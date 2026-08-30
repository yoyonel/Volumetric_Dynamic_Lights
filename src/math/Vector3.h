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

#ifndef VECTOR3_H
#define VECTOR3_H

#include <cmath>
#include <iostream>

#include "math/MathLibFunc.h"

/**
 * A 3-component vector class.
 */
class Vector3 {
   public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr Vector3() noexcept : x(0.0f), y(0.0f), z(0.0f) {}
    constexpr Vector3(const float x, const float y, const float z) noexcept : x(x), y(y), z(z) {}

    constexpr void set(const float newX, const float newY, const float newZ) noexcept {
        x = newX;
        y = newY;
        z = newZ;
    }

    constexpr void zero() noexcept {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    }

    constexpr float operator[](int i) const noexcept { return (i == 0) ? x : ((i == 1) ? y : z); }
    constexpr float& operator[](int i) noexcept { return (i == 0) ? x : ((i == 1) ? y : z); }

    constexpr Vector3 operator-() const noexcept { return Vector3(-x, -y, -z); }

    constexpr Vector3 operator+(const Vector3& v) const noexcept { return Vector3(x + v.x, y + v.y, z + v.z); }
    constexpr Vector3 operator-(const Vector3& v) const noexcept { return Vector3(x - v.x, y - v.y, z - v.z); }
    constexpr Vector3 operator*(const Vector3& v) const noexcept { return Vector3(x * v.x, y * v.y, z * v.z); }
    constexpr Vector3 operator/(const Vector3& v) const noexcept { return Vector3(x / v.x, y / v.y, z / v.z); }

    constexpr Vector3 operator*(const float v) const noexcept { return Vector3(x * v, y * v, z * v); }
    constexpr Vector3 operator/(const float v) const noexcept {
        const float inv = 1.0f / v;
        return Vector3(x * inv, y * inv, z * inv);
    }

    Vector3& operator+=(const Vector3& v) noexcept {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
    Vector3& operator-=(const Vector3& v) noexcept {
        x -= v.x;
        y -= v.y;
        z -= v.z;
        return *this;
    }
    Vector3& operator*=(const Vector3& v) noexcept {
        x *= v.x;
        y *= v.y;
        z *= v.z;
        return *this;
    }
    Vector3& operator/=(const Vector3& v) noexcept {
        x /= v.x;
        y /= v.y;
        z /= v.z;
        return *this;
    }

    Vector3& operator+=(const float v) noexcept {
        x += v;
        y += v;
        z += v;
        return *this;
    }
    Vector3& operator-=(const float v) noexcept {
        x -= v;
        y -= v;
        z -= v;
        return *this;
    }
    Vector3& operator*=(const float v) noexcept {
        x *= v;
        y *= v;
        z *= v;
        return *this;
    }
    Vector3& operator/=(const float v) noexcept {
        const float inv = 1.0f / v;
        x *= inv;
        y *= inv;
        z *= inv;
        return *this;
    }

    const float* toFloatPtr() const noexcept { return &x; }
    float* toFloatPtr() noexcept { return &x; }
    const float* data() const noexcept { return &x; }
    float* data() noexcept { return &x; }

    constexpr bool operator==(const Vector3& v) const noexcept { return (x == v.x) && (y == v.y) && (z == v.z); }
    constexpr bool operator!=(const Vector3& v) const noexcept { return (x != v.x) || (y != v.y) || (z != v.z); }
    constexpr bool equals(const Vector3& v) const noexcept { return (x == v.x) && (y == v.y) && (z == v.z); }

    void setPositiveValue() noexcept {
        x = std::abs(x);
        y = std::abs(y);
        z = std::abs(z);
    }

    float length() const noexcept { return std::sqrt(x * x + y * y + z * z); }
    constexpr float lengthSquared() const noexcept { return (x * x + y * y + z * z); }

    void normalize() noexcept {
        const float len = length();
        if (len > 0.0f) {
            const float invLen = 1.0f / len;
            x *= invLen;
            y *= invLen;
            z *= invLen;
        }
    }

    constexpr float dot(const Vector3& v) const noexcept { return (x * v.x + y * v.y + z * v.z); }

    constexpr void cross(const Vector3& v, const Vector3& w) noexcept {
        x = v.y * w.z - v.z * w.y;
        y = v.z * w.x - v.x * w.z;
        z = v.x * w.y - v.y * w.x;
    }

    constexpr Vector3 cross(const Vector3& v) const noexcept {
        return Vector3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
    }

    constexpr void lerp(const Vector3& v1, const Vector3& v2, const float l) noexcept {
        if (l <= 0.0f) {
            *this = v1;
        } else if (l >= 1.0f) {
            *this = v2;
        } else {
            *this = v1 + (v2 - v1) * l;
        }
    }

    float getAngle(const Vector3& v) const noexcept {
        const float dotProd = dot(v);
        const float angle = std::acos(dotProd) * MATH_RAD2DEG;
        return (y < 0.0f) ? -angle : angle;
    }
};

extern const Vector3 vec3_origin;
extern const Vector3 vec3_Xaxis;
extern const Vector3 vec3_Yaxis;
extern const Vector3 vec3_Zaxis;

#endif  // VECTOR3_H
