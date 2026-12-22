"""Report executable project lines from the instrumented production objects."""

import gzip
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def collect(gcov, root, objects):
    project_lines = {}
    for obj in objects:
        source = obj.relative_to(root / "build" / "coverage").with_suffix(".cpp")
        matched = False
        with tempfile.TemporaryDirectory() as output:
            subprocess.run([gcov, "--json-format", str(obj)], cwd=output, check=True,
                           stdout=subprocess.DEVNULL)
            reports = list(Path(output).glob("*.gcov.json.gz"))
            if len(reports) != 1:
                raise RuntimeError(f"Expected one coverage report for {obj}, got {len(reports)}")
            with gzip.open(reports[0], "rt", encoding="utf-8") as report:
                summary = json.load(report)

        source_root = Path(summary["current_working_directory"])
        for entry in summary["files"]:
            path = (source_root / entry["file"]).resolve()
            if not path.is_relative_to(root):
                continue
            path = path.relative_to(root)
            if path.parts[0] in {"tests", "build"} or path.suffix not in {".cpp", ".hpp", ".h"}:
                continue
            matched = matched or path == source
            lines = project_lines.setdefault(path, {})
            for line in entry["lines"]:
                number = line["line_number"]
                lines[number] = lines.get(number, False) or line["count"] > 0

        if not matched:
            raise RuntimeError(f"Missing coverage data for {source}")
    return project_lines


def main():
    gcov, minimum, *objects = sys.argv[1:]
    threshold = int(minimum)
    root = Path.cwd()
    coverage = collect(gcov, root, [Path(obj).resolve() for obj in objects])
    covered = total = 0
    for source, lines in sorted(coverage.items()):
        hits = sum(lines.values())
        covered += hits
        total += len(lines)
        if lines:
            print(f"{source}: {hits}/{len(lines)} ({100 * hits / len(lines):.2f}%)")
    if not total:
        raise SystemExit("No executable project lines found.")
    print(f"Total line coverage: {covered}/{total} ({100 * covered / total:.2f}%). Required: {threshold}%.")
    if covered * 100 < total * threshold:
        raise SystemExit("Line coverage is below the required threshold.")


if __name__ == "__main__":
    main()
