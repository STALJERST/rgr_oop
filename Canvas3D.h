#pragma once

#include "Camera3D.h"
#include "Math3D.h"
#include <windows.h>
#include <string>
#include <vector>

class Canvas3D {
public:
    Canvas3D() = default;
    ~Canvas3D();

    Canvas3D(const Canvas3D&) = delete;
    Canvas3D& operator=(const Canvas3D&) = delete;

    void beginFrame(int width, int height, const Camera3D& camera);

    void addLine(const Vec3& a, const Vec3& b, ColorRGB color, int widthPx = 1);
    void addQuad(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3,
                 ColorRGB fillColor, ColorRGB borderColor, bool filled = true, int borderWidthPx = 1);
    void addLabel(const Vec3& pos, const std::wstring& text, ColorRGB color);

    void drawAxesAndGrid(double extent = 5.0);
    void endFrame(HDC targetDC);

private:
    enum class PrimType {
        Line,
        Quad,
        Label
    };

    struct Primitive {
        PrimType type = PrimType::Line;
        double depth = 0.0;
        POINT pts[4]{};
        ColorRGB fillColor{};
        ColorRGB borderColor{};
        bool filled = false;
        int sizePx = 1;
        std::wstring text;
    };

    int width_ = 0;
    int height_ = 0;
    const Camera3D* camera_ = nullptr;
    std::vector<Primitive> primitives_;

    HDC memDC_ = nullptr;
    HBITMAP memBitmap_ = nullptr;
    HBITMAP oldBitmap_ = nullptr;
    int bufferWidth_ = 0;
    int bufferHeight_ = 0;

    void ensureBuffer(HDC refDC, int width, int height);
    void releaseBuffer();
};
