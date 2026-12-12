#include "raster.h"

#include <cstring>

// bmpNew.h 는 함수 정의가 헤더 안에 있어서 프로그램 전체에서 이 파일 한 곳에서만 include 한다.
// 또 BITMAPFILEHEADER_ 의 unsigned long 이 4바이트라고 가정하므로 MSVC(Windows)에서만 맞다.
#include "third_party/bmpNew.h"

namespace {
constexpr int kBytesPerPixel = 3;   // 24비트 BMP
constexpr int kRowAlignBytes = 4;   // BMP 행은 4바이트 배수로 맞춘다

int padded_row_bytes(int width) {
    return (width * kBytesPerPixel + kRowAlignBytes - 1) / kRowAlignBytes * kRowAlignBytes;
}
}  // namespace

Raster::Raster(int width, int height, Bgr fill)
    : width_(width), height_(height), row_bytes_(padded_row_bytes(width)),
      bytes_(static_cast<size_t>(row_bytes_) * height, 0) {
    for (int y = 0; y < height_; ++y)
        for (int x = 0; x < width_; ++x) set(x, y, fill);
}

Bgr Raster::at(int x, int y) const {
    const int i = offset(x, y);
    return {bytes_[i], bytes_[i + 1], bytes_[i + 2]};
}

void Raster::set(int x, int y, Bgr color) {
    const int i = offset(x, y);
    bytes_[i] = color.b;
    bytes_[i + 1] = color.g;
    bytes_[i + 2] = color.r;
}

Raster Raster::load(const std::string& path) {
    int w = 0, h = 0;
    unsigned char* data = ReadBmp(path.c_str(), &w, &h);
    if (data == nullptr || w <= 0 || h <= 0) {  // h<0 은 위→아래 저장 BMP, bmpNew.h 가 지원 안 함
        delete[] data;
        return {};
    }
    Raster img;
    img.width_ = w;
    img.height_ = h;
    img.row_bytes_ = padded_row_bytes(w);
    img.bytes_.assign(data, data + static_cast<size_t>(img.row_bytes_) * h);
    delete[] data;  // ReadBmp 가 new[] 로 잡은 메모리
    return img;
}

bool Raster::save(const std::string& path) const {
    // WriteBmp 가 unsigned char* 를 받으므로 복사본을 넘긴다 (원본은 const 유지)
    std::vector<std::uint8_t> copy = bytes_;
    return WriteBmp(path.c_str(), copy.data(), width_, height_);
}
