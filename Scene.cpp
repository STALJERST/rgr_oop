#include "Scene.h"

void Scene::render(Canvas3D& canvas, int width, int height, const Camera3D& camera, HDC targetDC) const {
    canvas.beginFrame(width, height, camera);
    canvas.drawAxesAndGrid(surface_.getMaxExtent());
    surface_.draw(canvas);
    canvas.endFrame(targetDC);
}
