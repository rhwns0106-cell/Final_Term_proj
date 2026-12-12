# 계획서 생성: 수업 양식 docx의 안내 문구 자리에 내용을 채워 etc/에 docx로 저장한다.
# 실행: python etc/make_plan_doc.py. PDF는 Word에서 열어 "다른 이름으로 저장 > PDF"로 프로젝트 루트에
# TP계획서_2021104199_고준혁.pdf로 저장한다(Word COM 자동 변환은 이 PC에서 스크립트로 돌리면 멈춤).
import copy
import os

import docx
from docx.oxml.ns import qn
from docx.shared import Pt, RGBColor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEMPLATE = os.path.join(ROOT, "..", "TermProject_안내자료", "04_TermProject_계획서양식.docx")
OUT = os.path.join(ROOT, "etc", "TP계획서_2021104199_고준혁.docx")

STUDENT_ID = "2021104199"
NAME = "고준혁"
GITHUB_URL = "https://github.com/rhwns0106-cell/Final_Term_proj"

FONT = "맑은 고딕"
BODY_PT = 9.5
TABLE_PT = 9
HEAD_FILL = "E8EEF5"
TABLE_WIDTH = 9865  # 양식 머리 표와 같은 폭(dxa)

TOPIC = ["몬테카를로로 캠퍼스 면적 재기: OpenStreetMap 지도 BMP에 점을 뿌려 경희대 국제캠퍼스 넓이와 오차 원인을 잰다"]

LECTURES = [
    "• 5강 Random processing (핵심): 수업에서는 rand()로 원과 사각형 안에 떨어진 점의 비율을 셌다. "
    "이 프로젝트는 실제 지도 BMP의 캠퍼스 영역에 점을 뿌려 면적(m²)과 95% 신뢰구간을 내고, "
    "수렴 속도와 구간 적중률을 반복 실험으로 확인한다. 강의 코드의 함정(float 카운터, RAND_MAX 32767)도 재현한다.",
    "• 2강 BMP: 강의 bmpNew.h의 ReadBmp, WriteBmp로 지도를 읽고, 안/밖 점을 찍은 결과 BMP를 저장한다"
    "(BGR 순서, 아래에서 위로 저장, 행 4바이트 패딩 처리).",
    "• 3강 Integration: 같은 경계를 행 적분(직사각형 합, 중점 합)과 픽셀 세기로도 재서, "
    "같은 정확도에 드는 시간을 몬테카를로와 비교한다. 3강의 SNR, Performance 정의도 계산한다.",
    "• 4강 LSM: log(오차)와 log(N)의 직선 기울기를 정규방정식으로 맞춰 수렴 차수를 잰다.",
    "• 새로 만드는 것: 분산 줄이기(층화 추출, Halton 준난수, 대조변량), 목표 정확도에서 자동 멈춤, "
    "지도 축척과 WGS84 타원체 보정, 색 임계값 민감도 분석, 명령줄 면적 프로그램.",
]

MOTIVATION = [
    "동기: 5강에서 원으로 π를 구할 때는 정답을 이미 알고 있었다. 정답을 모르는 실제 대상이면 결과를 얼마나 믿을 수 있는지, "
    "오차가 난수에서 오는지 지도에서 오는지 궁금했다. 그래서 매일 다니는 캠퍼스를 대상으로 골랐다.",
    "목표: 지도 BMP, 영역 색, 축척을 넣으면 면적(m²), 95% 신뢰구간, 점을 찍은 BMP를 내는 C++ 프로그램 campus_area를 만든다. "
    "그리고 지도 면적과 실제 넓이의 차이를 원인별 크기로 나눈다.",
]

FEATURES = [
    ("구분", "기능", "설명"),
    ("필수", "F1 BMP 입출력", "bmpNew.h로 24비트 BMP 읽기/쓰기, 폭이 4의 배수가 아닌 영상의 행 패딩 검사"),
    ("필수", "F2 영역 판정", "목표색과의 채널 차이 최댓값이 허용오차 이하이면 영역으로 판정"),
    ("필수", "F3 몬테카를로 면적", "점 N개로 면적, 표준오차, 95% 구간 계산. 적중 수는 long long으로 셈"),
    ("필수", "F4 축척", "m/px 직접 입력, 또는 두 점의 픽셀 좌표와 실제 거리로 계산"),
    ("필수", "F5 결과 BMP", "원본 지도 위에 안/밖 점을 다른 색으로 찍어 저장"),
    ("필수", "F6 비교 방법", "픽셀 세기, 행 적분(직사각형 합, 중점 합), 다각형 신발끈 공식"),
    ("필수", "F7 자체 테스트", "넓이를 아는 도형(사각형, 원, 오각형)으로 모든 방법을 검사"),
    ("선택", "S1 분산 줄이기", "층화 추출, Halton 준난수, 대조변량, 영역에 꼭 맞는 상자"),
    ("선택", "S2 자동 멈춤", "구간 반폭이 목표 상대오차에 닿으면 점 뿌리기를 멈춤"),
    ("선택", "S3 실제 면적 보정", "WGS84 타원체 넓이, Mercator 축척 보정, 확대 단계(해상도)별 비교"),
    ("선택", "S4 수렴 데모", "점이 쌓이며 추정값과 구간이 좁아지는 애니메이션"),
]

CRITERIA = [
    ("평가 대상", "성공 기준", "측정 방법"),
    ("정답 도형 (F7)", "신발끈 오차 1e−9, 중점 합 1e−4, 픽셀 세기 1%, 몬테카를로 |z| < 4",
     "selftest 실행, 모든 검사 PASS"),
    ("수렴 차수 (F3)", "log-log 기울기 −0.5 ± 0.05", "N = 10²~10⁷, 반복 200~1000회 RMS를 LSM으로 맞춤"),
    ("신뢰구간 (F3)", "95% 구간 적중률 93~97%", "같은 N에서 반복, 구간이 정답을 포함한 비율"),
    ("방법 비교 (F6)", "상대오차 10⁻³, 10⁻⁴에 닿는 방법별 시간 표", "Release 빌드, 0.05 s 이상 반복한 평균"),
    ("분산 줄이기 (S1)", "같은 N에서 오차 2배 이상 줄인 방법 1개 이상, 층화 기울기 −0.75 ± 0.05",
     "기준(mt19937, 지도 전체 상자)과 RMS 비"),
    ("실제 면적 (S3)", "지도 BMP 면적과 타원체 넓이 차이 1% 이내, 원인별 크기 표",
     "OSM 경계를 WGS84 타원체에서 계산한 넓이를 정답으로 씀"),
    ("자동 멈춤 (S2)", "멈춘 점 수가 이론값 1.96²(1−p)/(p·r²)와 5% 이내", "--target-rel 0.001로 실행"),
]

ENVIRONMENT = [
    "• 언어/도구: C++17(Visual Studio 2026, MSVC 19.50, CMake)로 핵심 계산 / Python 3.13 + numpy, matplotlib, Pillow로 "
    "입력 생성과 그래프 / Git, GitHub",
    "• 라이브러리: C++ 표준 라이브러리(<random>의 mt19937_64 등)와 강의 bmpNew.h(수정 없이 사용, 출처 표기). "
    "LSM은 Eigen 없이 2×2 정규방정식을 직접 푼다.",
    "• 데이터: OpenStreetMap 경희대 국제캠퍼스 경계(relation 11246784, Overpass API로 받음), "
    "OSM 표준 지도 타일 확대 16, 17단계를 이어 붙인 BMP. © OpenStreetMap contributors (ODbL).",
    "• AI 활용 계획: Claude Code로 C++ 코드 초안, 실험/그래프 스크립트, 문서 초안을 만들고, "
    "자체 테스트와 이론값 대조로 검증한다. 날짜, 용도, 검증 방법은 etc/ai_usage_log.md와 README에 기록한다.",
]

REFERENCES = [
    "• 소프트웨어랩 강의자료 5강(Random processing), 2강(BMP file), 3강(Integration), 4강(LSM)",
    "• OpenStreetMap Wiki, \"Zoom levels\"(지상 해상도 156543.03 × cos φ / 2^z), \"Overpass API\"",
    "• Wikipedia, \"Shoelace formula\", \"Halton sequence\", \"Stratified sampling\", \"Control variates\", \"Earth radius\"",
    "• Microsoft Learn, \"rand\"(MSVC RAND_MAX = 32767)",
]


def style_run(run, size=BODY_PT, bold=False):
    run.font.name = FONT
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.italic = False
    run.font.color.rgb = RGBColor(0, 0, 0)
    run._element.get_or_add_rPr().get_or_add_rFonts().set(qn("w:eastAsia"), FONT)


def set_text(par, content, size=BODY_PT, bold=False):
    for r in list(par.runs):
        r._element.getparent().remove(r._element)
    style_run(par.add_run(content), size, bold)


def shade(cell, fill):
    tc_pr = cell._element.get_or_add_tcPr()
    shd = tc_pr.makeelement(qn("w:shd"), {qn("w:val"): "clear", qn("w:color"): "auto", qn("w:fill"): fill})
    tc_pr.append(shd)


def make_table(doc, rows, widths):
    table = doc.add_table(rows=len(rows), cols=len(rows[0]))
    table.style = doc.tables[0].style
    table.autofit = False
    for i, row in enumerate(rows):
        for j, value in enumerate(row):
            cell = table.cell(i, j)
            cell.width = docx.shared.Twips(widths[j])
            par = cell.paragraphs[0]
            par.paragraph_format.space_after = Pt(0)
            set_text(par, value, TABLE_PT, bold=(i == 0))
            if i == 0:
                shade(cell, HEAD_FILL)
    return table


def fill(doc, hint, blocks):
    """hint 문단을 blocks[0]으로 바꾸고 나머지 문단/표를 그 뒤에 잇는다."""
    anchor = hint._element
    first = True
    for block in blocks:
        if isinstance(block, str):
            if first:
                par = hint
            else:
                par_el = copy.deepcopy(hint._element)
                anchor.addnext(par_el)
                par = docx.text.paragraph.Paragraph(par_el, hint._parent)
            set_text(par, block)
            par.paragraph_format.space_after = Pt(2)
            anchor = par._element
        else:
            assert not first, "첫 블록은 문단이어야 한다"
            anchor.addnext(block._tbl)
            anchor = block._tbl
        first = False
    if anchor.tag == qn("w:p"):
        docx.text.paragraph.Paragraph(anchor, hint._parent).paragraph_format.space_after = Pt(6)


def main():
    doc = docx.Document(TEMPLATE)
    head = doc.tables[0]
    set_text(head.cell(0, 1).paragraphs[0], STUDENT_ID, TABLE_PT + 0.5)
    set_text(head.cell(0, 3).paragraphs[0], NAME, TABLE_PT + 0.5)
    set_text(head.cell(1, 1).paragraphs[0], GITHUB_URL, TABLE_PT + 0.5)

    hints = [p for p in doc.paragraphs if p.text.startswith("(")]
    assert len(hints) == 7, [p.text for p in hints]
    features = make_table(doc, FEATURES, [900, 2300, TABLE_WIDTH - 3200])
    criteria = make_table(doc, CRITERIA, [1800, 4300, TABLE_WIDTH - 6100])
    sections = [
        TOPIC,
        LECTURES,
        MOTIVATION,
        ["필수 기능은 F, 선택 기능은 S로 표시한다.", features],
        ["모든 기준은 실행 결과 CSV와 그래프로 확인한다(results/).", criteria],
        ENVIRONMENT,
        REFERENCES,
    ]
    for hint, blocks in zip(hints, sections):
        fill(doc, hint, blocks)
    doc.save(OUT)
    print(OUT)


if __name__ == "__main__":
    main()
