"""OSM 경계와 지도 BMP 로 C++ 실험의 입력 파일을 만든다.

출력 (z 는 지도 확대 단계, 기본 16):
  data/campus_polygon_m.txt         경계 다각형, 미터 단위 (캠퍼스 중심 기준 국소 평면)
  data/campus_polygon_px_z{z}.txt    같은 경계, 지도 BMP 픽셀 단위 (x 오른쪽, y 위쪽)
  data/campus_region_z{z}.bmp        지도 위 캠퍼스 픽셀(픽셀 중심이 경계 안)을 영역 색 하나로 칠한 BMP
  data/campus_region_blend_z{z}.bmp  같은 영역을 영역 색 50% 로 반투명하게 칠한 BMP (사람이 형광펜처럼 칠한 경우, Q5 임계값 실험)
  data/campus_meta_z{z}.json         픽셀 한 변의 실제 길이(m) 등
  data/campus_scale_z{z}.txt         m_per_px 숫자 하나 (C++ 가 읽음)

다각형 파일 형식: 첫 줄 고리 수, 고리마다 꼭짓점 수 한 줄 + "x y" 줄들.
"""
import json
import math
import pathlib
import sys

from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parents[2]
EARTH_RADIUS_M = 6371008.8          # 평균 지구 반지름 (IUGG)
WEB_MERCATOR_EQUATOR_M_PER_PX_Z0 = 156543.03392804097  # 2*pi*6378137/256, 확대 0단계 적도에서 1픽셀 길이
REGION_COLOR = (255, 0, 255)        # 영역 색 (R,G,B). OSM 표준 지도에 쓰이지 않는 순수 자홍색
BLEND_ALPHA = 0.5                   # 반투명 칠하기의 영역 색 비율


def load_rings():
    data = json.loads((ROOT / "data/raw/osm_khu_global_relation.json").read_text(encoding="utf-8"))
    rel = data["elements"][0]
    return [[(p["lat"], p["lon"]) for p in m["geometry"]] for m in rel["members"] if m["role"] == "outer"]


def tile_xy(lat, lon, z):
    n = 2 ** z
    return (lon + 180.0) / 360.0 * n, (1.0 - math.asinh(math.tan(math.radians(lat))) / math.pi) / 2.0 * n


def write_polygon(path, rings):
    lines = [str(len(rings))]
    for ring in rings:
        lines.append(str(len(ring)))
        lines += [f"{x:.6f} {y:.6f}" for x, y in ring]
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main(z):
    rings = load_rings()
    pts = [p for r in rings for p in r]
    lat0 = sum(p[0] for p in pts) / len(pts)
    lon0 = sum(p[1] for p in pts) / len(pts)

    # 1) 미터 좌표: 캠퍼스가 1~2 km 라 등거리 원통 근사로 충분 (위도에 따른 축척 차이 0.03% 이하)
    to_m = lambda lat, lon: (math.radians(lon - lon0) * EARTH_RADIUS_M * math.cos(math.radians(lat0)),
                             math.radians(lat - lat0) * EARTH_RADIUS_M)
    write_polygon(ROOT / "data/campus_polygon_m.txt", [[to_m(*p) for p in r] for r in rings])

    # 2) 픽셀 좌표: 지도 BMP 의 georef 로 변환, y 는 BMP 처럼 아래에서 위로
    geo = json.loads((ROOT / f"data/campus_z{z}_georef.json").read_text(encoding="utf-8"))
    w, h = geo["width"], geo["height"]

    def to_px(lat, lon):
        tx, ty = tile_xy(lat, lon, z)
        return (tx - geo["tile_x_left"]) * 256, h - (ty - geo["tile_y_top"]) * 256

    px_rings = [[to_px(*p) for p in r] for r in rings]
    write_polygon(ROOT / f"data/campus_polygon_px_z{z}.txt", px_rings)

    # 3) 영역 BMP: PIL 다각형 채우기(위→아래 좌표)로 칠한다. 경계 픽셀 판정 차이는 Q5 에서 따로 잰다.
    base = Image.open(ROOT / f"data/campus_z{z}.bmp").convert("RGB")
    mask = Image.new("L", base.size, 0)
    draw = ImageDraw.Draw(mask)
    for r in px_rings:
        draw.polygon([(x - 0.5, (h - y) - 0.5) for x, y in r], fill=255)
    solid = Image.new("RGB", base.size, REGION_COLOR)
    Image.composite(solid, base, mask).save(ROOT / f"data/campus_region_z{z}.bmp")
    blended = Image.blend(base, solid, BLEND_ALPHA)
    Image.composite(blended, base, mask).save(ROOT / f"data/campus_region_blend_z{z}.bmp")

    m_per_px = WEB_MERCATOR_EQUATOR_M_PER_PX_Z0 * math.cos(math.radians(lat0)) / 2 ** z
    meta = {"zoom": z, "width": w, "height": h, "center_lat": lat0, "center_lon": lon0,
            "m_per_px": m_per_px, "region_color_rgb": REGION_COLOR,
            "note": "m_per_px = Web Mercator 지상 해상도 156543.034*cos(lat)/2^z"}
    (ROOT / f"data/campus_meta_z{z}.json").write_text(json.dumps(meta, indent=1), encoding="utf-8")
    (ROOT / f"data/campus_scale_z{z}.txt").write_text(f"{m_per_px:.10f}\n", encoding="utf-8")
    print(f"z{z}: {w}x{h}, {m_per_px:.4f} m/px")


if __name__ == "__main__":
    main(int(sys.argv[1]) if len(sys.argv) > 1 else 16)
