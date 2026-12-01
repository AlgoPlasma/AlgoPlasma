"""Provide a self-contained L01 source download in static HTML builds."""

from hashlib import sha256
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


def write_source_bundle(app, exception):
    if exception or app.builder.format != "html":
        return
    root = Path(app.srcdir).parents[1]
    model = Path("L_Physics_Models/L01_EUV_mask_plasma_1Dz")
    dirs = (model, Path("examples/L01_euv_mask_plasma"), Path("tests/013_l01_euv"))
    paths = [root / "LICENSE", root / "NOTICE"]
    for directory in dirs:
        for source in sorted((root / directory).rglob("*")):
            if source.is_file() and source.suffix in {
                ".md",
                ".py",
                ".cpp",
                ".cs",
                ".npz",
                ".json",
                ".csv",
                ".txt",
                ".sh",
                ".h",
                ".f90",
            }:
                paths.append(source)
    case_dir = root / "docs/source/_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz"
    paths.extend(sorted(case_dir.glob("case-*.js")))
    target = Path(app.outdir) / "_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/l01-python.zip"
    target.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(target, "w", ZIP_DEFLATED) as bundle:
        checksums = []
        for item in paths:
            name = item.relative_to(root).as_posix()
            content = item.read_bytes()
            bundle.writestr(name, content)
            checksums.append(f"{sha256(content).hexdigest()}  {name}")
        bundle.writestr(
            "VERSION.txt",
            "L01 JAP first-pulse supplement\nSHA-256 file manifest\n" + "\n".join(checksums) + "\n",
        )


def setup(app):
    app.connect("build-finished", write_source_bundle)
    return {"parallel_read_safe": True, "parallel_write_safe": True}


# Contributor: OpenAI Codex 2026-12-01 08:39 +0800
