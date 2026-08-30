#include "scene/Scene.h"

PointLightState gPointLight;

void renderSceneGeometry(GLuint objectMatUniform) {
    Matrix4 mat;

    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(1.0f, 0.0f, 1.0f);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(1.0f, 0.0f, 1.0f));
        glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    }
    glutSolidSphere(1.0, 20, 20);
    glPopMatrix();

    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(3.0f, 0.0f, 3.0f);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(3.0f, 0.0f, 3.0f));
        glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    }
    glutSolidTeapot(1.0);
    glPopMatrix();

    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(6.0f, 0.0f, 5.0f);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(6.0f, 0.0f, 5.0f));
        glUniformMatrix4fv(objectMatUniform, 1, false, matT.toFloatPtr());
    }
    glutSolidTorus(0.5, 2.0, 20.0, 20.0);
    glPopMatrix();

    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 16; ++i) {
        glPushMatrix();
        glTranslatef(-1.0f + float(i) * 0.4f, 5.0f, 5.0f);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        {
            Matrix4 matT;
            matT.setTranslation(Vector3(-1.0f + float(i) * 0.4f, 5.0f, 5.0f));
            Matrix4 matR;
            matR.setXRotation(90.0f * DEG2RAD);
            mat = matT * matR;
            glUniformMatrix4fv(objectMatUniform, 1, false, mat.toFloatPtr());
        }
        glutSolidCone(0.1, 10.0, 10, 10);
        glPopMatrix();
    }

    glColor3f(0.9f, 0.9f, 0.9f);
    mat.identity();
    glUniformMatrix4fv(objectMatUniform, 1, false, mat.toFloatPtr());
    {
        const float edgem = -100.0f;
        const float edgep = 100.0f;
        const float groundVertices[12] = {edgem, -2.0f, edgem, edgem, -2.0f, edgep,
                                          edgep, -2.0f, edgep, edgep, -2.0f, edgem};
        const float groundNormals[12] = {0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f};

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glVertexPointer(3, GL_FLOAT, 0, groundVertices);
        glNormalPointer(GL_FLOAT, 0, groundNormals);

        glDrawArrays(GL_QUADS, 0, 4);

        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
    }
}
