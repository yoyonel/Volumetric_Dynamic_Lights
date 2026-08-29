#include "Camera3D.h"

#include <algorithm>
#include <cmath>

#include "imgui.h"

#ifdef __linux__
#include <GL/glew.h>

#include <GL/glut.h>
#else
#include <glew/glew.h>

#include <glut/glut.h>
#endif

Camera3D::Camera3D()
    : velocity(0.0f, 0.0f, 0.0f),
      baseSpeed(6.0f),
      sprintMultiplier(2.5f),
      acceleration(25.0f),
      friction(8.0f),
      mouseSensitivity(0.003f),
      yawTarget(0.0f),
      pitchTarget(0.0f),
      rotationSmoothing(18.0f),
      invertY(false),
      moveForward(false),
      moveBackward(false),
      moveLeft(false),
      moveRight(false),
      moveUp(false),
      moveDown(false),
      isSprinting(false),
      isDragging(false),
      lastMouseX(0),
      lastMouseY(0) {
    this->position.set(-4.0f, 1.0f, 3.0f);
    this->yaw = -1.5707963f;
    this->pitch = 0.0f;
    this->yawTarget = this->yaw;
    this->pitchTarget = this->pitch;
    this->setOrientation(this->yaw, this->pitch, 0.0f);
}

Camera3D::~Camera3D() {}

void Camera3D::reset(const Vector3& pos, float initialYaw, float initialPitch) {
    this->position = pos;
    this->yaw = initialYaw;
    this->pitch = initialPitch;
    this->yawTarget = initialYaw;
    this->pitchTarget = initialPitch;
    this->velocity.set(0.0f, 0.0f, 0.0f);
    this->setOrientation(this->yaw, this->pitch, 0.0f);
}

void Camera3D::setRotationSpeed(float xAxis, float yAxis) {
    this->mouseSensitivity = xAxis;
}

void Camera3D::setTranslationSpeed(float speed) {
    this->baseSpeed = speed;
}

void Camera3D::onMouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON || button == GLUT_RIGHT_BUTTON || button == GLUT_MIDDLE_BUTTON) {
        if (state == GLUT_DOWN) {
            isDragging = true;
            lastMouseX = x;
            lastMouseY = y;
        } else if (state == GLUT_UP) {
            isDragging = false;
        }
    }
}

void Camera3D::onMouseMove(int x, int y) {
    if (isDragging) {
        int dx = x - lastMouseX;
        int dy = y - lastMouseY;
        lastMouseX = x;
        lastMouseY = y;

        yawTarget -= float(dx) * mouseSensitivity;
        pitchTarget += (invertY ? -1.0f : 1.0f) * float(dy) * mouseSensitivity;

        const float maxPitch = 1.55334f;  // ~89 deg
        if (pitchTarget > maxPitch) pitchTarget = maxPitch;
        if (pitchTarget < -maxPitch) pitchTarget = -maxPitch;
    }
}

void Camera3D::onMouseWheel(int dir) {
    if (dir > 0)
        baseSpeed = std::min(50.0f, baseSpeed * 1.15f);
    else if (dir < 0)
        baseSpeed = std::max(0.5f, baseSpeed * 0.85f);
}

void Camera3D::update(float dt) {
    if (dt <= 0.0f) return;
    if (dt > 0.1f) dt = 0.1f;  // clamp dt spike

    // Smooth rotation interpolation
    float rotLerp = 1.0f - std::exp(-rotationSmoothing * dt);
    this->yaw += (this->yawTarget - this->yaw) * rotLerp;
    this->pitch += (this->pitchTarget - this->pitch) * rotLerp;
    this->setOrientation(this->yaw, this->pitch, 0.0f);

    // Compute intended move direction from camera vectors
    Vector3 moveDir(0.0f, 0.0f, 0.0f);
    if (moveForward) moveDir -= this->Z;
    if (moveBackward) moveDir += this->Z;
    if (moveLeft) moveDir -= this->X;
    if (moveRight) moveDir += this->X;
    if (moveUp) moveDir += this->Y;
    if (moveDown) moveDir -= this->Y;

    float len = std::sqrt(moveDir.x * moveDir.x + moveDir.y * moveDir.y + moveDir.z * moveDir.z);
    float currentMaxSpeed = baseSpeed * (isSprinting ? sprintMultiplier : 1.0f);

    if (len > 0.0001f) {
        moveDir.x /= len;
        moveDir.y /= len;
        moveDir.z /= len;

        // Accelerate towards desired velocity
        Vector3 targetVel = moveDir * currentMaxSpeed;
        Vector3 velDiff = targetVel - velocity;
        velocity += velDiff * std::min(1.0f, acceleration * dt);
    } else {
        // Apply friction damping
        float damp = std::exp(-friction * dt);
        velocity *= damp;
        if (std::abs(velocity.x) < 0.001f) velocity.x = 0.0f;
        if (std::abs(velocity.y) < 0.001f) velocity.y = 0.0f;
        if (std::abs(velocity.z) < 0.001f) velocity.z = 0.0f;
    }

    // Integrate position
    this->position += velocity * dt;
}

void Camera3D::multOpenGLMatrix() {
    Matrix4 mt, mr;
    mt.setTranslation(-this->position.x, -this->position.y, -this->position.z);
    mr.genTransformMat(this->pitch, this->yaw, 0);
    mt = mr * mt;
    glMultMatrixf(mt.toFloatPtr());
}

void Camera3D::getViewMatrix(Matrix4& mat) {
    Matrix4 mt, mr;
    mt.setTranslation(-this->position.x, -this->position.y, -this->position.z);
    mr.genTransformMat(this->pitch, this->yaw, 0);
    mat = mr * mt;
}

void Camera3D::renderImGuiControls() {
    float camYaw = this->yaw * 57.2957795f;
    float camPitch = this->pitch * 57.2957795f;
    ImGui::Text("Position: (%.2f, %.2f, %.2f)", this->position.x, this->position.y, this->position.z);
    ImGui::Text("Yaw: %.1f deg | Pitch: %.1f deg", camYaw, camPitch);
    ImGui::Text("Velocity: (%.2f, %.2f, %.2f)", this->velocity.x, this->velocity.y, this->velocity.z);

    ImGui::SliderFloat("Base Move Speed", &this->baseSpeed, 0.5f, 30.0f, "%.1f m/s");
    ImGui::SliderFloat("Sprint Boost", &this->sprintMultiplier, 1.0f, 5.0f, "%.1fx");
    ImGui::SliderFloat("Acceleration", &this->acceleration, 5.0f, 50.0f, "%.1f");
    ImGui::SliderFloat("Friction Damping", &this->friction, 1.0f, 20.0f, "%.1f");
    ImGui::SliderFloat("Mouse Sensitivity", &this->mouseSensitivity, 0.0005f, 0.01f, "%.4f");
    ImGui::SliderFloat("Look Smoothing", &this->rotationSmoothing, 5.0f, 40.0f, "%.1f");
    ImGui::Checkbox("Invert Mouse Y", &this->invertY);

    if (ImGui::Button("Reset Camera to Origin")) {
        Vector3 startPos(-4.0f, 1.0f, 3.0f);
        this->reset(startPos, -1.5707963f, 0.0f);
    }
}
