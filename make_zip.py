"""제출용 zip 을 프로젝트 폴더 바로 위에 만든다: python make_zip.py

넣는 것: git 저장소에 커밋된 파일 전부 + 발표 영상(video/*.mp4, 용량 때문에 저장소에는 없음).
빌드 산출물과 확대 17단계 BMP(reproduce.py 가 다시 만듦)는 .gitignore 를 따라 자동으로 빠진다.
끝에 zip 크기와 필수 제출물이 있는지 출력한다.
"""
import pathlib
import subprocess
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent
NAME = ROOT.name  # TP_2021104199_고준혁
ZIP_PATH = ROOT.parent / f"{NAME}.zip"
SIZE_LIMIT_MB = 100
REQUIRED = ["TP계획서_2021104199_고준혁.pdf", "README.md", "slides/발표자료.pdf",
            "video/발표영상.mp4", "video/script.txt"]


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, check=True).stdout.decode("utf-8")


def submission_files():
    tracked = [ROOT / p for p in git("ls-files", "-z").split("\0") if p]
    return tracked + sorted((ROOT / "video").glob("*.mp4"))


def main():
    if git("status", "--porcelain", "--untracked-files=no").strip():
        print("경고: 커밋하지 않은 수정이 있습니다. zip 에는 지금 파일 내용이 들어가지만 저장소와 달라집니다.")
    files = submission_files()
    with zipfile.ZipFile(ZIP_PATH, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for p in files:
            zf.write(p, pathlib.PurePosixPath(NAME) / p.relative_to(ROOT).as_posix())
    size_mb = ZIP_PATH.stat().st_size / 2**20
    print(f"{ZIP_PATH}  {len(files)} files, {size_mb:.1f} MB (limit {SIZE_LIMIT_MB} MB)")
    figures = list((ROOT / "results").rglob("*.png"))
    missing = [r for r in REQUIRED if not (ROOT / r).exists()]
    print(f"results/ 그림 {len(figures)}개 (3개 이상 필요)")
    print("빠진 제출물:", ", ".join(missing) if missing else "없음")
    if size_mb > SIZE_LIMIT_MB:
        print("경고: 용량 초과. 발표영상을 YouTube 일부 공개로 올리고 README 에 링크를 적으세요.")


if __name__ == "__main__":
    main()
