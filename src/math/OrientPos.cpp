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

#include "math/OrientPos.h"

OrientPos::OrientPos()
    : yaw(0.0f), pitch(0.0f), roll(0.0f), position(0.0f, 0.0f, 0.0f), X(vec3_Xaxis), Y(vec3_Yaxis), Z(vec3_Zaxis) {}

void OrientPos::genLocalBaseFromYPRAngles() {
    Matrix4 mat;
    mat.genTransformMat(pitch, yaw, roll);
    X.set(mat[0], mat[4], mat[8]);
    Y.set(mat[1], mat[5], mat[9]);
    Z.set(mat[2], mat[6], mat[10]);
}

void OrientPos::transformIntoLocalSpace(Vector3& v) const noexcept {
    const Vector3 d = v - position;
    v.set(X.dot(d), Y.dot(d), Z.dot(d));
}

void OrientPos::transformBackFromLocalSpace(Vector3& v) const noexcept {
    v = position + X * v.x + Y * v.y + Z * v.z;
}

void OrientPos::getMatrix(Matrix4& m) const noexcept {
    Matrix4 mt;
    Matrix4 mr;
    mt.setTranslation(position.x, position.y, position.z);
    mr.genTransformMat(-pitch, -yaw, -roll);
    m = mt * mr;
}
