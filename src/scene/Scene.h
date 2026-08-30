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
    bool enabled = true;
    float colorRGB[3] = {1.0f, 0.65f, 0.35f};
    float intensity = 1.0f;
    float position[3] = {2.7f, 1.5f, 3.0f};
    float radius = 7.0f;
    float moveSpeed = 2.0f;
    bool isAnimated = false;
    bool isDirty = true;
    int animMode = 0;  // 0 = linear X sine, 1 = circular orbit XZ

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
        float y = position[1];
        float z = position[2];
        if (isAnimated) {
            if (animMode == 1) {
                x = position[0] + 2.5f * cosf(time * moveSpeed);
                z = position[2] + 2.5f * sinf(time * moveSpeed);
            } else {
                x += 3.0f * sinf(time * moveSpeed);
            }
        }
        return Vector4(x, y, z, radius);
    }

    Vector4 getColor() const {
        return Vector4(colorRGB[0] * intensity, colorRGB[1] * intensity, colorRGB[2] * intensity, 0.0f);
    }
};

constexpr int MAX_SCENE_LIGHTS = 4;
extern PointLightState gPointLights[MAX_SCENE_LIGHTS];
extern PointLightState& gPointLight;

void renderSceneGeometry(GLuint objectMatUniform);

#endif  // SCENE_H
