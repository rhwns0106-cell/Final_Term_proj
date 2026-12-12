// map_scale.h : 픽셀 단위 넓이를 실제 넓이(m²)로 바꾸는 축척
#pragma once
#include <cmath>

// 지도 위 두 점 (x1,y1), (x2,y2) 사이 실제 거리가 meters 일 때 픽셀 한 변의 길이 (m/px).
// 축척 막대 양 끝이나 거리를 아는 두 건물을 찍어서 쓴다.
inline double meters_per_pixel(double x1, double y1, double x2, double y2, double meters) {
    return meters / std::hypot(x2 - x1, y2 - y1);
}

// 넓이는 길이의 제곱으로 바뀌므로, 길이 축척 오차 e 는 넓이에 약 2e 로 들어간다 ((1+e)^2 ≈ 1+2e).
inline double px_area_to_m2(double px_area, double m_per_px) { return px_area * m_per_px * m_per_px; }
