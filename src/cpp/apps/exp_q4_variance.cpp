// Q4 : 분산 줄이기 (강의에 없는 확장)와 "목표 정확도에서 멈추기"의 함정
//
// 대상: Q1 과 같은 확대 16단계 캠퍼스 마스크. 정답 = 픽셀 세기.
// 기준(mt_full_box)에서 한 가지씩만 바꿔 효과를 따로 본다.
//   mt_tight_box    점을 뿌리는 상자를 캠퍼스에 꼭 맞게 (p 가 커져 상대분산 (1-p)/p 가 준다)
//   stratified      m x m 칸마다 점 하나 (층화 추출)
//   halton          Halton 준난수 + 무작위 평행이동
//   control_variate 8x8 로 거칠게 만든 마스크(넓이 앎)를 대조변량으로
// 출력: q4_variance.csv, q4_variance_fit.csv, q4_stopping.csv
#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <vector>

#include "../estimators.h"
#include "../stats.h"
#include "exp_common.h"

namespace experiment {
namespace {

constexpr double kLogNMin = 2.0, kLogNMax = 6.0, kLogNStep = 0.5;
constexpr int kRepeats = 200;            // 상대오차 RMS 의 상대 표준오차 약 5%
constexpr int kControlCoarseFactor = 8;  // 대조변량 마스크 한 칸 = 8x8 픽셀

// 반복 r, 점 개수 n 으로 한 번 추정하는 함수
using Trial = std::function<AreaEstimate(int r, long long n)>;

struct Method {
    const char* name;
    Trial run;
    bool square_n;  // 층화 추출은 n 을 m*m 으로 맞춘다
};

void compare_methods(const Paths& p, const MaskRegion& mask) {
    const double truth = pixel_count_area(mask);
    const Box tight = tight_bounds(mask);
    const BoxedRegion tight_region(mask, tight);
    const CoarseMask coarse(mask, kControlCoarseFactor);
    std::printf("Q4: tight box %.0fx%.0f (p %.3f -> %.3f), coarse control area %.0f (truth %.0f)\n",
                tight.x1 - tight.x0, tight.y1 - tight.y0, truth / mask.bounds().area(), truth / tight.area(),
                coarse.exact_area(), truth);

    const Method methods[] = {
        {"mt_full_box", [&](int r, long long n) { MersenneSource s(kBaseSeed + r); return monte_carlo_area(mask, s, n); }, false},
        {"mt_tight_box", [&](int r, long long n) { MersenneSource s(kBaseSeed + r); return monte_carlo_area(tight_region, s, n); }, false},
        {"stratified", [&](int r, long long n) {
             StratifiedSource s(int(std::llround(std::sqrt(double(n)))), kBaseSeed + r);
             return monte_carlo_area(mask, s, n); }, true},
        {"halton", [&](int r, long long n) { HaltonSource s(kBaseSeed + r); return monte_carlo_area(mask, s, n); }, false},
        {"control_variate", [&](int r, long long n) {
             MersenneSource s(kBaseSeed + r);
             return control_variate_area(mask, coarse, coarse.exact_area(), s, n); }, false},
    };

    std::ofstream csv(p.out + "/q4_variance.csv");
    csv.precision(10);
    csv << "method,n,repeats,rms_rel_err,ci95_coverage\n";
    std::ofstream fit_csv(p.out + "/q4_variance_fit.csv");
    fit_csv.precision(6);
    fit_csv << "method,slope,intercept,r_squared\n";

    for (const Method& m : methods) {
        std::vector<double> log_n, log_err;
        for (double e = kLogNMin; e <= kLogNMax + 1e-9; e += kLogNStep) {
            long long n = std::llround(std::pow(10.0, e));
            if (m.square_n) n = std::llround(std::sqrt(double(n))) * std::llround(std::sqrt(double(n)));
            std::vector<double> rel(kRepeats);
            int covered = 0;
            for (int r = 0; r < kRepeats; ++r) {
                const AreaEstimate est = m.run(r, n);
                rel[r] = (est.area - truth) / truth;
                // 구간은 모두 이항 공식(대조변량은 f-g 분산)으로 낸다. 층화, Halton 에는 맞지 않는 공식이다.
                if (est.ci_low() <= truth && truth <= est.ci_high()) ++covered;
            }
            csv << m.name << ',' << n << ',' << kRepeats << ',' << rms(rel) << ',' << double(covered) / kRepeats << '\n';
            log_n.push_back(std::log10(double(n)));
            log_err.push_back(std::log10(rms(rel)));
        }
        const LineFit f = fit_line(log_n, log_err);
        fit_csv << m.name << ',' << f.slope << ',' << f.intercept << ',' << f.r_squared << '\n';
        std::printf("  %-16s slope %.3f  R^2 %.4f\n", m.name, f.slope, f.r_squared);
    }
}

// ------------------------------------------------------------------
// 멈춤 규칙: "95% 구간 반폭 / 추정값 <= target 이면 멈춘다"를 쓰면 적중률이 95% 를 유지하나?

struct StopRule {
    const char* name;
    long long min_points;   // 이 수 전에는 멈추지 않는다
    long long check_every;  // 이만큼마다 멈출지 검사. 0 이면 검사 없이 min_points 에서 끝 (고정 N)
};

constexpr int kStopRepeats = 4000;  // 적중률 표준오차 약 0.34%p
constexpr long long kStopMaxPoints = 1'000'000;

// 규칙 하나를 kStopRepeats 번 돌려 적중률, 평균 점 수 등을 CSV 한 줄로 쓴다.
void run_stop_rule(const StopRule& rule, double target, long long oracle_n, const MaskRegion& mask, std::ofstream& csv) {
    const double truth = pixel_count_area(mask);
    int covered = 0, early = 0;
    double sum_n = 0;
    long long min_used = kStopMaxPoints;
    std::vector<double> rel(kStopRepeats);
    for (int r = 0; r < kStopRepeats; ++r) {
        MersenneSource src(kBaseSeed + r);
        MonteCarloRun run(mask, src);
        run.add(rule.min_points);
        while (rule.check_every > 0) {
            const AreaEstimate e = run.estimate();
            const double half = e.area > 0 ? kZ95 * e.std_error / e.area : 1.0;
            if (half <= target || e.samples >= kStopMaxPoints) break;
            run.add(rule.check_every);
        }
        const AreaEstimate e = run.estimate();
        if (e.ci_low() <= truth && truth <= e.ci_high()) ++covered;
        if (e.samples < oracle_n / 2) ++early;  // 이론 점 수의 절반도 안 돼서 멈춘 경우
        sum_n += double(e.samples);
        min_used = std::min(min_used, e.samples);
        rel[r] = (e.area - truth) / truth;
    }
    csv << rule.name << ',' << target << ',' << kStopRepeats << ',' << sum_n / kStopRepeats << ',' << min_used << ','
        << double(covered) / kStopRepeats << ',' << rms(rel) << ',' << double(early) / kStopRepeats << '\n';
    std::printf("  stop r=%.2f %-26s mean N %.0f  min N %lld  coverage %.3f  early %.3f\n", target, rule.name,
                sum_n / kStopRepeats, min_used, double(covered) / kStopRepeats, double(early) / kStopRepeats);
}

void stopping_rule(const Paths& p, const MaskRegion& mask) {
    constexpr double kTargetRels[] = {0.20, 0.05};  // 목표가 느슨할수록 적은 점에서 검사가 시작된다
    const double frac = pixel_count_area(mask) / mask.bounds().area();
    std::ofstream csv(p.out + "/q4_stopping.csv");
    csv.precision(8);
    csv << "rule,target_rel,repeats,mean_points,min_points_used,ci95_coverage,rms_rel_err,early_stop_share\n";
    for (double target : kTargetRels) {
        // 참 p 를 알 때 필요한 고정 점 수: z^2 (1-p) / (p r^2)
        const long long oracle_n = std::llround(kZ95 * kZ95 * (1 - frac) / (frac * target * target));
        const StopRule rules[] = {
            {"fixed_oracle_n", oracle_n, 0},
            {"check_every_10", 10, 10},
            {"check_every_100_min_1000", std::min(1000LL, oracle_n), 100},
        };
        for (const StopRule& rule : rules) run_stop_rule(rule, target, oracle_n, mask, csv);
    }
}

}  // namespace

void run_q4_variance(const Paths& p) {
    const MaskRegion mask = load_campus_mask(p);
    compare_methods(p, mask);
    stopping_rule(p, mask);
}

}  // namespace experiment
