#pragma once

#include "Canvas3D.h"
#include "Math3D.h"
#include "MathParser.h"
#include <string>
#include <vector>

class SurfacePlot {
public:
    struct GridPoint {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        bool valid = false;
    };

    bool rebuild(const std::string& formula,
                 double xMin, double xMax,
                 double yMin, double yMax,
                 int steps,
                 std::string& outError);

    void draw(Canvas3D& canvas) const;

    bool isVisible() const { return visible_; }
    void setVisible(bool v) { visible_ = v; }

    bool isFillEnabled() const { return fillEnabled_; }
    void setFillEnabled(bool f) { fillEnabled_ = f; }

    const std::string& getFormula() const { return formula_; }
    double getMaxExtent() const;

private:
    std::string formula_ = "sin(sqrt(x^2 + y^2))";
    double xMin_ = -5.0;
    double xMax_ = 5.0;
    double yMin_ = -5.0;
    double yMax_ = 5.0;
    int steps_ = 32;

    double zMin_ = -1.0;
    double zMax_ = 1.0;

    bool visible_ = true;
    bool fillEnabled_ = true;

    std::vector<GridPoint> grid_;
    MathParser parser_;

    ColorRGB heightToColor(double z) const;
};
