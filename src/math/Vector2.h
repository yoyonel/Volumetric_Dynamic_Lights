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

#ifndef VECTOR2_H
#define VECTOR2_H

#include <cmath>
#include <iostream>

#include "math/MathLibFunc.h"

/**
 * A 2-component vector class.
 */
class Vector2 {
   public:
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vector2() noexcept : x(0.0f), y(0.0f) {}
    constexpr Vector2(const float x, const float y) noexcept : x(x), y(y) {}

    constexpr void set(const float newX, const float newY) noexcept {
        x = newX;
        y = newY;
    }

    constexpr void zero() noexcept {
        x = 0.0f;
        y = 0.0f;
    }

    constexpr float operator[](int i) const noexcept { return (i == 0) ? x : y; }
    constexpr float& operator[](int i) noexcept { return (i == 0) ? x : y; }

    constexpr Vector2 operator-() const noexcept { return Vector2(-x, -y); }

    constexpr Vector2 operator+(const Vector2& v) const noexcept { return Vector2(x + v.x, y + v.y); }
    constexpr Vector2 operator-(const Vector2& v) const noexcept { return Vector2(x - v.x, y - v.y); }
    constexpr Vector2 operator*(const Vector2& v) const noexcept { return Vector2(x * v.x, y * v.y); }
    constexpr Vector2 operator/(const Vector2& v) const noexcept { return Vector2(x / v.x, y / v.y); }

    constexpr Vector2 operator*(const float v) const noexcept { return Vector2(x * v, y * v); }
    constexpr Vector2 operator/(const float v) const noexcept {
        const float inv = 1.0f / v;
        return Vector2(x * inv, y * inv);
    }

    Vector2& operator+=(const Vector2& v) noexcept {
        x += v.x;
        y += v.y;
        return *this;
    }
    Vector2& operator-=(const Vector2& v) noexcept {
        x -= v.x;
        y -= v.y;
        return *this;
    }
    Vector2& operator*=(const Vector2& v) noexcept {
        x *= v.x;
        y *= v.y;
        return *this;
    }
    Vector2& operator/=(const Vector2& v) noexcept {
        x /= v.x;
        y /= v.y;
        return *this;
    }

    Vector2& operator+=(const float v) noexcept {
        x += v;
        y += v;
        return *this;
    }
    Vector2& operator-=(const float v) noexcept {
        x -= v;
        y -= v;
        return *this;
    }
    Vector2& operator*=(const float v) noexcept {
        x *= v;
        y *= v;
        return *this;
    }
    Vector2& operator/=(const float v) noexcept {
        const float inv = 1.0f / v;
        x *= inv;
        y *= inv;
        return *this;
    }

    const float* toFloatPtr() const noexcept { return &x; }
    float* toFloatPtr() noexcept { return &x; }
    const float* data() const noexcept { return &x; }
    float* data() noexcept { return &x; }

    constexpr bool operator==(const Vector2& v) const noexcept { return (x == v.x) && (y == v.y); }
    constexpr bool operator!=(const Vector2& v) const noexcept { return (x != v.x) || (y != v.y); }
    constexpr bool equals(const Vector2& v) const noexcept { return (x == v.x) && (y == v.y); }

    void setPositiveValue() noexcept {
        x = std::abs(x);
        y = std::abs(y);
    }

    float length() const noexcept { return std::sqrt(x * x + y * y); }
    constexpr float lengthSquared() const noexcept { return (x * x + y * y); }

    void normalize() noexcept {
        const float len = length();
        if (len > 0.0f) {
            const float invLen = 1.0f / len;
            x *= invLen;
            y *= invLen;
        }
    }

    constexpr float dot(const Vector2& v) const noexcept { return (x * v.x + y * v.y); }

    constexpr void lerp(const Vector2& v1, const Vector2& v2, const float l) noexcept {
        if (l <= 0.0f) {
            *this = v1;
        } else if (l >= 1.0f) {
            *this = v2;
        } else {
            *this = v1 + (v2 - v1) * l;
        }
    }

    float getAngleWithX() const noexcept {
        const float len = length();
        if (len == 0.0f) return 0.0f;
        const float angle = std::acos(x / len) * MATH_RAD2DEG;
        return (y < 0.0f) ? -angle : angle;
    }

    float getAngle(const Vector2& v) const noexcept {
        const float dotProd = dot(v);
        const float angle = std::acos(dotProd) * MATH_RAD2DEG;
        return (y < 0.0f) ? -angle : angle;
    }
};

extern const Vector2 vec2_origin;
extern const Vector2 vec2_Xaxis;
extern const Vector2 vec2_Yaxis;

#endif  // VECTOR2_H
