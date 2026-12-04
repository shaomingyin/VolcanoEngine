//
//
#include <Volcano/Graphics/Drawable.h>

VOLCANO_GRAPHICS_BEGIN

Drawable::Drawable(Context& context, QObject* parent)
    : Object(context, parent)
    , flags_(FlagEnabled | FlagVisible)
    , detail_level_(1.0f) {
}

void Drawable::enable() noexcept {
    flags_ |= FlagEnabled;
}

void Drawable::disable() noexcept {
    flags_ &= ~FlagEnabled;
}


void Drawable::show() noexcept {
    flags_ |= FlagVisible;
}

void Drawable::hide() noexcept {
    flags_ &= ~FlagVisible;
}

void Drawable::setDetailLevel(float level) noexcept {
    detail_level_ = level;
}

void Drawable::tick() {
}

void Drawable::draw() {
}

VOLCANO_GRAPHICS_END
