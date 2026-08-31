#include "render/OGLShapes.h"

#include <cmath>
#include <vector>

#include "render/UtahTeapotMesh.h"

#ifdef __linux__
#include <GL/glew.h>
#else
#include <glew/glew.h>
#endif

SceneGeometryStats gSceneGeometryStats;

// ============================================================================
// MeshBuffer Implementation (Modern OpenGL 3.x/4.x VAO + VBO + EBO)
// ============================================================================

void MeshBuffer::release() {
    if (ebo != 0) {
        glDeleteBuffers(1, &ebo);
        ebo = 0;
    }
    if (vbo != 0) {
        glDeleteBuffers(1, &vbo);
        vbo = 0;
    }
    if (vao != 0) {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
    vertexCount = 0;
    indexCount = 0;
    triangleCount = 0;
    isIndexed = false;
}

void MeshBuffer::upload(const std::vector<VertexPN>& vertices, const std::vector<unsigned int>& indices) {
    release();
    if (vertices.empty() || indices.empty()) return;

    vertexCount = static_cast<int>(vertices.size());
    indexCount = static_cast<int>(indices.size());
    triangleCount = indexCount / 3;
    isIndexed = true;

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(VertexPN)), vertices.data(),
                 GL_STATIC_DRAW);

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, sizeof(VertexPN), reinterpret_cast<const void*>(offsetof(VertexPN, px)));

    glEnableClientState(GL_NORMAL_ARRAY);
    glNormalPointer(GL_FLOAT, sizeof(VertexPN), reinterpret_cast<const void*>(offsetof(VertexPN, nx)));

    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                 indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void MeshBuffer::upload(const std::vector<VertexPN>& vertices) {
    release();
    if (vertices.empty()) return;

    vertexCount = static_cast<int>(vertices.size());
    indexCount = 0;
    triangleCount = vertexCount / 3;
    isIndexed = false;

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(VertexPN)), vertices.data(),
                 GL_STATIC_DRAW);

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, sizeof(VertexPN), reinterpret_cast<const void*>(offsetof(VertexPN, px)));

    glEnableClientState(GL_NORMAL_ARRAY);
    glNormalPointer(GL_FLOAT, sizeof(VertexPN), reinterpret_cast<const void*>(offsetof(VertexPN, nx)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void MeshBuffer::draw() const {
    if (vao == 0) return;
    glBindVertexArray(vao);
    if (isIndexed) {
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
    } else {
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    }
    glBindVertexArray(0);
}

// ============================================================================
// Modern Procedural Mesh Builders
// ============================================================================

void buildSphereMesh(MeshBuffer& mesh, float radius, int slices, int stacks) {
    if (slices < 4) slices = 4;
    if (stacks < 3) stacks = 3;

    std::vector<VertexPN> vertices;
    std::vector<unsigned int> indices;
    const float pi = 3.14159265358979323846f;

    for (int i = 0; i <= stacks; ++i) {
        float phi = -pi * 0.5f + static_cast<float>(i) * pi / static_cast<float>(stacks);
        float y = radius * sinf(phi);
        float r = radius * cosf(phi);
        float ny = sinf(phi);
        float nr = cosf(phi);

        for (int j = 0; j <= slices; ++j) {
            float theta = static_cast<float>(j) * 2.0f * pi / static_cast<float>(slices);
            float x = r * cosf(theta);
            float z = r * sinf(theta);
            float nx = nr * cosf(theta);
            float nz = nr * sinf(theta);

            vertices.push_back({x, y, z, nx, ny, nz});
        }
    }

    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            unsigned int idx0 = static_cast<unsigned int>(i * (slices + 1) + j);
            unsigned int idx1 = static_cast<unsigned int>(i * (slices + 1) + j + 1);
            unsigned int idx2 = static_cast<unsigned int>((i + 1) * (slices + 1) + j);
            unsigned int idx3 = static_cast<unsigned int>((i + 1) * (slices + 1) + j + 1);

            indices.push_back(idx0);
            indices.push_back(idx1);
            indices.push_back(idx3);

            indices.push_back(idx0);
            indices.push_back(idx3);
            indices.push_back(idx2);
        }
    }

    mesh.upload(vertices, indices);
}

void buildCylinderMesh(MeshBuffer& mesh, float radius, float height, int slices) {
    if (slices < 4) slices = 4;

    std::vector<VertexPN> vertices;
    std::vector<unsigned int> indices;
    const float pi = 3.14159265358979323846f;
    const float yTop = height * 0.5f;
    const float yBot = -height * 0.5f;

    // Tube side vertices
    for (int i = 0; i <= slices; ++i) {
        float theta = static_cast<float>(i) * 2.0f * pi / static_cast<float>(slices);
        float c = cosf(theta), s = sinf(theta);
        float x = radius * c, z = radius * s;

        vertices.push_back({x, yBot, z, c, 0.0f, s});
        vertices.push_back({x, yTop, z, c, 0.0f, s});
    }

    for (int i = 0; i < slices; ++i) {
        unsigned int b0 = static_cast<unsigned int>(i * 2);
        unsigned int t0 = static_cast<unsigned int>(i * 2 + 1);
        unsigned int b1 = static_cast<unsigned int>((i + 1) * 2);
        unsigned int t1 = static_cast<unsigned int>((i + 1) * 2 + 1);

        indices.push_back(b0);
        indices.push_back(b1);
        indices.push_back(t1);

        indices.push_back(b0);
        indices.push_back(t1);
        indices.push_back(t0);
    }

    // Top Cap
    unsigned int topCenterIdx = static_cast<unsigned int>(vertices.size());
    vertices.push_back({0.0f, yTop, 0.0f, 0.0f, 1.0f, 0.0f});
    unsigned int topStartIdx = static_cast<unsigned int>(vertices.size());
    for (int i = 0; i <= slices; ++i) {
        float theta = static_cast<float>(i) * 2.0f * pi / static_cast<float>(slices);
        vertices.push_back({radius * cosf(theta), yTop, radius * sinf(theta), 0.0f, 1.0f, 0.0f});
    }
    for (int i = 0; i < slices; ++i) {
        indices.push_back(topCenterIdx);
        indices.push_back(topStartIdx + i);
        indices.push_back(topStartIdx + i + 1);
    }

    // Bottom Cap
    unsigned int botCenterIdx = static_cast<unsigned int>(vertices.size());
    vertices.push_back({0.0f, yBot, 0.0f, 0.0f, -1.0f, 0.0f});
    unsigned int botStartIdx = static_cast<unsigned int>(vertices.size());
    for (int i = 0; i <= slices; ++i) {
        float theta = static_cast<float>(i) * 2.0f * pi / static_cast<float>(slices);
        vertices.push_back({radius * cosf(theta), yBot, radius * sinf(theta), 0.0f, -1.0f, 0.0f});
    }
    for (int i = 0; i < slices; ++i) {
        indices.push_back(botCenterIdx);
        indices.push_back(botStartIdx + i + 1);
        indices.push_back(botStartIdx + i);
    }

    mesh.upload(vertices, indices);
}

void buildConeMesh(MeshBuffer& mesh, float base, float height, int slices, int stacks) {
    if (slices < 3) slices = 3;
    if (stacks < 1) stacks = 1;
    const float pi = 3.14159265358979323846f;
    std::vector<VertexPN> vertices;
    std::vector<unsigned int> indices;

    float rSlope = base / height;
    float nLen = sqrtf(1.0f + rSlope * rSlope);
    float nz = rSlope / nLen;
    float nRad = 1.0f / nLen;

    for (int j = 0; j <= stacks; ++j) {
        float frac = static_cast<float>(j) / static_cast<float>(stacks);
        float z = height * frac;
        float r = base * (1.0f - frac);

        for (int i = 0; i <= slices; ++i) {
            float theta = static_cast<float>(i) * 2.0f * pi / static_cast<float>(slices);
            float c = cosf(theta), s = sinf(theta);
            float x = r * c;
            float y = r * s;
            float nx = nRad * c;
            float ny = nRad * s;
            vertices.push_back({x, y, z, nx, ny, nz});
        }
    }

    for (int j = 0; j < stacks; ++j) {
        for (int i = 0; i < slices; ++i) {
            unsigned int idx0 = static_cast<unsigned int>(j * (slices + 1) + i);
            unsigned int idx1 = static_cast<unsigned int>(j * (slices + 1) + i + 1);
            unsigned int idx2 = static_cast<unsigned int>((j + 1) * (slices + 1) + i);
            unsigned int idx3 = static_cast<unsigned int>((j + 1) * (slices + 1) + i + 1);

            indices.push_back(idx0);
            indices.push_back(idx1);
            indices.push_back(idx3);

            indices.push_back(idx0);
            indices.push_back(idx3);
            indices.push_back(idx2);
        }
    }

    // Base cap at z = 0
    unsigned int baseCenterIdx = static_cast<unsigned int>(vertices.size());
    vertices.push_back({0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f});
    unsigned int baseStartIdx = static_cast<unsigned int>(vertices.size());
    for (int i = 0; i <= slices; ++i) {
        float theta = static_cast<float>(i) * 2.0f * pi / static_cast<float>(slices);
        vertices.push_back({base * cosf(theta), base * sinf(theta), 0.0f, 0.0f, 0.0f, -1.0f});
    }
    for (int i = 0; i < slices; ++i) {
        indices.push_back(baseCenterIdx);
        indices.push_back(baseStartIdx + i + 1);
        indices.push_back(baseStartIdx + i);
    }

    mesh.upload(vertices, indices);
}

void buildTorusMesh(MeshBuffer& mesh, float innerRadius, float outerRadius, int sides, int rings) {
    if (sides < 4) sides = 4;
    if (rings < 4) rings = 4;

    std::vector<VertexPN> vertices;
    std::vector<unsigned int> indices;
    const float pi = 3.14159265358979323846f;

    for (int i = 0; i <= rings; ++i) {
        float phi = static_cast<float>(i) * 2.0f * pi / static_cast<float>(rings);
        float cphi = cosf(phi), sphi = sinf(phi);

        for (int j = 0; j <= sides; ++j) {
            float psi = static_cast<float>(j) * 2.0f * pi / static_cast<float>(sides);
            float cpsi = cosf(psi), spsi = sinf(psi);

            float px = (outerRadius + innerRadius * cpsi) * cphi;
            float py = (outerRadius + innerRadius * cpsi) * sphi;
            float pz = innerRadius * spsi;
            float nx = cpsi * cphi;
            float ny = cpsi * sphi;
            float nz = spsi;

            vertices.push_back({px, py, pz, nx, ny, nz});
        }
    }

    for (int i = 0; i < rings; ++i) {
        for (int j = 0; j < sides; ++j) {
            unsigned int idx0 = static_cast<unsigned int>(i * (sides + 1) + j);
            unsigned int idx1 = static_cast<unsigned int>(i * (sides + 1) + j + 1);
            unsigned int idx2 = static_cast<unsigned int>((i + 1) * (sides + 1) + j);
            unsigned int idx3 = static_cast<unsigned int>((i + 1) * (sides + 1) + j + 1);

            indices.push_back(idx0);
            indices.push_back(idx1);
            indices.push_back(idx3);

            indices.push_back(idx0);
            indices.push_back(idx3);
            indices.push_back(idx2);
        }
    }

    mesh.upload(vertices, indices);
}

// Martin Newell / FreeGLUT Utah Teapot Bézier Patch Shape
void buildTeapotMesh(MeshBuffer& mesh, float scale, int grid) {
    int subDivs = (grid > 0) ? grid : 7;
    generateUtahTeapotMesh(mesh, scale, subDivs);
}

void buildGroundPlaneMesh(MeshBuffer& mesh, float extent, float yLevel) {
    const float em = -extent;
    const float ep = extent;

    std::vector<VertexPN> vertices = {
        {em, yLevel, em, 0.0f, 1.0f, 0.0f},
        {em, yLevel, ep, 0.0f, 1.0f, 0.0f},
        {ep, yLevel, ep, 0.0f, 1.0f, 0.0f},
        {ep, yLevel, em, 0.0f, 1.0f, 0.0f},
    };
    std::vector<unsigned int> indices = {0, 1, 2, 0, 2, 3};
    mesh.upload(vertices, indices);
}

// ============================================================================
// Direct Render Fallbacks
// ============================================================================

void renderSphere(float radius, int slices, int stacks) {
    static MeshBuffer sMesh;
    static float sR = -1;
    static int sSl = -1, sSt = -1;
    if (sR != radius || sSl != slices || sSt != stacks) {
        buildSphereMesh(sMesh, radius, slices, stacks);
        sR = radius;
        sSl = slices;
        sSt = stacks;
    }
    sMesh.draw();
    gSceneGeometryStats.record("Sphere", sMesh.getVertexCount(), sMesh.getTriangleCount());
}

void renderCylinder(float radius, float height, int slices) {
    static MeshBuffer sMesh;
    static float sR = -1, sH = -1;
    static int sSl = -1;
    if (sR != radius || sH != height || sSl != slices) {
        buildCylinderMesh(sMesh, radius, height, slices);
        sR = radius;
        sH = height;
        sSl = slices;
    }
    sMesh.draw();
    gSceneGeometryStats.record("Cylinder", sMesh.getVertexCount(), sMesh.getTriangleCount());
}

void renderTorus(float innerRadius, float outerRadius, int sides, int rings) {
    static MeshBuffer sMesh;
    static float sIn = -1, sOut = -1;
    static int sSd = -1, sR = -1;
    if (sIn != innerRadius || sOut != outerRadius || sSd != sides || sR != rings) {
        buildTorusMesh(sMesh, innerRadius, outerRadius, sides, rings);
        sIn = innerRadius;
        sOut = outerRadius;
        sSd = sides;
        sR = rings;
    }
    sMesh.draw();
    gSceneGeometryStats.record("Torus", sMesh.getVertexCount(), sMesh.getTriangleCount());
}

void renderTeapot(float scale) {
    static MeshBuffer sMesh;
    static float sScale = -1;
    if (sScale != scale) {
        buildTeapotMesh(sMesh, scale);
        sScale = scale;
    }
    sMesh.draw();
    gSceneGeometryStats.record("Knot/Teapot", sMesh.getVertexCount(), sMesh.getTriangleCount());
}

void renderGroundPlane(float extent, float yLevel) {
    static MeshBuffer sMesh;
    static float sExt = -1, sY = 999.0f;
    if (sExt != extent || sY != yLevel) {
        buildGroundPlaneMesh(sMesh, extent, yLevel);
        sExt = extent;
        sY = yLevel;
    }
    sMesh.draw();
    gSceneGeometryStats.record("Ground Plane", sMesh.getVertexCount(), sMesh.getTriangleCount());
}

// ============================================================================
// Modern Screen Quad & Cube Implementations
// ============================================================================

struct ScreenQuadVertex {
    float x, y;
    float u, v;
};

static GLuint sScreenQuadVAO = 0;
static GLuint sScreenQuadVBO = 0;

void renderScreenQuad() {
    if (sScreenQuadVAO == 0) {
        static const ScreenQuadVertex quadData[4] = {
            {-1.0f, -1.0f, 0.0f, 0.0f},
            {1.0f, -1.0f, 1.0f, 0.0f},
            {1.0f, 1.0f, 1.0f, 1.0f},
            {-1.0f, 1.0f, 0.0f, 1.0f},
        };
        glGenVertexArrays(1, &sScreenQuadVAO);
        glBindVertexArray(sScreenQuadVAO);
        glGenBuffers(1, &sScreenQuadVBO);
        glBindBuffer(GL_ARRAY_BUFFER, sScreenQuadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadData), quadData, GL_STATIC_DRAW);

        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(2, GL_FLOAT, sizeof(ScreenQuadVertex),
                        reinterpret_cast<const void*>(offsetof(ScreenQuadVertex, x)));
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, sizeof(ScreenQuadVertex),
                          reinterpret_cast<const void*>(offsetof(ScreenQuadVertex, u)));

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    glBindVertexArray(sScreenQuadVAO);
    glDrawArrays(GL_QUADS, 0, 4);
    glBindVertexArray(0);
}

static float cube_vertex[] = {-0.5f, 0.5f,  0.5f,  // x neg
                              -0.5f, 0.5f,  -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f,

                              0.5f,  0.5f,  0.5f,  // x pos
                              0.5f,  -0.5f, 0.5f,  0.5f,  -0.5f, -0.5f, 0.5f,  0.5f,  -0.5f,

                              0.5f,  -0.5f, 0.5f,  // y neg
                              -0.5f, -0.5f, 0.5f,  -0.5f, -0.5f, -0.5f, 0.5f,  -0.5f, -0.5f,

                              0.5f,  0.5f,  0.5f,  // y pos
                              0.5f,  0.5f,  -0.5f, -0.5f, 0.5f,  -0.5f, -0.5f, 0.5f,  0.5f,

                              0.5f,  0.5f,  -0.5f,  // z neg
                              0.5f,  -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f,  -0.5f,

                              0.5f,  0.5f,  0.5f,  // z pos
                              -0.5f, 0.5f,  0.5f,  -0.5f, -0.5f, 0.5f,  0.5f,  -0.5f, 0.5f};

static const float n3 = 0.57735f;
static float cube_normal_smooth[] = {-n3, n3,  n3,  // x neg
                                     -n3, n3,  -n3, -n3, -n3, -n3, -n3, -n3, n3,

                                     n3,  n3,  n3,  // x pos
                                     n3,  -n3, n3,  n3,  -n3, -n3, n3,  n3,  -n3,

                                     n3,  -n3, n3,  // y neg
                                     -n3, -n3, n3,  -n3, -n3, -n3, n3,  -n3, -n3,

                                     n3,  n3,  n3,  // y pos
                                     n3,  n3,  -n3, -n3, n3,  -n3, -n3, n3,  n3,

                                     n3,  n3,  -n3,  // z neg
                                     n3,  -n3, -n3, -n3, -n3, -n3, -n3, n3,  -n3,

                                     n3,  n3,  n3,  // z pos
                                     -n3, n3,  n3,  -n3, -n3, n3,  n3,  -n3, n3};

static float cube_normal_flat[] = {-1.0f, 0.0f,  0.0f,  // x neg
                                   -1.0f, 0.0f,  0.0f,  -1.0f, 0.0f,  0.0f,  -1.0f, 0.0f,  0.0f,

                                   1.0f,  0.0f,  0.0f,  // x pos
                                   1.0f,  0.0f,  0.0f,  1.0f,  0.0f,  0.0f,  1.0f,  0.0f,  0.0f,

                                   0.0f,  -1.0f, 0.0f,  // y neg
                                   0.0f,  -1.0f, 0.0f,  0.0f,  -1.0f, 0.0f,  0.0f,  -1.0f, 0.0f,

                                   0.0f,  1.0f,  0.0f,  // y pos
                                   0.0f,  1.0f,  0.0f,  0.0f,  1.0f,  0.0f,  0.0f,  1.0f,  0.0f,

                                   0.0f,  0.0f,  -1.0f,  // z neg
                                   0.0f,  0.0f,  -1.0f, 0.0f,  0.0f,  -1.0f, 0.0f,  0.0f,  -1.0f,

                                   0.0f,  0.0f,  1.0f,  // z pos
                                   0.0f,  0.0f,  1.0f,  0.0f,  0.0f,  1.0f,  0.0f,  0.0f,  1.0f};

static float cube_texCoord[] = {0.0f, 0.0f,  // x neg
                                1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,

                                0.0f, 0.0f,  // x pos
                                1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,

                                0.0f, 0.0f,  // y neg
                                1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,

                                0.0f, 0.0f,  // y pos
                                1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,

                                0.0f, 0.0f,  // z neg
                                1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,

                                0.0f, 0.0f,  // z pos
                                1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};

void renderSmoothCube(bool emitNormal, bool emitTexCoord) {
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, cube_vertex);
    if (emitNormal) {
        glEnableClientState(GL_NORMAL_ARRAY);
        glNormalPointer(GL_FLOAT, 0, cube_normal_smooth);
    }
    if (emitTexCoord) {
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, 0, cube_texCoord);
    }

    glDrawArrays(GL_QUADS, 0, 24);

    glDisableClientState(GL_VERTEX_ARRAY);
    if (emitNormal) {
        glDisableClientState(GL_NORMAL_ARRAY);
    }
    if (emitTexCoord) {
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    }
}

void renderEnvCube() {
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, cube_vertex);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(3, GL_FLOAT, 0, cube_normal_smooth);

    glDrawArrays(GL_QUADS, 0, 24);

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}

void renderFlatCube(bool emitNormal, bool emitTexCoord) {
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, cube_vertex);
    if (emitNormal) {
        glEnableClientState(GL_NORMAL_ARRAY);
        glNormalPointer(GL_FLOAT, 0, cube_normal_flat);
    }
    if (emitTexCoord) {
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, 0, cube_texCoord);
    }

    glDrawArrays(GL_QUADS, 0, 24);

    glDisableClientState(GL_VERTEX_ARRAY);
    if (emitNormal) {
        glDisableClientState(GL_NORMAL_ARRAY);
    }
    if (emitTexCoord) {
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    }
}