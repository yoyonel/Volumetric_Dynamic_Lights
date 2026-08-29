#include "scene/Camera3D.h"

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

static const float DEFAULT_MAX_PITCH = 89.0f;
static const float DEFAULT_MIN_PITCH = -89.0f;

Camera3D::Camera3D()
    : front(1.0f, 0.0f, 0.0f),
      right(0.0f, 0.0f, 1.0f),
      up(0.0f, 1.0f, 0.0f),
      worldUp(0.0f, 1.0f, 0.0f),
      yawTarget(0.0f),
      pitchTarget(0.0f),
      velocity(0.0f, 0.0f, 0.0f),
      baseSpeed(15.0f),
      sprintMultiplier(2.5f),
      acceleration(10.0f),
      friction(0.85f),
      sensitivity(0.15f),
      mouseSmoothingFactor(0.1f),
      smoothedX(0.0f),
      smoothedY(0.0f),
      rotationSmoothing(0.18f),
      invertY(false),
      fov(90.0f),
      isGrabbed(false),
      firstMouse(true),
      isDragging(false),
      lastMouseX(0),
      lastMouseY(0),
      bobbingEnabled(true),
      bobbingTime(0.0f),
      bobbingFrequency(2.2f),
      bobbingAmplitude(0.0004f),
      moveForward(false),
      moveBackward(false),
      moveLeft(false),
      moveRight(false),
      moveUp(false),
      moveDown(false),
      isSprinting(false) {
    this->position.set(-4.0f, 1.0f, 3.0f);
    this->yaw = 0.0f;
    this->pitch = 0.0f;
    updateVectors();
}

Camera3D::~Camera3D() {}

void Camera3D::reset(const Vector3& pos, float initialYawDeg, float initialPitchDeg) {
    this->position = pos;
    this->yaw = initialYawDeg;
    this->pitch = initialPitchDeg;
    this->yawTarget = initialYawDeg;
    this->pitchTarget = initialPitchDeg;
    this->smoothedX = 0.0f;
    this->smoothedY = 0.0f;
    this->velocity.set(0.0f, 0.0f, 0.0f);
    this->bobbingTime = 0.0f;
    updateVectors();
}

void Camera3D::updateVectors() {
    float yawRad = this->yaw * DEG2RAD;
    float pitchRad = this->pitch * DEG2RAD;

    front.x = std::cos(yawRad) * std::cos(pitchRad);
    front.y = std::sin(pitchRad);
    front.z = std::sin(yawRad) * std::cos(pitchRad);
    front.normalize();

    right.cross(front, worldUp);
    right.normalize();

    up.cross(right, front);
    up.normalize();

    this->X = right;
    this->Y = up;
    this->Z = -front;
}

void Camera3D::toggleGrab() {
    setGrab(!isGrabbed);
}

void Camera3D::setGrab(bool grab) {
    isGrabbed = grab;
    firstMouse = true;
    if (isGrabbed) {
        glutSetCursor(GLUT_CURSOR_NONE);
        int curW = glutGet(GLUT_WINDOW_WIDTH);
        int curH = glutGet(GLUT_WINDOW_HEIGHT);
        int centerX = (curW > 0 ? curW : 1280) / 2;
        int centerY = (curH > 0 ? curH : 720) / 2;
        glutWarpPointer(centerX, centerY);
    } else {
        glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
    }
}

void Camera3D::setRotationSpeed(float xAxis, float yAxis) {
    this->sensitivity = xAxis;
}

void Camera3D::setTranslationSpeed(float speed) {
    this->baseSpeed = speed;
}

void Camera3D::onMouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON || button == GLUT_RIGHT_BUTTON || button == GLUT_MIDDLE_BUTTON) {
        if (state == GLUT_DOWN) {
            isDragging = true;
            firstMouse = true;
            lastMouseX = x;
            lastMouseY = y;
        } else if (state == GLUT_UP) {
            isDragging = false;
        }
    }
}

void Camera3D::processMouseDelta(float dx, float dy) {
    // Smooth mouse input (100% suckless-ogl ISO)
    smoothedX = (mouseSmoothingFactor * smoothedX) + ((1.0f - mouseSmoothingFactor) * dx);
    smoothedY = (mouseSmoothingFactor * smoothedY) + ((1.0f - mouseSmoothingFactor) * dy);

    yawTarget += smoothedX * sensitivity;
    pitchTarget -= (invertY ? -1.0f : 1.0f) * smoothedY * sensitivity;

    if (pitchTarget > DEFAULT_MAX_PITCH) pitchTarget = DEFAULT_MAX_PITCH;
    if (pitchTarget < DEFAULT_MIN_PITCH) pitchTarget = DEFAULT_MIN_PITCH;
}

void Camera3D::onMouseMove(int x, int y) {
    if (firstMouse) {
        lastMouseX = x;
        lastMouseY = y;
        firstMouse = false;
        return;
    }

    if (isGrabbed || isDragging) {
        float dx = float(x - lastMouseX);
        float dy = float(y - lastMouseY);
        lastMouseX = x;
        lastMouseY = y;

        processMouseDelta(dx, dy);
    }
}

void Camera3D::onMouseWheel(int dir) {
    // Suckless-ogl impulse on scroll (DEFAULT_SCROLL_SENSITIVITY = 50.0f)
    Vector3 impulse = front * (float(dir) * 50.0f);
    velocity += impulse;
}

void Camera3D::update(float dt) {
    if (dt <= 0.0f) return;
    if (dt > 0.1f) dt = 0.1f;

    // Smooth rotation lerp (suckless-ogl ISO)
    float rotAlpha = std::min(1.0f, rotationSmoothing * (dt * 60.0f));
    this->yaw += (this->yawTarget - this->yaw) * rotAlpha;
    this->pitch += (this->pitchTarget - this->pitch) * rotAlpha;
    updateVectors();

    // Movement physics (suckless-ogl ISO)
    Vector3 targetVel(0.0f, 0.0f, 0.0f);
    float moveFwd = (moveForward ? 1.0f : 0.0f) - (moveBackward ? 1.0f : 0.0f);
    float moveRightLeft = (moveRight ? 1.0f : 0.0f) - (moveLeft ? 1.0f : 0.0f);
    float moveUpDown = (moveUp ? 1.0f : 0.0f) - (moveDown ? 1.0f : 0.0f);

    if (std::abs(moveFwd) > 0.0f) {
        targetVel += front * (moveFwd * baseSpeed);
    }
    if (std::abs(moveRightLeft) > 0.0f) {
        targetVel += right * (moveRightLeft * baseSpeed);
    }
    if (std::abs(moveUpDown) > 0.0f) {
        targetVel += worldUp * (moveUpDown * baseSpeed);
    }

    if (isSprinting) {
        targetVel *= sprintMultiplier;
    }

    float alpha = std::min(1.0f, acceleration * dt);
    velocity += (targetVel - velocity) * alpha;

    float targetNorm = targetVel.length();
    if (targetNorm < 0.01f) {
        float damp = std::pow(friction, dt * 60.0f);
        velocity *= damp;
        if (velocity.length() < 0.01f) {
            velocity.zero();
        }
    }

    // Head bobbing (suckless-ogl ISO)
    float velNorm = velocity.length();
    if (bobbingEnabled && velNorm > 0.5f) {
        bobbingTime += dt * (velNorm / baseSpeed);
        float bobbingOffset = std::sin(bobbingTime * bobbingFrequency) * bobbingAmplitude;
        position.y += bobbingOffset;
    } else {
        bobbingTime *= 0.95f;
    }

    position += velocity * dt;
}

void Camera3D::multOpenGLMatrix() {
    Matrix4 mat;
    getViewMatrix(mat);
    glMultMatrixf(mat.toFloatPtr());
}

void Camera3D::getViewMatrix(Matrix4& mat) const {
    // 100% suckless-ogl glm_lookat equivalent
    Vector3 f = front;
    f.normalize();
    Vector3 r = right;
    r.normalize();
    Vector3 u = up;
    u.normalize();

    float m[16];
    m[0] = r.x;
    m[1] = u.x;
    m[2] = -f.x;
    m[3] = 0.0f;

    m[4] = r.y;
    m[5] = u.y;
    m[6] = -f.y;
    m[7] = 0.0f;

    m[8] = r.z;
    m[9] = u.z;
    m[10] = -f.z;
    m[11] = 0.0f;

    m[12] = -r.dot(position);
    m[13] = -u.dot(position);
    m[14] = f.dot(position);
    m[15] = 1.0f;

    std::memcpy(mat.toFloatPtr(), m, sizeof(float) * 16);
}

Matrix4 Camera3D::getViewMatrix() const {
    Matrix4 mat;
    getViewMatrix(mat);
    return mat;
}

void Camera3D::renderImGuiControls() {
    ImGui::Text("Position: %.2f, %.2f, %.2f", this->position.x, this->position.y, this->position.z);
    ImGui::Text("Yaw: %.1f deg | Pitch: %.1f deg", this->yaw, this->pitch);
    ImGui::Text("Front: (%.2f, %.2f, %.2f)", this->front.x, this->front.y, this->front.z);
    ImGui::Text("Velocity: (%.2f, %.2f, %.2f)", this->velocity.x, this->velocity.y, this->velocity.z);

    if (ImGui::Button(this->isGrabbed ? "Camera Grab: ACTIVE ([C] to Release)"
                                      : "Camera Grab: INACTIVE ([C] to Grab)")) {
        this->toggleGrab();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Toggle mouse capture for continuous 360 FPS look (Key: C)");
    }

    ImGui::Separator();

    ImGui::SliderFloat("Speed", &this->baseSpeed, 1.0f, 100.0f, "%.1f m/s");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Maximum movement speed (units/sec)\nHigher = faster camera travel");
    }

    ImGui::SliderFloat("Sprint Boost", &this->sprintMultiplier, 1.0f, 5.0f, "%.1fx");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Multiplier applied to Speed when holding Left Shift");
    }

    ImGui::SliderFloat("Acceleration", &this->acceleration, 1.0f, 50.0f, "%.1f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("How quickly camera reaches max speed\nHigher = snappier response, Lower = more inertia");
    }

    ImGui::SliderFloat("Friction", &this->friction, 0.5f, 0.99f, "%.2f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Velocity damping per frame\n0.5 = stops fast (heavy), 0.99 = slides long (ice)");
    }

    ImGui::SliderFloat("Sensitivity", &this->sensitivity, 0.01f, 1.0f, "%.3f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Mouse look sensitivity\nMultiplier on raw mouse delta for yaw/pitch rotation");
    }

    ImGui::SliderFloat("Rotation Smoothing", &this->rotationSmoothing, 0.0f, 0.5f, "%.2f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Lerp factor for yaw/pitch interpolation\n0 = instant (no smoothing), 0.5 = heavy lag");
    }

    ImGui::SliderFloat("Mouse Smoothing", &this->mouseSmoothingFactor, 0.0f, 0.5f, "%.2f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "EMA filter on raw mouse input\n0 = raw (no filter), 0.5 = heavy averaging\nReduces jitter at cost of "
            "latency");
    }

    ImGui::SliderFloat("FOV", &this->fov, 10.0f, 120.0f, "%.1f deg");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Vertical field of view (degrees)\n60 = standard, 90 = wide, 10 = telephoto zoom");
    }

    ImGui::Checkbox("Invert Mouse Y", &this->invertY);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Inverts vertical pitch mouse look axis");
    }

    ImGui::Separator();

    ImGui::Checkbox("Head Bobbing", &this->bobbingEnabled);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Simulates head bob during movement\nAdds subtle vertical oscillation to camera position");
    }

    if (this->bobbingEnabled) {
        ImGui::SliderFloat("Bobbing Freq", &this->bobbingFrequency, 0.5f, 10.0f, "%.1f Hz");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Oscillation frequency (Hz)\nHigher = faster bobbing cycle");
        }

        ImGui::SliderFloat("Bobbing Amp", &this->bobbingAmplitude, 0.0f, 0.01f, "%.5f");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Vertical displacement amplitude (world units)\nHigher = more pronounced head movement");
        }
    }

    ImGui::Separator();

    if (ImGui::Button("Reset Camera")) {
        Vector3 startPos(-4.0f, 1.0f, 3.0f);
        this->reset(startPos, 0.0f, 0.0f);
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Resets camera position, orientation, and velocity to initial state");
    }
}
