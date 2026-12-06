#ifndef VOLCANO_SIMULATION_INPUT_H
#define VOLCANO_SIMULATION_INPUT_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include <QObject>
#include <QPointF>
#include <QSet>

#include <Volcano/Simulation/Common.h>

VOLCANO_SIMULATION_BEGIN

class Input: public QObject {
    Q_OBJECT
    Q_PROPERTY(QPointF mousePosition READ mousePosition NOTIFY mousePositionChanged)
    Q_PROPERTY(int mouseButtons READ mouseButtons NOTIFY mouseButtonsChanged)
    Q_PROPERTY(int modifiers READ modifiers NOTIFY modifiersChanged)

public:
    using BindingId = std::uint64_t;
    static constexpr BindingId invalidBindingId = 0;

    struct Event {
        enum class Type { KeyPress, KeyRelease, MousePress, MouseRelease, MouseMove, Wheel, FocusLost };
        Event(Type type, int code, const QPointF& position, const QPointF& delta, int modifiers, bool autoRepeat) noexcept;
        Type type;
        int code;
        QPointF position;
        QPointF delta;
        int modifiers;
        bool autoRepeat;
    };

    using Handler = std::function<void(const Event&)>;

    explicit Input(QObject* parent = nullptr);

public:
    Q_INVOKABLE bool isKeyDown(int key) const noexcept;
    Q_INVOKABLE bool isMouseButtonDown(int button) const noexcept;
    QPointF mousePosition() const noexcept;
    int mouseButtons() const noexcept;
    int modifiers() const noexcept;

    BindingId bind(Event::Type type, Handler handler);
    BindingId bind(Event::Type type, int code, Handler handler);
    BindingId bind(Event::Type type, int code, int modifiers, Handler handler);
    bool unbind(BindingId id);
    void clearBindings() noexcept;
    std::size_t bindingCount() const noexcept;

    void handle(const Event& event);

signals:
    void keyPressed(int key, bool autoRepeat);
    void keyReleased(int key, bool autoRepeat);
    void mousePressed(int button, const QPointF& position);
    void mouseReleased(int button, const QPointF& position);
    void mouseMoved(const QPointF& position);
    void wheelMoved(const QPointF& delta, const QPointF& position);
    void focusLost();
    void mousePositionChanged();
    void mouseButtonsChanged();
    void modifiersChanged();

private:
    struct Binding {
        BindingId id;
        Event::Type type;
        bool matchCode;
        int code;
        bool matchModifiers;
        int modifiers;
        Handler handler;
    };

    BindingId addBinding(Event::Type type, bool matchCode, int code, bool matchModifiers, int modifiers,
                         Handler handler);
    void dispatchBindings(const Event& event);

private:
    QSet<int> keys_;
    QPointF mousePosition_;
    int mouseButtons_;
    int modifiers_;
    BindingId nextBindingId_;
    std::vector<Binding> bindings_;
};

VOLCANO_SIMULATION_END

#endif // VOLCANO_SIMULATION_INPUT_H
