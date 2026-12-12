// Q3 : 강의 코드(5강 Ex5) 방식의 함정 세 가지
//   (a) rand() 해상도: 축마다 RAND_MAX+1 = 32768 가지 값뿐. 영상 폭이 이보다 크면 못 가는 열이 생긴다.
//   (b) float hit: float 는 가수 24비트라 2^24 = 16,777,216 에서 hit += 1 이 더해지지 않는다 (3강 Ex3 와 같은 이유).
//   (c) 시드: srand 시드가 같으면 같은 결과, 이웃한 시드의 첫 난수가 서로 비슷하다.
// 출력: q3_rand_resolution.csv, q3_float_counter.csv, q3_seed.csv
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>

#include "../estimators.h"
#include "exp_common.h"

namespace experiment {
namespace {

// 폭 W, 높이 1 인 띠. 홀수 번째 열만 영역이라 참 넓이는 정확히 W/2 (W 짝수일 때).
class OddColumnStripes : public Region {
public:
    explicit OddColumnStripes(int width) : width_(width) {}
    bool contains(double x, double y) const override {
        const long long col = static_cast<long long>(std::floor(x));
        return y >= 0 && y < 1 && col >= 0 && col < width_ && col % 2 == 1;
    }
    Box bounds() const override { return {0, 0, double(width_), 1}; }

private:
    int width_;
};

// rand() 가 낼 수 있는 값 0..RAND_MAX 를 전부 넣어 보고, 강의 식 x = rand()/(float)RAND_MAX * W 로
// 실제로 닿는 열이 몇 개인지 센다. 점을 아무리 많이 뿌려도 이 열들 밖으로는 못 간다.
int reachable_columns(int width) {
    std::vector<char> hit(width, 0);
    for (int k = 0; k <= RAND_MAX; ++k) {
        const int col = static_cast<int>(std::floor(k / static_cast<float>(RAND_MAX) * double(width)));
        if (col < width) hit[col] = 1;
    }
    int count = 0;
    for (char h : hit) count += h;
    return count;
}

void rand_resolution(const Paths& p) {
    constexpr long long kPoints = 1'000'000;
    constexpr int kWidths[] = {1000, 32766, 32768, 65534, 100000};
    std::ofstream csv(p.out + "/q3_rand_resolution.csv");
    csv.precision(8);
    csv << "width_px,rand_max,reachable_columns,reachable_ratio,true_fraction,rand_fraction,rand_z,mt_fraction,mt_z\n";
    const double se = std::sqrt(0.25 / kPoints);  // 참 비율 0.5 일 때 표준오차
    for (int w : kWidths) {
        const OddColumnStripes stripes(w);
        LectureRandSource lecture(kBaseSeed);
        MersenneSource mt(kBaseSeed);
        const double area = stripes.bounds().area();
        const double f_rand = monte_carlo_area(stripes, lecture, kPoints).area / area;
        const double f_mt = monte_carlo_area(stripes, mt, kPoints).area / area;
        const int reachable = reachable_columns(w);
        csv << w << ',' << RAND_MAX << ',' << reachable << ',' << double(reachable) / w << ",0.5," << f_rand << ','
            << (f_rand - 0.5) / se << ',' << f_mt << ',' << (f_mt - 0.5) / se << '\n';
        std::printf("  stripes W=%-6d reachable %d/%d  rand %.4f (z=%.1f)  mt %.4f (z=%.1f)\n", w, reachable, w,
                    f_rand, (f_rand - 0.5) / se, f_mt, (f_mt - 0.5) / se);
    }
}

void float_counter(const Paths& p) {
    constexpr long long kTotal = 200'000'000;
    constexpr long long kCheckpoints[] = {1'000'000,  5'000'000,  10'000'000,  20'000'000,  40'000'000,
                                          60'000'000, 80'000'000, 100'000'000, 150'000'000, 200'000'000};
    const MaskRegion mask = load_campus_mask(p);
    const Box box = mask.bounds();
    const double truth = pixel_count_area(mask);
    MersenneSource src(kBaseSeed);

    std::ofstream csv(p.out + "/q3_float_counter.csv");
    csv.precision(10);
    csv << "n,hits_int,hits_float,area_int_counter,area_float_counter,rel_err_int,rel_err_float\n";
    long long hits = 0;
    float hits_f = 0.0f;  // 5강 Ex5 의 float hit 그대로
    size_t next = 0;
    double u, v;
    for (long long n = 1; n <= kTotal; ++n) {
        src.next(u, v);
        if (mask.contains(box.x0 + u * (box.x1 - box.x0), box.y0 + v * (box.y1 - box.y0))) {
            ++hits;
            hits_f += 1.0f;
        }
        if (next < std::size(kCheckpoints) && n == kCheckpoints[next]) {
            const double a_int = box.area() * double(hits) / n;
            const double a_flt = box.area() * double(hits_f) / n;
            csv << n << ',' << hits << ',' << double(hits_f) << ',' << a_int << ',' << a_flt << ','
                << (a_int - truth) / truth << ',' << (a_flt - truth) / truth << '\n';
            std::printf("  N=%-10lld int %.5f%%  float %.5f%%\n", n, 100 * (a_int - truth) / truth,
                        100 * (a_flt - truth) / truth);
            ++next;
        }
    }
}

void seeds(const Paths& p) {
    constexpr long long kPoints = 10'000;  // 강의 예제와 같은 점 수
    constexpr unsigned kSeeds[] = {1, 2, 3, 4, 5, 42, 42};  // 42 를 두 번: 같은 시드 → 같은 결과 확인
    const MaskRegion mask = load_campus_mask(p);
    const double truth = pixel_count_area(mask);
    std::ofstream csv(p.out + "/q3_seed.csv");
    csv.precision(10);
    csv << "seed,first_rand,rand_hits,rand_rel_err,mt_hits,mt_rel_err\n";
    for (unsigned s : kSeeds) {
        std::srand(s);
        const int first = std::rand();
        LectureRandSource lecture(s);
        MersenneSource mt(s);
        const AreaEstimate a = monte_carlo_area(mask, lecture, kPoints);
        const AreaEstimate b = monte_carlo_area(mask, mt, kPoints);
        csv << s << ',' << first << ',' << a.hits << ',' << (a.area - truth) / truth << ',' << b.hits << ','
            << (b.area - truth) / truth << '\n';
    }
}

}  // namespace

void run_q3_pitfalls(const Paths& p) {
    std::printf("Q3 (a) rand resolution, RAND_MAX=%d\n", RAND_MAX);
    rand_resolution(p);
    std::printf("Q3 (b) float hit counter\n");
    float_counter(p);
    seeds(p);
}

}  // namespace experiment
