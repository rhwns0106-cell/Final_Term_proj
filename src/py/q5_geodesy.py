"""Q5 실제 면적의 투영, 지구 모양, 축척 보정 계산.

1) 지구를 구(평균 반지름)로 본 넓이와 WGS84 타원체로 본 넓이
2) Web Mercator 픽셀 넓이(축척 = 적도 반지름 기준)를 타원체 기준으로 보정
3) 거리를 아는 두 점으로 축척을 잡을 때(축척 막대 방식) 클릭 오차가 면적에 주는 영향
출력: results/q5/q5_geodesy.csv, results/q5/q5_scale_click.csv
"""
import csv
import json
import math
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
WGS84_A = 6378137.0                 # 적도 반지름 (m)
WGS84_F = 1 / 298.257223563         # 편평률
MEAN_RADIUS = 6371008.8             # 평균 반지름 (m), make_campus_inputs.py 와 같음
E2 = WGS84_F * (2 - WGS84_F)        # 이심률 제곱
CLICK_ERROR_PX = 1.0                # 축척 두 점을 찍을 때 점 하나의 위치 오차 (px)
BASELINES_PX = (50, 100, 300, 1000)


def rings_latlon():
    data = json.loads((ROOT / "data/raw/osm_khu_global_relation.json").read_text(encoding="utf-8"))
    return [[(p["lat"], p["lon"]) for p in m["geometry"]] for m in data["elements"][0]["members"] if m["role"] == "outer"]


def shoelace(pts):
    return abs(sum(pts[i][0] * pts[i + 1][1] - pts[i + 1][0] * pts[i][1] for i in range(len(pts) - 1))) / 2


def local_area(rings, lat0, lon0, east_radius, north_radius):
    """캠퍼스 중심의 접평면 근사: x = 동서 반지름 * cos(lat0) * dlon, y = 남북 반지름 * dlat."""
    total = 0.0
    for r in rings:
        pts = [(math.radians(lon - lon0) * east_radius * math.cos(math.radians(lat0)),
                math.radians(lat - lat0) * north_radius) for lat, lon in r]
        total += shoelace(pts)
    return total


def main():
    rings = rings_latlon()
    pts = [p for r in rings for p in r]
    lat0 = sum(p[0] for p in pts) / len(pts)
    lon0 = sum(p[1] for p in pts) / len(pts)
    s2 = math.sin(math.radians(lat0)) ** 2
    m_radius = WGS84_A * (1 - E2) / (1 - E2 * s2) ** 1.5   # 자오선 곡률반지름 M (남북)
    n_radius = WGS84_A / math.sqrt(1 - E2 * s2)            # 묘유선 곡률반지름 N (동서)

    sphere = local_area(rings, lat0, lon0, MEAN_RADIUS, MEAN_RADIUS)
    ellipsoid = local_area(rings, lat0, lon0, n_radius, m_radius)
    mercator_sphere_a = local_area(rings, lat0, lon0, WGS84_A, WGS84_A)  # Web Mercator 축척이 가정하는 넓이
    mercator_factor = m_radius * n_radius / WGS84_A ** 2               # 픽셀 넓이에 곱할 보정

    raster = list(csv.DictReader(open(ROOT / "results/q5/q5_rasterization.csv", encoding="utf-8")))
    rows = [("sphere_mean_radius_m2", sphere, "지구를 평균 반지름 구로"),
            ("ellipsoid_wgs84_m2", ellipsoid, "WGS84 타원체 (기준)"),
            ("sphere_equatorial_radius_m2", mercator_sphere_a, "Web Mercator 축척이 가정하는 구"),
            ("mercator_pixel_factor", mercator_factor, "M*N/a^2, Mercator 픽셀 넓이 보정")]
    for r in raster:
        z = r["zoom"]
        rows.append((f"z{z}_shoelace_px_corrected_m2", float(r["shoelace_px_m2"]) * mercator_factor,
                     "픽셀 다각형 신발끈 * 보정"))
        rows.append((f"z{z}_painted_corrected_m2", float(r["painted_m2"]) * mercator_factor,
                     "칠한 BMP 픽셀 세기 * 보정"))
    out = ROOT / "results/q5"
    with open(out / "q5_geodesy.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["quantity", "value", "rel_to_ellipsoid", "note"])
        for name, val, note in rows:
            rel = "" if name == "mercator_pixel_factor" else f"{val / ellipsoid - 1:.6f}"
            w.writerow([name, f"{val:.6f}", rel, note])
            print(f"{name:34s} {val:14.4f} {rel:>10s}  {note}")

    # 축척 막대 방식: 기준선 L px 의 양 끝을 각각 ±1 px 잘못 찍으면 길이 오차 최대 2/L, 넓이 오차 약 2배
    with open(out / "q5_scale_click.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["baseline_px", "max_length_rel_err", "max_area_rel_err"])
        for length in BASELINES_PX:
            le = 2 * CLICK_ERROR_PX / length
            w.writerow([length, f"{le:.5f}", f"{(1 + le) ** 2 - 1:.5f}"])
            print(f"baseline {length:5d} px: length {100 * le:.2f}%  area {100 * ((1 + le) ** 2 - 1):.2f}%")


if __name__ == "__main__":
    main()
