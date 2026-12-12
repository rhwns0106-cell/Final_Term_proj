// raster.h : 24비트 BMP 영상을 메모리에 들고 있는 구조체와 입출력 (2강 BMP 파일)
//
// 파일 입출력은 강의 배포 헤더 third_party/bmpNew.h 의 ReadBmp / WriteBmp 를 그대로 쓴다.
// 2강에서 본 BMP 형식의 세 가지 특징을 이 구조체가 감춘다.
//   1) 색 순서가 B, G, R
//   2) 0번 행이 영상의 맨 아래 (아래에서 위로 저장)
//   3) 한 행의 바이트 수가 4의 배수가 되도록 끝에 패딩이 붙는다
// 그래서 좌표는 항상 (x: 왼쪽→오른쪽, y: 아래→위) 픽셀 단위로 쓴다.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Bgr {
    std::uint8_t b = 0, g = 0, r = 0;
};

class Raster {
public:
    Raster() = default;
    Raster(int width, int height, Bgr fill);

    int width() const { return width_; }
    int height() const { return height_; }

    Bgr at(int x, int y) const;
    void set(int x, int y, Bgr color);

    // 실패하면 빈 Raster(width()==0)를 돌려준다.
    static Raster load(const std::string& path);
    bool save(const std::string& path) const;

private:
    int offset(int x, int y) const { return y * row_bytes_ + x * 3; }

    int width_ = 0, height_ = 0;
    int row_bytes_ = 0;  // 패딩 포함 한 행 바이트 수 = (width*3 + 3) / 4 * 4
    std::vector<std::uint8_t> bytes_;
};
