#include "Canvas3D.h"

#include <algorithm>
#include <cmath>

Canvas3D::~Canvas3D() {
    releaseBuffer();
}

void Canvas3D::releaseBuffer() {
    if (memDC_) {
        if (oldBitmap_) {
            SelectObject(memDC_, oldBitmap_);
            oldBitmap_ = nullptr;
        }
        if (memBitmap_) {
            DeleteObject(memBitmap_);
            memBitmap_ = nullptr;
        }
        DeleteDC(memDC_);
        memDC_ = nullptr;
    }
    bufferWidth_ = 0;
    bufferHeight_ = 0;
}

void Canvas3D::ensureBuffer(HDC refDC, int width, int height) {
    if (width <= 0 || height <= 0) return;
    if (memDC_ && bufferWidth_ == width && bufferHeight_ == height) return;

    releaseBuffer();
    memDC_ = CreateCompatibleDC(refDC);
    memBitmap_ = CreateCompatibleBitmap(refDC, width, height);
    oldBitmap_ = static_cast<HBITMAP>(SelectObject(memDC_, memBitmap_));
    bufferWidth_ = width;
    bufferHeight_ = height;
}

void Canvas3D::beginFrame(int width, int height, const Camera3D& camera) {
    width_ = width;
    height_ = height;
    camera_ = &camera;
    primitives_.clear();
}

void Canvas3D::addLine(const Vec3& a, const Vec3& b, ColorRGB color, int widthPx) {
    if (!camera_) return;
    POINT p0{}, p1{};
    double d0 = 0.0, d1 = 0.0;
    if (!camera_->project(a, width_, height_, p0, d0)) return;
    if (!camera_->project(b, width_, height_, p1, d1)) return;

    Primitive prim;
    prim.type = PrimType::Line;
    prim.depth = (d0 + d1) * 0.5;
    prim.pts[0] = p0;
    prim.pts[1] = p1;
    prim.borderColor = color;
    prim.sizePx = widthPx;
    primitives_.push_back(std::move(prim));
}

void Canvas3D::addQuad(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3,
                       ColorRGB fillColor, ColorRGB borderColor, bool filled, int borderWidthPx) {
    if (!camera_) return;
    POINT s0{}, s1{}, s2{}, s3{};
    double d0 = 0.0, d1 = 0.0, d2 = 0.0, d3 = 0.0;
    if (!camera_->project(p0, width_, height_, s0, d0)) return;
    if (!camera_->project(p1, width_, height_, s1, d1)) return;
    if (!camera_->project(p2, width_, height_, s2, d2)) return;
    if (!camera_->project(p3, width_, height_, s3, d3)) return;

    Primitive prim;
    prim.type = PrimType::Quad;
    prim.depth = (d0 + d1 + d2 + d3) * 0.25;
    prim.pts[0] = s0;
    prim.pts[1] = s1;
    prim.pts[2] = s2;
    prim.pts[3] = s3;
    prim.fillColor = fillColor;
    prim.borderColor = borderColor;
    prim.filled = filled;
    prim.sizePx = borderWidthPx;
    primitives_.push_back(std::move(prim));
}

void Canvas3D::addLabel(const Vec3& pos, const std::wstring& text, ColorRGB color) {
    if (!camera_) return;
    POINT pt{};
    double d = 0.0;
    if (!camera_->project(pos, width_, height_, pt, d)) return;

    Primitive prim;
    prim.type = PrimType::Label;
    prim.depth = d;
    prim.pts[0] = pt;
    prim.borderColor = color;
    prim.text = text;
    primitives_.push_back(std::move(prim));
}

void Canvas3D::drawAxesAndGrid(double extent) {
    ColorRGB gridColor{52, 58, 70};
    int stepMax = static_cast<int>(std::round(extent));
    for (int i = -stepMax; i <= stepMax; ++i) {
        if (i == 0) continue;
        addLine({static_cast<double>(i), -extent, 0.0}, {static_cast<double>(i), extent, 0.0}, gridColor, 1);
        addLine({-extent, static_cast<double>(i), 0.0}, {extent, static_cast<double>(i), 0.0}, gridColor, 1);
    }

    // Coordinate axes: X (red), Y (green), Z (blue)
    addLine({-extent, 0.0, 0.0}, {extent, 0.0, 0.0}, {225, 80, 80}, 2);
    addLine({0.0, -extent, 0.0}, {0.0, extent, 0.0}, {80, 210, 110}, 2);
    addLine({0.0, 0.0, -extent * 0.6}, {0.0, 0.0, extent}, {90, 160, 250}, 2);

    addLabel({extent + 0.35, 0.0, 0.0}, L"X", {255, 110, 110});
    addLabel({0.0, extent + 0.35, 0.0}, L"Y", {110, 240, 130});
    addLabel({0.0, 0.0, extent + 0.35}, L"Z", {120, 185, 255});
}

void Canvas3D::endFrame(HDC targetDC) {
    if (width_ <= 0 || height_ <= 0) return;
    ensureBuffer(targetDC, width_, height_);

    RECT bgRect{0, 0, width_, height_};
    HBRUSH bgBrush = CreateSolidBrush(RGB(28, 32, 38));
    FillRect(memDC_, &bgRect, bgBrush);
    DeleteObject(bgBrush);

    // Painter's algorithm: farthest first
    std::stable_sort(primitives_.begin(), primitives_.end(),
                     [](const Primitive& a, const Primitive& b) {
                         return a.depth > b.depth;
                     });

    HGDIOBJ oldPen = SelectObject(memDC_, GetStockObject(DC_PEN));
    HGDIOBJ oldBrush = SelectObject(memDC_, GetStockObject(DC_BRUSH));
    SetBkMode(memDC_, TRANSPARENT);

    HFONT font = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(memDC_, font);

    for (const Primitive& prim : primitives_) {
        switch (prim.type) {
        case PrimType::Line: {
            if (prim.sizePx <= 1) {
                SetDCPenColor(memDC_, prim.borderColor.toColorRef());
                MoveToEx(memDC_, prim.pts[0].x, prim.pts[0].y, nullptr);
                LineTo(memDC_, prim.pts[1].x, prim.pts[1].y);
            } else {
                HPEN pen = CreatePen(PS_SOLID, prim.sizePx, prim.borderColor.toColorRef());
                HGDIOBJ prev = SelectObject(memDC_, pen);
                MoveToEx(memDC_, prim.pts[0].x, prim.pts[0].y, nullptr);
                LineTo(memDC_, prim.pts[1].x, prim.pts[1].y);
                SelectObject(memDC_, prev);
                DeleteObject(pen);
            }
            break;
        }
        case PrimType::Quad: {
            if (prim.filled) {
                SetDCBrushColor(memDC_, prim.fillColor.toColorRef());
                if (prim.sizePx <= 1) {
                    SetDCPenColor(memDC_, prim.borderColor.toColorRef());
                    Polygon(memDC_, prim.pts, 4);
                } else {
                    HPEN pen = CreatePen(PS_SOLID, prim.sizePx, prim.borderColor.toColorRef());
                    HGDIOBJ prev = SelectObject(memDC_, pen);
                    Polygon(memDC_, prim.pts, 4);
                    SelectObject(memDC_, prev);
                    DeleteObject(pen);
                }
            } else {
                HGDIOBJ prevBrush = SelectObject(memDC_, GetStockObject(NULL_BRUSH));
                if (prim.sizePx <= 1) {
                    SetDCPenColor(memDC_, prim.borderColor.toColorRef());
                    Polygon(memDC_, prim.pts, 4);
                } else {
                    HPEN pen = CreatePen(PS_SOLID, prim.sizePx, prim.borderColor.toColorRef());
                    HGDIOBJ prevPen = SelectObject(memDC_, pen);
                    Polygon(memDC_, prim.pts, 4);
                    SelectObject(memDC_, prevPen);
                    DeleteObject(pen);
                }
                SelectObject(memDC_, prevBrush);
            }
            break;
        }
        case PrimType::Label: {
            SetTextColor(memDC_, prim.borderColor.toColorRef());
            TextOutW(memDC_, prim.pts[0].x, prim.pts[0].y,
                     prim.text.c_str(), static_cast<int>(prim.text.size()));
            break;
        }
        }
    }

    SelectObject(memDC_, oldFont);
    DeleteObject(font);
    SelectObject(memDC_, oldPen);
    SelectObject(memDC_, oldBrush);

    BitBlt(targetDC, 0, 0, width_, height_, memDC_, 0, 0, SRCCOPY);
}
