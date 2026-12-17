#!/usr/bin/env python3
"""
Runs the MiniC Phase 1 test suite (tests 1-28) against semantic_demo.

What it does
  1. Reads the test-suite text file and extracts every test's INPUT as a .mc file
     (tests/suite/<category>/testNN_<name>.mc).
  2. Runs  <exe> <file.mc>  for each test.
  3. Compares the STAGE of the first reported error (lexical / syntax / semantic / none)
     and the LINE number with what the suite expects.

The suite says its messages are only illustrative, so the message text is NOT compared.

Usage (from the repository root):
    python tools/run_suite.py MiniC_Phase1_Complete_Test_Suite.txt
    python tools/run_suite.py MiniC_Phase1_Complete_Test_Suite.txt --exe semantic_demo.exe --show

Result per test:
    PASS       stage and line match
    LINE-DIFF  stage matches, but the first error is on a different line (check by hand)
    FAIL       wrong stage (e.g. a valid program was rejected, or an error was missed)
"""
import argparse
import os
import re
import subprocess
import sys


def parse_suite(path):
    """Returns a list of dicts: number, title, input, expected_stage, expected_line."""
    with open(path, encoding="utf-8-sig") as f:
        lines = f.read().splitlines()

    starts = []
    for i, line in enumerate(lines):
        m = re.match(r"^TEST\s+(\d+)\s*[\u2013\u2014-]\s*(.*)$", line)
        if m:
            starts.append((i, int(m.group(1)), m.group(2).strip()))

    tests = []
    for k, (i, num, title) in enumerate(starts):
        end = starts[k + 1][0] if k + 1 < len(starts) else len(lines)
        block = lines[i:end]
        # a block also ends at the next "=====" separator (start of the next section)
        for j, line in enumerate(block):
            if j > 0 and line.startswith("====="):
                block = block[:j]
                break
        try:
            inp = next(j for j, l in enumerate(block) if l.strip() == "INPUT:")
            exp = next(j for j, l in enumerate(block) if l.strip() == "EXPECTED OUTPUT:")
        except StopIteration:
            continue
        # skip the "-----" line after each header
        src = block[inp + 2:exp]
        while src and not src[-1].strip():
            src.pop()
        expected = "\n".join(block[exp + 2:])

        first = expected.strip().splitlines()[0].strip() if expected.strip() else ""
        if first.startswith("Compilation successful"):
            stage = {"OK"}
        elif first.startswith("LEXICAL ERROR"):
            stage = {"LEXICAL"}
        elif first.startswith("SYNTAX ERROR"):
            stage = {"SYNTAX"}
        elif first.startswith("SEMANTIC ERROR"):
            stage = {"SEMANTIC"}
        elif "Compilation failed" in expected:
            stage = {"LEXICAL", "SYNTAX"}          # test 13: lexer OR parser may reject it
        else:
            stage = {"OK"}
        m = re.search(r"^Line\s+(\d+):", expected, re.M)
        tests.append({
            "number": num,
            "title": title,
            "input": "\n".join(src) + "\n",
            "stages": stage,
            "line": int(m.group(1)) if m else None,
        })
    return tests


def category(stages):
    if stages == {"OK"}:
        return "valid"
    if "SEMANTIC" in stages:
        return "semantic_errors"
    if stages == {"SYNTAX"}:
        return "syntax_errors"
    return "lexical_errors"


def slug(title):
    s = title.encode("ascii", "ignore").decode().lower()
    s = re.sub(r"[^a-z0-9]+", "_", s).strip("_")
    return "_".join(s.split("_")[:4])


def classify(output):
    """Stage and line of the FIRST error in the program output."""
    if "Semantic analysis OK" in output:
        return "OK", None
    for line in output.splitlines():
        m = re.search(r"(lexical|syntax|semantic)\s+error", line, re.I)
        if m:
            stage = m.group(1).upper()
            n = re.search(r"(?:at\s+|line\s+)(\d+)(?::\d+)?", line, re.I)
            return stage, int(n.group(1)) if n else None
    return "UNKNOWN", None


def main():
    ap = argparse.ArgumentParser(description="Run the MiniC Phase 1 test suite.")
    ap.add_argument("suite", help="MiniC_Phase1_Complete_Test_Suite.txt")
    ap.add_argument("--exe", default="semantic_demo.exe", help="path of the compiled semantic_demo")
    ap.add_argument("--out", default=os.path.join("tests", "suite"), help="where to write the .mc files")
    ap.add_argument("--show", action="store_true", help="print the program output of tests that do not PASS")
    args = ap.parse_args()

    tests = parse_suite(args.suite)
    if not tests:
        print("No tests found in", args.suite)
        return 2
    exe = args.exe
    if os.path.sep in exe or "/" in exe:
        exe = os.path.abspath(exe)
    elif os.path.exists(exe):
        exe = os.path.abspath(exe)

    counts = {"PASS": 0, "LINE-DIFF": 0, "FAIL": 0}
    rows = []
    for t in tests:
        folder = os.path.join(args.out, category(t["stages"]))
        os.makedirs(folder, exist_ok=True)
        path = os.path.join(folder, "test%02d_%s.mc" % (t["number"], slug(t["title"])))
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(t["input"])
        try:
            p = subprocess.run([exe, path], capture_output=True, text=True, errors="replace", timeout=20)
            output = p.stdout + p.stderr
        except FileNotFoundError:
            print("Cannot run '%s'. Build it first (see README) or pass --exe." % args.exe)
            return 2
        except subprocess.TimeoutExpired:
            output = "TIMEOUT"
        stage, line = classify(output)

        if stage not in t["stages"]:
            verdict = "FAIL"
        elif t["line"] is not None and line is not None and line != t["line"]:
            verdict = "LINE-DIFF"
        else:
            verdict = "PASS"
        counts[verdict] += 1
        expected = "/".join(sorted(t["stages"]))
        exp_line = t["line"] if t["line"] is not None else "-"
        got_line = line if line is not None else "-"
        rows.append((t["number"], verdict, expected, exp_line, stage, got_line, t["title"], output))

    print("%-5s %-10s %-17s %-9s %-10s %-8s %s" % ("Test", "Result", "Expected stage", "Exp.line", "Got stage", "Got.line", "Title"))
    print("-" * 100)
    for num, verdict, expected, el, stage, gl, title, output in rows:
        title_ascii = title.encode("ascii", "replace").decode()
        print("%-5d %-10s %-17s %-9s %-10s %-8s %s" % (num, verdict, expected, el, stage, gl, title_ascii))
    print("-" * 100)
    print("PASS: %d   LINE-DIFF: %d   FAIL: %d   (total %d)" % (counts["PASS"], counts["LINE-DIFF"], counts["FAIL"], len(rows)))

    if args.show:
        for num, verdict, expected, el, stage, gl, title, output in rows:
            if verdict != "PASS":
                print("\n=== Test %d (%s) program output ===" % (num, verdict))
                print(output.rstrip().encode("ascii", "replace").decode())
    print("\n.mc files written to:", args.out)
    return 1 if counts["FAIL"] else 0


if __name__ == "__main__":
    sys.exit(main())
