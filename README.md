# 몬테카를로로 캠퍼스 면적 재기

EE370 소프트웨어랩 기말 Term Project / 전자공학과 2021104199 고준혁

- GitHub 저장소: https://github.com/rhwns0106-cell/Final_Term_proj
- 발표 영상: `video/발표영상.mp4`
- 계획서: `TP계획서_2021104199_고준혁.pdf`, 발표자료: `slides/발표자료.pdf`

OpenStreetMap 지도를 BMP로 만들고, 경희대 국제캠퍼스 영역에 점을 뿌려 넓이(m²)와 95% 신뢰구간을 구한다.
같은 경계를 픽셀 세기, 행 적분, 타원체 넓이로도 계산해서 몬테카를로 결과가 맞는지, 틀리면 원인이 무엇인지 확인한다.

## 결과 한눈에

| 값 | 넓이 | 비고 |
|---|---|---|
| 정답 (OSM 경계, WGS84 타원체) | 719,960 m² | `results/q5/q5_geodesy.csv` |
| 칠한 지도 BMP 픽셀 세기 | 723,949 m² | 200,215 px × 1.901541² m² |
| 몬테카를로 1,400만 점 (`--target-rel 0.001`) | 723,661 m² ± 0.10% | 픽셀 세기와 −0.04% |

- 정답과의 차이 +0.5%는 난수 때문이 아니다. 축척 공식이 적도 반지름을 써서 +0.18%, 경계 픽셀까지 칠해서 +0.37%가 생긴다.
- 학교 공식 교지 면적은 확인하지 못했다. 출처 없는 2차 자료 한 곳이 약 150만 m²라고 적는데, OSM 경계의 2.1배다.
- 질문별 자세한 수치와 실패 기록: [`results/summary.md`](results/summary.md)

## 강의 연계

| 강의 | 이 프로젝트에서 쓰는 곳 | 강의 실습보다 더 한 것 |
|---|---|---|
| 5강 Random processing (핵심) | 점 뿌리기, 표준오차, 95% 구간 (`src/cpp/estimators.cpp`) | 실제 지도 대상, 적중률 검증, 층화/Halton/대조변량, 자동 멈춤, `float` 카운터와 `RAND_MAX` 함정 재현 |
| 2강 BMP | 강의 `bmpNew.h`로 지도 읽기, 점 찍은 BMP 저장 (`src/cpp/raster.cpp`) | 폭이 4의 배수가 아닌 영상의 행 패딩 검사, 지도 위에 점 그리기 |
| 3강 Integration | 행 적분(직사각형 합, 중점 합)과 몬테카를로 비교 (`exp_q2_methods.cpp`) | 같은 정확도에 드는 시간 비교, SNR/Performance 정의의 한계 확인 |
| 4강 LSM | log-log 수렴 기울기 (`src/cpp/stats.cpp`) | Eigen 없이 2×2 정규방정식 |

## 개발 환경

| 항목 | 버전 |
|---|---|
| OS | Windows 11 (10.0.26300) |
| C++ | C++17, MSVC 19.50 (Visual Studio 2026 Community), CMake 4.3.1, Release 빌드 |
| Python | 3.13.6, numpy 2.1.2, matplotlib 3.10.5, Pillow 11.0.0 |
| 문서 생성 (선택) | python-pptx 1.0.2, python-docx 1.2.0, PowerPoint, Word |

C++ 쪽은 표준 라이브러리와 강의 `bmpNew.h`만 쓴다. `bmpNew.h`가 `unsigned long`을 4바이트로 가정하므로 MSVC(Windows)에서 빌드한다.

## 빌드와 실행

PowerShell에서 프로젝트 폴더로 이동한 뒤 실행한다.

```powershell
python -m pip install numpy matplotlib pillow
python reproduce.py
```

`reproduce.py`가 하는 일 (이 PC에서 전체 11분 38초, 대부분 Q1):

1. `data/raw/`의 OSM 경계와 타일 캐시로 지도 BMP, 칠한 영역 BMP, 다각형, 축척 파일을 만든다(인터넷 불필요).
2. CMake로 `src/cpp`를 Release 빌드한다(`build/`). PATH에 cmake가 없으면 Visual Studio에 들어 있는 cmake를 찾는다.
3. 자체 테스트 21개(`selftest`), 실험 Q1~Q5(`experiments`), 그래프 10장, 데모 GIF를 만든다.

빌드와 면적 프로그램만 빨리 확인하려면 `python reproduce.py --quick`.

시드는 학번 2021104199로 고정했다. 12-12에 처음부터 다시 돌려 확인한 결과, CSV 18개 중 17개가 바이트 단위로 같았고 Q2의 시간 열 두 개만 달랐다(3~4배 느림, 방법 순서는 같음. `results/summary.md` 한계 절).

### 면적 프로그램 `campus_area`

```powershell
.\build\Release\campus_area.exe data\campus_region_z16.bmp 255,0,255 --m-per-px 1.901541
.\build\Release\campus_area.exe data\campus_region_z16.bmp 255,0,255 --m-per-px 1.901541 --target-rel 0.001
.\build\Release\campus_area.exe data\campus_region_z16.bmp 255,0,255 --m-per-px 1.901541 --background data\campus_z16.bmp --dots dots.bmp
```

```
campus_area <map.bmp> <R,G,B> [--tol T] [--m-per-px S | --scale x1 y1 x2 y2 D]
            [--points N | --target-rel R] [--seed S] [--dots FILE] [--background FILE] [--frames DIR]
```

| 옵션 | 뜻 |
|---|---|
| `<R,G,B>`, `--tol` | 영역 색과 허용오차(채널 차이 최댓값, 기본 0) |
| `--m-per-px` | 축척(m/px). 또는 `--scale`로 두 점의 픽셀 좌표와 실제 거리(m)를 준다 |
| `--points`, `--target-rel` | 점 수(기본 10⁶), 또는 95% 구간 반폭이 이 상대오차가 될 때까지 |
| `--dots`, `--background` | 안/밖 점을 찍은 BMP 저장, 그 바탕 지도 |
| `--frames` | 데모 GIF용 중간 프레임 |

다른 지도를 쓰려면 그림판 등으로 원하는 영역을 한 가지 불투명한 색(예: 255,0,255)으로 칠하고, 그 지도의 축척을 넣는다.
반투명으로 칠하면 결과가 허용오차에 크게 흔들린다(Q5).

### 출력 예

```
map            data\campus_region_z16.bmp (908 x 1024 px), scale 1.901541 m/px
points         14006000 (inside 3014756)  [stopped by --target-rel]
area (MC)      723661 m^2   95% CI [722937, 724385]  (+-0.100%)
pixel count    723949 m^2   (200215 px, exact on this image)
MC - pixel     -0.040%
```

## 폴더

| 위치 | 내용 |
|---|---|
| `src/cpp/` | 핵심 계산. `raster`(BMP), `region`(영역 판정), `point_source`(난수, 층화, Halton), `estimators`(넓이 추정), `shapes`, `stats` |
| `src/cpp/apps/` | `campus_area`(면적 프로그램), `experiments`(Q1~Q5), `selftest` |
| `src/cpp/third_party/bmpNew.h` | 강의 배포 파일, 수정 없이 사용 |
| `src/py/` | OSM 받기, 입력 BMP 생성, 측지 계산(Q5), 그래프, 데모 GIF |
| `data/` | 지도 BMP(확대 16단계), 칠한 영역, 경계 다각형, 축척. `raw/`는 OSM 원본 캐시 |
| `results/` | 질문별 CSV, `figures/` 그래프 10장, `demo/` GIF, 점 찍은 BMP, `summary.md` |
| `slides/`, `video/` | 발표자료(PDF, PPTX), 대본 |
| `etc/` | AI 사용 기록, 계획서 원본(docx)과 생성 스크립트 |

zip에는 확대 17단계 BMP 3개(33MB)를 넣지 않았다. `python reproduce.py`가 `data/raw/tiles_z17/` 캐시로 다시 만든다.

## 실험 질문

| 질문 | 내용 | 그림 |
|---|---|---|
| Q0 | 넓이를 아는 도형으로 모든 방법 검사 | `results/q0/` |
| Q1 | 점 수에 따른 오차(기울기 −0.495), 95% 구간 적중률 | `q1_error_vs_n.png`, `q1_ci_coverage.png` |
| Q2 | 행 적분, 픽셀 세기, 몬테카를로의 정확도 대 시간 | `q2_error_vs_time.png`, `q2_strip_order.png` |
| Q3 | `float` 카운터가 2²⁴에서 멈춤, `rand()` 해상도, 시드 | `q3_float_counter.png` |
| Q4 | 분산 줄이기 4가지, 멈춤 규칙 가설(틀림) | `q4_variance.png`, `q4_coverage.png` |
| Q5 | 지도 면적과 타원체 넓이 차이의 원인, 색 임계값 | `q5_error_budget.png`, `q5_threshold.png` |

## AI 활용 내역

| 도구 | 용도 | 검증 방법 |
|---|---|---|
| Claude Code (Anthropic) | C++ 핵심 코드와 실험 코드 초안, Python 입력/그래프/데모 스크립트 | 넓이를 식으로 아는 도형 21개 자체 테스트, 이론 표준편차와 측정 RMS 비교, 리팩터링 전후 CSV 바이트 비교, 잘못된 입력 6종 직접 실행 |
| Claude Code | 실험 설계 검토, 결과 해석 초안 | 이론값(기울기 −0.5와 −0.75, 2²⁴/p, 1.82배)과 측정값 대조, 점 그림 BMP를 열어 "우연히 맞은" 결과 확인 |
| Claude Code | 발표자료, 대본, 계획서, README 초안 | 숫자를 CSV와 실행 출력에 대조, 슬라이드와 계획서를 그림으로 뽑아 잘림 확인 |

날짜별 기록: [`etc/ai_usage_log.md`](etc/ai_usage_log.md).

## 출처

- 강의: 소프트웨어랩 5강(Random processing), 2강(BMP file, `bmpNew.h`), 3강(Integration), 4강(LSM)
- 지도와 경계: © OpenStreetMap contributors, ODbL. 경계 relation 11246784(Overpass API), 표준 지도 타일(tile.openstreetmap.org) 확대 16, 17단계
- OpenStreetMap Wiki, "Zoom levels" (지상 해상도 156543.03 × cos φ / 2^z)
- Wikipedia, "Shoelace formula", "Halton sequence", "Stratified sampling", "Control variates", "Earth radius"(WGS84 M, N)
- Microsoft Learn, "rand" (MSVC `RAND_MAX` = 32767)
- 그래프 색: Okabe and Ito, "Color Universal Design" 팔레트
