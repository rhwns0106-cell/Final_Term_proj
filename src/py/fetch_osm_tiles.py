"""OpenStreetMap 표준 지도 타일을 받아 캠퍼스를 덮는 한 장의 24비트 BMP로 이어 붙인다.

지도 출처: (c) OpenStreetMap contributors, 타일 https://tile.openstreetmap.org (CC BY-SA / ODbL)
타일 이용 정책(https://operations.osmfoundation.org/policies/tiles/)에 맞게 적은 수만 한 번 받고 캐시한다.
출력: data/raw/tiles_z{Z}/*.png (원본), data/campus_z{Z}.bmp (가공본), data/campus_z{Z}_georef.json (픽셀↔위경도)
"""
import io
import json
import math
import pathlib
import sys
import time
import urllib.request

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[2]
TILE_URL = "https://tile.openstreetmap.org/{z}/{x}/{y}.png"
TILE_PX = 256
# 캠퍼스 경계(relation 11246784)를 감싸는 위경도 범위에 여유를 조금 둔 값
LAT_MIN, LAT_MAX = 37.2335, 37.2510
LON_MIN, LON_MAX = 127.0720, 127.0915
REQUEST_GAP_S = 1.0  # 타일 서버 부담을 줄이려고 요청 사이에 쉰다


def lonlat_to_tile(lon, lat, z):
    """Web Mercator 타일 좌표(실수). 정수부가 타일 번호, 소수부가 타일 안 위치."""
    n = 2 ** z
    x = (lon + 180.0) / 360.0 * n
    y = (1.0 - math.asinh(math.tan(math.radians(lat))) / math.pi) / 2.0 * n
    return x, y


def fetch_tile(z, x, y, cache_dir):
    path = cache_dir / f"{x}_{y}.png"
    if not path.exists():
        req = urllib.request.Request(TILE_URL.format(z=z, x=x, y=y),
                                     headers={"User-Agent": "ee370-course-project/0.1"})
        with urllib.request.urlopen(req, timeout=30) as resp:
            path.write_bytes(resp.read())
        time.sleep(REQUEST_GAP_S)
    return Image.open(path).convert("RGB")


def main(z):
    cache_dir = ROOT / "data" / "raw" / f"tiles_z{z}"
    cache_dir.mkdir(parents=True, exist_ok=True)
    x0f, y0f = lonlat_to_tile(LON_MIN, LAT_MAX, z)  # 왼쪽 위
    x1f, y1f = lonlat_to_tile(LON_MAX, LAT_MIN, z)  # 오른쪽 아래
    tx0, ty0, tx1, ty1 = int(x0f), int(y0f), int(x1f), int(y1f)
    mosaic = Image.new("RGB", ((tx1 - tx0 + 1) * TILE_PX, (ty1 - ty0 + 1) * TILE_PX))
    for ty in range(ty0, ty1 + 1):
        for tx in range(tx0, tx1 + 1):
            mosaic.paste(fetch_tile(z, tx, ty, cache_dir), ((tx - tx0) * TILE_PX, (ty - ty0) * TILE_PX))
    # 관심 범위만 잘라낸다. 폭은 bmpNew.h 행 패딩이 생기지 않도록 4의 배수로 맞춘다.
    left = round((x0f - tx0) * TILE_PX)
    top = round((y0f - ty0) * TILE_PX)
    width = (round((x1f - tx0) * TILE_PX) - left) // 4 * 4
    height = round((y1f - ty0) * TILE_PX) - top
    crop = mosaic.crop((left, top, left + width, top + height))
    out_bmp = ROOT / "data" / f"campus_z{z}.bmp"
    crop.save(out_bmp)  # PIL은 24비트, 아래에서 위로 저장하는 BMP를 쓴다 (bmpNew.h와 같은 형식)
    georef = {"zoom": z, "width": width, "height": height,
              "tile_x_left": tx0 + left / TILE_PX, "tile_y_top": ty0 + top / TILE_PX,
              "attribution": "(c) OpenStreetMap contributors"}
    (ROOT / "data" / f"campus_z{z}_georef.json").write_text(json.dumps(georef, indent=1), encoding="utf-8")
    print("saved", out_bmp, width, "x", height)


if __name__ == "__main__":
    main(int(sys.argv[1]) if len(sys.argv) > 1 else 16)
