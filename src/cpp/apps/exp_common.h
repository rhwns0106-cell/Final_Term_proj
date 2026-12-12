// exp_common.h : 실험 앱(experiments)의 질문별 파일이 같이 쓰는 입력, 상수, 시간 측정
#pragma once
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "../region.h"

namespace experiment {

constexpr unsigned kBaseSeed = 2021104199u;  // 모든 실험의 기준 시드 (학번). 반복 r 은 kBaseSeed + r
const Bgr kRegionColor{255, 0, 255};         // 영역 BMP 의 캠퍼스 색 (B,G,R), make_campus_inputs.py 와 같음

struct Paths {
    std::string data;  // data/ 폴더
    std::string out;   // 결과 CSV 를 쓸 폴더
};

// 지도 확대 16단계 BMP 위 캠퍼스 영역 (Q1, Q3 의 래스터 실험 대상)
inline MaskRegion load_campus_mask(const Paths& p) {
    const Raster img = Raster::load(p.data + "/campus_region_z16.bmp");
    if (img.width() == 0) {
        std::fprintf(stderr, "cannot read %s/campus_region_z16.bmp\n", p.data.c_str());
        std::exit(1);
    }
    return MaskRegion(img, kRegionColor, 0);
}

inline PolygonRegion load_campus_polygon_m(const Paths& p) {
    PolygonRegion poly = load_polygon(p.data + "/campus_polygon_m.txt");
    if (poly.rings().empty()) {
        std::fprintf(stderr, "cannot read %s/campus_polygon_m.txt\n", p.data.c_str());
        std::exit(1);
    }
    return poly;
}

// 3강 Ex6 처럼 steady_clock 으로 초 단위 경과 시간을 잰다
class Stopwatch {
public:
    Stopwatch() : start_(std::chrono::steady_clock::now()) {}
    double seconds() const {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - start_).count();
    }

private:
    std::chrono::steady_clock::time_point start_;
};

void run_q1_convergence(const Paths& p);
void run_q2_methods(const Paths& p);
void run_q3_pitfalls(const Paths& p);
void run_q4_variance(const Paths& p);
void run_q5_real_area(const Paths& p);

}  // namespace experiment
