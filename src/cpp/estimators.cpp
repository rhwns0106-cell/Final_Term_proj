#include "estimators.h"

#include <cmath>

AreaEstimate MonteCarloRun::estimate() const {
    AreaEstimate e;
    e.samples = samples_;
    e.hits = hits_;
    if (samples_ == 0) return e;
    const double p = static_cast<double>(hits_) / samples_;
    e.area = box_.area() * p;
    e.std_error = box_.area() * std::sqrt(p * (1.0 - p) / samples_);
    return e;
}

AreaEstimate monte_carlo_area(const Region& region, PointSource& source, long long n) {
    MonteCarloRun run(region, source);
    run.add(n);
    return run.estimate();
}

AreaEstimate control_variate_area(const Region& region, const Region& control, double control_area,
                                  PointSource& source, long long n) {
    const Box box = region.bounds();
    long long sum_d = 0, sum_d2 = 0, hits = 0;  // d = f - g 는 -1, 0, 1 중 하나
    double u, v;
    for (long long i = 0; i < n; ++i) {
        source.next(u, v);
        const double x = box.x0 + u * (box.x1 - box.x0);
        const double y = box.y0 + v * (box.y1 - box.y0);
        const int f = region.contains(x, y), g = control.contains(x, y);
        hits += f;
        sum_d += f - g;
        sum_d2 += (f - g) * (f - g);
    }
    const double mean_d = double(sum_d) / n;
    const double var_d = double(sum_d2) / n - mean_d * mean_d;
    AreaEstimate e;
    e.area = control_area + box.area() * mean_d;
    e.std_error = box.area() * std::sqrt(var_d / n);
    e.samples = n;
    e.hits = hits;
    return e;
}

double pixel_count_area(const MaskRegion& mask) { return static_cast<double>(mask.count()); }

double strip_integral_area(const PolygonRegion& poly, double h, StripRule rule) {
    const Box box = poly.bounds();
    const double offset = (rule == StripRule::Midpoint) ? 0.5 * h : 0.0;
    double area = 0.0;
    // 구간 수를 정수로 정해 y 를 매번 곱으로 계산한다. y += h 로 누적하면 3강에서 본 반올림 오차가 쌓인다.
    const long long strips = static_cast<long long>(std::ceil((box.y1 - box.y0) / h));
    for (long long k = 0; k < strips; ++k) area += poly.width_at(box.y0 + k * h + offset) * h;
    return area;
}
