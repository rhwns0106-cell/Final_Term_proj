// Q5 : 픽셀 넓이를 실제 면적(m²)으로. 오차가 어디서 생기는지 하나씩 나눠 잰다.
//   (a) 래스터화: 같은 경계를 픽셀로 바꾸는 규칙(픽셀 중심 판정 / 경계 픽셀까지 칠하기)과 해상도(z16, z17)
//   (b) 색 임계값: 반투명하게 칠한 영역을 색 허용오차로 고를 때 허용오차에 따른 면적
//   (c) 색만으로 고르기: 칠하지 않은 원본 지도에서 OSM 의 대학 바탕색만으로 고를 때
// 축척(m/px)은 data/campus_scale_z{z}.txt (Web Mercator 지상 해상도). 투영, 타원체 보정은 src/py/q5_geodesy.py.
// 출력: q5_rasterization.csv, q5_threshold.csv
#include <cmath>
#include <fstream>
#include <string>

#include "../estimators.h"
#include "../map_scale.h"
#include "../shapes.h"
#include "exp_common.h"

namespace experiment {
namespace {

constexpr int kZooms[] = {16, 17};
constexpr int kTolStep = 4;                    // 허용오차를 4 단위로 훑는다
const Bgr kBlendTarget{242, 128, 255};         // 자홍(255,0,255)과 OSM 대학 바탕색(255,255,229)을 반씩 섞은 색 (B,G,R)
const Bgr kOsmUniversityFill{229, 255, 255};   // OSM 표준 스타일 amenity=university 바탕색 #ffffe5 (B,G,R)
const Bgr kWhite{255, 255, 255};

double read_scale(const Paths& p, int z) {
    std::ifstream in(p.data + "/campus_scale_z" + std::to_string(z) + ".txt");
    double s = 0;
    if (!(in >> s) || s <= 0) {
        std::fprintf(stderr, "cannot read campus_scale_z%d.txt\n", z);
        std::exit(1);
    }
    return s;
}

Raster load_or_exit(const std::string& path) {
    Raster r = Raster::load(path);
    if (r.width() == 0) {
        std::fprintf(stderr, "cannot read %s\n", path.c_str());
        std::exit(1);
    }
    return r;
}

void rasterization(const Paths& p) {
    std::ofstream csv(p.out + "/q5_rasterization.csv");
    csv.precision(10);
    csv << "zoom,m_per_px,perimeter_px,shoelace_px_m2,center_rule_m2,painted_m2,center_minus_shoelace_px,"
           "painted_minus_shoelace_px,painted_extra_per_perimeter_px\n";
    for (int z : kZooms) {
        const double s = read_scale(p, z);
        const std::string zs = std::to_string(z);
        const PolygonRegion poly = load_polygon(p.data + "/campus_polygon_px_z" + zs + ".txt");
        const Raster painted = load_or_exit(p.data + "/campus_region_z" + zs + ".bmp");
        const MaskRegion painted_mask(painted, kRegionColor, 0);
        const Raster center = rasterize(poly, painted.width(), painted.height(), kRegionColor, kWhite);
        const MaskRegion center_mask(center, kRegionColor, 0);

        const double exact_px = poly.exact_area();
        const double center_px = pixel_count_area(center_mask);
        const double painted_px = pixel_count_area(painted_mask);
        csv << z << ',' << s << ',' << poly.perimeter() << ',' << px_area_to_m2(exact_px, s) << ','
            << px_area_to_m2(center_px, s) << ',' << px_area_to_m2(painted_px, s) << ',' << center_px - exact_px
            << ',' << painted_px - exact_px << ',' << (painted_px - exact_px) / poly.perimeter() << '\n';
        std::printf("  z%d: shoelace %.0f m2, center rule %+.3f%%, painted %+.3f%%  (painted extra %.3f px per px of boundary)\n",
                    z, px_area_to_m2(exact_px, s), 100 * (center_px - exact_px) / exact_px,
                    100 * (painted_px - exact_px) / exact_px, (painted_px - exact_px) / poly.perimeter());
    }
}

void threshold_sweep(const Paths& p) {
    const double s = read_scale(p, 16);
    const Raster blend = load_or_exit(p.data + "/campus_region_blend_z16.bmp");
    const Raster plain = load_or_exit(p.data + "/campus_z16.bmp");
    const double reference_px = pixel_count_area(load_campus_mask(p));  // 진하게 칠한 같은 영역
    std::ofstream csv(p.out + "/q5_threshold.csv");
    csv.precision(10);
    csv << "tolerance,blend_area_m2,blend_rel_to_solid,color_only_area_m2,color_only_rel_to_solid\n";
    for (int tol = 0; tol <= 255; tol += kTolStep) {
        const double b = pixel_count_area(MaskRegion(blend, kBlendTarget, tol));
        const double c = pixel_count_area(MaskRegion(plain, kOsmUniversityFill, tol));
        csv << tol << ',' << px_area_to_m2(b, s) << ',' << b / reference_px - 1 << ',' << px_area_to_m2(c, s) << ','
            << c / reference_px - 1 << '\n';
    }
    std::printf("  threshold sweep written (tolerance 0..255 step %d)\n", kTolStep);
}

}  // namespace

void run_q5_real_area(const Paths& p) {
    std::printf("Q5 (a) rasterization\n");
    rasterization(p);
    std::printf("Q5 (b,c) colour threshold\n");
    threshold_sweep(p);
}

}  // namespace experiment
