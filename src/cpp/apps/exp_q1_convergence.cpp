// Q1 : 몬테카를로 오차가 1/sqrt(N) 로 줄어드는지, 95% 신뢰구간이 실제로 95% 를 맞히는지.
//
// 대상: 확대 16단계 지도 BMP 위 캠퍼스 영역. 정답은 그 영상의 픽셀 수(픽셀 세기).
// 출력: q1_convergence.csv (N 별 요약), q1_fit.csv (log-log 직선), q1_trajectory.csv (한 번 실행의 수렴 과정)
#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <vector>

#include "../estimators.h"
#include "../stats.h"
#include "exp_common.h"

namespace experiment {
namespace {

constexpr double kLogNMin = 2.0, kLogNMax = 7.0, kLogNStep = 0.5;  // N = 10^2 ~ 10^7, 반 자리씩

// N 이 클수록 한 번이 오래 걸리므로 반복 수를 줄인다.
// 적중률(0.95)의 표준오차는 sqrt(0.95*0.05/M): M=1000 → 0.7%p, 200 → 1.5%p.
// 처음에 N>10^6 을 50회로 돌렸을 때 적중률 88% 가 나왔는데, 표준오차가 3.1%p 라 판단할 수 없어 200 회로 늘렸다.
int repeats_for(long long n) { return n <= 100'000 ? 1000 : 200; }

enum class SourceKind { Mersenne, LectureRand };

std::unique_ptr<PointSource> make_source(SourceKind kind, unsigned seed) {
    if (kind == SourceKind::Mersenne) return std::make_unique<MersenneSource>(seed);
    return std::make_unique<LectureRandSource>(seed);
}

void write_trajectory(const MaskRegion& mask, const Paths& p) {
    // 데모와 그래프용: 점을 하나씩 더하면서 추정값과 95% 구간이 좁아지는 모습
    constexpr long long kTotal = 1'000'000;
    constexpr long long kFirstCheckpoint = 10;
    constexpr double kCheckpointRatio = 1.05;  // 기록 간격이 로그로 고르게
    MersenneSource src(kBaseSeed);
    MonteCarloRun run(mask, src);
    std::ofstream csv(p.out + "/q1_trajectory.csv");
    csv << "n,estimate_px,ci_low_px,ci_high_px,truth_px\n";
    double mark = kFirstCheckpoint;
    while (run.estimate().samples < kTotal) {
        const long long target = std::min(kTotal, static_cast<long long>(std::ceil(mark)));
        run.add(target - run.estimate().samples);
        const AreaEstimate e = run.estimate();
        csv << e.samples << ',' << e.area << ',' << e.ci_low() << ',' << e.ci_high() << ',' << mask.count() << '\n';
        while (mark <= e.samples) mark *= kCheckpointRatio;  // 다음 기록 지점은 지금보다 커야 한다
    }
}

}  // namespace

void run_q1_convergence(const Paths& p) {
    const MaskRegion mask = load_campus_mask(p);
    const double truth = pixel_count_area(mask);
    const double frac = truth / mask.bounds().area();  // 점 하나가 영역에 들 확률 p
    std::printf("Q1: campus %lld px of %.0f (p=%.4f)\n", mask.count(), mask.bounds().area(), frac);

    std::ofstream csv(p.out + "/q1_convergence.csv");
    csv.precision(10);
    csv << "source,n,repeats,rms_rel_err,mean_abs_rel_err,theory_rel_sd,ci95_coverage,mean_rel_se,lag1_corr\n";
    std::ofstream fit_csv(p.out + "/q1_fit.csv");
    fit_csv.precision(10);
    fit_csv << "source,slope,intercept,r_squared,theory_slope,theory_intercept\n";

    const struct { SourceKind kind; const char* name; } sources[] = {
        {SourceKind::Mersenne, "mt19937_64"}, {SourceKind::LectureRand, "rand"}};

    for (const auto& s : sources) {
        std::vector<double> log_n, log_err;
        for (double e = kLogNMin; e <= kLogNMax + 1e-9; e += kLogNStep) {
            const long long n = std::llround(std::pow(10.0, e));
            const int reps = repeats_for(n);
            std::vector<double> rel_err(reps), rel_se(reps);
            int covered = 0;
            for (int r = 0; r < reps; ++r) {
                auto src = make_source(s.kind, kBaseSeed + r);
                const AreaEstimate est = monte_carlo_area(mask, *src, n);
                rel_err[r] = (est.area - truth) / truth;
                rel_se[r] = est.std_error / truth;
                if (est.ci_low() <= truth && truth <= est.ci_high()) ++covered;
            }
            std::vector<double> abs_err(reps);
            for (int r = 0; r < reps; ++r) abs_err[r] = std::abs(rel_err[r]);
            const double theory = std::sqrt((1.0 - frac) / (frac * n));  // 상대 표준편차 sqrt(p(1-p)/N)/p
            csv << s.name << ',' << n << ',' << reps << ',' << rms(rel_err) << ',' << mean(abs_err) << ',' << theory
                << ',' << double(covered) / reps << ',' << mean(rel_se) << ',' << lag1_correlation(rel_err) << '\n';
            log_n.push_back(std::log10(double(n)));
            log_err.push_back(std::log10(rms(rel_err)));
            std::printf("  %-10s N=%-9lld rms=%.3e theory=%.3e cover=%.3f\n", s.name, n, rms(rel_err), theory,
                        double(covered) / reps);
        }
        const LineFit f = fit_line(log_n, log_err);
        fit_csv << s.name << ',' << f.slope << ',' << f.intercept << ',' << f.r_squared << ",-0.5,"
                << std::log10(std::sqrt((1.0 - frac) / frac)) << '\n';
        std::printf("  %-10s slope=%.4f (theory -0.5), R^2=%.4f\n", s.name, f.slope, f.r_squared);
    }
    write_trajectory(mask, p);
}

}  // namespace experiment
