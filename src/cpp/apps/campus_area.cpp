// campus_area : 지도 BMP 에서 원하는 색 영역의 실제 면적(m²)과 95% 신뢰구간을 몬테카를로로 구한다.
//
// 사용 예
//   campus_area data/campus_region_z16.bmp 255,0,255 --m-per-px 1.901541 --target-rel 0.001
//   campus_area map.bmp 255,0,255 --scale 10 20 410 20 500 --points 1000000 --dots out.bmp
//
// 옵션
//   --tol T              색 허용오차 0~255 (채널별 차이의 최댓값, 기본 0)
//   --m-per-px S         픽셀 한 변의 실제 길이 (m)
//   --scale x1 y1 x2 y2 D  두 점 사이 실제 거리 D(m)로 축척 계산 (픽셀 좌표, y 는 아래에서 위로)
//   --points N           점 개수 고정 (기본 1,000,000)
//   --target-rel R       95% 구간 반폭 / 추정값 이 R 이하가 되면 멈춤 (최대 kMaxPoints 개)
//   --seed S             난수 시드 (기본 학번)
//   --dots FILE          처음 kMaxDrawnPoints 개 점을 지도 위에 찍은 BMP 저장 (안: 파랑, 밖: 주황)
//   --background FILE    점을 찍을 바탕 지도 (영역을 칠하기 전 원본, 크기가 같아야 함). 없으면 입력 지도에 찍는다
//   --frames DIR         점이 쌓이는 과정을 BMP 여러 장 + frames.csv 로 저장 (데모 영상용)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../estimators.h"
#include "../map_scale.h"

namespace {

constexpr unsigned kDefaultSeed = 2021104199u;
constexpr long long kDefaultPoints = 1'000'000;
constexpr long long kMaxPoints = 100'000'000;     // 멈춤 규칙의 상한 (hit 는 long long 이라 넘쳐도 안전)
constexpr long long kStopCheckBatch = 1'000;      // 멈춤 규칙을 이만큼마다 검사
constexpr long long kMaxDrawnPoints = 8'000;      // 이보다 많이 찍으면 908x1024 지도가 점으로 덮인다
constexpr int kDotRadius = 1;                     // 점 하나를 (2r+1)x(2r+1) 픽셀로 그려 영상에서 보이게
constexpr int kFrameCount = 60;                   // 데모 프레임 수
constexpr long long kFirstFramePoints = 10;
const Bgr kInsideDot{178, 114, 0};                // Okabe-Ito 파랑 (B,G,R)
const Bgr kOutsideDot{0, 159, 230};               // Okabe-Ito 주황 (B,G,R)

struct Options {
    std::string map_path;
    Bgr color;
    int tolerance = 0;
    double m_per_px = 0.0;
    long long points = kDefaultPoints;
    double target_rel = 0.0;  // 0 이면 멈춤 규칙 안 씀
    unsigned seed = kDefaultSeed;
    std::string dots_path, frames_dir, background_path;
};

[[noreturn]] void fail(const std::string& msg) {
    std::fprintf(stderr, "error: %s\n(usage: see the comment at the top of campus_area.cpp or README)\n", msg.c_str());
    std::exit(2);
}

double to_number(const char* s, const char* what) {
    char* end = nullptr;
    const double v = std::strtod(s, &end);
    if (end == s || *end != '\0') fail(std::string("not a number for ") + what + ": " + s);
    return v;
}

Bgr parse_rgb(const std::string& s) {
    std::istringstream in(s);
    int r = -1, g = -1, b = -1;
    char c1 = 0, c2 = 0;
    if (!(in >> r >> c1 >> g >> c2 >> b) || c1 != ',' || c2 != ',' || in.peek() != EOF)
        fail("color must be R,G,B: " + s);
    for (int c : {r, g, b})
        if (c < 0 || c > 255) fail("color values must be 0..255: " + s);
    return Bgr{std::uint8_t(b), std::uint8_t(g), std::uint8_t(r)};
}

Options parse(int argc, char** argv) {
    if (argc < 3) fail("need <map.bmp> <R,G,B>");
    Options o;
    o.map_path = argv[1];
    o.color = parse_rgb(argv[2]);
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        auto need = [&](int k) {
            if (i + k >= argc) fail(a + " needs " + std::to_string(k) + " value(s)");
        };
        if (a == "--tol") { need(1); o.tolerance = int(to_number(argv[++i], "--tol")); }
        else if (a == "--m-per-px") { need(1); o.m_per_px = to_number(argv[++i], "--m-per-px"); }
        else if (a == "--scale") {
            need(5);
            double v[5];
            for (double& x : v) x = to_number(argv[++i], "--scale");
            if (std::hypot(v[2] - v[0], v[3] - v[1]) == 0) fail("--scale points must differ");
            o.m_per_px = meters_per_pixel(v[0], v[1], v[2], v[3], v[4]);
        }
        else if (a == "--points") { need(1); o.points = (long long)to_number(argv[++i], "--points"); }
        else if (a == "--target-rel") { need(1); o.target_rel = to_number(argv[++i], "--target-rel"); }
        else if (a == "--seed") { need(1); o.seed = (unsigned)to_number(argv[++i], "--seed"); }
        else if (a == "--dots") { need(1); o.dots_path = argv[++i]; }
        else if (a == "--frames") { need(1); o.frames_dir = argv[++i]; }
        else if (a == "--background") { need(1); o.background_path = argv[++i]; }
        else fail("unknown option " + a);
    }
    if (o.tolerance < 0 || o.tolerance > 255) fail("--tol must be 0..255");
    if (!(o.m_per_px > 0)) fail("give the scale with --m-per-px or --scale (must be > 0)");
    if (o.points <= 0 || o.points > kMaxPoints) fail("--points must be 1.." + std::to_string(kMaxPoints));
    if (o.target_rel < 0 || o.target_rel >= 1) fail("--target-rel must be in (0, 1)");
    return o;
}

void draw_dot(Raster& img, double x, double y, bool inside) {
    for (int dy = -kDotRadius; dy <= kDotRadius; ++dy)
        for (int dx = -kDotRadius; dx <= kDotRadius; ++dx) {
            const int px = int(x) + dx, py = int(y) + dy;
            if (px >= 0 && py >= 0 && px < img.width() && py < img.height())
                img.set(px, py, inside ? kInsideDot : kOutsideDot);
        }
}

// 상대 반폭 = 1.96 * 표준오차 / 추정값. 추정값이 0 이면 아직 멈출 수 없다.
double relative_half_width(const AreaEstimate& e) { return e.area > 0 ? kZ95 * e.std_error / e.area : 1.0; }

// 입력 지도와 점을 찍을 그림. 읽기 실패나 맞는 색이 없으면 여기서 멈춘다.
struct Inputs {
    Raster map;
    Raster canvas;  // 점을 찍을 사본 (--background 가 있으면 그 지도)
};

Inputs load_inputs(const Options& opt) {
    Inputs in{Raster::load(opt.map_path), Raster()};
    if (in.map.width() == 0) fail("cannot read 24-bit bottom-up BMP: " + opt.map_path);
    in.canvas = opt.background_path.empty() ? in.map : Raster::load(opt.background_path);
    if (in.canvas.width() != in.map.width() || in.canvas.height() != in.map.height())
        fail("--background must be a readable BMP of the same size as the map");
    return in;
}

// 데모용 프레임: 점 수가 kFirstFramePoints 에서 limit 까지 등비로 kFrameCount 번 늘 때마다 그림 한 장과 CSV 한 줄.
// dir 가 비어 있으면 아무것도 하지 않는다.
class FrameRecorder {
public:
    FrameRecorder(const std::string& dir, long long limit, double m_per_px, double exact_m2)
        : dir_(dir), limit_(limit), m_per_px_(m_per_px), exact_m2_(exact_m2),
          ratio_(std::pow(double(limit) / kFirstFramePoints, 1.0 / (kFrameCount - 1))) {
        if (dir_.empty()) return;
        csv_.open(dir_ + "/frames.csv");
        if (!csv_) fail("cannot write to --frames folder " + dir_ + " (does it exist?)");
        csv_ << "frame,n,area_m2,ci_low_m2,ci_high_m2,pixel_count_m2\n";
    }

    bool active() const { return csv_.is_open(); }

    // 다음 프레임까지 남은 점 수 (최소 1)
    long long points_to_next(long long samples) const {
        return std::max(1LL, (long long)std::ceil(next_) - samples);
    }

    void maybe_save(const AreaEstimate& e, const Raster& canvas) {
        if (!active() || (e.samples < next_ && e.samples != limit_)) return;
        char name[32];
        std::snprintf(name, sizeof(name), "/frame_%03d.bmp", frame_);
        canvas.save(dir_ + name);
        csv_ << frame_ << ',' << e.samples << ',' << px_area_to_m2(e.area, m_per_px_) << ','
             << px_area_to_m2(e.ci_low(), m_per_px_) << ',' << px_area_to_m2(e.ci_high(), m_per_px_) << ','
             << exact_m2_ << '\n';
        ++frame_;
        while (next_ <= e.samples) next_ *= ratio_;
    }

private:
    std::string dir_;
    long long limit_;
    double m_per_px_, exact_m2_, ratio_;
    double next_ = kFirstFramePoints;
    int frame_ = 0;
    std::ofstream csv_;
};

// 점을 뿌린다. --target-rel 이면 kStopCheckBatch 개마다 구간 폭을 보고 멈추고, 아니면 --points 개를 뿌린다.
// 처음 kMaxDrawnPoints 개는 canvas 에 찍는다.
AreaEstimate sample_area(const Options& opt, const MaskRegion& region, Raster& canvas) {
    MersenneSource src(opt.seed);
    MonteCarloRun run(region, src);
    long long drawn = 0;
    auto visit = [&](double x, double y, bool inside) {
        if (drawn < kMaxDrawnPoints) {
            draw_dot(canvas, x, y, inside);
            ++drawn;
        }
    };
    const bool stop_rule = opt.target_rel > 0;
    const long long limit = stop_rule ? kMaxPoints : opt.points;
    FrameRecorder frames(opt.frames_dir, limit, opt.m_per_px,
                         px_area_to_m2(pixel_count_area(region), opt.m_per_px));

    while (run.estimate().samples < limit) {
        const long long done = run.estimate().samples;
        long long step = stop_rule ? kStopCheckBatch : limit - done;
        if (frames.active()) step = std::min(step, frames.points_to_next(done));
        run.add(std::min(step, limit - done), visit);
        const AreaEstimate e = run.estimate();
        frames.maybe_save(e, canvas);
        if (stop_rule && relative_half_width(e) <= opt.target_rel) break;
    }
    return run.estimate();
}

void print_report(const Options& opt, const Raster& map, const MaskRegion& region, const AreaEstimate& e) {
    const double exact = px_area_to_m2(pixel_count_area(region), opt.m_per_px);
    const double area = px_area_to_m2(e.area, opt.m_per_px);
    std::printf("map            %s (%d x %d px), scale %.6f m/px\n", opt.map_path.c_str(), map.width(), map.height(),
                opt.m_per_px);
    std::printf("points         %lld (inside %lld)%s\n", e.samples, e.hits,
                opt.target_rel > 0 ? "  [stopped by --target-rel]" : "");
    std::printf("area (MC)      %.0f m^2   95%% CI [%.0f, %.0f]  (+-%.3f%%)\n", area,
                px_area_to_m2(e.ci_low(), opt.m_per_px), px_area_to_m2(e.ci_high(), opt.m_per_px),
                100 * relative_half_width(e));
    std::printf("pixel count    %.0f m^2   (%lld px, exact on this image)\n", exact, region.count());
    std::printf("MC - pixel     %+.3f%%\n", 100 * (area - exact) / exact);
}

}  // namespace

int main(int argc, char** argv) {
    const Options opt = parse(argc, argv);
    Inputs in = load_inputs(opt);
    const MaskRegion region(in.map, opt.color, opt.tolerance);
    if (region.count() == 0) fail("no pixel matches the color (try a larger --tol)");

    const AreaEstimate e = sample_area(opt, region, in.canvas);
    print_report(opt, in.map, region, e);
    if (!opt.dots_path.empty() && !in.canvas.save(opt.dots_path)) fail("cannot write " + opt.dots_path);
    return 0;
}
