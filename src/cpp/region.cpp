#include "region.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>

int color_distance(Bgr a, Bgr b) {
    return std::max({std::abs(a.b - b.b), std::abs(a.g - b.g), std::abs(a.r - b.r)});
}

MaskRegion::MaskRegion(const Raster& img, Bgr target, int tolerance)
    : width_(img.width()), height_(img.height()),
      inside_(static_cast<size_t>(img.width()) * img.height(), 0) {
    for (int y = 0; y < height_; ++y)
        for (int x = 0; x < width_; ++x)
            if (color_distance(img.at(x, y), target) <= tolerance) {
                inside_[y * width_ + x] = 1;
                ++count_;
            }
}

bool MaskRegion::contains(double x, double y) const {
    const int px = static_cast<int>(std::floor(x));
    const int py = static_cast<int>(std::floor(y));
    if (px < 0 || py < 0 || px >= width_ || py >= height_) return false;
    return pixel(px, py);
}

// ---------------------------------------------------------------------------

namespace {
double signed_ring_area(const Ring& r) {  // 신발끈 공식, 반시계 방향이면 양수
    double twice = 0.0;
    for (size_t i = 0, n = r.size(); i < n; ++i) {
        const Point& a = r[i];
        const Point& b = r[(i + 1) % n];
        twice += a.x * b.y - b.x * a.y;
    }
    return 0.5 * twice;
}

// 반직선 교차 판정(짝홀). 한 고리만 본다.
bool ring_contains(const Ring& r, double x, double y) {
    bool inside = false;
    for (size_t i = 0, n = r.size(), j = n - 1; i < n; j = i++) {
        const Point& a = r[i];
        const Point& b = r[j];
        if ((a.y > y) != (b.y > y) && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
            inside = !inside;
    }
    return inside;
}
}  // namespace

PolygonRegion::PolygonRegion(std::vector<Ring> rings) : rings_(std::move(rings)) {
    const double inf = std::numeric_limits<double>::infinity();
    box_ = {inf, inf, -inf, -inf};
    for (const Ring& r : rings_)
        for (const Point& p : r) {
            box_.x0 = std::min(box_.x0, p.x);
            box_.y0 = std::min(box_.y0, p.y);
            box_.x1 = std::max(box_.x1, p.x);
            box_.y1 = std::max(box_.y1, p.y);
        }
}

bool PolygonRegion::contains(double x, double y) const {
    bool inside = false;
    for (const Ring& r : rings_)
        if (ring_contains(r, x, y)) inside = !inside;
    return inside;
}

double PolygonRegion::exact_area() const {
    // 다른 고리 몇 개 안에 들어 있는지(깊이)가 짝수면 바깥 경계(+), 홀수면 구멍(-).
    // 고리끼리 교차하지 않는다고 가정한다 (OSM multipolygon 규칙).
    double area = 0.0;
    for (size_t i = 0; i < rings_.size(); ++i) {
        int depth = 0;
        for (size_t k = 0; k < rings_.size(); ++k)
            if (k != i && ring_contains(rings_[k], rings_[i][0].x, rings_[i][0].y)) ++depth;
        const double a = std::abs(signed_ring_area(rings_[i]));
        area += (depth % 2 == 0) ? a : -a;
    }
    return area;
}

double PolygonRegion::width_at(double y) const {
    std::vector<double> xs;
    for (const Ring& r : rings_)
        for (size_t i = 0, n = r.size(), j = n - 1; i < n; j = i++) {
            const Point& a = r[i];
            const Point& b = r[j];
            if ((a.y > y) != (b.y > y))  // 반열린 규칙: 꼭짓점을 두 번 세지 않는다
                xs.push_back((b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x);
        }
    std::sort(xs.begin(), xs.end());
    double w = 0.0;
    for (size_t i = 0; i + 1 < xs.size(); i += 2) w += xs[i + 1] - xs[i];  // 들어감-나옴 쌍
    return w;
}

double PolygonRegion::perimeter() const {
    double len = 0.0;
    for (const Ring& r : rings_)
        for (size_t i = 0, n = r.size(); i < n; ++i)
            len += std::hypot(r[(i + 1) % n].x - r[i].x, r[(i + 1) % n].y - r[i].y);
    return len;
}

PolygonRegion load_polygon(const std::string& path) {
    std::ifstream in(path);
    int ring_count = 0;
    std::vector<Ring> rings;
    if (!(in >> ring_count)) return PolygonRegion({});
    for (int r = 0; r < ring_count; ++r) {
        int n = 0;
        if (!(in >> n) || n < 3) return PolygonRegion({});
        Ring ring(n);
        for (Point& p : ring)
            if (!(in >> p.x >> p.y)) return PolygonRegion({});
        rings.push_back(std::move(ring));
    }
    return PolygonRegion(std::move(rings));
}

Box tight_bounds(const MaskRegion& mask) {
    int x0 = mask.width(), y0 = mask.height(), x1 = -1, y1 = -1;
    for (int y = 0; y < mask.height(); ++y)
        for (int x = 0; x < mask.width(); ++x)
            if (mask.pixel(x, y)) {
                x0 = std::min(x0, x);
                y0 = std::min(y0, y);
                x1 = std::max(x1, x);
                y1 = std::max(y1, y);
            }
    return {double(x0), double(y0), double(x1 + 1), double(y1 + 1)};  // 픽셀 (x1,y1) 의 오른쪽 위 모서리까지
}

CoarseMask::CoarseMask(const MaskRegion& fine, int factor)
    : factor_(factor), width_(fine.width()), height_(fine.height()),
      cols_((fine.width() + factor - 1) / factor), rows_((fine.height() + factor - 1) / factor),
      cell_inside_(static_cast<size_t>(cols_) * rows_, 0) {
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c) {
            const int cx = std::min(c * factor + factor / 2, width_ - 1);
            const int cy = std::min(r * factor + factor / 2, height_ - 1);
            if (!fine.pixel(cx, cy)) continue;
            cell_inside_[r * cols_ + c] = 1;
            // 영상 가장자리 칸은 잘려 있으므로 실제 칸 넓이를 더한다
            area_ += double(std::min(factor, width_ - c * factor)) * std::min(factor, height_ - r * factor);
        }
}

bool CoarseMask::contains(double x, double y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return false;
    return cell_inside_[int(y) / factor_ * cols_ + int(x) / factor_] != 0;
}
