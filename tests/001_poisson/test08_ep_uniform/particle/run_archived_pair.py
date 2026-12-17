"""Run the rotating reference pair on D08 with the original particle archive."""
import argparse
import hashlib
import json
import os
from pathlib import Path

from run_study import run_case

MANIFEST_SHA256 = "6e7e803836a25937f022648ab490f09a7c970e92fc5e379f190a32dccb2acf45"
STEPS = 20_000
RANKS = 4


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify_archive(archive):
    manifest = archive / "manifest.json"
    if sha256(manifest) != MANIFEST_SHA256:
        raise ValueError("Expected the original rotating fine-grid manifest.json")
    for relative, expected in json.loads(manifest.read_text(encoding="utf-8"))["sha256"].items():
        if sha256(archive / relative) != expected:
            raise ValueError(f"Input checksum mismatch: {relative}")
    particles = str(archive / "output_init_particles_bin")
    if len(os.fsencode(particles)) > 512 or any(c in particles for c in "\r\n"):
        raise ValueError("The archived particle path must fit on one line in the 512-byte Fortran field")
    return particles


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path, help="Built pic_3draz executable")
    parser.add_argument("archive", type=Path, help="Original reflecting/rotating/input_fine directory")
    parser.add_argument("out", type=Path, help="New output directory")
    parser.add_argument("--mpiexec", default=os.environ.get("MPIEXEC", "mpirun"))
    args = parser.parse_args()
    args.ranks = RANKS
    args.exe = args.exe.resolve()
    try:
        executable_sha = sha256(args.exe)
        particles = verify_archive(args.archive.resolve())
        args.out.mkdir(parents=True)
        (args.out / "archive.json").write_text(
            json.dumps({"input_manifest_sha256": MANIFEST_SHA256}, indent=2) + "\n", encoding="utf-8"
        )
        for method in ("explicit", "ep"):
            directory = args.out / method
            settings = dict(case_kind="ecdi", method=method, nr=24, na=96, nz=4, ppc=16,
                            dt=5e-12, steps=STEPS, sample_every=40, legacy_probes=True,
                            archived_particles=particles)
            run_case(directory, settings, args, executable_sha)
            record = json.loads((directory / "case.json").read_text(encoding="utf-8"))
            if record.get("completed_steps") != STEPS:
                raise RuntimeError(f"{method} stopped early. Inspect {directory / 'run.log'}")
    except (OSError, ValueError, RuntimeError) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")


if __name__ == "__main__":
    main()

# 2026-12-07 11:31 +08:00 | Zhijun Zhou | edit
# 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
# 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
