#include "point_source.h"

#include <cmath>
#include <cstdlib>

LectureRandSource::LectureRandSource(unsigned seed) { std::srand(seed); }

void LectureRandSource::next(double& u, double& v) {
    // 강의 코드 그대로 float 로 나눈다. 결과는 0 이상 1 이하(1.0 도 나올 수 있음).
    u = std::rand() / static_cast<float>(RAND_MAX);
    v = std::rand() / static_cast<float>(RAND_MAX);
}

void StratifiedSource::next(double& u, double& v) {
    const long long cell = index_++ % (static_cast<long long>(m_) * m_);
    const int row = static_cast<int>(cell / m_), col = static_cast<int>(cell % m_);
    u = (col + unit_(engine_)) / m_;
    v = (row + unit_(engine_)) / m_;
}

double radical_inverse(unsigned long long index, unsigned base) {
    double result = 0.0, digit_weight = 1.0 / base;
    while (index > 0) {
        result += (index % base) * digit_weight;
        index /= base;
        digit_weight /= base;
    }
    return result;
}

HaltonSource::HaltonSource(std::uint64_t seed) {
    std::mt19937_64 engine(seed);
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    shift_u_ = unit(engine);
    shift_v_ = unit(engine);
}

void HaltonSource::next(double& u, double& v) {
    constexpr unsigned kBaseU = 2, kBaseV = 3;  // 서로소인 두 소수
    u = std::fmod(radical_inverse(index_, kBaseU) + shift_u_, 1.0);
    v = std::fmod(radical_inverse(index_, kBaseV) + shift_v_, 1.0);
    ++index_;
}
