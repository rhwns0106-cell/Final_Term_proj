"""campus_area 의 --frames 출력으로 "점이 쌓이며 면적이 수렴하는" 데모 GIF 를 만든다 (발표 영상 데모용).

사용법: python src/py/make_demo.py <프레임 폴더>
  프레임 폴더는 campus_area ... --frames <폴더> 로 만든 것 (frame_000.bmp ..., frames.csv).
출력: results/demo/campus_area_demo.gif, results/demo/campus_area_demo_last.png
"""
import csv
import pathlib
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "results" / "demo"
FRAME_MS = 400        # 한 장 보여 주는 시간
HOLD_LAST_MS = 6000   # 마지막 장을 오래 보여 준다
BLUE, ORANGE, RED, SKY = "#0072B2", "#E69F00", "#D55E00", "#56B4E9"
TEN_THOUSAND = 1e4    # m² → 만 m²

plt.rcParams.update({"font.family": ["DejaVu Sans", "Malgun Gothic"], "axes.unicode_minus": False,
                     "font.size": 10})


def render(rows, k, frame_dir):
    """k 번째 프레임: 왼쪽 점 찍힌 지도, 오른쪽 지금까지의 추정값과 95% 구간."""
    fig = plt.figure(figsize=(11, 5.6), dpi=100)
    ax_map = fig.add_axes([0.0, 0.0, 0.47, 1.0])
    ax_map.imshow(Image.open(frame_dir / f"frame_{k:03d}.bmp"))
    ax_map.axis("off")

    ax = fig.add_axes([0.56, 0.30, 0.41, 0.58])
    n = [float(r["n"]) for r in rows[: k + 1]]
    est = [float(r["area_m2"]) / TEN_THOUSAND for r in rows[: k + 1]]
    lo = [float(r["ci_low_m2"]) / TEN_THOUSAND for r in rows[: k + 1]]
    hi = [float(r["ci_high_m2"]) / TEN_THOUSAND for r in rows[: k + 1]]
    exact = float(rows[0]["pixel_count_m2"]) / TEN_THOUSAND
    ax.fill_between(n, lo, hi, color=SKY, alpha=0.35, label="95% 신뢰구간")
    ax.plot(n, est, color=BLUE, label="몬테카를로 추정")
    ax.axhline(exact, color=RED, ls="--", label=f"픽셀 세기 {exact:.1f}만 m²")
    ax.set_xscale("log")
    ax.set_xlim(float(rows[0]["n"]), float(rows[-1]["n"]))
    ax.set_ylim(exact * 0.5, exact * 1.5)
    ax.set_xlabel("뿌린 점 개수 n")
    ax.set_ylabel("캠퍼스 면적 (만 m²)")
    ax.grid(alpha=0.3)
    ax.legend(loc="upper right", fontsize=9)

    r = rows[k]
    half = (float(r["ci_high_m2"]) - float(r["ci_low_m2"])) / 2
    fig.text(0.56, 0.17, f"n = {int(float(r['n'])):,}", fontsize=14)
    fig.text(0.56, 0.09, f"면적 = {float(r['area_m2']):,.0f} ± {half:,.0f} m²", fontsize=14, color=BLUE)
    fig.text(0.56, 0.02, "점: 캠퍼스 안 파랑 / 밖 주황 (처음 8,000개만 표시)", fontsize=9)
    fig.text(0.56, 0.93, "경희대 국제캠퍼스 면적, 난수로 재기", fontsize=15, weight="bold")
    fig.canvas.draw()
    img = Image.frombuffer("RGBA", fig.canvas.get_width_height(), fig.canvas.buffer_rgba()).convert("RGB")
    plt.close(fig)
    return img


def main(frame_dir):
    frame_dir = pathlib.Path(frame_dir)
    with open(frame_dir / "frames.csv", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    frames = [render(rows, k, frame_dir) for k in range(len(rows))]
    OUT.mkdir(parents=True, exist_ok=True)
    durations = [FRAME_MS] * (len(frames) - 1) + [HOLD_LAST_MS]
    frames[0].save(OUT / "campus_area_demo.gif", save_all=True, append_images=frames[1:], duration=durations,
                   loop=0, optimize=True)
    frames[-1].save(OUT / "campus_area_demo_last.png")
    print("saved", OUT / "campus_area_demo.gif", len(frames), "frames")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: python src/py/make_demo.py <frames_dir>")
    main(sys.argv[1])
