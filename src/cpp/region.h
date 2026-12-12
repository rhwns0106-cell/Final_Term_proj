// region.h : "이 점이 영역 안인가?"에 답하는 영역들.
//
// 몬테카를로, 픽셀 세기, 행 적분이 모두 이 인터페이스 하나로 같은 영역을 본다.
// 좌표 단위는 픽셀(래스터) 또는 미터(다각형)이고, 결과 넓이는 그 단위의 제곱이다.
#pragma once
#include <string>
#include <vector>

#include "raster.h"

struct Box {
    double x0, y0, x1, y1;  // 왼쪽 아래 (x0,y0), 오른쪽 위 (x1,y1)
    double area() const { return (x1 - x0) * (y1 - y0); }
};

class Region {
public:
    virtual ~Region() = default;
    virtual bool contains(double x, double y) const = 0;
    virtual Box bounds() const = 0;  // 영역을 완전히 감싸는 사각형 (점을 뿌리는 범위)
};

// ---------- 래스터 영역: BMP 픽셀 중 목표 색에 가까운 것 ----------

// 두 색의 거리: 채널별 차이의 최댓값 (0~255). 색 하나만 크게 달라도 다른 색으로 본다.
int color_distance(Bgr a, Bgr b);

class MaskRegion : public Region {
public:
    // 목표 색과의 거리가 tolerance 이하인 픽셀을 영역으로 본다.
    MaskRegion(const Raster& img, Bgr target, int tolerance);

    bool contains(double x, double y) const override;  // (x,y)가 속한 픽셀이 영역이면 참
    Box bounds() const override { return {0.0, 0.0, double(width_), double(height_)}; }

    bool pixel(int x, int y) const { return inside_[y * width_ + x] != 0; }
    long long count() const { return count_; }  // 영역 픽셀 수 = 픽셀 세기 넓이
    int width() const { return width_; }
    int height() const { return height_; }

private:
    int width_, height_;
    std::vector<unsigned char> inside_;
    long long count_ = 0;
};

// ---------- 벡터 영역: 다각형 (OSM 경계, 시험 도형) ----------

struct Point {
    double x, y;
};
using Ring = std::vector<Point>;  // 닫힌 꼭짓점 목록 (마지막 점이 첫 점과 같을 필요 없음)

class PolygonRegion : public Region {
public:
    // 여러 고리(바깥 경계, 구멍)를 짝홀 규칙으로 해석한다: 경계를 홀수 번 지나면 안쪽.
    explicit PolygonRegion(std::vector<Ring> rings);

    bool contains(double x, double y) const override;
    Box bounds() const override { return box_; }

    double exact_area() const;            // 신발끈 공식 (고리마다 부호 있는 넓이, 짝홀에 맞게 합)
    double width_at(double y) const;      // 수평선 y 위에서 영역 안에 든 길이의 합 (행 적분용)
    double perimeter() const;
    const std::vector<Ring>& rings() const { return rings_; }

private:
    std::vector<Ring> rings_;
    Box box_;
};

// 다각형 파일 읽기. 형식: 첫 줄 고리 수, 고리마다 꼭짓점 수 한 줄 + "x y" 줄들
// (src/py/make_campus_inputs.py 가 만든다). 실패하면 고리가 없는 다각형을 돌려준다.
PolygonRegion load_polygon(const std::string& path);

// ---------- Q4 분산 줄이기용 ----------

// 다른 영역을 그대로 쓰되, 점을 뿌리는 상자만 바꾼다 (영역을 꼭 맞게 감싸는 상자 = 빗나가는 점 줄이기).
class BoxedRegion : public Region {
public:
    BoxedRegion(const Region& inner, Box box) : inner_(inner), box_(box) {}
    bool contains(double x, double y) const override { return inner_.contains(x, y); }
    Box bounds() const override { return box_; }

private:
    const Region& inner_;
    Box box_;
};

// 영역 픽셀을 모두 감싸는 가장 작은 상자
Box tight_bounds(const MaskRegion& mask);

// 마스크를 factor x factor 칸으로 묶어, 칸 가운데 픽셀이 영역이면 칸 전체를 영역으로 보는 거친 마스크.
// 넓이를 정확히 알기 때문에 대조변량(control variate)으로 쓴다.
class CoarseMask : public Region {
public:
    CoarseMask(const MaskRegion& fine, int factor);
    bool contains(double x, double y) const override;
    Box bounds() const override { return {0.0, 0.0, double(width_), double(height_)}; }
    double exact_area() const { return area_; }

private:
    int factor_, width_, height_, cols_, rows_;
    std::vector<unsigned char> cell_inside_;
    double area_ = 0.0;
};
