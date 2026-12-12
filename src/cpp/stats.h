// stats.h : 실험 결과를 요약하는 작은 통계 도구
#pragma once
#include <vector>

// y = slope * x + intercept 최소제곱 직선 (4강 LSM).
// 정규방정식 [Σx² Σx; Σx n][a; b] = [Σxy; Σy] 를 2x2 역행렬로 직접 푼다.
struct LineFit {
    double slope = 0.0, intercept = 0.0, r_squared = 0.0;
};
LineFit fit_line(const std::vector<double>& x, const std::vector<double>& y);

double mean(const std::vector<double>& v);
double rms(const std::vector<double>& v);                                 // sqrt(평균(v²))
double lag1_correlation(const std::vector<double>& v);                    // 이웃한 값끼리 상관계수
double snr_db(double truth, double error_rms);                            // 3강 Drill 2: 10log10(신호²/오차²)
