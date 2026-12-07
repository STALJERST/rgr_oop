#include "Camera3D.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double PI = 3.14159265358979323846;
}

Camera3D::Camera3D() {
    reset();
}

void Camera3D::reset() {
    target_ = {0.0, 0.0, 0.0};
    yaw_ = -0.85;
    pitch_ = 0.55;
    distance_ = 16.0;
}

void Camera3D::orbit(double deltaYawRad, double deltaPitchRad) {
    yaw_ += deltaYawRad;
    pitch_ += deltaPitchRad;
    const double maxPitch = 85.0 * PI / 180.0;
    pitch_ = std::clamp(pitch_, -maxPitch, maxPitch);
}

void Camera3D::pan(double deltaScreenX, double deltaScreenY, int viewportWidth, int viewportHeight) {
    Vec3 eye, right, up, forward;
    computeBasis(eye, right, up, forward);

    double focal = static_cast<double>(std::min(viewportWidth, viewportHeight)) * 0.95;
    if (focal < 1.0) focal = 1.0;

    double worldPerPixel = distance_ / focal;
    target_ = target_ - right * (deltaScreenX * worldPerPixel) + up * (deltaScreenY * worldPerPixel);
}

void Camera3D::zoom(double wheelSteps) {
    double factor = std::pow(0.9, wheelSteps);
    distance_ = std::clamp(distance_ * factor, 1.5, 250.0);
}

void Camera3D::computeBasis(Vec3& outEye, Vec3& outRight, Vec3& outUp, Vec3& outForward) const {
    double cosP = std::cos(pitch_);
    double sinP = std::sin(pitch_);
    double cosY = std::cos(yaw_);
    double sinY = std::sin(yaw_);

    Vec3 offset{
        distance_ * cosP * cosY,
        distance_ * cosP * sinY,
        distance_ * sinP
    };

    outEye = target_ + offset;
    outForward = (target_ - outEye).normalized();
    outRight = outForward.cross(Vec3{0.0, 0.0, 1.0}).normalized();
    outUp = outRight.cross(outForward).normalized();
}

Vec3 Camera3D::getEyePosition() const {
    Vec3 eye, right, up, forward;
    computeBasis(eye, right, up, forward);
    return eye;
}

bool Camera3D::project(const Vec3& world, int width, int height, POINT& outPt, double& outDepth) const {
    if (width <= 0 || height <= 0) return false;

    Vec3 eye, right, up, forward;
    computeBasis(eye, right, up, forward);

    Vec3 rel = world - eye;
    double camZ = rel.dot(forward);
    if (camZ <= 0.1) return false;

    double camX = rel.dot(right);
    double camY = rel.dot(up);

    double focal = static_cast<double>(std::min(width, height)) * 0.95;
    double sx = width * 0.5 + (camX / camZ) * focal;
    double sy = height * 0.5 - (camY / camZ) * focal;

    // Guard against integer overflow on extreme coordinates near the camera plane
    if (sx < -32000.0 || sx > 32000.0 || sy < -32000.0 || sy > 32000.0) {
        return false;
    }

    outPt.x = static_cast<LONG>(std::llround(sx));
    outPt.y = static_cast<LONG>(std::llround(sy));
    outDepth = camZ;
    return true;
}
