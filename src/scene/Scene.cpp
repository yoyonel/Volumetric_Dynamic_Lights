#include "scene/Scene.h"

PointLightState gPointLight;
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
        buildCylinderMesh(m_cylinderMesh, 0.1f, 10.0f, gSceneTessConfig.cylinderSlices);
        m_cachedCylinderSlices = gSceneTessConfig.cylinderSlices;
    }

    if (!m_groundMesh.isValid()) {
        buildGroundPlaneMesh(m_groundMesh, 100.0f, -2.0f);
    }
}

void SceneGeometryManager::render(GLuint objectMatUniform) {
    updateIfDirty();

    Matrix4 mat;

    // 1. Smooth Sphere
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(1.0f, 0.0f, 1.0f);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(1.0f, 0.0f, 1.0f));
        glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    }
    m_sphereMesh.draw();
    glPopMatrix();
    gSceneGeometryStats.record("Smooth Sphere", m_sphereMesh.getVertexCount(), m_sphereMesh.getTriangleCount());

    // 2. Utah Teapot / Knot
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(3.0f, 0.0f, 3.0f);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(3.0f, 0.0f, 3.0f));
        glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    }
    m_teapotMesh.draw();
    glPopMatrix();
    gSceneGeometryStats.record("Teapot / Knot", m_teapotMesh.getVertexCount(), m_teapotMesh.getTriangleCount());

    // 3. Smooth Torus
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(6.0f, 0.0f, 5.0f);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(6.0f, 0.0f, 5.0f));
        glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    }
    m_torusMesh.draw();
    glPopMatrix();
    gSceneGeometryStats.record("Smooth Torus", m_torusMesh.getVertexCount(), m_torusMesh.getTriangleCount());

    // 4. 16 Modern Vertical Cylinders (Pillars)
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 16; ++i) {
        glPushMatrix();
        glTranslatef(-1.0f + float(i) * 0.4f, 0.0f, 5.0f);
        {
            Matrix4 matT;
            matT.setTranslation(Vector3(-1.0f + float(i) * 0.4f, 0.0f, 5.0f));
            glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
        }
        m_cylinderMesh.draw();
        glPopMatrix();
        gSceneGeometryStats.record("Cylinder Column", m_cylinderMesh.getVertexCount(),
                                   m_cylinderMesh.getTriangleCount());
    }

    // 5. Infinite Ground Plane
    glColor3f(0.9f, 0.9f, 0.9f);
    mat.identity();
    glUniformMatrix4fv(objectMatUniform, 1, false, mat.toFloatPtr());
    m_groundMesh.draw();
    gSceneGeometryStats.record("Ground Plane", m_groundMesh.getVertexCount(), m_groundMesh.getTriangleCount());
}

void renderSceneGeometry(GLuint objectMatUniform) {
    SceneGeometryManager::getInstance().render(objectMatUniform);
}
