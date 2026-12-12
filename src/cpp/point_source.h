// point_source.h : 단위 정사각형 [0,1]x[0,1] 위에 점을 하나씩 내주는 생성기들 (5강 랜덤)
//
// 추정기는 이 인터페이스만 보므로 난수기를 바꿔 끼워 비교할 수 있다(Q3, Q4).
#pragma once
#include <cstdint>
#include <random>
#include <string>

class PointSource {
public:
    virtual ~PointSource() = default;
    virtual void next(double& u, double& v) = 0;
    virtual std::string name() const = 0;
};

// 5강 Ex5 와 같은 방식: rand() / (float)RAND_MAX, srand 로 시드 지정 (5강 Ex8).
// MSVC 의 RAND_MAX 는 32767 이라 한 축에 32768 가지 값만 나온다.
class LectureRandSource : public PointSource {
public:
    explicit LectureRandSource(unsigned seed);
    void next(double& u, double& v) override;
    std::string name() const override { return "rand()/RAND_MAX"; }
};

// C++11 메르센 트위스터. 53비트 해상도의 double 균등분포.
class MersenneSource : public PointSource {
public:
    explicit MersenneSource(std::uint64_t seed) : engine_(seed), unit_(0.0, 1.0) {}
    void next(double& u, double& v) override {
        u = unit_(engine_);
        v = unit_(engine_);
    }
    std::string name() const override { return "mt19937_64"; }

private:
    std::mt19937_64 engine_;
    std::uniform_real_distribution<double> unit_;
};

// ---------- Q4 분산 줄이기용 (강의에 없음) ----------

// 층화 추출: 단위 정사각형을 m x m 칸으로 나누고 칸마다 점 하나를 무작위로 둔다.
// m*m 개를 다 뿌려야 층화가 완성되므로 점 개수는 m*m 으로 고정해서 쓴다.
class StratifiedSource : public PointSource {
public:
    StratifiedSource(int cells_per_side, std::uint64_t seed)
        : m_(cells_per_side), engine_(seed), unit_(0.0, 1.0) {}
    void next(double& u, double& v) override;
    std::string name() const override { return "stratified"; }

private:
    int m_;
    long long index_ = 0;  // 지금까지 낸 점 수 = 다음 칸 번호
    std::mt19937_64 engine_;
    std::uniform_real_distribution<double> unit_;
};

// Halton 준난수: 밑 2, 3 의 자릿수 뒤집기(radical inverse)로 빈틈을 고르게 메우는 수열.
// 수열 자체는 결정적이라 오차 막대를 낼 수 없어서, 시드마다 무작위 평행이동(mod 1)을 더한다
// (Cranley-Patterson 이동). 이동해도 고르게 퍼진 성질은 그대로다.
class HaltonSource : public PointSource {
public:
    explicit HaltonSource(std::uint64_t seed);
    void next(double& u, double& v) override;
    std::string name() const override { return "halton"; }

private:
    unsigned long long index_ = 1;  // 0 번째 점 (0,0) 은 건너뛴다
    double shift_u_, shift_v_;
};

double radical_inverse(unsigned long long index, unsigned base);  // 예: 밑 2 에서 6 = 110₂ → 0.011₂ = 0.375
