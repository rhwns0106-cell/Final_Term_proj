"""입력 데이터부터 그래프, 데모까지 한 번에 다시 만든다.

    python reproduce.py            # 전체 (빌드 + 실험 + 그래프 + 데모)
    python reproduce.py --quick    # 빌드 + 자체 테스트 + 면적 프로그램만 (1분 안)

시드가 고정돼 있어 같은 PC, 같은 컴파일러에서는 CSV 숫자가 매번 같다(시간 측정 열만 다름).
지도 타일과 OSM 경계는 data/raw/ 캐시를 쓰므로 인터넷이 필요 없다.
캐시를 지우면 src/py/fetch_osm_boundary.py, fetch_osm_tiles.py 가 OSM 서버에서 다시 받는다.
"""
import argparse
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent
BUILD = ROOT / "build"
EXE_DIR = BUILD / "Release"
# PATH 에 cmake 가 없을 때 Visual Studio 2026 에 들어 있는 cmake 를 쓴다
VS_CMAKE = pathlib.Path(r"C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE"
                        r"\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe")
ZOOMS = (16, 17)
CAMPUS_COLOR = "255,0,255"
DEMO_POINTS = "2000000"


def run(*args):
    print(">", " ".join(str(a) for a in args), flush=True)
    subprocess.run([str(a) for a in args], cwd=ROOT, check=True)


def py(script, *args):
    run(sys.executable, ROOT / "src" / "py" / script, *args)


def exe(name, *args):
    run(EXE_DIR / f"{name}.exe", *args)


def find_cmake():
    found = shutil.which("cmake") or (VS_CMAKE if VS_CMAKE.exists() else None)
    if not found:
        sys.exit("cmake 를 찾지 못했습니다. Visual Studio 2022 이상(C++ 데스크톱 개발) 또는 CMake 를 설치하세요.")
    return found


def make_inputs():
    for z in ZOOMS:
        py("fetch_osm_tiles.py", z)       # 캐시가 있으면 내려받지 않고 이어 붙이기만 함
        py("make_campus_inputs.py", z)


def build():
    cmake = find_cmake()
    run(cmake, "-S", ROOT / "src" / "cpp", "-B", BUILD)
    run(cmake, "--build", BUILD, "--config", "Release")


def area_program(scale):
    region = ROOT / "data" / "campus_region_z16.bmp"
    background = ROOT / "data" / "campus_z16.bmp"
    exe("campus_area", region, CAMPUS_COLOR, "--m-per-px", scale, "--target-rel", "0.001")
    exe("campus_area", region, CAMPUS_COLOR, "--m-per-px", scale,
        "--background", background, "--dots", ROOT / "results" / "campus_dots_z16.bmp")


def experiments(scale):
    for q in ("q1", "q2", "q3", "q4", "q5"):
        out = ROOT / "results" / q
        out.mkdir(parents=True, exist_ok=True)
        exe("experiments", ROOT / "data", out, q)
    py("q5_geodesy.py")
    plain = ROOT / "data" / "campus_z16.bmp"
    blend = ROOT / "data" / "campus_region_blend_z16.bmp"
    # Q5 점 그림: 원본 지도의 대학 바탕색만으로 고른 경우, 반투명하게 칠한 경우
    exe("campus_area", plain, "255,255,229", "--tol", "16", "--m-per-px", scale, "--points", "1000000",
        "--dots", ROOT / "results" / "q5" / "color_only_tol16_dots.bmp")
    exe("campus_area", blend, "255,128,242", "--tol", "64", "--m-per-px", scale, "--points", "1000000",
        "--background", plain, "--dots", ROOT / "results" / "q5" / "blend_tol64_dots.bmp")
    py("plot_results.py")


def demo(scale):
    frames = BUILD / "demo_frames"
    exe("campus_area", ROOT / "data" / "campus_region_z16.bmp", CAMPUS_COLOR, "--m-per-px", scale,
        "--background", ROOT / "data" / "campus_z16.bmp", "--points", DEMO_POINTS, "--frames", frames)
    py("make_demo.py", frames)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--quick", action="store_true", help="빌드, 자체 테스트, 면적 프로그램만")
    quick = parser.parse_args().quick

    make_inputs()
    build()
    (ROOT / "results" / "q0").mkdir(parents=True, exist_ok=True)
    exe("selftest", ROOT / "results" / "q0")
    scale = (ROOT / "data" / "campus_scale_z16.txt").read_text(encoding="utf-8").strip()
    area_program(scale)
    if quick:
        return
    experiments(scale)
    demo(scale)
    print("done: results/ 아래 CSV, 그래프, 데모가 다시 만들어졌습니다.")


if __name__ == "__main__":
    main()
