#ifndef SCENE_H
#define SCENE_H

#ifdef __linux__
#include <GL/glew.h>

#include <GL/freeglut.h>
#include <GL/glut.h>
#else
#include <glew/glew.h>

#include <glut/glut.h>
#endif

#include "math/MathLib.h"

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
