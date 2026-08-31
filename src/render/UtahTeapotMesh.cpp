#include "render/UtahTeapotMesh.h"

#include <cmath>
#include <cstring>
#include <vector>

#include "render/fg_teapot_data.h"

namespace {

void bernstein3(int i, float x, float* r0, float* r1) {
    float s = 1.0f - x;
    switch (i) {
        case 0:
            *r0 = s * s * s;
            *r1 = -3.0f * s * s;
            break;
        case 1:
            *r0 = 3.0f * x * s * s;
            *r1 = 3.0f * s * (s - 2.0f * x);
            break;
        case 2:
            *r0 = 3.0f * x * x * s;
            *r1 = 3.0f * x * (2.0f * s - x);
            break;
        case 3:
            *r0 = x * x * x;
            *r1 = 3.0f * x * x;
            break;
        default:
            *r0 = 0.0f;
            *r1 = 0.0f;
            break;
    }
}

void pregenBernstein(int nSubDivs, std::vector<std::vector<float>>& bern_0, std::vector<std::vector<float>>& bern_1) {
    bern_0.assign(nSubDivs, std::vector<float>(4, 0.0f));
    bern_1.assign(nSubDivs, std::vector<float>(4, 0.0f));
    for (int i = 0; i < nSubDivs; ++i) {
        float x = static_cast<float>(i) / static_cast<float>(nSubDivs - 1);
        for (int j = 0; j <= 3; ++j) {
            bernstein3(j, x, &bern_0[i][j], &bern_1[i][j]);
        }
    }
}

void rotOrReflect(int flag, int nVals, int nSubDivs, std::vector<float>& vals, size_t startOffset) {
    if (flag == 4) {
        size_t i1 = startOffset + static_cast<size_t>(nVals);
        size_t i2 = startOffset + static_cast<size_t>(nVals * 2);
        size_t i3 = startOffset + static_cast<size_t>(nVals * 3);
        for (int o = 0; o < nVals; o += 3) {
            size_t src = startOffset + static_cast<size_t>(o);
            // 90 deg rotation
            vals[i1 + static_cast<size_t>(o) + 0] = vals[src + 2];
            vals[i1 + static_cast<size_t>(o) + 1] = vals[src + 1];
            vals[i1 + static_cast<size_t>(o) + 2] = -vals[src + 0];
            // 180 deg rotation
            vals[i2 + static_cast<size_t>(o) + 0] = -vals[src + 0];
            vals[i2 + static_cast<size_t>(o) + 1] = vals[src + 1];
            vals[i2 + static_cast<size_t>(o) + 2] = -vals[src + 2];
            // 270 deg rotation
            vals[i3 + static_cast<size_t>(o) + 0] = -vals[src + 2];
            vals[i3 + static_cast<size_t>(o) + 1] = vals[src + 1];
            vals[i3 + static_cast<size_t>(o) + 2] = vals[src + 0];
        }
    } else if (flag == 2) {
        // copy over values, reversing row order to keep winding correct, and negating z to perform the flip
        for (int u = 0; u < nSubDivs; ++u) {
            int off = (nSubDivs - u - 1) * nSubDivs * 3;
            int o = nVals + u * nSubDivs * 3;
            for (int i = 0; i < nSubDivs * 3; i += 3, o += 3) {
                size_t src = startOffset + static_cast<size_t>(off + i);
                size_t dst = startOffset + static_cast<size_t>(o);
                vals[dst + 0] = vals[src + 0];
                vals[dst + 1] = vals[src + 1];
                vals[dst + 2] = -vals[src + 2];
            }
        }
    }
}

}  // namespace

void generateUtahTeapotMesh(MeshBuffer& mesh, float scale, int subDivs) {
    const int nSubDivs = (subDivs == 10 || subDivs <= 0) ? 7 : subDivs;
    const int nInputPatches = GLUT_TEAPOT_N_INPUT_PATCHES;  // 10
    const int nPatches = 32;                                // 6 * 4 + 4 * 2
    const int totalVerts = nPatches * nSubDivs * nSubDivs;
    const float zOffset = 1.575f;

    std::vector<std::vector<float>> bern_0;
    std::vector<std::vector<float>> bern_1;
    pregenBernstein(nSubDivs, bern_0, bern_1);

    std::vector<float> verts(static_cast<size_t>(totalVerts * 3), 0.0f);
    std::vector<float> norms(static_cast<size_t>(totalVerts * 3), 0.0f);

    size_t o = 0;
    for (int p = 0; p < nInputPatches; ++p) {
        int flag = (p < 6) ? 4 : 2;
        int normalFix = 0;
        if (p == 3) {
            normalFix = 1;
        } else if (p == 5) {
            normalFix = 2;
        }

        float cp[4][4][3];
        for (int i = 0; i < 16; ++i) {
            int cpIdx = patchdata_teapot[p][i];
            cp[i / 4][i % 4][0] = cpdata_teapot[cpIdx][0] * scale * 0.5f;
            cp[i / 4][i % 4][1] = (cpdata_teapot[cpIdx][2] - zOffset) * scale * 0.5f;
            cp[i / 4][i % 4][2] = -cpdata_teapot[cpIdx][1] * scale * 0.5f;
        }

        size_t patchStart = o;
        for (int u = 0; u < nSubDivs; ++u) {
            for (int v = 0; v < nSubDivs; ++v) {
                float vert[3] = {0.0f, 0.0f, 0.0f};
                float uDeriv[3] = {0.0f, 0.0f, 0.0f};
                float vDeriv[3] = {0.0f, 0.0f, 0.0f};

                for (int i = 0; i <= 3; ++i) {
                    float vert_0[3] = {0.0f, 0.0f, 0.0f};
                    float vert_1[3] = {0.0f, 0.0f, 0.0f};
                    for (int j = 0; j <= 3; ++j) {
                        vert_0[0] += bern_0[v][j] * cp[i][j][0];
                        vert_0[1] += bern_0[v][j] * cp[i][j][1];
                        vert_0[2] += bern_0[v][j] * cp[i][j][2];

                        vert_1[0] += bern_1[v][j] * cp[i][j][0];
                        vert_1[1] += bern_1[v][j] * cp[i][j][1];
                        vert_1[2] += bern_1[v][j] * cp[i][j][2];
                    }

                    vert[0] += bern_0[u][i] * vert_0[0];
                    vert[1] += bern_0[u][i] * vert_0[1];
                    vert[2] += bern_0[u][i] * vert_0[2];

                    uDeriv[0] += bern_1[u][i] * vert_0[0];
                    uDeriv[1] += bern_1[u][i] * vert_0[1];
                    uDeriv[2] += bern_1[u][i] * vert_0[2];

                    vDeriv[0] += bern_0[u][i] * vert_1[0];
                    vDeriv[1] += bern_0[u][i] * vert_1[1];
                    vDeriv[2] += bern_0[u][i] * vert_1[2];
                }

                size_t curIdx = patchStart + static_cast<size_t>((u * nSubDivs + v) * 3);
                verts[curIdx + 0] = vert[0];
                verts[curIdx + 1] = vert[1];
                verts[curIdx + 2] = vert[2];

                float nx = vDeriv[1] * uDeriv[2] - vDeriv[2] * uDeriv[1];
                float ny = vDeriv[2] * uDeriv[0] - vDeriv[0] * uDeriv[2];
                float nz = vDeriv[0] * uDeriv[1] - vDeriv[1] * uDeriv[0];
                float len = std::sqrt(nx * nx + ny * ny + nz * nz);
                if (len > 0.00001f) {
                    nx /= len;
                    ny /= len;
                    nz /= len;
                }
                norms[curIdx + 0] = nx;
                norms[curIdx + 1] = ny;
                norms[curIdx + 2] = nz;
            }
        }

        if (normalFix == 1) {
            for (int v = 0; v < nSubDivs; ++v) {
                size_t curIdx = patchStart + static_cast<size_t>(v * 3);
                norms[curIdx + 0] = 0.0f;
                norms[curIdx + 1] = 1.0f;
                norms[curIdx + 2] = 0.0f;
            }
        } else if (normalFix == 2) {
            for (int v = 0; v < nSubDivs; ++v) {
                size_t curIdx = patchStart + static_cast<size_t>(v * 3);
                norms[curIdx + 0] = 0.0f;
                norms[curIdx + 1] = -1.0f;
                norms[curIdx + 2] = 0.0f;
            }
        }

        rotOrReflect(flag, nSubDivs * nSubDivs * 3, nSubDivs, verts, patchStart);
        rotOrReflect(flag, nSubDivs * nSubDivs * 3, nSubDivs, norms, patchStart);

        o += static_cast<size_t>(nSubDivs * nSubDivs * 3 * flag);
    }

    std::vector<VertexPN> vertexBuffer(static_cast<size_t>(totalVerts));
    for (int i = 0; i < totalVerts; ++i) {
        size_t idx = static_cast<size_t>(i) * 3;
        vertexBuffer[i].px = verts[idx + 0];
        vertexBuffer[i].py = verts[idx + 1];
        vertexBuffer[i].pz = verts[idx + 2];
        vertexBuffer[i].nx = norms[idx + 0];
        vertexBuffer[i].ny = norms[idx + 1];
        vertexBuffer[i].nz = norms[idx + 2];
    }

    std::vector<unsigned int> indices;
    indices.reserve(static_cast<size_t>(nPatches) * static_cast<size_t>(nSubDivs - 1) *
                    static_cast<size_t>(nSubDivs - 1) * 6);
    for (int p = 0; p < nPatches; ++p) {
        int idx = p * nSubDivs * nSubDivs;
        for (int r = 0; r < nSubDivs - 1; ++r) {
            int loc = r * nSubDivs;
            for (int c = 0; c < nSubDivs - 1; ++c) {
                unsigned int row1 = static_cast<unsigned int>(idx + loc + c);
                unsigned int row2 = (row1 + nSubDivs);

                indices.push_back(row1 + 0);
                indices.push_back(row2 + 0);
                indices.push_back(row2 + 1);

                indices.push_back(row1 + 0);
                indices.push_back(row2 + 1);
                indices.push_back(row1 + 1);
            }
        }
    }

    mesh.upload(vertexBuffer, indices);
}
