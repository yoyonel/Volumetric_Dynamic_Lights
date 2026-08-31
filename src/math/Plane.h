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

#ifndef PLANE_H
#define PLANE_H

#include <cmath>
#include <iostream>

#include "math/MathLibFunc.h"
#include "math/Vector3.h"

/**
 * A plane class based on the plane equation: Ax + By + Cz + D = 0
 * with (A, B, C) = normal and D = d.
 */
class Plane {
   public:
    Vector3 n;
    float d = 0.0f;

    constexpr Plane() noexcept : n(0.0f, 0.0f, 1.0f), d(0.0f) {}
    constexpr Plane(const Vector3& n, const float d) noexcept : n(n), d(d) {}

    constexpr void set(const Vector3& newN, const float newD) noexcept {
        n = newN;
        d = newD;
    }

    void create(const Vector3& v1, const Vector3& v2, const Vector3& p) noexcept {
        n.cross(v1, v2);
        n.normalize();
        d = -n.dot(p);
    }

    constexpr bool operator==(const Plane& p) const noexcept { return equals(p); }
    constexpr bool operator!=(const Plane& p) const noexcept { return !equals(p); }
    constexpr bool equals(const Plane& p) const noexcept { return (d == p.d) && (n == p.n); }

    float distanceFromPointToPlaneABS(const Vector3& p) const noexcept { return std::abs(distanceFromPointToPlane(p)); }

    constexpr float distanceFromPointToPlane(const Vector3& p) const noexcept {
        const float dotp = p.dot(n);
        return -dotp - d;
    }

    constexpr void projectOnPlane(const Vector3& p, Vector3& dest) const noexcept {
        const float dotp = p.dot(n);
        dest = p - (n * dotp) - (n * d);
    }

    constexpr float intersect_value(const Vector3& origin, const Vector3& direction) const noexcept {
        const float numer = n.dot(origin) + d;
        const float denom = n.dot(direction);
        return (denom != 0.0f) ? (numer / denom) : 0.0f;
    }

    constexpr void intersect(const Vector3& origin, const Vector3& direction, Vector3& dest) const noexcept {
        const float numer = n.dot(origin) + d;
        const float denom = n.dot(direction);
        const float factor = (denom != 0.0f) ? (numer / denom) : 0.0f;
        dest = origin - direction * factor;
    }
};

extern const Plane plane_x;
extern const Plane plane_y;
extern const Plane plane_z;

#endif  // PLANE_H
