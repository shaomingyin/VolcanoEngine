//
//
#ifndef VOLCANO_GRAPHICS_BUFFERALLOCATOR_H
#define VOLCANO_GRAPHICS_BUFFERALLOCATOR_H

#include <QList>
#include <QOpenGLBuffer>

extern "C" {
#include <buddy2.h>
}

#include <Volcano/Graphics/Common.h>
#include <Volcano/Graphics/Buffer.h>

VOLCANO_GRAPHICS_BEGIN

class BufferAllocator {
public:
    BufferAllocator(QOpenGLBuffer::Type type, QOpenGLBuffer::UsagePattern usage, GLsizei block_size = 64 * 1024 * 1024) noexcept;
    virtual ~BufferAllocator();

public:
    QOpenGLBuffer::Type type() const noexcept {
        return type_;
    }

    QOpenGLBuffer::UsagePattern usage() const noexcept {
        return usage_;
    }

    GLsizei blockSize() const noexcept {
        return block_size_;
    }

    Buffer* allocBuffer(GLsizei size);
    void dump() const;

private:
    class Block final: public QOpenGLBuffer {
    public:
        Block(Type type, GLsizei size);
        ~Block();

    public:
        Buffer* allocBuffer(GLsizei size);
        void dump() const;

    private:
        GLsizei size_;
        buddy2* allocator_;
    };

private:
    QOpenGLBuffer::Type type_;
    QOpenGLBuffer::UsagePattern usage_;
    GLsizei block_size_;
    QList<Block> blocks_;
};

VOLCANO_GRAPHICS_END

#endif // VOLCANO_GRAPHICS_BUFFERALLOCATOR_H
