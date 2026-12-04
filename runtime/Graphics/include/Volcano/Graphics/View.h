//
//
#ifndef VOLCANO_GRAPHICS_VIEW_H
#define VOLCANO_GRAPHICS_VIEW_H

#include <vector>

#include <QColor>
#include <QUrl>
#include <QVector3D>
#include <QRectF>
#include <QMatrix4x4>

#include <Volcano/Graphics/ModelResource.h>

VOLCANO_GRAPHICS_BEGIN

struct LightData {
    int type;
    QVector3D position;
    QVector3D direction;
    QVector3D radiance;
    float coneCosine;
};

struct DrawItem {
    MeshData* mesh;
    const MaterialData* material;
    QMatrix4x4 modelView;
    float depth;
};

class View {
public:
	View() = default;
	View(int w, int h) noexcept;
    View(const QRectF& viewport, const QMatrix4x4& viewMatrix, const QMatrix4x4& projectionMatrix) noexcept;
    View(const View&) = default;
    View& operator=(const View&) = default;
    View(View&&) noexcept = default;
    View& operator=(View&&) noexcept = default;
	virtual ~View();

public:
	void reset() noexcept;

    QRectF& viewport() noexcept {
		return viewport_;
	}

    const QRectF& viewport() const noexcept {
		return viewport_;
	}

    const QMatrix4x4& viewMatrix() const noexcept {
		return view_matrix_;
	}

    const QMatrix4x4& projectionMatrix() const noexcept {
        return projection_matrix_;
	}

public:
    struct Model {
        QUrl source;
        QMatrix4x4 worldMatrix;
    };

    std::vector<Model> models;
    std::vector<LightData> lights;
    QVector3D ambient;
    QUrl skyboxSource;
    QColor backgroundColor;
    std::vector<DrawItem> opaque;
    std::vector<DrawItem> transparent;

private:
    QRectF viewport_;
    QMatrix4x4 view_matrix_;
    QMatrix4x4 projection_matrix_;
};

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_VIEW_H
