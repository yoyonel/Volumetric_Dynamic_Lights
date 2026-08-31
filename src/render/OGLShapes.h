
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

#ifndef OGLTOOLS_OGLSHAPES
#define OGLTOOLS_OGLSHAPES

#include <algorithm>
#include <string>
#include <vector>

#ifdef __linux__
#include <GL/glew.h>
#else
#include <glew/glew.h>
#endif

struct VertexPN {
    float px, py, pz;
    float nx, ny, nz;
};

class MeshBuffer {
   public:
    MeshBuffer() = default;
    ~MeshBuffer() { release(); }

    MeshBuffer(const MeshBuffer&) = delete;
    MeshBuffer& operator=(const MeshBuffer&) = delete;

    MeshBuffer(MeshBuffer&& other) noexcept { moveFrom(std::move(other)); }
    MeshBuffer& operator=(MeshBuffer&& other) noexcept {
        if (this != &other) {
            release();
            moveFrom(std::move(other));
        }
        return *this;
    }

    void upload(const std::vector<VertexPN>& vertices, const std::vector<unsigned int>& indices);
    void upload(const std::vector<VertexPN>& vertices);
    void draw() const;
    void release();

    bool isValid() const { return vao != 0; }
    int getVertexCount() const { return vertexCount; }
    int getIndexCount() const { return indexCount; }
    int getTriangleCount() const { return triangleCount; }

   private:
    void moveFrom(MeshBuffer&& other) noexcept {
        vao = other.vao;
        vbo = other.vbo;
        ebo = other.ebo;
        vertexCount = other.vertexCount;
        indexCount = other.indexCount;
        triangleCount = other.triangleCount;
        isIndexed = other.isIndexed;

        other.vao = 0;
        other.vbo = 0;
        other.ebo = 0;
        other.vertexCount = 0;
        other.indexCount = 0;
        other.triangleCount = 0;
        other.isIndexed = false;
    }

    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    int vertexCount = 0;
    int indexCount = 0;
    int triangleCount = 0;
    bool isIndexed = false;
};

struct MeshProfileEntry {
    std::string name;
    int instanceCount = 0;
    int trianglesPerInstance = 0;
    int verticesPerInstance = 0;
    int totalTriangles = 0;
    int totalVertices = 0;
};

struct SceneGeometryStats {
    int frameDrawCalls = 0;
    int frameTotalTriangles = 0;
    int frameTotalVertices = 0;
    std::vector<MeshProfileEntry> meshes;

    void reset() {
        frameDrawCalls = 0;
        frameTotalTriangles = 0;
        frameTotalVertices = 0;
        meshes.clear();
    }

    void record(const std::string& name, int vertices, int triangles) {
        frameDrawCalls++;
        frameTotalTriangles += triangles;
        frameTotalVertices += vertices;

        auto it =
            std::find_if(meshes.begin(), meshes.end(), [&name](const MeshProfileEntry& m) { return m.name == name; });
        if (it != meshes.end()) {
            it->instanceCount++;
            it->totalTriangles += triangles;
            it->totalVertices += vertices;
        } else {
            meshes.push_back({name, 1, triangles, vertices, triangles, vertices});
        }
    }
};

extern SceneGeometryStats gSceneGeometryStats;

// Modern Mesh Builders (VAO/VBO/IBO)
void buildSphereMesh(MeshBuffer& mesh, float radius, int slices = 36, int stacks = 36);
void buildCylinderMesh(MeshBuffer& mesh, float radius, float height, int slices = 32);
void buildConeMesh(MeshBuffer& mesh, float base, float height, int slices = 10, int stacks = 10);
void buildTorusMesh(MeshBuffer& mesh, float innerRadius, float outerRadius, int sides = 36, int rings = 36);
void buildTeapotMesh(MeshBuffer& mesh, float scale = 1.0f, int grid = 6);
void buildGroundPlaneMesh(MeshBuffer& mesh, float extent = 100.0f, float yLevel = -2.0f);

// Direct Rendering Fallbacks
void renderSphere(float radius, int slices = 36, int stacks = 36);
void renderCylinder(float radius, float height, int slices = 32);
void renderTorus(float innerRadius, float outerRadius, int sides = 36, int rings = 36);
void renderTeapot(float scale = 1.0f);
void renderGroundPlane(float extent = 100.0f, float yLevel = -2.0f);

// Cube & Screen Quads
void renderSmoothCube(bool emitNormal, bool emitTexCoord);
void renderFlatCube(bool emitNormal, bool emitTexCoord);
void renderScreenQuad();
void renderEnvCube();

#endif
