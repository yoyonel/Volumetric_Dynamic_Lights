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

#include <iostream>

#include "math/MathLibFunc.h"
#include "math/Vector3.h"

/**
 * A plane class based on the plane equation: Ax + By + Cz + D = 0
 * with (A, B, C) = normal and D = d.
 *
 * @author Hillaire Sébastien
 */
class Plane {
   public:
    /**
     * The normal of the plane (normalized)
     */
    Vector3 n;
    /**
     * The d component of the plane equation
     */
    float d;

    /**
     * Default constructor (parallel to XY plane, passing through origin)
     */
    inline Plane() : n(0.0f, 0.0f, 1.0f), d(0.0f) {}

    /**
     * Constructor with parameters
     *
     * @param n : the normal
     * @param d : d component of plane equation
     */
    inline Plane(const Vector3& n, const float d) : n(n), d(d) {}

    /**
     * Modify the plane
     *
     * @param n : the normal
     * @param d : d component of plane equation
     */
    inline void set(const Vector3& n, const float d) {
        this->n = n;
        this->d = d;
    }

    /**
     * Create a plane from two vectors and one point
     *
     * @param v1 : first vector
     * @param v2 : second vector
     * @param p  : a point in space
     */
    inline void create(const Vector3& v1, const Vector3& v2, const Vector3& p) {
#ifdef NDEBUG
        if (v1 == v2) return;
#endif
        this->n.cross(v1, v2);
        this->n.normalize();
        this->d = -this->n.dot(p);
    }

    inline bool operator==(const Plane& p) const { return equals(p); }
    inline bool operator!=(const Plane& p) const { return !equals(p); }

    inline bool equals(const Plane& p) const { return ((d == p.d) && (n == p.n)); }

    inline float distanceFromPointToPlaneABS(const Vector3& p) const { return ABS(this->distanceFromPointToPlane(p)); }

    inline float distanceFromPointToPlane(const Vector3& p) const {
        float dotp = p.dot(this->n);
        return -dotp - d;
    }

    inline void projectOnPlane(const Vector3& p, Vector3& dest) const {
        float dotp = p.dot(this->n);
        dest = p - (this->n * dotp) - (this->n * d);
    }

    inline float intersect_value(const Vector3& origin, const Vector3& direction) const {
        float numer = this->n.dot(origin) + d;
        float denom = this->n.dot(direction);
        return (numer / denom);
    }

    inline void intersect(const Vector3& origin, const Vector3& direction, Vector3& dest) const {
        float numer = this->n.dot(origin) + d;
        float denom = this->n.dot(direction);
        dest = origin - direction * (numer / denom);
    }
};

extern const Plane plane_x;
extern const Plane plane_y;
extern const Plane plane_z;

#endif
