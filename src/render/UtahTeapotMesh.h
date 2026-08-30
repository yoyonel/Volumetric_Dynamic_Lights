#ifndef UTAH_TEAPOT_MESH_H
#define UTAH_TEAPOT_MESH_H

#include "render/OGLShapes.h"

// Generates exact Martin Newell / FreeGLUT Utah Teapot bicubic Bézier patch mesh into MeshBuffer
void generateUtahTeapotMesh(MeshBuffer& mesh, float scale, int subDivs = 7);

#endif  // UTAH_TEAPOT_MESH_H
