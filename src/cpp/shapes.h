// shapes.h : 넓이를 식으로 아는 시험 도형과, 영역을 BMP 로 그리는 함수 (2강 Drill 2 의 도형 그리기)
#pragma once
#include "raster.h"
#include "region.h"

// 원은 정 n각형으로 만든다. 정 n각형 넓이는 (n/2) r^2 sin(2pi/n) 으로 정확히 알 수 있다.
constexpr int kCircleSegments = 4096;

Ring make_rect(double x0, double y0, double x1, double y1);
Ring make_circle(double cx, double cy, double r, int segments = kCircleSegments);
double regular_polygon_area(double r, int segments = kCircleSegments);

// 픽셀 중심 (x+0.5, y+0.5) 이 영역 안이면 fg, 아니면 bg 로 칠한다.
Raster rasterize(const Region& region, int width, int height, Bgr fg, Bgr bg);
