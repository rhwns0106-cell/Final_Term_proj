#include "stats.h"

#include <cmath>

LineFit fit_line(const std::vector<double>& x, const std::vector<double>& y) {
    const double n = static_cast<double>(x.size());
    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (size_t i = 0; i < x.size(); ++i) {
        sx += x[i];
        sy += y[i];
        sxx += x[i] * x[i];
        sxy += x[i] * y[i];
    }
    const double det = n * sxx - sx * sx;  // 정규방정식 행렬의 행렬식
    LineFit f;
    f.slope = (n * sxy - sx * sy) / det;
    f.intercept = (sxx * sy - sx * sxy) / det;

    const double my = sy / n;
    double ss_res = 0, ss_tot = 0;
    for (size_t i = 0; i < x.size(); ++i) {
        const double r = y[i] - (f.slope * x[i] + f.intercept);
        ss_res += r * r;
        ss_tot += (y[i] - my) * (y[i] - my);
    }
    f.r_squared = 1.0 - ss_res / ss_tot;
    return f;
}

double mean(const std::vector<double>& v) {
    double s = 0;
    for (double a : v) s += a;
    return s / v.size();
}

double rms(const std::vector<double>& v) {
    double s = 0;
    for (double a : v) s += a * a;
    return std::sqrt(s / v.size());
}

double lag1_correlation(const std::vector<double>& v) {
    const double m = mean(v);
    double num = 0, den = 0;
    for (size_t i = 0; i < v.size(); ++i) {
        den += (v[i] - m) * (v[i] - m);
        if (i + 1 < v.size()) num += (v[i] - m) * (v[i + 1] - m);
    }
    return den > 0 ? num / den : 0.0;
}

double snr_db(double truth, double error_rms) { return 10.0 * std::log10(truth * truth / (error_rms * error_rms)); }
