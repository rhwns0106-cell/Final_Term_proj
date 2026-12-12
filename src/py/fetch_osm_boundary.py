"""OpenStreetMap에서 경희대 국제캠퍼스 경계(relation 11246784)를 받아 data/raw/에 저장한다.

데이터 출처: (c) OpenStreetMap contributors, ODbL 1.0 (https://www.openstreetmap.org/copyright)
한 번만 실행하면 된다. 받은 원본은 저장소에 같이 넣어 두므로 재현할 때는 다시 받을 필요가 없다.
"""
import json
import pathlib
import urllib.parse
import urllib.request

OVERPASS_URL = "https://overpass-api.de/api/interpreter"
CAMPUS_RELATION_ID = 11246784  # 경희대학교 국제캠퍼스, amenity=university
OUT_PATH = pathlib.Path(__file__).resolve().parents[2] / "data" / "raw" / "osm_khu_global_relation.json"


def main():
    query = f"[out:json][timeout:60];relation({CAMPUS_RELATION_ID});out geom;"
    req = urllib.request.Request(
        OVERPASS_URL,
        data=urllib.parse.urlencode({"data": query}).encode(),
        headers={"User-Agent": "ee370-course-project/0.1"},
    )
    with urllib.request.urlopen(req, timeout=90) as resp:
        data = json.load(resp)
    OUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    OUT_PATH.write_text(json.dumps(data, ensure_ascii=False, indent=1), encoding="utf-8")
    print("saved", OUT_PATH)


if __name__ == "__main__":
    main()
