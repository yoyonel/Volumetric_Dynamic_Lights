#ifndef OGLTOOLS_CAMERA3D
#define OGLTOOLS_CAMERA3D

#include "math/Matrix4.h"
#include "math/OrientPos.h"
#include "math/Vector3.h"

/**
 * Realistic physical first-person 3D camera with momentum and smooth mouse look.
 */
class Camera3D : public OrientPos {
   public:
    // Vectors (100% suckless-ogl ISO - LookAt vector space without Euler gimbal lock)
    Vector3 front;
    Vector3 right;
    Vector3 up;
    Vector3 worldUp;

    // Orientation targets in degrees (suckless-ogl ISO)
    float yawTarget;
    float pitchTarget;

    // Physical properties
    Vector3 velocity;
    float baseSpeed;
    float sprintMultiplier;
    float acceleration;
    float friction;

    // Mouse orientation & smoothing (100% suckless-ogl ISO)
    float sensitivity;
    float mouseSmoothingFactor;
    float smoothedX;
    float smoothedY;
    float rotationSmoothing;
    bool invertY;
    float fov;

    // Camera grab & mouse state
    bool isGrabbed;
    bool firstMouse;
    bool isDragging;
    int lastMouseX;
    int lastMouseY;

    // Head bobbing (suckless-ogl ISO)
    bool bobbingEnabled;
    float bobbingTime;
    float bobbingFrequency;
    float bobbingAmplitude;

    // Movement key flags
    bool moveForward;
    bool moveBackward;
    bool moveLeft;
    bool moveRight;
    bool moveUp;
    bool moveDown;
    bool isSprinting;

   public:
    Camera3D();
    ~Camera3D();

    void reset(const Vector3& pos, float initialYawDeg, float initialPitchDeg);
    void update(float dt);
    void updateVectors();

    void toggleGrab();
    void setGrab(bool grab);

    void onMouseMove(int x, int y);
    void processMouseDelta(float dx, float dy);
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
    void getViewMatrix(Matrix4& mat) const;
    Matrix4 getViewMatrix() const;

    void renderImGuiControls();
};

#endif
