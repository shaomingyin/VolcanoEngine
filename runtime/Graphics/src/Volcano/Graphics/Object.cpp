//
//
#include <Volcano/Graphics/Object.h>

VOLCANO_GRAPHICS_BEGIN

Object::Object(Context& context, QObject* parent)
    : QObject(parent)
    , context_(context) {
}

Context& Object::context() noexcept {
    return context_;
}

const Context& Object::context() const noexcept {
    return context_;
}

VOLCANO_GRAPHICS_END
