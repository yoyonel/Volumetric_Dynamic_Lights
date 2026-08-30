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

#ifndef MATHLIBFUNC_H
#define MATHLIBFUNC_H

#include <algorithm>
#include <cmath>
#include <cstdlib>

// Mathematical constants
#ifndef PI
#define PI 3.1415926535897932384626433832795f
#endif

#ifndef DEG2RAD
#define DEG2RAD (PI / 180.0f)
#endif

#ifndef RAD2DEG
#define RAD2DEG (180.0f / PI)
#endif

constexpr float MATH_PI = 3.14159265358979323846f;
constexpr float MATH_DEG2RAD = MATH_PI / 180.0f;
constexpr float MATH_RAD2DEG = 180.0f / MATH_PI;

/**
 * Compute absolute value of a float.
 */
constexpr inline float ABS(const float x) noexcept {
    return (x < 0.0f) ? -x : x;
}

/**
 * Compute the maximum of two floats.
 */
constexpr inline float MAX(const float v1, const float v2) noexcept {
    return (v1 > v2) ? v1 : v2;
}

/**
 * Compute the minimum of two floats.
 */
constexpr inline float MIN(const float v1, const float v2) noexcept {
    return (v1 < v2) ? v1 : v2;
}

/**
 * Check if an integer is a power of 2.
 */
constexpr inline bool isPower2(const int x) noexcept {
    return (x > 0) && ((x & (x - 1)) == 0);
}

/**
 * Compute the next power of 2 greater than or equal to x.
 */
inline int nextPower2(int x) noexcept {
    if (x <= 0) return 1;
    --x;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1;
}

/**
 * Linear interpolation between two values/vectors.
 */
template <typename T>
constexpr inline T lerp(const T& a, const T& b, const float t) noexcept {
    return a + (b - a) * t;
}

/**
 * Bilinear interpolation between four values/vectors.
 */
template <typename T>
constexpr inline T bilerp(const T& a, const T& b, const T& c, const T& d, const float u, const float v) noexcept {
    return lerp(lerp(a, b, u), lerp(c, d, u), v);
}

/**
 * Generate a pseudo-random float in [0, 1].
 */
inline float rand01() noexcept {
    return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
}

/**
 * Generate a pseudo-random float in [min, max].
 */
inline float randRange(const float min, const float max) noexcept {
    return min + (max - min) * rand01();
}

#endif  // MATHLIBFUNC_H