# AI 사용 기록

| 날짜 | 도구 | 무엇에 썼나 | 어떻게 검증했나 |
|---|---|---|---|
| 12-06 | Claude Code (Claude Opus 5.5) | 채점 기준표와 요구사항 비교, 계획 검토 초안 | 안내자료 PDF 원문과 항목별 대조 |
| 12-06 | Claude Code | OSM 경계/타일 수집 스크립트(`src/py/fetch_osm_*.py`) | 받은 relation 태그(name, amenity) 확인, 지도 BMP를 눈으로 확인 |
| 12-06 | Claude Code | C++ 핵심 코드 초안(raster, region, point_source, estimators, shapes) | `selftest`: 넓이를 식으로 아는 사각형/원/고리 13개 검사 통과, 폭 301 BMP 왕복 일치 |
| 12-06 | Claude Code | 캠퍼스 입력 생성(`make_campus_inputs.py`), stats(LSM), Q1~Q3 실험 코드(`src/cpp/apps/exp_q*.cpp`), 그래프 스크립트 | Q1 이론 표준편차와 측정 RMS를 N마다 비교(차이 10% 이내), 1행 간격 적분 = 픽셀 수 일치 확인, float 카운터가 무너지는 N을 2²⁴/p 계산값과 대조, 그래프는 PNG를 열어 축/범례 확인 |
| 12-06 | Claude Code | `MonteCarloRun`으로 몬테카를로 루프 통합, 면적 프로그램 `campus_area`, 데모 GIF 스크립트 | 통합 전후 Q1 CSV가 바이트 단위로 같음, 나눠 뿌리기 = 한 번에 뿌리기 테스트, 자동 멈춤 점 수를 이론식과 대조, 잘못된 입력 6종 직접 실행 |
| 12-06 | Claude Code | Q4 생성기(층화, Halton), 대조변량, 멈춤 규칙 실험, Q5 래스터화/임계값/투영 계산, 그래프 4장 | radical inverse, 층화 칸당 1점 테스트 추가(자체 테스트 21개 통과), 좁은 상자 감소 비율을 이론 √((1−p)/p)와 대조(1.82 대 1.84), Mercator 보정 후 다각형 넓이가 타원체 넓이와 0.0016% 차이, 점 그림으로 "우연히 맞은" 색 임계값 확인. 공개 면적은 웹 검색으로 공식값을 못 찾아 미확인으로 표시 |
| 12-12 | Claude Code | 발표자료 14장 초안, PDF 내보내기, 발표 대본(`video/script.txt`) | 모든 쪽을 PNG로 뽑아 잘림/넘침 확인 후 2곳 수정(숫자 줄바꿈, 카드 넘침), 슬라이드 숫자를 `results/summary.md`와 현재 `campus_area` 실행 출력과 대조 |
| 12-12 | Claude Code | 계획서 내용 초안과 양식 채우기 스크립트(`etc/make_plan_doc.py`) | 양식의 안내 문구 7곳이 모두 바뀌었는지 검사(assert), PDF 2쪽을 그림으로 확인, 기준 숫자를 `results/summary.md`의 성공 기준 표와 대조 |
| 12-12 | Claude Code | `reproduce.py`(일괄 재현), `make_zip.py`(제출 zip), README | 재현 전 결과를 복사해 두고 처음부터 다시 돌려 CSV 18개를 바이트 비교(17개 일치, Q2는 시간 열만 다름), zip 크기와 필수 제출물 자동 점검 |
| 12-12 | Claude Code | `campus_area.cpp` main 분리 리팩터링 | 전후 출력 바이트 비교(점 그림 3개, 프레임 60장, frames.csv, 콘솔), 잘못된 입력 8종 직접 실행 |
