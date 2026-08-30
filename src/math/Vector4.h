/**********************************************************************\
* AUTHOR : HILLAIRE Sébastien
*
* MAIL   : hillaire_sebastien@yahoo.fr
* SITE   : sebastien.hillaire.free.fr
*
*	You are free to totally or partially use this file/code.
* If you do, please credit me in your software or demo and leave this
* note.
*	Share your work and your ideas as much as possible!
\*********************************************************************/

#ifndef VECTOR4_H
#define VECTOR4_H

#include <cmath>
#include <iostream>

#include "math/MathLibFunc.h"
#include "math/Vector3.h"

/**
 * A 4-component vector class.
 */
class Vector4 {
   public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;

    constexpr Vector4() noexcept : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
    constexpr Vector4(const float x, const float y, const float z, const float w) noexcept : x(x), y(y), z(z), w(w) {}
    constexpr explicit Vector4(const Vector3& v, const float w = 0.0f) noexcept : x(v.x), y(v.y), z(v.z), w(w) {}

    constexpr void set(const float newX, const float newY, const float newZ, const float newW) noexcept {
        x = newX;
        y = newY;
        z = newZ;
        w = newW;
    }

    constexpr void zero() noexcept {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 0.0f;
    }

    constexpr float operator[](int i) const noexcept { return (i == 0) ? x : ((i == 1) ? y : ((i == 2) ? z : w)); }
    constexpr float& operator[](int i) noexcept { return (i == 0) ? x : ((i == 1) ? y : ((i == 2) ? z : w)); }

    constexpr Vector4 operator-() const noexcept { return Vector4(-x, -y, -z, -w); }

    constexpr Vector4 operator+(const Vector4& v) const noexcept { return Vector4(x + v.x, y + v.y, z + v.z, w + v.w); }
    constexpr Vector4 operator-(const Vector4& v) const noexcept { return Vector4(x - v.x, y - v.y, z - v.z, w - v.w); }
    constexpr Vector4 operator*(const Vector4& v) const noexcept { return Vector4(x * v.x, y * v.y, z * v.z, w * v.w); }
    constexpr Vector4 operator/(const Vector4& v) const noexcept { return Vector4(x / v.x, y / v.y, z / v.z, w / v.w); }

    constexpr Vector4 operator*(const float v) const noexcept { return Vector4(x * v, y * v, z * v, w * v); }
    constexpr Vector4 operator/(const float v) const noexcept {
        const float inv = 1.0f / v;
        return Vector4(x * inv, y * inv, z * inv, w * inv);
    }

    Vector4& operator+=(const Vector4& v) noexcept {
        x += v.x;
        y += v.y;
        z += v.z;
        w += v.w;
        return *this;
    }
    Vector4& operator-=(const Vector4& v) noexcept {
        x -= v.x;
        y -= v.y;
        z -= v.z;
        w -= v.w;
        return *this;
    }
    Vector4& operator*=(const Vector4& v) noexcept {
        x *= v.x;
        y *= v.y;
        z *= v.z;
        w *= v.w;
        return *this;
    }
    Vector4& operator/=(const Vector4& v) noexcept {
        x /= v.x;
        y /= v.y;
        z /= v.z;
        w /= v.w;
        return *this;
    }

    Vector4& operator+=(const float v) noexcept {
        x += v;
        y += v;
        z += v;
        w += v;
        return *this;
    }
    Vector4& operator-=(const float v) noexcept {
        x -= v;
        y -= v;
        z -= v;
        w -= v;
        return *this;
    }
    Vector4& operator*=(const float v) noexcept {
        x *= v;
        y *= v;
        z *= v;
        w *= v;
        return *this;
    }
    Vector4& operator/=(const float v) noexcept {
        const float inv = 1.0f / v;
        x *= inv;
        y *= inv;
        z *= inv;
        w *= inv;
        return *this;
    }

    const float* toFloatPtr() const noexcept { return &x; }
    float* toFloatPtr() noexcept { return &x; }
    const float* data() const noexcept { return &x; }
    float* data() noexcept { return &x; }

    constexpr bool operator==(const Vector4& v) const noexcept {
        return (x == v.x) && (y == v.y) && (z == v.z) && (w == v.w);
    }
    constexpr bool operator!=(const Vector4& v) const noexcept {
        return (x != v.x) || (y != v.y) || (z != v.z) || (w != v.w);
    }
    constexpr bool equals(const Vector4& v) const noexcept {
        return (x == v.x) && (y == v.y) && (z == v.z) && (w == v.w);
    }

    void setPositiveValue() noexcept {
        x = std::abs(x);
        y = std::abs(y);
        z = std::abs(z);
        w = std::abs(w);
    }

    float length() const noexcept { return std::sqrt(x * x + y * y + z * z + w * w); }
    constexpr float lengthSquared() const noexcept { return (x * x + y * y + z * z + w * w); }

    void normalize() noexcept {
        const float len = length();
        if (len > 0.0f) {
            const float invLen = 1.0f / len;
            x *= invLen;
            y *= invLen;
            z *= invLen;
            w *= invLen;
        }
    }

    constexpr float dot(const Vector4& v) const noexcept { return (x * v.x + y * v.y + z * v.z + w * v.w); }

    constexpr void lerp(const Vector4& v1, const Vector4& v2, const float l) noexcept {
        if (l <= 0.0f) {
            *this = v1;
        } else if (l >= 1.0f) {
            *this = v2;
        } else {
            *this = v1 + (v2 - v1) * l;
        }
    }

    float getAngle(const Vector4& v) const noexcept {
        const float dotProd = dot(v);
        const float angle = std::acos(dotProd) * MATH_RAD2DEG;
        return (y < 0.0f) ? -angle : angle;
    }
};

extern const Vector4 vec4_origin1;
extern const Vector4 vec4_origin0;
extern const Vector4 vec4_Xaxis1;
extern const Vector4 vec4_Yaxis1;
extern const Vector4 vec4_Zaxis1;
extern const Vector4 vec4_Xaxis0;
extern const Vector4 vec4_Yaxis0;
extern const Vector4 vec4_Zaxis0;

#endif  // VECTOR4_H
