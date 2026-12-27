"""Check and query the M02 maintenance maps using only the Python standard library.

Read-only. The Markdown tables are the editable files. The readers below handle
the repository's explicit source lists and simple m02_test() registrations.
"""
import argparse
from collections import Counter
from pathlib import Path
import re
import sys
from typing import NamedTuple

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
MODULE = ROOT / "M_Boundary" / HERE.name
TESTS = ROOT / "tests" / "014_boundary" / HERE.name
EXAMPLES = ROOT / "examples" / HERE.name


class Entry(NamedTuple):
    group: str
    symbol: str
    purpose: str


class Test(NamedTuple):
    suite: str
    groups: list
    focus: str


def text(path):
    return path.read_text(encoding="utf-8")


def tables(errors):
    files, tests = {}, {}
    for doc, records in [("SourceMap.md", files), ("Testing.md", tests)]:
        section = ""
        for number, line in enumerate(text(HERE / doc).splitlines(), 1):
            if line.startswith("## "):
                section = line[3:].strip()
            if not line.startswith("| `"):
                continue
            cells = [s.strip().strip("`") for s in line.strip("|").split("|")]
            if len(cells) != 3 or not all(cells) or not section:
                errors.append(f"{doc}:{number}: malformed row")
                continue
            key, field, description = cells
            if key in records:
                errors.append(f"{doc}:{number}: duplicate {key}")
            if records is files:
                records[key] = Entry(section, field, description)
            else:
                records[key] = Test(section, field.split(), description)
    return files, tests


def registrations():
    # Resolve explicit sources and the same-name test helper in Targets.cmake.
    targets = {}
    for folder, prefix in [(TESTS, "m02_tests"), (EXAMPLES, "m02_examples")]:
        cmake = text(folder / "Targets.cmake")
        pattern = r'(?m)^\s*add_executable\((\w+)\s+(?:EXCLUDE_FROM_ALL\s+)?"\$\{' + prefix + r'\}/([^"]+)"'
        for target, path in re.findall(pattern, cmake):
            targets[target] = folder / path
    for target in re.findall(r"(?m)^\s*m02_executable\((\w+)\)", text(TESTS / "Targets.cmake")):
        targets[target] = TESTS / (target + ".cpp")
    suite = "Default tests"
    for line in text(TESTS / "Regression.cmake").splitlines():
        line = line.strip()
        if line == "if(ALGOPLASMA_EB_EXTENDED_TESTS)":
            suite = "Extended tests"
        elif line == "endif()":
            suite = "Default tests"
        elif line.startswith("m02_test("):
            name, target, _ = line[len("m02_test("):].split(maxsplit=2)
            yield name, suite, target, targets.get(target)


def check_routes(groups, errors):
    # Only local Markdown links and simple ATX headings are used by this guide.
    index = text(HERE / "INDEX.md")
    for group in sorted(groups):
        if f"`{group}`" not in index:
            errors.append(f"INDEX.md: no route to {group}")
    for page in sorted(HERE.glob("*.md")):
        for link in re.findall(r"\]\(([^)]+)\)", text(page)):
            if "://" in link:
                continue
            name, _, anchor = link.partition("#")
            target = HERE / name if name else page
            if not target.exists():
                errors.append(f"{page.name}: missing {link}")
            elif anchor and target.suffix == ".md":
                headings = re.findall(r"(?m)^#+ (.+)$", text(target))
                anchors = {re.sub(r"[^\w -]", "", h.lower()).replace(" ", "-") for h in headings}
                if anchor not in anchors:
                    errors.append(f"{page.name}: unknown heading in {link}")


def validate():
    errors = []
    files, tests = tables(errors)
    groups = {entry.group for entry in files.values()}
    check_routes(groups, errors)
    sources = {f.relative_to(MODULE).as_posix() for prefix in ("src", "include")
               for f in (MODULE / prefix).rglob("*")
               if f.suffix.lower() in {".cpp", ".cc", ".cxx", ".hpp", ".h", ".hxx", ".ipp", ".inl"}}
    cmake = text(MODULE / "cmake/GeometrySources.cmake")
    compiled = Counter(re.findall(r"(?m)^\s*(src/[\w./-]+\.(?:cpp|cc|cxx))\s*$", cmake))
    for path in sorted(sources | files.keys() | compiled.keys()):
        if path not in sources:
            errors.append(f"{path}: missing source")
            continue
        if path not in files:
            errors.append(f"{path}: missing SourceMap row")
        else:
            code = re.sub(r"//[^\n]*|/\*.*?\*/", "", text(MODULE / path), flags=re.S)
            if not re.search(r"\b" + re.escape(files[path].symbol) + r"\b", code):
                errors.append(f"{path}: missing search key {files[path].symbol}")
        if path.endswith((".cpp", ".cxx", ".cc")) and compiled[path] != 1:
            errors.append(f"{path}: listed {compiled[path]} times in GeometrySources.cmake")
    registered = {}
    covered = set()
    for name, suite, target, src in registrations():
        if name in registered:
            errors.append(f"{name}: duplicate CTest registration")
        if not src or not src.is_file():
            errors.append(f"{name}: unresolved target source {target}")
        registered[name] = (target, src)
        if name not in tests or tests[name].suite != suite:
            errors.append(f"{name}: missing or misplaced Testing row, expected {suite}")
    used = {src for _, src in registered.values()}
    for path in sorted(set(TESTS.glob("*.cpp")) - used):
        errors.append(f"{path.name}: unregistered test source")
    for name, test in tests.items():
        if name not in registered:
            errors.append(f"{name}: absent from Regression.cmake")
        for group in test.groups:
            if group not in groups:
                errors.append(f"{name}: unknown source group {group}")
            covered.add(group)
    for group in sorted(groups - covered):
        errors.append(f"{group}: no suggested test")
    if errors:
        raise ValueError("\n".join(errors))
    return files, tests, registered


def show_tests(group, tests, registered):
    for suite in ("Default tests", "Extended tests"):
        names = [n for n, t in tests.items() if group in t.groups and t.suite == suite]
        if names:
            print(suite)
            for name in names:
                target, src = registered[name]
                print(f"  {name} -> {target} ({src.relative_to(ROOT)})\n    {tests[name].focus}")
            print("  CTest filter: -R '^(" + "|".join(names) + ")$'")


def local_includes(path, files):
    for quoted, name in re.findall(r'(?m)^\s*#\s*include\s*(["<])([^">]+)[">]', text(MODULE / path)):
        candidate = (Path(path).parent / name).as_posix()
        if quoted == '"' and candidate in files:
            yield candidate
        elif "include/" + name in files:
            yield "include/" + name


def show_file(path, files, tests, registered):
    path = Path(path).as_posix()
    hits = [k for k in files if k == path or k.endswith("/" + path)
            or path in {str(MODULE / k), str(MODULE.relative_to(ROOT) / k)}]
    if len(hits) != 1:
        raise ValueError("Expected one indexed file. Matches: " + (", ".join(hits) or "none"))
    path = hits[0]
    group, symbol, purpose = files[path]
    lines = text(MODULE / path).splitlines()
    locations = [i for i, line in enumerate(lines, 1) if re.search(r"\b" + re.escape(symbol) + r"\b", line)]
    print(f"{path} [{group}] {purpose}\n  {symbol} at lines {locations[:6]}")
    includes = sorted(set(local_includes(path, files)))
    users = sorted(k for k in files if path in local_includes(k, files))
    print("Direct local includes:", ", ".join(includes) or "none")
    print("Included directly by:", ", ".join(users) or "none")
    show_tests(group, tests, registered)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("check", help="check guide links, source inventory and test registrations")
    commands.add_parser("find", help="match path, symbol, group or description").add_argument("term")
    commands.add_parser("file", help="show local includes and candidate checks").add_argument("path")
    commands.add_parser("tests", help="list regression candidates for one group").add_argument("group")
    args = parser.parse_args()
    files, tests, registered = validate()
    groups = {f.group for f in files.values()}
    if args.command == "check":
        default = sum(t.suite == "Default tests" for t in tests.values())
        print(f"OK: {len(files)} files, {len(groups)} groups, {default} default and {len(tests)-default} extended tests")
    elif args.command == "find":
        hits = [k for k, v in files.items() if args.term.casefold() in " ".join([k, *v]).casefold()]
        if not hits:
            raise ValueError("No matching files")
        for k in hits:
            print(f"{k} [{files[k].group}] {files[k].symbol} - {files[k].purpose}")
    elif args.command == "file":
        show_file(args.path, files, tests, registered)
    elif args.group in groups:
        show_tests(args.group, tests, registered)
    else:
        raise ValueError("Choose one group: " + ", ".join(sorted(groups)))


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError) as exc:
        sys.exit(str(exc))


# 2026-12-27 15:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
