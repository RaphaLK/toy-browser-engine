#!/usr/bin/env python3
"""Snapshot test runner for toybrowser --dump=<stage> outputs."""

from __future__ import annotations

import argparse
import difflib
import pathlib
import subprocess
import sys
import tempfile

STAGES = ("tokens", "dom", "style", "layout", "display-list")


def discover_cases(snapshot_dir: pathlib.Path) -> list[tuple[pathlib.Path, str, pathlib.Path]]:
    """Find (html_path, stage, expected_path) tuples under snapshot_dir."""
    cases: list[tuple[pathlib.Path, str, pathlib.Path]] = []
    for html_path in sorted(snapshot_dir.rglob("*.html")):
        stem = html_path.with_suffix("")
        for stage in STAGES:
            expected_path = pathlib.Path(f"{stem}.{stage}.expected")
            if expected_path.exists():
                cases.append((html_path, stage, expected_path))
    return cases


def compare_or_bless(
    actual: str,
    expected_path: pathlib.Path,
    bless: bool,
) -> tuple[bool, str]:
    """Compare actual dump text against expected_path, or overwrite if bless=True."""
    if bless:
        expected_path.write_text(actual, encoding="utf-8")
        return True, f"BLESSED {expected_path}"

    expected = expected_path.read_text(encoding="utf-8")
    if actual == expected:
        return True, f"PASS {expected_path}"

    diff = "".join(
        difflib.unified_diff(
            expected.splitlines(keepends=True),
            actual.splitlines(keepends=True),
            fromfile=str(expected_path),
            tofile="<actual>",
        )
    )
    return False, f"FAIL {expected_path}\n{diff}"


def run_snapshots(binary: pathlib.Path, snapshot_dir: pathlib.Path, bless: bool) -> int:
    cases = discover_cases(snapshot_dir)
    if not cases:
        print(f"No snapshot cases found in {snapshot_dir} (ready for Milestone 2+).")
        return 0

    failures = 0
    for html_path, stage, expected_path in cases:
        proc = subprocess.run(
            [str(binary), str(html_path), f"--dump={stage}"],
            capture_output=True,
            text=True,
            check=False,
        )
        if proc.returncode != 0:
            failures += 1
            print(f"FAIL {expected_path}: exited {proc.returncode}\n{proc.stderr}", file=sys.stderr)
            continue

        ok, message = compare_or_bless(proc.stdout, expected_path, bless)
        print(message)
        if not ok:
            failures += 1

    print(f"Ran {len(cases)} snapshot(s), {failures} failure(s).")
    return 1 if failures else 0


def run_self_test() -> int:
    """Verify snapshot discovery, diff failure detection, and --bless."""
    with tempfile.TemporaryDirectory() as tmp:
        root = pathlib.Path(tmp)
        html = root / "sample.html"
        html.write_text("<p>hi</p>\n", encoding="utf-8")
        expected = root / "sample.dom.expected"
        expected.write_text("old\n", encoding="utf-8")

        cases = discover_cases(root)
        assert cases == [(html, "dom", expected)], f"Unexpected cases: {cases}"

        ok, msg = compare_or_bless("new\n", expected, bless=False)
        assert not ok and "-old" in msg and "+new" in msg

        ok, _ = compare_or_bless("new\n", expected, bless=True)
        assert ok and expected.read_text(encoding="utf-8") == "new\n"

        ok, _ = compare_or_bless("new\n", expected, bless=False)
        assert ok

    print("Snapshot runner self-test passed.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=pathlib.Path, help="Path to toybrowser binary")
    parser.add_argument("--dir", type=pathlib.Path, help="Snapshots directory")
    parser.add_argument("--bless", action="store_true", help="Overwrite .expected files")
    parser.add_argument("--self-test", action="store_true", help="Run runner self-test")
    args = parser.parse_args()

    if args.self_test:
        return run_self_test()

    if not args.binary or not args.dir:
        parser.error("--binary and --dir are required unless --self-test is set")

    return run_snapshots(args.binary, args.dir, args.bless)


if __name__ == "__main__":
    raise SystemExit(main())
