//
//
#ifndef VOLCANO_GRAPHICS_DRAWABLE_H
#define VOLCANO_GRAPHICS_DRAWABLE_H

#include <Volcano/Graphics/Common.h>
#include <Volcano/Graphics/Object.h>

VOLCANO_GRAPHICS_BEGIN

class Drawable: public Object {
    Q_OBJECT

public:
    Drawable(Context& context, QObject* parent = nullptr);

public:
    bool isEnabled() const noexcept {
        return (flags_ & FlagEnabled);
    }

    bool isVisible() const noexcept {
        return (flags_ & FlagVisible);
    }

    float detailLevel() const noexcept {
        return detail_level_;
    }

    void update() {
        if (flags_ & FlagEnabled) {
            //tick(elapsed);
        }
    }

    void render() {
        if (isEnabled() && isVisible()) {
            draw();
        }
    }

    virtual void enable() noexcept;
    virtual void disable() noexcept;
    virtual void show() noexcept;
    virtual void hide() noexcept;
    virtual void setDetailLevel(float level) noexcept;

protected:
    virtual void tick();
    virtual void draw();

private:
    enum {
        FlagEnabled = 0x1,
        FlagVisible = 0x2
    };

    int flags_;
    float detail_level_;
};

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_DRAWABLE_H
