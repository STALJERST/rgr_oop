#pragma once

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3 operator+(const Vec3& other) const { return {x + other.x, y + other.y, z + other.z}; }
    Vec3 operator-(const Vec3& other) const { return {x - other.x, y - other.y, z - other.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }

    double dot(const Vec3& other) const {
        return x * other.x + y * other.y + z * other.z;
    }

    Vec3 cross(const Vec3& other) const {
        return {
            y * other.z - z * other.y,
            z * other.x - x * other.z,
            x * other.y - y * other.x
        };
    }

    double length() const {
        return std::sqrt(x * x + y * y + z * z);
    }

    Vec3 normalized() const {
        double len = length();
        if (len < 1e-12) return {0.0, 0.0, 0.0};
        return {x / len, y / len, z / len};
    }
};

struct ColorRGB {
    uint8_t r = 70;
    uint8_t g = 150;
    uint8_t b = 230;

    COLORREF toColorRef() const {
        return RGB(r, g, b);
    }

    ColorRGB scaled(double factor) const {
        auto clampByte = [](double v) -> uint8_t {
            return static_cast<uint8_t>(std::clamp(v, 0.0, 255.0));
        };
        return {clampByte(r * factor), clampByte(g * factor), clampByte(b * factor)};
    }

    static ColorRGB fromColorRef(COLORREF c) {
        return {GetRValue(c), GetGValue(c), GetBValue(c)};
    }
};
