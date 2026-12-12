"""results/ 의 CSV 로 그래프 PNG 를 만든다. 모든 그래프에 축 이름, 단위, 범례를 단다.

색은 색약도 구분되는 Okabe-Ito 팔레트, 선 모양(실선/점선)과 표식도 같이 바꿔 색 없이도 구분되게 한다.
사용법: python src/py/plot_results.py
"""
import csv
import json
import math
import pathlib

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = pathlib.Path(__file__).resolve().parents[2]
RES = ROOT / "results"
FIG = RES / "figures"
COLORS = {"blue": "#0072B2", "orange": "#E69F00", "green": "#009E73", "red": "#D55E00",
          "purple": "#CC79A7", "sky": "#56B4E9", "black": "#000000"}
FLOAT_MANTISSA_LIMIT = 2 ** 24  # float 가 1 단위로 셀 수 있는 마지막 정수

plt.rcParams.update({"font.family": ["DejaVu Sans", "Malgun Gothic"], "mathtext.fontset": "dejavusans", "axes.unicode_minus": False, "figure.dpi": 150,
                     "axes.grid": True, "grid.alpha": 0.3, "font.size": 10})


def read(path):
    with open(path, encoding="utf-8") as f:
        return list(csv.DictReader(f))


def col(rows, key, cast=float):
    return [cast(r[key]) for r in rows]


def m2_per_px():
    meta = json.loads((ROOT / "data/campus_meta_z16.json").read_text(encoding="utf-8"))
    return meta["m_per_px"] ** 2


def save(fig, name):
    FIG.mkdir(parents=True, exist_ok=True)
    fig.tight_layout()
    fig.savefig(FIG / name)
    plt.close(fig)
    print("saved", FIG / name)


# ---------------------------------------------------------------- Q1
def q1_error_vs_n():
    rows = read(RES / "q1/q1_convergence.csv")
    fits = {r["source"]: r for r in read(RES / "q1/q1_fit.csv")}
    fig, ax = plt.subplots(figsize=(6, 4.2))
    styles = {"mt19937_64": (COLORS["blue"], "o", "-"), "rand": (COLORS["orange"], "s", "--")}
    for src, (c, m, ls) in styles.items():
        rs = [r for r in rows if r["source"] == src]
        f = fits[src]
        ax.loglog(col(rs, "n"), col(rs, "rms_rel_err"), marker=m, ls=ls, color=c,
                  label=f"{src} 측정 (LSM 기울기 {float(f['slope']):.3f})")
    mt = [r for r in rows if r["source"] == "mt19937_64"]
    ax.loglog(col(mt, "n"), col(mt, "theory_rel_sd"), color=COLORS["black"], ls=":",
              label="이론 √((1−p)/(pN)), 기울기 −0.5")
    ax.set_xlabel("점 개수 N")
    ax.set_ylabel("상대오차 RMS (무차원)")
    ax.set_title("Q1 몬테카를로 오차 수렴 (지도 z16 캠퍼스)")
    ax.legend(fontsize=8)
    save(fig, "q1_error_vs_n.png")


def q1_coverage():
    rows = read(RES / "q1/q1_convergence.csv")
    fig, ax = plt.subplots(figsize=(6, 4.2))
    for src, c, m in (("mt19937_64", COLORS["blue"], "o"), ("rand", COLORS["orange"], "s")):
        rs = [r for r in rows if r["source"] == src]
        n = col(rs, "n")
        cov = [100 * x for x in col(rs, "ci95_coverage")]
        err = [100 * 2 * math.sqrt(0.95 * 0.05 / int(r["repeats"])) for r in rs]  # 반복 수에 따른 ±2σ
        ax.errorbar(n, cov, yerr=err, marker=m, color=c, capsize=3, ls="none", label=f"{src} 적중률 (±2σ)")
    ax.axhline(95, color=COLORS["black"], ls=":", label="목표 95%")
    ax.axhspan(93, 97, color=COLORS["green"], alpha=0.12, label="성공 기준 93~97%")
    ax.set_xscale("log")
    ax.set_xlabel("점 개수 N")
    ax.set_ylabel("95% 신뢰구간이 참값을 포함한 비율 (%)")
    ax.set_title("Q1 신뢰구간 적중률")
    ax.set_ylim(84, 100)  # 범례가 오차 막대를 가리지 않도록 아래쪽 공간을 둔다
    ax.legend(fontsize=8, loc="lower center", ncol=2)
    save(fig, "q1_ci_coverage.png")


def q1_trajectory():
    rows = read(RES / "q1/q1_trajectory.csv")
    s = m2_per_px() / 1e4  # px² → 만 m²
    n = col(rows, "n")
    fig, ax = plt.subplots(figsize=(6, 4.2))
    ax.fill_between(n, [v * s for v in col(rows, "ci_low_px")], [v * s for v in col(rows, "ci_high_px")],
                    color=COLORS["sky"], alpha=0.35, label="95% 신뢰구간")
    ax.plot(n, [v * s for v in col(rows, "estimate_px")], color=COLORS["blue"], label="몬테카를로 추정값")
    ax.axhline(float(rows[0]["truth_px"]) * s, color=COLORS["red"], ls="--", label="픽셀 세기 (참값)")
    ax.set_xscale("log")
    ax.set_xlabel("지금까지 뿌린 점 개수 n")
    ax.set_ylabel("캠퍼스 면적 (만 m²)")
    ax.set_title("Q1 점이 쌓이며 수렴하는 과정 (시드 고정, 1회)")
    ax.legend(fontsize=8)
    save(fig, "q1_trajectory.png")


# ---------------------------------------------------------------- Q2
def q2_error_vs_time():
    rows = [r for r in read(RES / "q2/q2_methods.csv") if r["world"] == "vector"]
    styles = {"monte_carlo": ("몬테카를로 (점 10³~10⁷)", COLORS["blue"], "o", "-"),
              "pixel_count": ("픽셀 세기 (16~0.5 m/px)", COLORS["green"], "^", "-."),
              "strip_left": ("행 적분 직사각형 합 (h 64~0.125 m)", COLORS["orange"], "s", "--"),
              "strip_mid": ("행 적분 중점 합 (h 64~0.125 m)", COLORS["red"], "D", ":")}
    fig, ax = plt.subplots(figsize=(6.4, 4.4))
    for key, (label, c, m, ls) in styles.items():
        rs = [r for r in rows if r["method"] == key]
        ax.loglog(col(rs, "time_s"), col(rs, "rel_err"), marker=m, ls=ls, color=c, label=label)
    ax.set_xlabel("한 번 계산 시간 (s, Release)")
    ax.set_ylabel("상대오차 (신발끈 넓이 기준)")
    ax.set_title("Q2 방법별 오차 대 시간 (OSM 경계 다각형)")
    ax.legend(fontsize=8)
    save(fig, "q2_error_vs_time.png")


def q2_strip_order():
    rows = read(RES / "q2/q2_strip_order.csv")
    fits = {(r["shape"], r["rule"]): float(r["order"]) for r in read(RES / "q2/q2_strip_order_fit.csv")}
    fig, ax = plt.subplots(figsize=(6.4, 4.4))
    styles = {("circle_r500m", "left"): ("원 r=500 m, 직사각형", COLORS["orange"], "s", "--"),
              ("circle_r500m", "mid"): ("원 r=500 m, 중점", COLORS["red"], "D", ":"),
              ("campus", "left"): ("캠퍼스, 직사각형", COLORS["blue"], "o", "-"),
              ("campus", "mid"): ("캠퍼스, 중점", COLORS["green"], "^", "-.")}
    for key, (label, c, m, ls) in styles.items():
        rs = [r for r in rows if (r["shape"], r["rule"]) == key and float(r["rel_err"]) > 0]
        ax.loglog(col(rs, "h"), col(rs, "rel_err"), marker=m, ls=ls, color=c,
                  label=f"{label} (기울기 {fits[key]:.2f})")
    hs = [64, 0.125]
    for order, ls in ((1.5, (0, (1, 3))), (2.0, (0, (5, 5)))):
        ref = 1e-3
        ax.loglog(hs, [ref * (h / 64) ** order for h in hs], color=COLORS["black"], ls=ls, lw=1,
                  label=f"참고선 h^{order:g}")
    ax.set_xlabel("행 간격 h (m)")
    ax.set_ylabel("상대오차")
    ax.set_title("Q2 행 적분 오차의 차수")
    ax.legend(fontsize=7)
    save(fig, "q2_strip_order.png")


# ---------------------------------------------------------------- Q3
def q3_float_counter():
    rows = read(RES / "q3/q3_float_counter.csv")
    n = col(rows, "n")
    fig, ax = plt.subplots(figsize=(6, 4.2))
    ax.plot(n, [100 * v for v in col(rows, "rel_err_int")], marker="o", color=COLORS["blue"],
            label="정수 카운터 (long long)")
    ax.plot(n, [100 * v for v in col(rows, "rel_err_float")], marker="s", ls="--", color=COLORS["red"],
            label="강의 코드의 float hit")
    p = float(rows[0]["hits_int"]) / n[0]
    ax.axvline(FLOAT_MANTISSA_LIMIT / p, color=COLORS["black"], ls=":",
               label=f"hit가 2²⁴에 닿는 N ≈ {FLOAT_MANTISSA_LIMIT / p / 1e6:.0f}×10⁶")
    ax.set_xscale("log")
    ax.set_xlabel("점 개수 N")
    ax.set_ylabel("면적 상대오차 (%)")
    ax.set_title("Q3 float 카운터는 2²⁴에서 멈춘다")
    ax.legend(fontsize=8)
    save(fig, "q3_float_counter.png")


# ---------------------------------------------------------------- Q4
Q4_STYLES = {"mt_full_box": ("기준: mt, 지도 전체 상자", COLORS["black"], "o", "-"),
             "mt_tight_box": ("캠퍼스에 꼭 맞는 상자", COLORS["sky"], "v", "--"),
             "stratified": ("층화 추출", COLORS["green"], "^", "-."),
             "halton": ("Halton 준난수", COLORS["purple"], "D", ":"),
             "control_variate": ("대조변량 (8x8 거친 마스크)", COLORS["orange"], "s", "--")}


def q4_variance():
    rows = read(RES / "q4/q4_variance.csv")
    fits = {r["method"]: float(r["slope"]) for r in read(RES / "q4/q4_variance_fit.csv")}
    fig, ax = plt.subplots(figsize=(6.4, 4.4))
    for key, (label, c, m, ls) in Q4_STYLES.items():
        rs = [r for r in rows if r["method"] == key]
        ax.loglog(col(rs, "n"), col(rs, "rms_rel_err"), marker=m, ls=ls, color=c,
                  label=f"{label} (기울기 {fits[key]:.2f})")
    ax.set_xlabel("점 개수 N")
    ax.set_ylabel("상대오차 RMS (무차원)")
    ax.set_title("Q4 같은 N에서 분산 줄이기 (반복 200회)")
    ax.legend(fontsize=8)
    save(fig, "q4_variance.png")


def q4_coverage():
    rows = read(RES / "q4/q4_variance.csv")
    fig, ax = plt.subplots(figsize=(6.4, 4.2))
    for key, (label, c, m, ls) in Q4_STYLES.items():
        rs = [r for r in rows if r["method"] == key]
        ax.plot(col(rs, "n"), [100 * v for v in col(rs, "ci95_coverage")], marker=m, ls=ls, color=c, label=label)
    ax.axhline(95, color=COLORS["black"], ls=":", lw=1)
    ax.set_xscale("log")
    ax.set_ylim(35, 102)
    ax.set_xlabel("점 개수 N")
    ax.set_ylabel("95% 구간 적중률 (%)")
    ax.set_title("Q4 구간 공식이 맞지 않는 경우 (층화/Halton 100%, 대조변량 작은 N)")
    ax.legend(fontsize=8, loc="lower right")
    save(fig, "q4_coverage.png")


# ---------------------------------------------------------------- Q5
def q5_threshold():
    rows = read(RES / "q5/q5_threshold.csv")
    tol = col(rows, "tolerance")
    fig, ax = plt.subplots(figsize=(6.4, 4.2))
    ax.plot(tol, [100 * v for v in col(rows, "blend_rel_to_solid")], color=COLORS["blue"], marker="o", ms=3,
            label="반투명 칠한 영역 (목표색 255,128,242)")
    ax.plot(tol, [100 * v for v in col(rows, "color_only_rel_to_solid")], color=COLORS["orange"], ls="--",
            marker="s", ms=3, label="칠하지 않은 지도의 대학 바탕색 (255,255,229)")
    ax.axhspan(-1, 1, color=COLORS["green"], alpha=0.15, label="±1%")
    ax.set_xlim(0, 120)
    ax.set_ylim(-110, 400)
    ax.set_xlabel("색 허용오차 (채널별 차이 최댓값, 0~255)")
    ax.set_ylabel("면적 차이 (%, 진하게 칠한 영역 기준)")
    ax.set_title("Q5 색 임계값 민감도")
    ax.legend(fontsize=8, loc="upper left")
    save(fig, "q5_threshold.png")


def q5_error_budget():
    """정답(WGS84 타원체 신발끈) 대비 오차 원인별 크기. 막대 길이 = |오차| (%)."""
    geo = {r["quantity"]: r for r in read(RES / "q5/q5_geodesy.csv")}
    click = {r["baseline_px"]: float(r["max_area_rel_err"]) for r in read(RES / "q5/q5_scale_click.csv")}
    rast = {r["zoom"]: r for r in read(RES / "q5/q5_rasterization.csv")}
    thr = {int(r["tolerance"]): float(r["blend_rel_to_solid"]) for r in read(RES / "q5/q5_threshold.csv")}
    items = [
        ("구를 평균 반지름으로 계산", abs(float(geo["sphere_mean_radius_m2"]["rel_to_ellipsoid"]))),
        ("Mercator 축척 보정 안 함 (적도 반지름)", abs(float(geo["sphere_equatorial_radius_m2"]["rel_to_ellipsoid"]))),
        ("경계 픽셀까지 칠함, z17", abs(float(rast["17"]["painted_m2"]) / float(rast["17"]["shoelace_px_m2"]) - 1)),
        ("경계 픽셀까지 칠함, z16", abs(float(rast["16"]["painted_m2"]) / float(rast["16"]["shoelace_px_m2"]) - 1)),
        ("몬테카를로 10⁶점 95% 반폭", 0.00375),
        ("축척 두 점 300 px, 클릭 ±1 px", click["300"]),
        ("축척 두 점 100 px, 클릭 ±1 px", click["100"]),
        ("반투명 칠하기, 허용오차 48", abs(thr[48])),
    ]
    fig, ax = plt.subplots(figsize=(7.2, 4.2))
    names = [n for n, _ in items]
    vals = [100 * v for _, v in items]
    ax.barh(names, vals, color=COLORS["blue"])
    for y, v in enumerate(vals):
        ax.text(v * 1.15, y, f"{v:.3f}%", va="center", fontsize=8)
    ax.set_xscale("log")
    ax.set_xlim(0.01, 100)
    ax.invert_yaxis()
    ax.set_xlabel("면적 오차 크기 (%, 로그 눈금)")
    ax.set_title("Q5 오차 원인별 크기 (기준: 타원체 넓이 719,960 m²)")
    save(fig, "q5_error_budget.png")


if __name__ == "__main__":
    for fn in (q1_error_vs_n, q1_coverage, q1_trajectory, q2_error_vs_time, q2_strip_order, q3_float_counter,
               q4_variance, q4_coverage, q5_threshold, q5_error_budget):
        try:
            fn()
        except FileNotFoundError as e:
            print("skip", fn.__name__, "-", e.filename)
