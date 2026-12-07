#include "SurfacePlot.h"

#include <algorithm>
#include <cmath>
#include <limits>

bool SurfacePlot::rebuild(const std::string& formula,
                          double xMin, double xMax,
                          double yMin, double yMax,
                          int steps,
                          std::string& outError) {
    if (xMin >= xMax) {
        outError = "X від має бути меншим за X до";
        return false;
    }
    if (yMin >= yMax) {
        outError = "Y від має бути меншим за Y до";
        return false;
    }
    if (steps < 4) steps = 4;
    if (steps > 80) steps = 80;

    if (!parser_.compile(formula, outError)) {
        return false;
    }

    formula_ = formula;
    xMin_ = xMin;
    xMax_ = xMax;
    yMin_ = yMin;
    yMax_ = yMax;
    steps_ = steps;

    const int n = steps_ + 1;
    grid_.assign(static_cast<size_t>(n) * n, GridPoint{});

    double minZ = std::numeric_limits<double>::infinity();
    double maxZ = -std::numeric_limits<double>::infinity();

    for (int iy = 0; iy < n; ++iy) {
        double ty = static_cast<double>(iy) / steps_;
        double y = yMin_ + ty * (yMax_ - yMin_);
        for (int ix = 0; ix < n; ++ix) {
            double tx = static_cast<double>(ix) / steps_;
            double x = xMin_ + tx * (xMax_ - xMin_);
            double z = parser_.evaluate(x, y);

            GridPoint& pt = grid_[static_cast<size_t>(iy) * n + ix];
            pt.x = x;
            pt.y = y;
            pt.z = z;
            pt.valid = std::isfinite(z) && std::abs(z) < 1e4;

            if (pt.valid) {
                if (z < minZ) minZ = z;
                if (z > maxZ) maxZ = z;
            }
        }
    }

    if (!std::isfinite(minZ) || !std::isfinite(maxZ)) {
        zMin_ = -1.0;
        zMax_ = 1.0;
    } else if (std::abs(maxZ - minZ) < 1e-9) {
        zMin_ = minZ - 1.0;
        zMax_ = maxZ + 1.0;
    } else {
        zMin_ = minZ;
        zMax_ = maxZ;
    }

    return true;
}

double SurfacePlot::getMaxExtent() const {
    double m = std::max({std::abs(xMin_), std::abs(xMax_), std::abs(yMin_), std::abs(yMax_)});
    return std::max(5.0, m);
}

ColorRGB SurfacePlot::heightToColor(double z) const {
    double t = (z - zMin_) / (zMax_ - zMin_);
    t = std::clamp(t, 0.0, 1.0);

    double r = 0.0, g = 0.0, b = 0.0;
    if (t < 0.25) {
        double k = t / 0.25;
        r = 45.0;
        g = 80.0 + 150.0 * k;
        b = 230.0;
    } else if (t < 0.5) {
        double k = (t - 0.25) / 0.25;
        r = 45.0;
        g = 230.0;
        b = 230.0 - 165.0 * k;
    } else if (t < 0.75) {
        double k = (t - 0.5) / 0.25;
        r = 45.0 + 200.0 * k;
        g = 230.0;
        b = 65.0;
    } else {
        double k = (t - 0.75) / 0.25;
        r = 245.0;
        g = 230.0 - 165.0 * k;
        b = 65.0;
    }

    return {
        static_cast<uint8_t>(std::clamp(r, 0.0, 255.0)),
        static_cast<uint8_t>(std::clamp(g, 0.0, 255.0)),
        static_cast<uint8_t>(std::clamp(b, 0.0, 255.0))
    };
}

void SurfacePlot::draw(Canvas3D& canvas) const {
    if (!visible_ || grid_.empty()) return;

    const int n = steps_ + 1;

    if (fillEnabled_) {
        for (int iy = 0; iy < steps_; ++iy) {
            for (int ix = 0; ix < steps_; ++ix) {
                const GridPoint& p00 = grid_[static_cast<size_t>(iy) * n + ix];
                const GridPoint& p10 = grid_[static_cast<size_t>(iy) * n + (ix + 1)];
                const GridPoint& p11 = grid_[static_cast<size_t>(iy + 1) * n + (ix + 1)];
                const GridPoint& p01 = grid_[static_cast<size_t>(iy + 1) * n + ix];

                if (!(p00.valid && p10.valid && p11.valid && p01.valid)) continue;

                double avgZ = (p00.z + p10.z + p11.z + p01.z) * 0.25;
                ColorRGB fill = heightToColor(avgZ);
                ColorRGB border = fill.scaled(0.42);

                canvas.addQuad({p00.x, p00.y, p00.z},
                               {p10.x, p10.y, p10.z},
                               {p11.x, p11.y, p11.z},
                               {p01.x, p01.y, p01.z},
                               fill, border, true, 1);
            }
        }
    } else {
        for (int iy = 0; iy < n; ++iy) {
            for (int ix = 0; ix < steps_; ++ix) {
                const GridPoint& a = grid_[static_cast<size_t>(iy) * n + ix];
                const GridPoint& b = grid_[static_cast<size_t>(iy) * n + (ix + 1)];
                if (a.valid && b.valid) {
                    ColorRGB c = heightToColor((a.z + b.z) * 0.5);
                    canvas.addLine({a.x, a.y, a.z}, {b.x, b.y, b.z}, c, 1);
                }
            }
        }
        for (int ix = 0; ix < n; ++ix) {
            for (int iy = 0; iy < steps_; ++iy) {
                const GridPoint& a = grid_[static_cast<size_t>(iy) * n + ix];
                const GridPoint& b = grid_[static_cast<size_t>(iy + 1) * n + ix];
                if (a.valid && b.valid) {
                    ColorRGB c = heightToColor((a.z + b.z) * 0.5);
                    canvas.addLine({a.x, a.y, a.z}, {b.x, b.y, b.z}, c, 1);
                }
            }
        }
    }
}
