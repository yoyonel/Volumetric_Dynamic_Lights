#ifndef OGLTOOLS_CAMERA3D
#define OGLTOOLS_CAMERA3D

#include "Matrix4.h"
#include "OrientPos.h"
#include "Vector3.h"

/**
 * Realistic physical first-person 3D camera with momentum and smooth mouse look.
 */
class Camera3D : public OrientPos {
   public:
    // Physical properties
    Vector3 velocity;
    float baseSpeed;
    float sprintMultiplier;
    float acceleration;
    float friction;

    // Mouse orientation
    float mouseSensitivity;
    float yawTarget;
    float pitchTarget;
    float rotationSmoothing;
    bool invertY;

    // Movement key flags
    bool moveForward;
    bool moveBackward;
    bool moveLeft;
    bool moveRight;
    bool moveUp;
    bool moveDown;
    bool isSprinting;

    // Mouse drag state
    bool isDragging;
    int lastMouseX;
    int lastMouseY;

   public:
    Camera3D();
    ~Camera3D();

    void reset(const Vector3& pos, float initialYaw, float initialPitch);
    void update(float dt);

    void onMouseMove(int x, int y);
    void onMouseButton(int button, int state, int x, int y);
    void onMouseWheel(int dir);

    void setForward(bool b) { moveForward = b; }
    void setBackward(bool b) { moveBackward = b; }
    void setLeft(bool b) { moveLeft = b; }
    void setRight(bool b) { moveRight = b; }
    void setUp(bool b) { moveUp = b; }
    void setDown(bool b) { moveDown = b; }
    void setSprint(bool b) { isSprinting = b; }

    void setRotationSpeed(float xAxis, float yAxis);
    void setTranslationSpeed(float speed);

    float getYaw() const { return this->yaw; }
    float getPitch() const { return this->pitch; }

    void multOpenGLMatrix() override;
    void getViewMatrix(Matrix4& mat);

    void renderImGuiControls();
};

#endif
