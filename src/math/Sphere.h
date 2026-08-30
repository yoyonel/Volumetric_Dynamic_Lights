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

#ifndef SPHERE_H
#define SPHERE_H

#include <cmath>

#include "math/MathLibFunc.h"
#include "math/Vector3.h"

/**
 * A 3D sphere characterized by its center point and radius.
 */
class Sphere {
   private:
    float r = 1.0f;

   public:
    Vector3 c;

    constexpr Sphere() noexcept : r(1.0f), c(0.0f, 0.0f, 0.0f) {}
    constexpr Sphere(const Vector3& c, const float r) noexcept : r((r < 0.0f) ? -r : r), c(c) {}

    constexpr float getRadius() const noexcept { return r; }

    void setRadius(float newR) noexcept { r = std::abs(newR); }

    void set(const Vector3& newC, const float newR) noexcept {
        c = newC;
        r = std::abs(newR);
    }

    constexpr bool operator==(const Sphere& s) const noexcept { return equals(s); }
    constexpr bool operator!=(const Sphere& s) const noexcept { return !equals(s); }
    constexpr bool equals(const Sphere& s) const noexcept { return (r == s.r) && (c == s.c); }

    void intersectSphere(const Vector3& dO, const Vector3& dV, Vector3& dest) const noexcept {
        const Vector3 Q = c - dO;
        const float qLen = Q.length();
        const float v = Q.dot(dV);
        const float d = (r * r) - (qLen * qLen - v * v);

        if (d < 0.0f) {
            dest = vec3_origin;
        } else {
            dest = dO + dV * (v - std::sqrt(d));
        }
    }

    float intersectSphere(const Vector3& dO, const Vector3& dV) const noexcept {
        const Vector3 Q = c - dO;
        const float qLen = Q.length();
        const float v = Q.dot(dV);
        const float d = (r * r) - (qLen * qLen - v * v);

        if (d < 0.0f) {
            return -1.0f;
        }
        return v - std::sqrt(d);
    }
};

extern const Sphere sphere_ident;

#endif  // SPHERE_H
