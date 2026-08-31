/**********************************************************************\
* AUTHOR : HILLAIRE Sébastien
*		   Some methods inspired by David HENRY MD5 loader
*
* MAIL   : hillaire_sebastien@yahoo.fr
* SITE   : sebastien.hillaire.free.fr
*
*	You are free to totally or partially use this file/code.
* If you do, please credit me in your software or demo and leave this
* note.
*	Share your work and your ideas as much as possible!
\*********************************************************************/

#ifndef QUATERNION_H
#define QUATERNION_H

#include <cmath>
#include <iostream>

#include "math/MathLibFunc.h"
#include "math/Matrix4.h"
#include "math/Vector3.h"

/**
 * A quaternion class for 3D rotations.
 */
class Quaternion {
   public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;

    constexpr Quaternion() noexcept : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
    constexpr Quaternion(const float x, const float y, const float z, const float w) noexcept
        : x(x), y(y), z(z), w(w) {}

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

    void computeW() noexcept {
        const float t = 1.0f - (x * x) - (y * y) - (z * z);
        w = (t <= 0.0f) ? 0.0f : std::sqrt(t);
    }

    constexpr float operator[](int i) const noexcept { return (i == 0) ? x : ((i == 1) ? y : ((i == 2) ? z : w)); }
    constexpr float& operator[](int i) noexcept { return (i == 0) ? x : ((i == 1) ? y : ((i == 2) ? z : w)); }

    constexpr Quaternion operator-() const noexcept { return Quaternion(-x, -y, -z, -w); }

    constexpr void negateRotation() noexcept {
        x = -x;
        y = -y;
        z = -z;
    }

    constexpr Quaternion operator+(const Quaternion& v) const noexcept {
        return Quaternion(x + v.x, y + v.y, z + v.z, w + v.w);
    }
    constexpr Quaternion operator-(const Quaternion& v) const noexcept {
        return Quaternion(x - v.x, y - v.y, z - v.z, w - v.w);
    }
    constexpr Quaternion operator*(const Quaternion& q) const noexcept {
        return Quaternion(w * q.x + x * q.w + y * q.z - z * q.y, w * q.y + y * q.w + z * q.x - x * q.z,
                          w * q.z + z * q.w + x * q.y - y * q.x, w * q.w - x * q.x - y * q.y - z * q.z);
    }

    constexpr void multVector3(const Quaternion& qIn, const Vector3& vIn) noexcept {
        w = -(qIn.x * vIn.x) - (qIn.y * vIn.y) - (qIn.z * vIn.z);
        x = (qIn.w * vIn.x) + (qIn.y * vIn.z) - (qIn.z * vIn.y);
        y = (qIn.w * vIn.y) + (qIn.z * vIn.x) - (qIn.x * vIn.z);
        z = (qIn.w * vIn.z) + (qIn.x * vIn.y) - (qIn.y * vIn.x);
    }

    void rotatePoint(const Vector3& vIn, Vector3& vOut) const noexcept {
        Quaternion tmp;
        Quaternion inv = *this;
        inv.negateRotation();
        inv.normalize();

        tmp.multVector3(*this, vIn);
        const Quaternion final = tmp * inv;

        vOut.set(final.x, final.y, final.z);
    }

    constexpr Quaternion operator*(const float v) const noexcept { return Quaternion(x * v, y * v, z * v, w * v); }

    Quaternion& operator+=(const Quaternion& q) noexcept {
        x += q.x;
        y += q.y;
        z += q.z;
        w += q.w;
        return *this;
    }
    Quaternion& operator-=(const Quaternion& q) noexcept {
        x -= q.x;
        y -= q.y;
        z -= q.z;
        w -= q.w;
        return *this;
    }
    Quaternion& operator*=(const Quaternion& q) noexcept {
        const float tx = w * q.x + x * q.w + y * q.z - z * q.y;
        const float ty = w * q.y + y * q.w + z * q.x - x * q.z;
        const float tz = w * q.z + z * q.w + x * q.y - y * q.x;
        w = w * q.w - x * q.x - y * q.y - z * q.z;
        x = tx;
        y = ty;
        z = tz;
        return *this;
    }

    Quaternion& operator+=(const float v) noexcept {
        x += v;
        y += v;
        z += v;
        w += v;
        return *this;
    }
    Quaternion& operator-=(const float v) noexcept {
        x -= v;
        y -= v;
        z -= v;
        w -= v;
        return *this;
    }
    Quaternion& operator*=(const float v) noexcept {
        x *= v;
        y *= v;
        z *= v;
        w *= v;
        return *this;
    }

    const float* toFloatPtr() const noexcept { return &x; }
    float* toFloatPtr() noexcept { return &x; }
    const float* data() const noexcept { return &x; }
    float* data() noexcept { return &x; }

    constexpr bool operator==(const Quaternion& q) const noexcept {
        return (x == q.x) && (y == q.y) && (z == q.z) && (w == q.w);
    }
    constexpr bool operator!=(const Quaternion& q) const noexcept {
        return (x != q.x) || (y != q.y) || (z != q.z) || (w != q.w);
    }
    constexpr bool equals(const Quaternion& q) const noexcept {
        return (x == q.x) && (y == q.y) && (z == q.z) && (w == q.w);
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

    constexpr float dot(const Quaternion& q) const noexcept { return (x * q.x + y * q.y + z * q.z + w * q.w); }

    constexpr void lerp(const Quaternion& q1, const Quaternion& q2, const float l) noexcept {
        if (l <= 0.0f) {
            *this = q1;
        } else if (l >= 1.0f) {
            *this = q2;
        } else {
            *this = q1 + (q2 - q1) * l;
        }
    }

    void slerp(const Quaternion& q1, const Quaternion& q2, float t) noexcept {
        Quaternion temp;
        float scale0 = 0.0f;
        float scale1 = 0.0f;

        if (t <= 0.0f) {
            *this = q1;
            return;
        }
        if (t >= 1.0f) {
            *this = q2;
            return;
        }
        if (q1 == q2) {
            *this = q2;
            return;
        }

        float cosom = q1.x * q2.x + q1.y * q2.y + q1.z * q2.z + q1.w * q2.w;
        if (cosom < 0.0f) {
            temp = -q2;
            cosom = -cosom;
        } else {
            temp = q2;
        }

        if ((1.0f - cosom) > 1e-6f) {
            const float omega = std::acos(cosom);
            const float sinom = 1.0f / std::sin(omega);
            scale0 = std::sin((1.0f - t) * omega) * sinom;
            scale1 = std::sin(t * omega) * sinom;
        } else {
            scale0 = 1.0f - t;
            scale1 = t;
        }

        *this = (q1 * scale0) + (temp * scale1);
    }

    constexpr void inverse() noexcept {
        x = -x;
        y = -y;
        z = -z;
    }

    void toMatrix4(Matrix4& mat) const noexcept {
        float* ptr = mat.toFloatPtr();
        const float x2 = x + x;
        const float y2 = y + y;
        const float z2 = z + z;

        const float xx = x * x2;
        const float xy = x * y2;
        const float xz = x * z2;

        const float yy = y * y2;
        const float yz = y * z2;
        const float zz = z * z2;

        const float wx = w * x2;
        const float wy = w * y2;
        const float wz = w * z2;

        mat.identity();
        ptr[0] = 1.0f - (yy + zz);
        ptr[4] = xy - wz;
        ptr[8] = xz + wy;

        ptr[1] = xy + wz;
        ptr[5] = 1.0f - (xx + zz);
        ptr[9] = yz - wx;

        ptr[2] = xz - wy;
        ptr[6] = yz + wx;
        ptr[10] = 1.0f - (xx + yy);
    }
};

extern const Quaternion quat_Xaxis;
extern const Quaternion quat_Yaxis;
extern const Quaternion quat_Zaxis;

#endif  // QUATERNION_H
