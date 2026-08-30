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

#ifndef FRUSTUM_H
#define FRUSTUM_H

#include <GL/glew.h>

#include <cmath>

#include "math/MathLib.h"

/**
 * Defines an arbitrary convex clipping volume with 6 planes.
 */
struct ClippingVolume {
    double clipPlanes[6][4];

    void enableClipVolume();
    void DisableClipVolume();
};

/**
 * Defines a bounding sphere.
 */
struct BoundingSphere {
    float radius;
    Vector3 pos;
};

/**
 * Defines an Axis-Aligned Bounding Box (AABB).
 */
struct BoundingBox {
    Vector3 pos;
    float sizex = 0.0f;
    float sizey = 0.0f;
    float sizez = 0.0f;

    float minx = 0.0f;
    float miny = 0.0f;
    float minz = 0.0f;
    float maxx = 0.0f;
    float maxy = 0.0f;
    float maxz = 0.0f;

    void render();
    void computeLimit();
    void computeLimitInverse();
    bool collide(const BoundingBox* aabb) const;
};

/**
 * Viewing Frustum management and plane extraction for culling.
 */
class Frustum {
   protected:
    float frustum[6][4]{};
    float modl[16]{};
    float proj[16]{};
    float clip[16]{};

   public:
    Frustum();
    ~Frustum() = default;

    void update();

    bool pointInFrustum(const float* pos) const;
    bool sphereInFrustum(const float* pos, float radius) const;
    bool cubeInFrustum(const float* pos, float sideSize) const;
    bool paveInFrustum(const float* pos, float sideSizex, float sideSizey, float sideSizez) const;
    bool rectangleInFrustum(const float* v1, const float* v2, const float* v3, const float* v4) const;
    bool triangleInFrustum(const float* v1, const float* v2, const float* v3) const;

    void getClippingVolume(ClippingVolume* cv) const;
    void genCubicFrustum(const float* pos, float sideSizex, float sideSizey, float sideSizez);

    const float* getModelViewMat() const noexcept { return modl; }

    void setPortalv(const float camera[3], const float portal[4][3]);
    void moveFrontClipPlane(const float* p);
};

#endif  // FRUSTUM_H