#ifndef SCENE_H
#define SCENE_H

#ifdef __linux__
#include <GL/glew.h>
#else
#include <glew/glew.h>
#endif

#include "math/MathLib.h"
#include "render/OGLShapes.h"

struct SceneTessellationConfig {
    int cylinderSlices = 32;
    int sphereSlices = 36;
    int sphereStacks = 36;
    int torusSides = 36;
    int torusRings = 36;
    int teapotGrid = 6;
};

extern SceneTessellationConfig gSceneTessConfig;

class SceneGeometryManager {
   public:
    static SceneGeometryManager& getInstance() {
        static SceneGeometryManager instance;
        return instance;
    }

    void init();
    void updateIfDirty();
    void render(GLuint objectMatUniform);

   private:
    SceneGeometryManager() = default;

    MeshBuffer m_sphereMesh;
    MeshBuffer m_teapotMesh;
    MeshBuffer m_torusMesh;
    MeshBuffer m_cylinderMesh;
    MeshBuffer m_groundMesh;

    int m_cachedCylinderSlices = -1;
    int m_cachedSphereSlices = -1;
    int m_cachedSphereStacks = -1;
    int m_cachedTorusSides = -1;
    int m_cachedTorusRings = -1;
    int m_cachedTeapotGrid = -1;
    bool m_initialized = false;
};

struct PointLightState {
    float colorRGB[3] = {4.0f * 0.7f, 2.0f * 0.7f, 1.0f * 0.7f};
    float position[3] = {2.7f, 1.5f, 3.0f};
    float radius = 7.0f;
    float moveSpeed = 2.0f;
    bool isAnimated = false;
    bool isDirty = true;

    void setAnimated(bool animated) {
        if (isAnimated != animated) {
            isAnimated = animated;
            isDirty = true;
        }
    }

    void toggleAnimated() {
        isAnimated = !isAnimated;
        isDirty = true;
    }

    Vector4 getPositionAndRadius(float time) const {
        float x = position[0];
        if (isAnimated) {
            x += 3.0f * sinf(time * moveSpeed);
        }
        return Vector4(x, position[1], position[2], radius);
    }

    Vector4 getColor() const { return Vector4(colorRGB[0], colorRGB[1], colorRGB[2], 0.0f); }
};

extern PointLightState gPointLight;

void renderSceneGeometry(GLuint objectMatUniform);

#endif  // SCENE_H
