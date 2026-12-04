//
//
#ifndef VOLCANO_MATH_H
#define VOLCANO_MATH_H

#include <cmath>

#include <QMetaType>

#include <Volcano/Common.h>

VOLCANO_BEGIN

class Vector2 final {
    Q_GADGET
    Q_PROPERTY(float x READ x WRITE setX FINAL)
    Q_PROPERTY(float y READ y WRITE setY FINAL)

public:
    Vector2() = default;
    Vector2(const Vector2&) = default;

    Vector2(float x, float y) noexcept
        : v_(x, y) {
    }

    Vector2(const Eigen::Vector2f& v) noexcept
        : v_(v) {
    }

    Vector2& operator=(const Vector2&) = default;

    Vector2& operator=(const Eigen::Vector2f& v) noexcept {
        v_ = v;
        return (*this);
    }

    bool operator==(const Vector2& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Vector2f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Vector2& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Vector2f& v) const noexcept {
        return !v_.isApprox(v);
    }

    Vector2& operator+=(const Vector2& v) noexcept {
        v_ += v.v_;
        return (*this);
    }

    Vector2& operator+=(const Eigen::Vector2f& v) noexcept {
        v_ += v;
        return (*this);
    }

    friend Vector2 operator+(const Vector2& a, const Vector2& b) noexcept {
        return Vector2(a.v_ + b.v_);
    }

    friend Vector2 operator+(const Vector2& a, const Eigen::Vector2f& b) noexcept {
        return Vector2(a.v_ + b);
    }

    Vector2& operator-=(const Vector2& v) noexcept {
        v_ -= v.v_;
        return (*this);
    }

    Vector2& operator-=(const Eigen::Vector2f& v) noexcept {
        v_ -= v;
        return (*this);
    }

    friend Vector2 operator-(const Vector2& a, const Vector2& b) noexcept {
        return Vector2(a.v_ - b.v_);
    }

    friend Vector2 operator-(const Vector2& a, const Eigen::Vector2f& b) noexcept {
        return Vector2(a.v_ - b);
    }

    Vector2& operator*=(float v) noexcept {
        v_ *= v;
        return (*this);
    }

    Vector2& operator*=(const Vector2& v) noexcept {
        v_.cwiseProduct(v.v_);
        return (*this);
    }

    Vector2& operator*=(const Eigen::Vector2f& v) noexcept {
        v_.cwiseProduct(v);
        return (*this);
    }

    friend Vector2 operator*(const Vector2& a, float v) noexcept {
        return Vector2(a.v_ * v);
    }

    Vector2& operator/=(float v) noexcept {
        v_ /= v;
        return (*this);
    }

    friend Vector2 operator/(const Vector2& a, float v) noexcept {
        return Vector2(a.v_ / v);
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Vector2f& toEigen() const noexcept {
        return v_;
    }

    float x() const noexcept {
        return v_.x();
    }

    void setX(float v) noexcept {
        v_.x() = v;
    }

    float y() const noexcept {
        return v_.x();
    }

    void setY(float v) noexcept {
        v_.y() = v;
    }

    Q_INVOKABLE void normalize() noexcept {
        v_.normalize();
    }

private:
    Eigen::Vector2f v_;
};

class Vector3 final {
    Q_GADGET
    Q_PROPERTY(float x READ x WRITE setX FINAL)
    Q_PROPERTY(float y READ y WRITE setY FINAL)
    Q_PROPERTY(float z READ z WRITE setZ FINAL)

public:
    Vector3() = default;
    Vector3(const Vector3&) = default;
    Vector3& operator=(const Vector3&) = default;

    Vector3(float x, float y, float z) noexcept
        : v_(x, y, z) {
    }

    Vector3(const Eigen::Vector3f& v) noexcept
        : v_(v) {
    }

    Vector3& operator=(const Eigen::Vector3f& v) noexcept {
        v_ = v;
        return (*this);
    }

    bool operator==(const Vector3& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Vector3f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Vector3& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Vector3f& v) const noexcept {
        return !v_.isApprox(v);
    }

    Vector3& operator+=(const Vector3& v) noexcept {
        v_ += v.v_;
        return (*this);
    }

    Vector3& operator+=(const Eigen::Vector3f& v) noexcept {
        v_ += v;
        return (*this);
    }

    friend Vector3 operator+(const Vector3& a, const Vector3& b) noexcept {
        return Vector3(a.v_ + b.v_);
    }

    friend Vector3 operator+(const Vector3& a, const Eigen::Vector3f& b) noexcept {
        return Vector3(a.v_ + b);
    }

    Vector3& operator-=(const Vector3& v) noexcept {
        v_ -= v.v_;
        return (*this);
    }

    Vector3& operator-=(const Eigen::Vector3f& v) noexcept {
        v_ -= v;
        return (*this);
    }

    friend Vector3 operator-(const Vector3& a, const Vector3& b) noexcept {
        return Vector3(a.v_ - b.v_);
    }

    friend Vector3 operator-(const Vector3& a, const Eigen::Vector3f& b) noexcept {
        return Vector3(a.v_ - b);
    }

    Vector3& operator*=(float v) noexcept {
        v_ *= v;
        return (*this);
    }

    Vector3& operator*=(const Vector3& v) noexcept {
        v_.cross(v.v_);
        return (*this);
    }

    Vector3& operator*=(const Eigen::Vector3f& v) noexcept {
        v_.cross(v);
        return (*this);
    }

    friend Vector3 operator*(const Vector3& a, float v) noexcept {
        return Vector3(a.v_ * v);
    }

    friend Vector3 operator*(const Vector3& a, const Vector3& b) noexcept {
        return Vector3(a.v_.cross(b.v_));
    }

    friend Vector3 operator*(const Vector3& a, const Eigen::Vector3f& b) noexcept {
        return Vector3(a.v_.cross(b));
    }

    Vector3& operator/=(float v) noexcept {
        v_ /= v;
        return (*this);
    }

    friend Vector3 operator/(const Vector3& a, float v) noexcept {
        return Vector3(a.v_ / v);
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Vector3f& toEigen() const noexcept {
        return v_;
    }

    float x() const noexcept {
        return v_.x();
    }

    void setX(float v) noexcept {
        v_.x() = v;
    }

    float y() const noexcept {
        return v_.x();
    }

    void setY(float v) noexcept {
        v_.y() = v;
    }

    float z() const noexcept {
        return v_.z();
    }

    void setZ(float v) noexcept {
        v_.z() = v;
    }

    Q_INVOKABLE void normalize() noexcept {
        v_.normalize();
    }

    Q_INVOKABLE Vector2 toVector2() const noexcept {
        return Vector2(x(), y());
    }

private:
    Eigen::Vector3f v_;
};

class Vector4 final {
    Q_GADGET
    Q_PROPERTY(float x READ x WRITE setX FINAL)
    Q_PROPERTY(float y READ y WRITE setY FINAL)
    Q_PROPERTY(float z READ z WRITE setZ FINAL)
    Q_PROPERTY(float w READ w WRITE setW FINAL)

public:
    Vector4() = default;
    Vector4(const Vector4&) = default;
    Vector4& operator=(const Vector4&) = default;

    Vector4(float x, float y, float z, float w) noexcept
        : v_(x, y, z, w) {
    }

    Vector4(const Eigen::Vector4f& v) noexcept
        : v_(v) {
    }

    Vector4& operator=(const Eigen::Vector4f& v) noexcept {
        v_ = v;
        return (*this);
    }

    bool operator==(const Vector4& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Vector4f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Vector4& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Vector4f& v) const noexcept {
        return !v_.isApprox(v);
    }

    Vector4& operator+=(const Vector4& v) noexcept {
        v_ += v.v_;
        return (*this);
    }

    Vector4& operator+=(const Eigen::Vector4f& v) noexcept {
        v_ += v;
        return (*this);
    }

    friend Vector4 operator+(const Vector4& a, const Vector4& b) noexcept {
        return Vector4(a.v_ + b.v_);
    }

    friend Vector4 operator+(const Vector4& a, const Eigen::Vector4f& b) noexcept {
        return Vector4(a.v_ + b);
    }

    Vector4& operator-=(const Vector4& v) noexcept {
        v_ -= v.v_;
        return (*this);
    }

    Vector4& operator-=(const Eigen::Vector4f& v) noexcept {
        v_ -= v;
        return (*this);
    }

    friend Vector4 operator-(const Vector4& a, const Vector4& b) noexcept {
        return Vector4(a.v_ - b.v_);
    }

    friend Vector4 operator-(const Vector4& a, const Eigen::Vector4f& b) noexcept {
        return Vector4(a.v_ - b);
    }

    Vector4& operator*=(float v) noexcept {
        v_ *= v;
        return (*this);
    }

    friend Vector4 operator*(const Vector4& a, float v) noexcept {
        return Vector4(a.v_ * v);
    }

    Vector4& operator/=(float v) noexcept {
        v_ /= v;
        return (*this);
    }

    friend Vector4 operator/(const Vector4& a, float v) noexcept {
        return Vector4(a.v_ / v);
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Vector4f& toEigen() const noexcept {
        return v_;
    }

    float x() const noexcept {
        return v_.x();
    }

    void setX(float v) noexcept {
        v_.x() = v;
    }

    float y() const noexcept {
        return v_.x();
    }

    void setY(float v) noexcept {
        v_.y() = v;
    }

    float z() const noexcept {
        return v_.z();
    }

    void setZ(float v) noexcept {
        v_.z() = v;
    }

    float w() const noexcept {
        return v_.w();
    }

    void setW(float v) noexcept {
        v_.w() = v;
    }

    Q_INVOKABLE void normalize() noexcept {
        v_.normalize();
    }

    Q_INVOKABLE Vector2 toVector2() const noexcept {
        return Vector2(v_.x(), v_.y());
    }

    Q_INVOKABLE Vector3 toVector3() const noexcept {
        return Vector3(v_.x(), v_.y(), v_.z());
    }

private:
    Eigen::Vector4f v_;
};

class Matrix2 final {
    Q_GADGET

public:
    Matrix2() = default;
    Matrix2(const Matrix2&) = default;
    Matrix2& operator=(const Matrix2&) = default;

    Matrix2(const Eigen::Matrix2f& v) noexcept
        : v_(v) {
    }

    Matrix2& operator=(const Eigen::Matrix2f& v) noexcept {
        v_ = v;
        return (*this);
    }

    bool operator==(const Matrix2& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Matrix2f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Matrix2& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Matrix2f& v) const noexcept {
        return !v_.isApprox(v);
    }

    Matrix2& operator+=(const Matrix2& v) noexcept {
        v_ += v.v_;
        return (*this);
    }

    Matrix2& operator+=(const Eigen::Matrix2f& v) noexcept {
        v_ += v;
        return (*this);
    }

    friend Matrix2 operator+(const Matrix2& a, const Matrix2& b) noexcept {
        return Matrix2(a.v_ + b.v_);
    }

    friend Matrix2 operator+(const Matrix2& a, const Eigen::Matrix2f& b) noexcept {
        return Matrix2(a.v_ + b);
    }

    Matrix2& operator-=(const Matrix2& v) noexcept {
        v_ -= v.v_;
        return (*this);
    }

    Matrix2& operator-=(const Eigen::Matrix2f& v) noexcept {
        v_ -= v;
        return (*this);
    }

    friend Matrix2 operator-(const Matrix2& a, const Matrix2& b) noexcept {
        return Matrix2(a.v_ - b.v_);
    }

    friend Matrix2 operator-(const Matrix2& a, const Eigen::Matrix2f& b) noexcept {
        return Matrix2(a.v_ - b);
    }

    Matrix2& operator*=(float v) noexcept {
        v_ *= v;
        return (*this);
    }

    Matrix2& operator*=(const Matrix2& v) noexcept {
        v_ *= v.v_;
        return (*this);
    }

    Matrix2& operator*=(const Eigen::Matrix2f& v) noexcept {
        v_ *= v;
        return (*this);
    }

    friend Matrix2 operator*(const Matrix2& a, float v) noexcept {
        return Matrix2(a.v_ * v);
    }

    friend Matrix2 operator*(const Matrix2& a, const Matrix2& b) noexcept {
        return Matrix2(a.v_ * b.v_);
    }

    friend Matrix2 operator*(const Matrix2& a, const Eigen::Matrix2f& b) noexcept {
        return Matrix2(a.v_ * b);
    }

    friend Vector2 operator*(const Matrix2& a, const Vector2& b) noexcept {
        return Vector2(a.v_ * b.toEigen());
    }

    friend Vector2 operator*(const Matrix2& a, const Eigen::Vector2f& b) noexcept {
        return Vector2(a.v_ * b);
    }

    Matrix2& operator/=(float v) noexcept {
        v_ /= v;
        return (*this);
    }

    friend Matrix2 operator/(const Matrix2& a, float v) noexcept {
        return Matrix2(a.v_ / v);
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Matrix2f& toEigen() const noexcept {
        return v_;
    }

private:
    Eigen::Matrix2f v_;
};

class Matrix3 final {
    Q_GADGET

public:
    Matrix3() = default;
    Matrix3(const Matrix3&) = default;
    Matrix3& operator=(const Matrix3&) = default;

    Matrix3(const Eigen::Matrix3f& v) noexcept
        : v_(v) {
    }

    Matrix3& operator=(const Eigen::Matrix3f& v) noexcept {
        v_ = v;
        return (*this);
    }

    bool operator==(const Matrix3& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Matrix3f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Matrix3& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Matrix3f& v) const noexcept {
        return !v_.isApprox(v);
    }

    Matrix3& operator+=(const Matrix3& v) noexcept {
        v_ += v.v_;
        return (*this);
    }

    Matrix3& operator+=(const Eigen::Matrix3f& v) noexcept {
        v_ += v;
        return (*this);
    }

    friend Matrix3 operator+(const Matrix3& a, const Matrix3& b) noexcept {
        return Matrix3(a.v_ + b.v_);
    }

    friend Matrix3 operator+(const Matrix3& a, const Eigen::Matrix3f& b) noexcept {
        return Matrix3(a.v_ + b);
    }

    Matrix3& operator-=(const Matrix3& v) noexcept {
        v_ -= v.v_;
        return (*this);
    }

    Matrix3& operator-=(const Eigen::Matrix3f& v) noexcept {
        v_ -= v;
        return (*this);
    }

    friend Matrix3 operator-(const Matrix3& a, const Matrix3& b) noexcept {
        return Matrix3(a.v_ - b.v_);
    }

    friend Matrix3 operator-(const Matrix3& a, const Eigen::Matrix3f& b) noexcept {
        return Matrix3(a.v_ - b);
    }

    Matrix3& operator*=(float v) noexcept {
        v_ *= v;
        return (*this);
    }

    Matrix3& operator*=(const Matrix3& v) noexcept {
        v_ *= v.v_;
        return (*this);
    }

    Matrix3& operator*=(const Eigen::Matrix3f& v) noexcept {
        v_ *= v;
        return (*this);
    }

    friend Matrix3 operator*(const Matrix3& a, float v) noexcept {
        return Matrix3(a.v_ * v);
    }

    friend Matrix3 operator*(const Matrix3& a, const Matrix3& b) noexcept {
        return Matrix3(a.v_ * b.v_);
    }

    friend Matrix3 operator*(const Matrix3& a, const Eigen::Matrix3f& b) noexcept {
        return Matrix3(a.v_ * b);
    }

    friend Vector3 operator*(const Matrix3& a, const Vector3& b) noexcept {
        return Vector3(a.v_ * b.toEigen());
    }

    friend Vector3 operator*(const Matrix3& a, const Eigen::Vector3f& b) noexcept {
        return Vector3(a.v_ * b);
    }

    Matrix3& operator/=(float v) noexcept {
        v_ /= v;
        return (*this);
    }

    friend Matrix3 operator/(const Matrix3& a, float v) noexcept {
        return Matrix3(a.v_ / v);
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Matrix3f& toEigen() const noexcept {
        return v_;
    }

private:
    Eigen::Matrix3f v_;
};

class Matrix4 final {
    Q_GADGET

public:
    Matrix4() = default;
    Matrix4(const Matrix4&) = default;
    Matrix4& operator=(const Matrix4&) = default;

    Matrix4(const Eigen::Matrix4f& v) noexcept
        : v_(v) {
    }

    Matrix4& operator=(const Eigen::Matrix4f& v) noexcept {
        v_ = v;
        return (*this);
    }

    bool operator==(const Matrix4& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Matrix4f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Matrix4& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Matrix4f& v) const noexcept {
        return !v_.isApprox(v);
    }

    Matrix4& operator+=(const Matrix4& v) noexcept {
        v_ += v.v_;
        return (*this);
    }

    Matrix4& operator+=(const Eigen::Matrix4f& v) noexcept {
        v_ += v;
        return (*this);
    }

    friend Matrix4 operator+(const Matrix4& a, const Matrix4& b) noexcept {
        return Matrix4(a.v_ + b.v_);
    }

    friend Matrix4 operator+(const Matrix4& a, const Eigen::Matrix4f& b) noexcept {
        return Matrix4(a.v_ + b);
    }

    Matrix4& operator-=(const Matrix4& v) noexcept {
        v_ -= v.v_;
        return (*this);
    }

    Matrix4& operator-=(const Eigen::Matrix4f& v) noexcept {
        v_ -= v;
        return (*this);
    }

    friend Matrix4 operator-(const Matrix4& a, const Matrix4& b) noexcept {
        return Matrix4(a.v_ - b.v_);
    }

    friend Matrix4 operator-(const Matrix4& a, const Eigen::Matrix4f& b) noexcept {
        return Matrix4(a.v_ - b);
    }

    Matrix4& operator*=(float v) noexcept {
        v_ *= v;
        return (*this);
    }

    Matrix4& operator*=(const Matrix4& v) noexcept {
        v_ *= v.v_;
        return (*this);
    }

    Matrix4& operator*=(const Eigen::Matrix4f& v) noexcept {
        v_ *= v;
        return (*this);
    }

    friend Matrix4 operator*(const Matrix4& a, float v) noexcept {
        return Matrix4(a.v_ * v);
    }

    friend Matrix4 operator*(const Matrix4& a, const Matrix4& b) noexcept {
        return Matrix4(a.v_ * b.v_);
    }

    friend Matrix4 operator*(const Matrix4& a, const Eigen::Matrix4f& b) noexcept {
        return Matrix4(a.v_ * b);
    }

    friend Vector4 operator*(const Matrix4& a, const Vector4& b) noexcept {
        return Vector4(a.v_ * b.toEigen());
    }

    friend Vector4 operator*(const Matrix4& a, const Eigen::Vector4f& b) noexcept {
        return Vector4(a.v_ * b);
    }

    Matrix4& operator/=(float v) noexcept {
        v_ /= v;
        return (*this);
    }

    friend Matrix4 operator/(const Matrix4& a, float v) noexcept {
        return Matrix4(a.v_ / v);
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Matrix4f& toEigen() const noexcept {
        return v_;
    }

private:
    Eigen::Matrix4f v_;
};

class AngleAxis final {
    Q_GADGET
    Q_PROPERTY(float angle READ angle WRITE setAngle FINAL)
    Q_PROPERTY(Vector3 axis READ axis WRITE setAxis FINAL)

public:
    AngleAxis() = default;
    AngleAxis(const AngleAxis&) = default;
    AngleAxis& operator=(const AngleAxis&) = default;

    AngleAxis(const Eigen::Matrix3f& v) noexcept
        : v_(v) {
    }

    AngleAxis(const Matrix3& v) noexcept
        : v_(v.toEigen()) {
    }

    AngleAxis(const Eigen::AngleAxisf& v) noexcept
        : v_(v) {
    }

    AngleAxis& operator=(const Eigen::AngleAxisf& v) noexcept {
        v_ = v;
        return (*this);
    }

    bool operator==(const AngleAxis& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::AngleAxisf& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const AngleAxis& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::AngleAxisf& v) const noexcept {
        return !v_.isApprox(v);
    }

    const Eigen::AngleAxisf& toEigen() const noexcept {
        return v_;
    }

    float angle() const noexcept {
        return v_.angle();
    }

    void setAngle(float v) noexcept {
        v_.angle() = v;
    }

    Vector3 axis() const noexcept {
        return Vector3(v_.axis());
    }

    void setAxis(const Vector3& v) noexcept {
        v_.axis() = v.toEigen();
    }

private:
    Eigen::AngleAxisf v_;
};

class Quaternion final {
    Q_GADGET
    Q_PROPERTY(float x READ x WRITE setX FINAL)
    Q_PROPERTY(float y READ y WRITE setY FINAL)
    Q_PROPERTY(float z READ z WRITE setZ FINAL)
    Q_PROPERTY(float w READ w WRITE setW FINAL)

public:
    Quaternion() = default;
    Quaternion(const Quaternion&) = default;
    Quaternion& operator=(const Quaternion&) = default;

    Quaternion(float w, float x, float y, float z) noexcept
        : v_(w, x, y, z) {
    }

    Quaternion(const Eigen::Quaternionf& v) noexcept
        : v_(v) {
    }

    bool operator==(const Quaternion& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Quaternionf& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Quaternion& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Quaternionf& v) const noexcept {
        return !v_.isApprox(v);
    }

    float x() const noexcept {
        return v_.x();
    }

    void setX(float v) noexcept {
        v_.x() = v;
    }

    float y() const noexcept {
        return v_.x();
    }

    void setY(float v) noexcept {
        v_.y() = v;
    }

    float z() const noexcept {
        return v_.z();
    }

    void setZ(float v) noexcept {
        v_.z() = v;
    }

    float w() const noexcept {
        return v_.w();
    }

    void setW(float v) noexcept {
        v_.w() = v;
    }

    const Eigen::Quaternionf& toEigen() const noexcept {
        return v_;
    }

    Q_INVOKABLE void normalize() noexcept {
        v_.normalize();
    }

    Q_INVOKABLE Matrix3 toRotationMatrix() const noexcept {
        return v_.toRotationMatrix();
    }

private:
    Eigen::Quaternionf v_;
};

class Affine2 final {
    Q_GADGET
    Q_PROPERTY(Vector2 translation READ translation WRITE setTranslation FINAL)
    Q_PROPERTY(Vector2 scaling READ scaling WRITE setScaling FINAL)
    Q_PROPERTY(Matrix2 rotation READ rotation WRITE setRotation FINAL)

public:
    Affine2() = default;
    Affine2(const Affine2&) = default;
    Affine2& operator=(const Affine2&) = default;

    Affine2(const Eigen::Affine2f& v) noexcept
        : v_(v) {
    }

    bool operator==(const Affine2& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Affine2f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Affine2& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Affine2f& v) const noexcept {
        return !v_.isApprox(v);
    }

    friend Affine2 operator*(const Affine2& a, const Affine2& b) noexcept {
        return Affine2(a.v_ * b.v_);
    }

    friend Vector2 operator*(const Affine2& a, const Vector2& b) noexcept {
        return Vector2(a.v_ * b.toEigen());
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Affine2f& toEigen() const noexcept {
        return v_;
    }

    Vector2 translation() const noexcept {
        return Vector2(v_.translation());
    }

    void setTranslation(const Vector2& v) noexcept {
        v_.translate(v.toEigen());
    }

    Vector2 scaling() const noexcept {
        auto linear = v_.linear();
        return Vector2(linear.col(0).norm(), linear.col(1).norm());
    }

    void setScaling(const Vector2& v) noexcept {
        v_.scale(v.toEigen());
    }

    Matrix2 rotation() const noexcept {
        return Matrix2(v_.rotation());
    }

    void setRotation(const Matrix2& v) noexcept {
        v_.rotate(v.toEigen());
    }

    Q_INVOKABLE void setToIdentity() noexcept {
        v_ = Eigen::Affine2f::Identity();
    }

private:
    Eigen::Affine2f v_;
};

class Affine3 final {
    Q_GADGET
    Q_PROPERTY(Vector3 translation READ translation WRITE setTranslation FINAL)
    Q_PROPERTY(Vector3 scaling READ scaling WRITE setScaling FINAL)
    Q_PROPERTY(Matrix3 rotation READ rotation WRITE setRotation FINAL)

public:
    Affine3() = default;
    Affine3(const Affine3&) = default;
    Affine3& operator=(const Affine3&) = default;

    static const Affine3& identity() noexcept;

    Affine3(const Eigen::Affine3f& v) noexcept
        : v_(v) {
    }

    bool operator==(const Affine3& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Affine3f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Affine3& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Affine3f& v) const noexcept {
        return !v_.isApprox(v);
    }

    friend Affine3 operator*(const Affine3& a, const Affine3& b) noexcept {
        return Affine3(a * b);
    }

    friend Vector3 operator*(const Affine3& a, const Vector3& b) noexcept {
        return Vector3(a * b);
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Affine3f& toEigen() const noexcept {
        return v_;
    }

    Vector3 translation() const noexcept {
        return Vector3(v_.translation());
    }

    void setTranslation(const Vector3& v) noexcept {
        v_.translate(v.toEigen());
    }

    Vector3 scaling() const noexcept {
        auto linear = v_.linear();
        return Vector3(linear.col(0).norm(), linear.col(1).norm(), linear.col(2).norm());
    }

    void setScaling(const Vector3& v) noexcept {
        v_.scale(v.toEigen());
    }

    Matrix3 rotation() const noexcept {
        return Matrix3(v_.rotation());
    }

    void setRotation(const Matrix3& v) noexcept {
        v_.rotate(v.toEigen());
    }

    void setRotation(const AngleAxis& v) noexcept {
        v_.rotate(v.toEigen());
    }

    Q_INVOKABLE void setToIdentity() noexcept {
        v_ = Eigen::Affine3f::Identity();
    }

    Q_INVOKABLE Affine3 inverted() const noexcept {
        return v_.inverse();
    }

private:
    Eigen::Affine3f v_;
};

class Projective3 final {
    Q_GADGET

public:
    Projective3() = default;
    Projective3(const Projective3&) = default;
    Projective3& operator=(const Projective3&) = default;

    Projective3(const Eigen::Projective3f& v) noexcept
        : v_(v) {
    }

    bool operator==(const Projective3& v) const noexcept {
        return v_.isApprox(v.toEigen());
    }

    bool operator==(const Eigen::Projective3f& v) const noexcept {
        return v_.isApprox(v);
    }

    bool operator!=(const Projective3& v) const noexcept {
        return !v_.isApprox(v.toEigen());
    }

    bool operator!=(const Eigen::Projective3f& v) const noexcept {
        return !v_.isApprox(v);
    }

    float* data() noexcept {
        return v_.data();
    }

    const float* data() const noexcept {
        return v_.data();
    }

    const Eigen::Projective3f& toEigen() const noexcept {
        return v_;
    }

    Q_INVOKABLE void frustum(float left, float right, float bottom, float top, float near_plane, float far_plane) noexcept {
    }

    Q_INVOKABLE void ortho(float left, float right, float bottom, float top, float near_plane, float far_plane) noexcept {
    }

    Q_INVOKABLE void perspective(float vfov, float aspect_ratio, float near_plane, float far_plane) noexcept {
    }

private:
    Eigen::Projective3f v_;
};

VOLCANO_END

#endif // VOLCANO_MATH_H
