// selftest : 넓이를 식으로 아는 도형으로 세 방법과 BMP 입출력을 검사한다 (Q0).
//
// 사용법: selftest <출력폴더>
//   통과하지 못한 검사 수를 종료 코드로 돌려준다(0 이면 전부 통과).
//   <출력폴더>/q0_<도형>.bmp 와 q0_shapes.csv 를 남긴다.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "../estimators.h"
#include "../map_scale.h"
#include "../shapes.h"

namespace {
constexpr int kImageSize = 512;                // 시험 영상 한 변 (픽셀)
constexpr int kOddWidth = 301;                 // 행 패딩이 생기는 폭 (301*3 = 903, 4의 배수 아님)
constexpr long long kMcSamples = 1'000'000;    // 몬테카를로 점 수
constexpr unsigned kSeed = 2021104199u;        // 고정 시드 (학번)
constexpr double kStripStep = 0.5;             // 행 적분 간격 (픽셀)

// 허용 기준. 근거는 README "성공 기준" 표.
constexpr double kShoelaceTol = 1e-9;          // 신발끈: 부동소수 반올림 수준
constexpr double kStripTol = 1e-4;             // 중점 합 h=0.5: 상대오차
constexpr double kPixelTol = 0.01;             // 픽셀 세기: 상대오차 1%
constexpr double kMcSigmaTol = 4.0;            // 몬테카를로: 픽셀 세기와 차이가 표준오차 4배 이내

const Bgr kInk{40, 40, 200};      // 영역 색 (B,G,R 순서 → 빨강 계열)
const Bgr kPaper{255, 255, 255};  // 바탕 흰색

int g_failures = 0;

void check(bool ok, const std::string& what, double value, double limit) {
    std::printf("[%s] %-38s value=%.3e limit=%.1e\n", ok ? "PASS" : "FAIL", what.c_str(), value, limit);
    if (!ok) ++g_failures;
}

double rel_err(double est, double truth) { return std::abs(est - truth) / truth; }

struct TestShape {
    std::string name;
    PolygonRegion region;
    double true_area;
};

void run_shape(const TestShape& s, const std::string& out_dir, std::ofstream& csv) {
    std::printf("--- %s (true area %.2f px^2)\n", s.name.c_str(), s.true_area);

    // 1) 벡터: 신발끈과 행 적분
    const double shoelace = s.region.exact_area();
    check(rel_err(shoelace, s.true_area) < kShoelaceTol, s.name + " shoelace", rel_err(shoelace, s.true_area), kShoelaceTol);
    const double strip = strip_integral_area(s.region, kStripStep, StripRule::Midpoint);
    check(rel_err(strip, s.true_area) < kStripTol, s.name + " strip midpoint h=0.5", rel_err(strip, s.true_area), kStripTol);

    // 2) 래스터: BMP 로 저장했다 다시 읽어 픽셀 세기
    const std::string bmp_path = out_dir + "/q0_" + s.name + ".bmp";
    rasterize(s.region, kImageSize, kImageSize, kInk, kPaper).save(bmp_path);
    const Raster img = Raster::load(bmp_path);
    const MaskRegion mask(img, kInk, 0);
    const double pixels = pixel_count_area(mask);
    check(rel_err(pixels, s.true_area) < kPixelTol, s.name + " pixel count", rel_err(pixels, s.true_area), kPixelTol);

    // 3) 몬테카를로: 래스터 위 정답(픽셀 세기)과 표준오차 단위로 비교
    MersenneSource src(kSeed);
    const AreaEstimate mc = monte_carlo_area(mask, src, kMcSamples);
    const double z = std::abs(mc.area - pixels) / mc.std_error;
    check(z < kMcSigmaTol, s.name + " monte carlo |z|", z, kMcSigmaTol);

    // 픽셀 오차가 둘레에 비례하는지 보려고 (픽셀 넓이 - 참값) / 둘레 도 남긴다
    csv << s.name << ',' << s.true_area << ',' << s.region.perimeter() << ',' << shoelace << ',' << strip << ','
        << pixels << ',' << mc.area << ',' << mc.std_error << ',' << (pixels - s.true_area) / s.region.perimeter() << '\n';
}

void check_scale() {
    // 3-4-5 직각삼각형: 두 점 거리 500 px 가 1000 m 이면 2 m/px, 100 px² 는 400 m²
    const double s = meters_per_pixel(0, 0, 300, 400, 1000);
    check(std::abs(s - 2.0) < 1e-12, "scale from two points (m/px)", std::abs(s - 2.0), 1e-12);
    check(std::abs(px_area_to_m2(100, s) - 400) < 1e-9, "px^2 -> m^2", std::abs(px_area_to_m2(100, s) - 400), 1e-9);
    // 길이 1% 오차 → 넓이 약 2.01% 오차
    const double rel = px_area_to_m2(1, 1.01) / px_area_to_m2(1, 1.0) - 1;
    check(std::abs(rel - 0.0201) < 1e-12, "1% length error -> 2.01% area", rel, 0.0201);
}

void check_split_run() {
    // 점을 나눠 뿌려도(멈춤 규칙, 프레임 저장) 한 번에 뿌린 것과 결과가 같아야 한다
    const PolygonRegion disk({make_circle(0, 0, 1)});
    MersenneSource a(kSeed), b(kSeed);
    MonteCarloRun whole(disk, a), split(disk, b);
    whole.add(200'000);
    split.add(1);
    split.add(99'999);
    split.add(100'000);
    const long long diff = whole.estimate().hits - split.estimate().hits;
    check(diff == 0, "MonteCarloRun split == whole", double(diff), 0.5);
}

void check_q4_sources() {
    // 밑 2 에서 6 = 110₂ → 0.011₂ = 0.375, 밑 3 에서 5 = 12₃ → 0.21₃ = 7/9
    check(radical_inverse(6, 2) == 0.375, "radical inverse base 2 of 6", radical_inverse(6, 2), 0.375);
    check(std::abs(radical_inverse(5, 3) - 7.0 / 9.0) < 1e-15, "radical inverse base 3 of 5", radical_inverse(5, 3), 7.0 / 9.0);
    // 층화 추출: m*m 점이면 칸마다 정확히 하나
    constexpr int m = 16;
    StratifiedSource strat(m, kSeed);
    std::vector<int> per_cell(m * m, 0);
    double u, v;
    for (int i = 0; i < m * m; ++i) {
        strat.next(u, v);
        ++per_cell[int(v * m) * m + int(u * m)];
    }
    int bad = 0;
    for (int c : per_cell) bad += (c != 1);
    check(bad == 0, "stratified: one point per cell", bad, 0.5);
}

void check_bmp_padding(const std::string& out_dir) {
    // 폭이 4의 배수가 아니어도 저장→읽기→저장 결과 픽셀이 그대로인지
    Raster img(kOddWidth, 7, kPaper);
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x)
            img.set(x, y, Bgr{std::uint8_t(x), std::uint8_t(y * 30), std::uint8_t(x + y)});
    const std::string path = out_dir + "/q0_padding_check.bmp";
    img.save(path);
    const Raster back = Raster::load(path);
    int diff = (back.width() == img.width() && back.height() == img.height()) ? 0 : 1;
    for (int y = 0; diff == 0 && y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x)
            if (color_distance(back.at(x, y), img.at(x, y)) != 0) ++diff;
    check(diff == 0, "BMP round trip, width 301 (padding)", diff, 0.5);
}
}  // namespace

int main(int argc, char** argv) {
    const std::string out_dir = (argc > 1) ? argv[1] : ".";
    const double c = kImageSize / 2.0;
    const double big_r = 200.0, small_r = 100.0;

    const TestShape shapes[] = {
        {"rect", PolygonRegion({make_rect(100.3, 150.7, 399.9, 350.2)}), 299.6 * 199.5},
        {"circle", PolygonRegion({make_circle(c, c, big_r)}), regular_polygon_area(big_r)},
        {"annulus", PolygonRegion({make_circle(c, c, big_r), make_circle(c, c, small_r)}),
         regular_polygon_area(big_r) - regular_polygon_area(small_r)},
    };

    std::ofstream csv(out_dir + "/q0_shapes.csv");
    csv.precision(12);
    csv << "shape,true_area,perimeter,shoelace,strip_mid_h0.5,pixel_count,mc_area,mc_std_error,pixel_err_per_perimeter\n";
    for (const TestShape& s : shapes) run_shape(s, out_dir, csv);
    check_bmp_padding(out_dir);
    check_scale();
    check_split_run();
    check_q4_sources();

    std::printf("%s: %d failure(s)\n", g_failures == 0 ? "ALL PASS" : "SOME FAILED", g_failures);
    return g_failures;
}
