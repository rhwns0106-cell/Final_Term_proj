#include "shapes.h"

#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kPixelCenter = 0.5;
}  // namespace

Ring make_rect(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

Ring make_circle(double cx, double cy, double r, int segments) {
    Ring ring;
    ring.reserve(segments);
    for (int k = 0; k < segments; ++k) {
        const double t = 2.0 * kPi * k / segments;
        ring.push_back({cx + r * std::cos(t), cy + r * std::sin(t)});
    }
    return ring;
}

double regular_polygon_area(double r, int segments) {
    return 0.5 * segments * r * r * std::sin(2.0 * kPi / segments);
}

Raster rasterize(const Region& region, int width, int height, Bgr fg, Bgr bg) {
    Raster img(width, height, bg);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            if (region.contains(x + kPixelCenter, y + kPixelCenter)) img.set(x, y, fg);
    return img;
}
