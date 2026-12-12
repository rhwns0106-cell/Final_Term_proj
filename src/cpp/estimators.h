// estimators.h : 넓이를 구하는 세 방법
//
//   1) 몬테카를로 (5강 Ex5 원주율 예제를 일반 영역으로 확장)
//   2) 픽셀 세기   (2강 BMP, 래스터 위의 정확한 값)
//   3) 행 적분     (3강 적분: 행마다 폭 w(y)를 구해 직사각형 합 / 중점 합)
#pragma once
#include "point_source.h"
#include "region.h"

constexpr double kZ95 = 1.959963984540054;  // 표준정규분포 양쪽 95% 분위수

struct AreaEstimate {
    double area = 0.0;
    double std_error = 0.0;  // 추정값의 표준오차 (몬테카를로만 의미 있음)
    long long samples = 0;
    long long hits = 0;

    double ci_low() const { return area - kZ95 * std_error; }
    double ci_high() const { return area + kZ95 * std_error; }
};

// 영역을 감싸는 사각형 안에 점을 뿌려 안에 든 비율 p 로 넓이를 추정한다.
//   넓이 = 사각형 넓이 * p,  표준오차 = 사각형 넓이 * sqrt(p(1-p)/n)  (이항분포, 5강 Ex4)
// 점을 나눠서 더할 수 있어 "중간 결과 보기", "목표 정확도에서 멈추기", "점 그리기"에 같이 쓴다.
class MonteCarloRun {
public:
    MonteCarloRun(const Region& region, PointSource& source)
        : region_(region), source_(source), box_(region.bounds()) {}

    // 점 n 개를 더 뿌린다. visit(x, y, inside) 는 점마다 불린다 (그림용, 필요 없으면 생략).
    template <class Visit>
    void add(long long n, Visit visit) {
        double u, v;
        for (long long i = 0; i < n; ++i) {
            source_.next(u, v);
            const double x = box_.x0 + u * (box_.x1 - box_.x0);
            const double y = box_.y0 + v * (box_.y1 - box_.y0);
            const bool inside = region_.contains(x, y);
            hits_ += inside;  // 정수로 센다. float 로 세면 2^24 이후 1이 더해지지 않는다(Q3).
            visit(x, y, inside);
        }
        samples_ += n;
    }
    void add(long long n) { add(n, [](double, double, bool) {}); }

    AreaEstimate estimate() const;

private:
    const Region& region_;
    PointSource& source_;
    Box box_;
    long long samples_ = 0, hits_ = 0;
};

AreaEstimate monte_carlo_area(const Region& region, PointSource& source, long long n);

// 대조변량 몬테카를로 (Q4, 강의에 없음).
// 넓이를 정확히 아는 비슷한 영역 g 를 같이 판정해, 넓이 = A_g + 상자넓이 * 평균(f - g) 로 추정한다.
// f 와 g 가 다른 곳(경계 근처)만 오차에 들어가므로, 같은 N 에서 분산이 줄어든다.
AreaEstimate control_variate_area(const Region& region, const Region& control, double control_area,
                                  PointSource& source, long long n);

// 영역 픽셀 수. 픽셀 하나 넓이가 1 이므로 그대로 넓이다.
double pixel_count_area(const MaskRegion& mask);

enum class StripRule { Left, Midpoint };

// y 방향으로 간격 h 마다 잘라 w(y) * h 를 더한다. Left 는 구간 아래 끝 y, Midpoint 는 y + h/2.
// 3강 Ex2 의 t 대 t + dt/2 비교와 같은 구조다.
double strip_integral_area(const PolygonRegion& poly, double h, StripRule rule);
