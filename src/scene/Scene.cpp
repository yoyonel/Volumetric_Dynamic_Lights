#include "scene/Scene.h"

PointLightState gPointLights[MAX_SCENE_LIGHTS] = {
    // Light 0: Warm golden main key light (baseline reference)
    {true, {1.0f, 0.50f, 0.25f}, 2.8f, {2.7f, 1.5f, 3.0f}, 7.0f, 2.0f, false, true, 0},
    // Light 1: Cool cyan accent fill light (toggleable)
    {false, {0.30f, 0.70f, 1.0f}, 0.8f, {-2.5f, 1.8f, -1.0f}, 6.0f, 1.5f, false, true, 1},
    // Light 2: Magenta rim light (toggleable)
    {false, {0.90f, 0.30f, 0.80f}, 0.6f, {0.0f, 3.0f, -3.5f}, 5.5f, 1.2f, false, true, 0},
    // Light 3: Emerald green accent light (toggleable)
    {false, {0.20f, 0.90f, 0.40f}, 0.5f, {-1.0f, 0.5f, 2.5f}, 4.5f, 1.8f, false, true, 1}};
PointLightState& gPointLight = gPointLights[0];
SceneTessellationConfig gSceneTessConfig;

void SceneGeometryManager::init() {
    updateIfDirty();
    m_initialized = true;
}

void SceneGeometryManager::updateIfDirty() {
    if (m_cachedSphereSlices != gSceneTessConfig.sphereSlices ||
        m_cachedSphereStacks != gSceneTessConfig.sphereStacks) {
        buildSphereMesh(m_sphereMesh, 1.0f, gSceneTessConfig.sphereSlices, gSceneTessConfig.sphereStacks);
        m_cachedSphereSlices = gSceneTessConfig.sphereSlices;
        m_cachedSphereStacks = gSceneTessConfig.sphereStacks;
    }

    if (m_cachedTeapotGrid != gSceneTessConfig.teapotGrid) {
        buildTeapotMesh(m_teapotMesh, 1.0f, gSceneTessConfig.teapotGrid);
        m_cachedTeapotGrid = gSceneTessConfig.teapotGrid;
    }

    if (m_cachedTorusSides != gSceneTessConfig.torusSides || m_cachedTorusRings != gSceneTessConfig.torusRings) {
        buildTorusMesh(m_torusMesh, 0.5f, 2.0f, gSceneTessConfig.torusSides, gSceneTessConfig.torusRings);
        m_cachedTorusSides = gSceneTessConfig.torusSides;
        m_cachedTorusRings = gSceneTessConfig.torusRings;
    }

    if (m_cachedCylinderSlices != gSceneTessConfig.cylinderSlices) {
        buildConeMesh(m_cylinderMesh, 0.1f, 10.0f, gSceneTessConfig.cylinderSlices, 10);
        m_cachedCylinderSlices = gSceneTessConfig.cylinderSlices;
    }

    if (!m_groundMesh.isValid()) {
        buildGroundPlaneMesh(m_groundMesh, 100.0f, -2.0f);
    }
}

void SceneGeometryManager::render(GLuint objectMatUniform) {
    updateIfDirty();

    Matrix4 matT;

    // 1. Smooth Sphere
    glColor3f(1.0f, 1.0f, 1.0f);
    matT.setTranslation(Vector3(1.0f, 0.0f, 1.0f));
    glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    m_sphereMesh.draw();
    gSceneGeometryStats.record("Smooth Sphere", m_sphereMesh.getVertexCount(), m_sphereMesh.getTriangleCount());

    // 2. Utah Teapot / Knot
    glColor3f(1.0f, 1.0f, 1.0f);
    matT.setTranslation(Vector3(3.0f, 0.0f, 3.0f));
    glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    m_teapotMesh.draw();
    gSceneGeometryStats.record("Utah Teapot", m_teapotMesh.getVertexCount(), m_teapotMesh.getTriangleCount());

    // 3. Smooth Torus
    glColor3f(1.0f, 1.0f, 1.0f);
    matT.setTranslation(Vector3(6.0f, 0.0f, 5.0f));
    glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    m_torusMesh.draw();
    gSceneGeometryStats.record("Smooth Torus", m_torusMesh.getVertexCount(), m_torusMesh.getTriangleCount());

    // 4. 16 Modern Vertical Cones (Pillars)
    glColor3f(1.0f, 1.0f, 1.0f);
    Matrix4 matR;
    matR.setXRotation(90.0f * (3.14159265358979323846f / 180.0f));
    for (int i = 0; i < 16; ++i) {
        matT.setTranslation(Vector3(-1.0f + static_cast<float>(i) * 0.4f, 5.0f, 5.0f));
        Matrix4 mat = matT * matR;
        glUniformMatrix4fv(objectMatUniform, 1, false, mat.toFloatPtr());
        m_cylinderMesh.draw();
        gSceneGeometryStats.record("Cone Column", m_cylinderMesh.getVertexCount(), m_cylinderMesh.getTriangleCount());
    }

    // 5. Infinite Ground Plane
    glColor3f(0.9f, 0.9f, 0.9f);
    matT.identity();
    glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    m_groundMesh.draw();
    gSceneGeometryStats.record("Ground Plane", m_groundMesh.getVertexCount(), m_groundMesh.getTriangleCount());
}

void renderSceneGeometry(GLuint objectMatUniform) {
    SceneGeometryManager::getInstance().render(objectMatUniform);
}
