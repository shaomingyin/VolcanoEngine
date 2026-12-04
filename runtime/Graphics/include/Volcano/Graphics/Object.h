//
//
#ifndef VOLCANO_GRAPHICS_OBJECT_H
#define VOLCANO_GRAPHICS_OBJECT_H

#include <QObject>

#include <Volcano/Graphics/Common.h>
#include <Volcano/Graphics/Context.h>

VOLCANO_GRAPHICS_BEGIN

class Object: public QObject {
    Q_OBJECT

public:
    explicit Object(Context& context, QObject* parent = nullptr);
    ~Object() override = default;

public:
    Context& context() noexcept;
    const Context& context() const noexcept;

private:
    Context& context_;
};

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_OBJECT_H
