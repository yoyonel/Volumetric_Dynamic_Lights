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

#ifndef MATRIX4_H
#define MATRIX4_H

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>

#include "math/MathLibFunc.h"
#include "math/Vector3.h"
#include "math/Vector4.h"

/**
 * A 4x4 column-major matrix class compatible with OpenGL memory layout.
 */
class Matrix4 {
   private:
    float mat[16]{};

   public:
    constexpr Matrix4() noexcept : mat{} {}

    explicit Matrix4(const float* m) noexcept {
        if (m != nullptr) {
            std::copy_n(m, 16, mat);
        } else {
            zero();
        }
    }

    constexpr Matrix4(const float xx, const float xy, const float xz, const float xw, const float yx, const float yy,
                      const float yz, const float yw, const float zx, const float zy, const float zz, const float zw,
                      const float wx, const float wy, const float wz, const float ww) noexcept
        : mat{xx, yx, zx, wx, xy, yy, zy, wy, xz, yz, zz, wz, xw, yw, zw, ww} {}

    void set(const float xx, const float xy, const float xz, const float xw, const float yx, const float yy,
             const float yz, const float yw, const float zx, const float zy, const float zz, const float zw,
             const float wx, const float wy, const float wz, const float ww) noexcept {
        mat[0] = xx;
        mat[4] = xy;
        mat[8] = xz;
        mat[12] = xw;
        mat[1] = yx;
        mat[5] = yy;
        mat[9] = yz;
        mat[13] = yw;
        mat[2] = zx;
        mat[6] = zy;
        mat[10] = zz;
        mat[14] = zw;
        mat[3] = wx;
        mat[7] = wy;
        mat[11] = wz;
        mat[15] = ww;
    }

    constexpr float operator[](int i) const noexcept { return mat[i]; }
    float& operator[](int i) noexcept { return mat[i]; }

    const float* toFloatPtr() const noexcept { return mat; }
    float* toFloatPtr() noexcept { return mat; }
    const float* data() const noexcept { return mat; }
    float* data() noexcept { return mat; }

    Vector3 operator*(const Vector3& m) const noexcept {
        return Vector3(mat[0] * m.x + mat[4] * m.y + mat[8] * m.z + mat[12],
                       mat[1] * m.x + mat[5] * m.y + mat[9] * m.z + mat[13],
                       mat[2] * m.x + mat[6] * m.y + mat[10] * m.z + mat[14]);
    }

    Vector4 operator*(const Vector4& m) const noexcept {
        return Vector4(mat[0] * m.x + mat[4] * m.y + mat[8] * m.z + mat[12] * m.w,
                       mat[1] * m.x + mat[5] * m.y + mat[9] * m.z + mat[13] * m.w,
                       mat[2] * m.x + mat[6] * m.y + mat[10] * m.z + mat[14] * m.w,
                       mat[3] * m.x + mat[7] * m.y + mat[11] * m.z + mat[15] * m.w);
    }

    Matrix4 operator*(const Matrix4& m) const noexcept {
        Matrix4 ret;
        float* rm = ret.mat;
        rm[0] = mat[0] * m[0] + mat[4] * m[1] + mat[8] * m[2] + mat[12] * m[3];
        rm[1] = mat[1] * m[0] + mat[5] * m[1] + mat[9] * m[2] + mat[13] * m[3];
        rm[2] = mat[2] * m[0] + mat[6] * m[1] + mat[10] * m[2] + mat[14] * m[3];
        rm[3] = mat[3] * m[0] + mat[7] * m[1] + mat[11] * m[2] + mat[15] * m[3];
        rm[4] = mat[0] * m[4] + mat[4] * m[5] + mat[8] * m[6] + mat[12] * m[7];
        rm[5] = mat[1] * m[4] + mat[5] * m[5] + mat[9] * m[6] + mat[13] * m[7];
        rm[6] = mat[2] * m[4] + mat[6] * m[5] + mat[10] * m[6] + mat[14] * m[7];
        rm[7] = mat[3] * m[4] + mat[7] * m[5] + mat[11] * m[6] + mat[15] * m[7];
        rm[8] = mat[0] * m[8] + mat[4] * m[9] + mat[8] * m[10] + mat[12] * m[11];
        rm[9] = mat[1] * m[8] + mat[5] * m[9] + mat[9] * m[10] + mat[13] * m[11];
        rm[10] = mat[2] * m[8] + mat[6] * m[9] + mat[10] * m[10] + mat[14] * m[11];
        rm[11] = mat[3] * m[8] + mat[7] * m[9] + mat[11] * m[10] + mat[15] * m[11];
        rm[12] = mat[0] * m[12] + mat[4] * m[13] + mat[8] * m[14] + mat[12] * m[15];
        rm[13] = mat[1] * m[12] + mat[5] * m[13] + mat[9] * m[14] + mat[13] * m[15];
        rm[14] = mat[2] * m[12] + mat[6] * m[13] + mat[10] * m[14] + mat[14] * m[15];
        rm[15] = mat[3] * m[12] + mat[7] * m[13] + mat[11] * m[14] + mat[15] * m[15];
        return ret;
    }

    Matrix4 operator+(const Matrix4& m) const noexcept {
        Matrix4 ret;
        for (int i = 0; i < 16; ++i)
            ret.mat[i] = mat[i] + m.mat[i];
        return ret;
    }

    Matrix4 operator-(const Matrix4& m) const noexcept {
        Matrix4 ret;
        for (int i = 0; i < 16; ++i)
            ret.mat[i] = mat[i] - m.mat[i];
        return ret;
    }

    bool operator==(const Matrix4& m) const noexcept { return equals(m); }
    bool operator!=(const Matrix4& a) const noexcept { return !equals(a); }

    bool equals(const Matrix4& m) const noexcept {
        for (int i = 0; i < 16; ++i) {
            if (m.mat[i] != mat[i]) return false;
        }
        return true;
    }

    void zero() noexcept { std::fill_n(mat, 16, 0.0f); }

    void identity() noexcept {
        zero();
        mat[0] = 1.0f;
        mat[5] = 1.0f;
        mat[10] = 1.0f;
        mat[15] = 1.0f;
    }

    void transpose() noexcept {
        std::swap(mat[1], mat[4]);
        std::swap(mat[2], mat[8]);
        std::swap(mat[3], mat[12]);
        std::swap(mat[6], mat[9]);
        std::swap(mat[7], mat[13]);
        std::swap(mat[11], mat[14]);
    }

    void inverse() noexcept {
        float ret[16];
        float det = mat[0] * mat[5] * mat[10];
        det += mat[4] * mat[9] * mat[2];
        det += mat[8] * mat[1] * mat[6];
        det -= mat[8] * mat[5] * mat[2];
        det -= mat[4] * mat[1] * mat[10];
        det -= mat[0] * mat[9] * mat[6];
        if (std::abs(det) < 1e-12f) return;
        det = 1.0f / det;

        ret[0] = (mat[5] * mat[10] - mat[9] * mat[6]) * det;
        ret[1] = -(mat[1] * mat[10] - mat[9] * mat[2]) * det;
        ret[2] = (mat[1] * mat[6] - mat[5] * mat[2]) * det;
        ret[3] = 0.0f;
        ret[4] = -(mat[4] * mat[10] - mat[8] * mat[6]) * det;
        ret[5] = (mat[0] * mat[10] - mat[8] * mat[2]) * det;
        ret[6] = -(mat[0] * mat[6] - mat[4] * mat[2]) * det;
        ret[7] = 0.0f;
        ret[8] = (mat[4] * mat[9] - mat[8] * mat[5]) * det;
        ret[9] = -(mat[0] * mat[9] - mat[8] * mat[1]) * det;
        ret[10] = (mat[0] * mat[5] - mat[4] * mat[1]) * det;
        ret[11] = 0.0f;
        ret[12] = -(mat[12] * ret[0] + mat[13] * ret[4] + mat[14] * ret[8]);
        ret[13] = -(mat[12] * ret[1] + mat[13] * ret[5] + mat[14] * ret[9]);
        ret[14] = -(mat[12] * ret[2] + mat[13] * ret[6] + mat[14] * ret[10]);
        ret[15] = 1.0f;
        std::copy_n(ret, 16, mat);
    }

    void setXRotation(float rad) noexcept {
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        identity();
        mat[5] = c;
        mat[9] = -s;
        mat[6] = s;
        mat[10] = c;
    }

    void setYRotation(float rad) noexcept {
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        identity();
        mat[0] = c;
        mat[8] = s;
        mat[2] = -s;
        mat[10] = c;
    }

    void setZRotation(float rad) noexcept {
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        identity();
        mat[0] = c;
        mat[4] = -s;
        mat[1] = s;
        mat[5] = c;
    }

    void setTranslation(const Vector3& v) noexcept {
        identity();
        mat[12] = v.x;
        mat[13] = v.y;
        mat[14] = v.z;
    }

    void setTranslation(float x, float y, float z) noexcept {
        identity();
        mat[12] = x;
        mat[13] = y;
        mat[14] = z;
    }

    void setScale(const Vector3& v) noexcept {
        zero();
        mat[0] = v.x;
        mat[5] = v.y;
        mat[10] = v.z;
        mat[15] = 1.0f;
    }

    void setScale(float x, float y, float z) noexcept {
        zero();
        mat[0] = x;
        mat[5] = y;
        mat[10] = z;
        mat[15] = 1.0f;
    }

    void setPerspective(float fov, float aspect, float znear, float zfar) noexcept {
        const float y = std::tan(fov * 0.5f * MATH_DEG2RAD);
        const float x = y * aspect;
        zero();
        mat[0] = 1.0f / x;
        mat[5] = 1.0f / y;
        mat[10] = -(zfar + znear) / (zfar - znear);
        mat[14] = -(2.0f * zfar * znear) / (zfar - znear);
        mat[11] = -1.0f;
    }

    void genTransformMat(float pitch, float yaw, float roll) noexcept {
        const float cx = std::cos(pitch);
        const float sx = std::sin(pitch);
        const float cy = std::cos(yaw);
        const float sy = std::sin(yaw);
        const float cz = std::cos(roll);
        const float sz = std::sin(roll);

        const float cxsy = cx * sy;
        const float sxsy = sx * sy;

        identity();

        mat[0] = cy * cz;
        mat[1] = -cy * sz;
        mat[2] = -sy;
        mat[4] = -sxsy * cz + cx * sz;
        mat[5] = sxsy * sz + cx * cz;
        mat[6] = -sx * cy;
        mat[8] = cxsy * cz + sx * sz;
        mat[9] = -cxsy * sz + sx * cz;
        mat[10] = cx * cy;

        transpose();
    }
};

#endif  // MATRIX4_H
