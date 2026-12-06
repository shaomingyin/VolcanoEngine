#include <Volcano/Simulation/Input.h>

#include <algorithm>
#include <utility>

#include <QPointer>

VOLCANO_SIMULATION_BEGIN

Input::Event::Event(Type type, int code, const QPointF& position, const QPointF& delta,
                    int modifiers, bool autoRepeat) noexcept
    : type(type), code(code), position(position), delta(delta), modifiers(modifiers), autoRepeat(autoRepeat) {
}

Input::Input(QObject* parent)
    : QObject(parent)
    , keys_()
    , mousePosition_()
    , mouseButtons_(0)
    , modifiers_(0)
    , nextBindingId_(1)
    , bindings_() {
}

bool Input::isKeyDown(int key) const noexcept { return keys_.contains(key); }
bool Input::isMouseButtonDown(int button) const noexcept { return (mouseButtons_ & button) != 0; }
QPointF Input::mousePosition() const noexcept { return mousePosition_; }
int Input::mouseButtons() const noexcept { return mouseButtons_; }
int Input::modifiers() const noexcept { return modifiers_; }

Input::BindingId Input::bind(Event::Type type, Handler handler) {
    return addBinding(type, false, 0, false, 0, std::move(handler));
}

Input::BindingId Input::bind(Event::Type type, int code, Handler handler) {
    return addBinding(type, true, code, false, 0, std::move(handler));
}

Input::BindingId Input::bind(Event::Type type, int code, int modifiers, Handler handler) {
    return addBinding(type, true, code, true, modifiers, std::move(handler));
}

bool Input::unbind(BindingId id) {
    if (id == invalidBindingId) {
        return false;
    }
    const auto removed = std::erase_if(bindings_, [id](const Binding& binding) {
        return binding.id == id;
    });
    return removed > 0;
}

void Input::clearBindings() noexcept {
    bindings_.clear();
}

std::size_t Input::bindingCount() const noexcept {
    return bindings_.size();
}

Input::BindingId Input::addBinding(Event::Type type, bool matchCode, int code, bool matchModifiers, int modifiers,
                                   Handler handler) {
    if (!handler) {
        return invalidBindingId;
    }
    const BindingId id = nextBindingId_++;
    bindings_.push_back({id, type, matchCode, code, matchModifiers, modifiers, std::move(handler)});
    return id;
}

void Input::dispatchBindings(const Event& event) {
    if (bindings_.empty()) {
        return;
    }
    std::vector<Binding> snapshot;
    snapshot.reserve(bindings_.size());
    for (const auto& binding: bindings_) {
        if (binding.type != event.type) {
            continue;
        }
        if (binding.matchCode && binding.code != event.code) {
            continue;
        }
        if (binding.matchModifiers && binding.modifiers != event.modifiers) {
            continue;
        }
        snapshot.push_back(binding);
    }
    const QPointer<Input> guard(this);
    for (const auto& binding: snapshot) {
        if (!guard) {
            return;
        }
        const bool active = std::ranges::any_of(bindings_, [id = binding.id](const Binding& entry) {
            return entry.id == id;
        });
        if (active && binding.handler) {
            binding.handler(event);
        }
    }
}

void Input::handle(const Event& event) {
    if (event.type == Event::Type::FocusLost) {
        const auto keys = std::exchange(keys_, {});
        const int buttons = std::exchange(mouseButtons_, 0);
        const int modifiers = std::exchange(modifiers_, 0);
        if (buttons) emit mouseButtonsChanged();
        if (modifiers) emit modifiersChanged();
        for (const int key: keys) emit keyReleased(key, false);
        for (unsigned bit = 1; bit && bit <= static_cast<unsigned>(Qt::MaxMouseButton); bit <<= 1) {
            if (static_cast<unsigned>(buttons) & bit) emit mouseReleased(static_cast<int>(bit), mousePosition_);
        }
        emit focusLost();
        dispatchBindings(event);
        return;
    }
    if (modifiers_ != event.modifiers) {
        modifiers_ = event.modifiers;
        emit modifiersChanged();
    }
    switch (event.type) {
    case Event::Type::KeyPress:
        keys_.insert(event.code);
        emit keyPressed(event.code, event.autoRepeat);
        break;
    case Event::Type::KeyRelease:
        if (!event.autoRepeat) keys_.remove(event.code);
        emit keyReleased(event.code, event.autoRepeat);
        break;
    case Event::Type::MousePress:
    case Event::Type::MouseRelease:
    case Event::Type::MouseMove:
    case Event::Type::Wheel: {
        if (mousePosition_ != event.position) {
            mousePosition_ = event.position;
            emit mousePositionChanged();
        }
        if (event.type == Event::Type::MousePress || event.type == Event::Type::MouseRelease) {
            const int buttons = event.type == Event::Type::MousePress ? mouseButtons_ | event.code : mouseButtons_ & ~event.code;
            if (buttons != mouseButtons_) {
                mouseButtons_ = buttons;
                emit mouseButtonsChanged();
            }
            if (event.type == Event::Type::MousePress) emit mousePressed(event.code, mousePosition_);
            else emit mouseReleased(event.code, mousePosition_);
        } else if (event.type == Event::Type::MouseMove) {
            emit mouseMoved(mousePosition_);
        } else {
            emit wheelMoved(event.delta, mousePosition_);
        }
        break;
    }
    case Event::Type::FocusLost:
        break;
    }
    dispatchBindings(event);
}

VOLCANO_SIMULATION_END
