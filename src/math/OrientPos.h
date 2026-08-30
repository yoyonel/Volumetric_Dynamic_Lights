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

#ifndef OGLTOOLS_ORIENTPOS
#define OGLTOOLS_ORIENTPOS

#include "math/MathLib.h"

/**
 * Represents the position and orientation of an entity in 3D space.
 */
class OrientPos {
   private:
    void genLocalBaseFromYPRAngles();

   protected:
    float yaw = 0.0f;
    float pitch = 0.0f;
    float roll = 0.0f;
    Vector3 position;
    Vector3 X = vec3_Xaxis;
    Vector3 Y = vec3_Yaxis;
    Vector3 Z = vec3_Zaxis;

   public:
    OrientPos();
    virtual ~OrientPos() = default;

    void setPosition(const Vector3& v) noexcept { position = v; }
    void setOrientation(float newYaw, float newPitch, float newRoll) noexcept {
        yaw = newYaw;
        pitch = newPitch;
        roll = newRoll;
        genLocalBaseFromYPRAngles();
    }
    void setYaw(float newYaw) noexcept {
        yaw = newYaw;
        genLocalBaseFromYPRAngles();
    }
    void setPitch(float newPitch) noexcept {
        pitch = newPitch;
        genLocalBaseFromYPRAngles();
    }
    void setRoll(float newRoll) noexcept {
        roll = newRoll;
        genLocalBaseFromYPRAngles();
    }

    void getPosition(Vector3& v) const noexcept { v = position; }
    const Vector3& getPosition() const noexcept { return position; }

    void getOrientation(float& outYaw, float& outPitch, float& outRoll) const noexcept {
        outYaw = yaw;
        outPitch = pitch;
        outRoll = roll;
    }
    void getYaw(float& outYaw) const noexcept { outYaw = yaw; }
    void getPitch(float& outPitch) const noexcept { outPitch = pitch; }
    void getRoll(float& outRoll) const noexcept { outRoll = roll; }

    void transformIntoLocalSpace(Vector3& v) const noexcept;
    void transformBackFromLocalSpace(Vector3& v) const noexcept;

    void getMatrix(Matrix4& m) const noexcept;
};

#endif  // OGLTOOLS_ORIENTPOS
