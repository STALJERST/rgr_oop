#pragma once

#include "Math3D.h"
#include <windows.h>

class Camera3D {
public:
    Camera3D();

    void reset();
    void orbit(double deltaYawRad, double deltaPitchRad);
    void pan(double deltaScreenX, double deltaScreenY, int viewportWidth, int viewportHeight);
    void zoom(double wheelSteps);

    bool project(const Vec3& world, int width, int height, POINT& outPt, double& outDepth) const;

    Vec3 getEyePosition() const;

private:
    Vec3 target_;
    double yaw_;
    double pitch_;
    double distance_;

    void computeBasis(Vec3& outEye, Vec3& outRight, Vec3& outUp, Vec3& outForward) const;
};
