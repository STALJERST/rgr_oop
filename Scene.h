#pragma once

#include "Camera3D.h"
#include "Canvas3D.h"
#include "SurfacePlot.h"

class Scene {
public:
    Scene() = default;

    SurfacePlot& getSurface() { return surface_; }
    const SurfacePlot& getSurface() const { return surface_; }

    void render(Canvas3D& canvas, int width, int height, const Camera3D& camera, HDC targetDC) const;

private:
    SurfacePlot surface_;
};
