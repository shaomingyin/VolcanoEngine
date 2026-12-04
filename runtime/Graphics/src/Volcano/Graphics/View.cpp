//
//
#include <Volcano/Graphics/View.h>

VOLCANO_GRAPHICS_BEGIN

View::View(int, int) noexcept {
}

View::View(const QRectF& viewport, const QMatrix4x4& viewMatrix, const QMatrix4x4& projectionMatrix) noexcept
    : viewport_(viewport)
    , view_matrix_(viewMatrix)
    , projection_matrix_(projectionMatrix) {
}

View::~View() {
}

void View::reset() noexcept {
}

VOLCANO_GRAPHICS_END
