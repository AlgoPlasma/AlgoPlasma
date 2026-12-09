"""Build the self-contained HEMPT source download from its maintained files."""

from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


def write_hempt_download(app, exception):
    if exception or app.builder.format != "html":
        return
    repo = Path(app.srcdir).resolve().parents[1]
    source = repo / "paper_supplements/hempt_magnetic_optimization"
    target = Path(app.outdir) / "_static/papers/hempt_magnetic_optimization.zip"
    target.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(target, "w", ZIP_DEFLATED) as archive:
        for filename in ("README.md", "README.zh-CN.md", "requirements.txt", "run.py"):
            archive.write(source / filename, f"{source.name}/{filename}")
        for pattern in ("common/*.py", "cases/*/*.py"):
            for script in sorted(source.glob(pattern)):
                archive.write(script, str(Path(source.name) / script.relative_to(source)))
        for filename in ("LICENSE", "NOTICE", "CITATION.cff"):
            archive.write(repo / filename, f"{source.name}/{filename}")


def setup(app):
    app.connect("build-finished", write_hempt_download)
    return {"parallel_read_safe": True, "parallel_write_safe": True}


# Contributor: Codex (supplement preparation), 2026-12-07 12:22 +0800
# 2026-12-07 12:22 +08:00 | Yinjian Zhao | supplement preparation (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
