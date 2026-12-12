// Q2 : 몬테카를로 / 픽셀 세기 / 행 적분의 정확도, 시간, SNR, Performance 비교 (3강 Drill 2 정의)
//
// 두 가지 세계에서 비교한다.
//   vector : OSM 경계 다각형(미터). 정답 = 신발끈 공식. 경계가 연속이라 적분 간격 h 의 효과가 보인다.
//   raster : 지도 BMP 위 캠퍼스 픽셀. 정답 = 픽셀 세기. 행 적분은 "k 행마다 한 행만 세기"가 된다.
// 출력: q2_methods.csv, q2_strip_order.csv
#include <cmath>
#include <fstream>
#include <vector>

#include "../estimators.h"
#include "../shapes.h"
#include "../stats.h"
#include "exp_common.h"

namespace experiment {
namespace {

constexpr double kMinTimingSeconds = 0.05;  // 너무 빠른 계산은 이 시간을 넘을 때까지 반복해 평균 (3강 Drill 2 의 repeat)
constexpr int kMcRepeats = 20;              // 몬테카를로 RMS 오차를 구할 반복 수
constexpr long long kMcNs[] = {1'000, 10'000, 100'000, 1'000'000, 10'000'000};
constexpr double kStripSteps_m[] = {64, 32, 16, 8, 4, 2, 1, 0.5, 0.25, 0.125};
constexpr double kPixelSizes_m[] = {16, 8, 4, 2, 1, 0.5};
constexpr int kRowSteps[] = {1, 2, 4, 8, 16, 32};
constexpr double kOrderCircleRadius_m = 500.0;  // 적분 차수 확인용 원 (캠퍼스와 비슷한 크기)

struct Row {
    const char* world;
    const char* method;
    double param;
    const char* param_unit;
    double area, truth, rms_err, seconds;
};

void write_row(std::ofstream& csv, const Row& r) {
    const double rel = r.rms_err / r.truth;
    // 오차가 정확히 0 이면 SNR 이 무한대가 되므로 빈칸으로 둔다
    csv << r.world << ',' << r.method << ',' << r.param << ',' << r.param_unit << ',' << r.area << ',' << rel << ','
        << r.seconds << ',';
    if (r.rms_err > 0) csv << snr_db(r.truth, r.rms_err) << ',' << snr_db(r.truth, r.rms_err) / r.seconds;
    else csv << ',';
    csv << '\n';
}

// f() 를 kMinTimingSeconds 이상 반복해 한 번 평균 시간을 잰다. 마지막 결과를 out 에 남긴다.
template <class F>
double time_per_call(F f, double& out) {
    Stopwatch sw;
    int calls = 0;
    do {
        out = f();
        ++calls;
    } while (sw.seconds() < kMinTimingSeconds);
    return sw.seconds() / calls;
}

template <class R>
void monte_carlo_rows(std::ofstream& csv, const char* world, const R& region, double truth) {
    for (long long n : kMcNs) {
        std::vector<double> err(kMcRepeats);
        double area = 0;
        Stopwatch sw;
        for (int r = 0; r < kMcRepeats; ++r) {
            MersenneSource src(kBaseSeed + r);
            area = monte_carlo_area(region, src, n).area;
            err[r] = area - truth;
        }
        write_row(csv, {world, "monte_carlo", double(n), "points", area, truth, rms(err), sw.seconds() / kMcRepeats});
    }
}

// 다각형을 한 변 s 미터 픽셀로 그린 뒤 픽셀을 센다 (래스터화 시간 포함)
double rasterized_pixel_area(const PolygonRegion& poly, double s) {
    const Box b = poly.bounds();
    std::vector<Ring> px_rings;
    for (const Ring& ring : poly.rings()) {
        Ring scaled;
        for (const Point& pt : ring) scaled.push_back({(pt.x - b.x0) / s, (pt.y - b.y0) / s});
        px_rings.push_back(scaled);
    }
    const int w = int(std::ceil((b.x1 - b.x0) / s)) + 1;
    const int h = int(std::ceil((b.y1 - b.y0) / s)) + 1;
    const Raster img = rasterize(PolygonRegion(px_rings), w, h, kRegionColor, Bgr{255, 255, 255});
    return pixel_count_area(MaskRegion(img, kRegionColor, 0)) * s * s;
}

// 래스터 세계의 행 적분: k 행마다 한 행의 폭(픽셀 수)을 세어 k 를 곱한다.
// Left 는 구간 첫 행, Midpoint 는 구간 가운데 행.
double row_sampled_area(const MaskRegion& mask, int k, StripRule rule) {
    const int offset = (rule == StripRule::Midpoint) ? k / 2 : 0;
    double area = 0;
    for (int y0 = 0; y0 < mask.height(); y0 += k) {
        const int y = y0 + offset;
        if (y >= mask.height()) continue;
        int width = 0;
        for (int x = 0; x < mask.width(); ++x) width += mask.pixel(x, y);
        area += double(width) * k;
    }
    return area;
}

void vector_world(const Paths& p, std::ofstream& csv) {
    const PolygonRegion poly = load_campus_polygon_m(p);
    const double truth = poly.exact_area();
    std::printf("Q2 vector: shoelace %.1f m^2, perimeter %.1f m\n", truth, poly.perimeter());

    for (StripRule rule : {StripRule::Left, StripRule::Midpoint})
        for (double h : kStripSteps_m) {
            double area = 0;
            const double t = time_per_call([&] { return strip_integral_area(poly, h, rule); }, area);
            write_row(csv, {"vector", rule == StripRule::Left ? "strip_left" : "strip_mid", h, "m", area, truth,
                            std::abs(area - truth), t});
        }
    for (double s : kPixelSizes_m) {
        double area = 0;
        const double t = time_per_call([&] { return rasterized_pixel_area(poly, s); }, area);
        write_row(csv, {"vector", "pixel_count", s, "m_per_px", area, truth, std::abs(area - truth), t});
    }
    monte_carlo_rows(csv, "vector", poly, truth);
}

void raster_world(const Paths& p, std::ofstream& csv) {
    const MaskRegion mask = load_campus_mask(p);
    double truth = 0;
    const double t_count = time_per_call([&] {
        long long c = 0;  // 저장된 count() 대신 실제로 다시 센 시간을 잰다
        for (int y = 0; y < mask.height(); ++y)
            for (int x = 0; x < mask.width(); ++x) c += mask.pixel(x, y);
        return double(c);
    }, truth);
    write_row(csv, {"raster", "pixel_count", 1, "px", truth, truth, 0.0, t_count});

    for (StripRule rule : {StripRule::Left, StripRule::Midpoint})
        for (int k : kRowSteps) {
            double area = 0;
            const double t = time_per_call([&] { return row_sampled_area(mask, k, rule); }, area);
            write_row(csv, {"raster", rule == StripRule::Left ? "rows_left" : "rows_mid", double(k), "rows", area,
                            truth, std::abs(area - truth), t});
        }
    monte_carlo_rows(csv, "raster", mask, truth);
}

// 적분 간격 h 에 대한 오차 차수: log(오차) = 차수 * log(h) + c 를 LSM 으로
void strip_order(const Paths& p) {
    std::ofstream csv(p.out + "/q2_strip_order.csv");
    csv.precision(10);
    csv << "shape,rule,h,rel_err\n";
    std::ofstream fit(p.out + "/q2_strip_order_fit.csv");
    fit.precision(6);
    fit << "shape,rule,order,r_squared\n";

    const PolygonRegion circle({make_circle(0, 0, kOrderCircleRadius_m)});
    const PolygonRegion campus = load_campus_polygon_m(p);
    const struct { const char* name; const PolygonRegion* poly; double truth; } shapes[] = {
        {"circle_r500m", &circle, regular_polygon_area(kOrderCircleRadius_m)},
        {"campus", &campus, campus.exact_area()}};

    for (const auto& s : shapes)
        for (StripRule rule : {StripRule::Left, StripRule::Midpoint}) {
            std::vector<double> lh, le;
            for (double h : kStripSteps_m) {
                const double rel = std::abs(strip_integral_area(*s.poly, h, rule) - s.truth) / s.truth;
                const char* rname = rule == StripRule::Left ? "left" : "mid";
                csv << s.name << ',' << rname << ',' << h << ',' << rel << '\n';
                if (rel > 0) {
                    lh.push_back(std::log10(h));
                    le.push_back(std::log10(rel));
                }
            }
            const LineFit f = fit_line(lh, le);
            fit << s.name << ',' << (rule == StripRule::Left ? "left" : "mid") << ',' << f.slope << ',' << f.r_squared
                << '\n';
            std::printf("  order %-13s %-4s %.3f (R^2 %.3f)\n", s.name, rule == StripRule::Left ? "left" : "mid",
                        f.slope, f.r_squared);
        }
}

}  // namespace

void run_q2_methods(const Paths& p) {
    std::ofstream csv(p.out + "/q2_methods.csv");
    csv.precision(10);
    csv << "world,method,param,param_unit,area,rel_err,time_s,snr_db,performance_db_per_s\n";
    vector_world(p, csv);
    raster_world(p, csv);
    strip_order(p);
}

}  // namespace experiment
