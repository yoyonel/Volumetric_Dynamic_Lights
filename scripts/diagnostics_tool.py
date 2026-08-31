#!/usr/bin/env python3
"""
Programmatic Clang-Tidy Diagnostics & Iterative Remediation Tool
Analyzes, categorizes, aggregates, and auto-fixes clang-tidy warnings across the codebase.
"""

import argparse
import json
import multiprocessing
import os
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path


def get_source_files():
    src_dir = Path("src")
    files = sorted(list(src_dir.rglob("*.cpp")))
    return [str(f) for f in files]


def run_clang_tidy_diagnostics(files, build_dir="build", extra_args=None):
    if extra_args is None:
        extra_args = []

    cmd = [
        "run-clang-tidy",
        f"-p={build_dir}",
        f"-j={multiprocessing.cpu_count()}",
        "-header-filter=^src/",
        "-quiet",
    ] + extra_args + files

    result = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return result.stdout


def parse_diagnostics(output):
    """
    Parses clang-tidy output into structured diagnostic items:
    {
       'file': str,
       'line': int,
       'col': int,
       'severity': str,
       'message': str,
       'check': str,
       'category': str
    }
    """
    diag_pattern = re.compile(r"^([^:\n]+):(\d+):(\d+):\s+(warning|error|note):\s+(.*?)\s+\[([a-zA-Z0-9\-_,\.]+)\]$", re.MULTILINE)
    
    diagnostics = []
    for match in diag_pattern.finditer(output):
        file_path, line, col, severity, msg, check = match.groups()
        
        # Determine check category
        category = check.split("-")[0] if "-" in check else "general"
        if check.startswith("cppcoreguidelines-"):
            category = "cppcoreguidelines"
        elif check.startswith("clang-analyzer-"):
            category = "clang-analyzer"

        diagnostics.append({
            "file": os.path.relpath(file_path, os.getcwd()) if os.path.isabs(file_path) else file_path,
            "line": int(line),
            "col": int(col),
            "severity": severity,
            "message": msg,
            "check": check,
            "category": category,
        })

    return diagnostics


def print_summary_report(diagnostics):
    if not diagnostics:
        print("\n🎉 Zero clang-tidy warnings found! Codebase is 100% clean.\n")
        return

    # Count by category & check
    category_counts = defaultdict(int)
    check_counts = defaultdict(int)
    file_counts = defaultdict(int)

    for d in diagnostics:
        category_counts[d["category"]] += 1
        check_counts[d["check"]] += 1
        file_counts[d["file"]] += 1

    print("\n" + "=" * 70)
    print(f"📊 CLANG-TIDY DIAGNOSTICS REPORT : {len(diagnostics)} Total Warnings")
    print("=" * 70)

    print("\n📁 Top Warnings by Category:")
    print("-" * 50)
    for cat, count in sorted(category_counts.items(), key=lambda x: x[1], reverse=True):
        print(f"  • {cat:<25} : {count:>4} warnings")

    print("\n🔍 Top Diagnostic Checks:")
    print("-" * 50)
    for check, count in sorted(check_counts.items(), key=lambda x: x[1], reverse=True)[:15]:
        print(f"  • {check:<45} : {count:>4}")

    print("\n📄 Top Files with Warnings:")
    print("-" * 50)
    for file, count in sorted(file_counts.items(), key=lambda x: x[1], reverse=True)[:10]:
        print(f"  • {file:<45} : {count:>4}")

    print("\n" + "=" * 70 + "\n")


def generate_markdown_report(diagnostics, output_path=".diagnostics/tidy_report.md"):
    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    
    category_counts = defaultdict(int)
    check_counts = defaultdict(int)
    file_counts = defaultdict(int)

    for d in diagnostics:
        category_counts[d["category"]] += 1
        check_counts[d["check"]] += 1
        file_counts[d["file"]] += 1

    with open(output_path, "w", encoding="utf-8") as f:
        f.write("# 🔍 Clang-Tidy Codebase Diagnostics Report\n\n")
        f.write(f"**Total Warnings:** `{len(diagnostics)}`\n\n")

        f.write("## 1. Summary by Category\n\n")
        f.write("| Category | Warning Count |\n| :--- | :---: |\n")
        for cat, count in sorted(category_counts.items(), key=lambda x: x[1], reverse=True):
            f.write(f"| `{cat}` | **{count}** |\n")

        f.write("\n## 2. Check Breakdown\n\n")
        f.write("| Check Name | Category | Count |\n| :--- | :--- | :---: |\n")
        for check, count in sorted(check_counts.items(), key=lambda x: x[1], reverse=True):
            cat = check.split("-")[0]
            f.write(f"| `{check}` | `{cat}` | {count} |\n")

        f.write("\n## 3. Files Breakdown\n\n")
        f.write("| File | Warnings |\n| :--- | :---: |\n")
        for file, count in sorted(file_counts.items(), key=lambda x: x[1], reverse=True):
            f.write(f"| [`{file}`]({file}) | {count} |\n")

    print(f"📝 Full markdown report written to {output_path}")


def apply_autofix(check_filter=None, build_dir="build"):
    """
    Applies automatic fixes using clang-tidy -fix
    """
    files = get_source_files()
    checks_flag = f"-checks=-*,{check_filter}" if check_filter else ""
    print(f"🔧 Applying clang-tidy autofixes for: {check_filter or 'configured rules'}...")
    
    cmd = [
        "run-clang-tidy",
        f"-p={build_dir}",
        "-fix",
        f"-j={multiprocessing.cpu_count()}",
        "-header-filter=^src/",
    ]
    if checks_flag:
        cmd.append(checks_flag)
    cmd += files

    subprocess.run(cmd)
    
    # Re-run clang-format
    print("✨ Re-formatting code after clang-tidy fixes...")
    subprocess.run(["task", "fmt"])


def main():
    parser = argparse.ArgumentParser(description="Programmatic Clang-Tidy Diagnostics & Remediation")
    parser.add_argument("--report", action="store_true", help="Generate full terminal and markdown report")
    parser.add_argument("--fix", type=str, metavar="CHECKS", help="Apply clang-tidy auto-fix for specified checks (e.g. 'modernize-*')")
    parser.add_argument("--fix-safe", action="store_true", help="Apply safe modernization fixes (nullptr, redundant string cstr, const-return)")
    parser.add_argument("--json", action="store_true", help="Output raw JSON diagnostics")
    parser.add_argument("--filter", type=str, help="Filter diagnostics by check name pattern")

    args = parser.parse_args()

    files = get_source_files()
    if not files:
        print("No source files found.")
        sys.exit(1)

    if args.fix_safe:
        safe_checks = "modernize-use-nullptr,readability-redundant-string-cstr,readability-const-return-type"
        apply_autofix(safe_checks)
        return

    if args.fix:
        apply_autofix(args.fix)
        return

    # Run analysis
    raw_output = run_clang_tidy_diagnostics(files)
    diagnostics = parse_diagnostics(raw_output)

    if args.filter:
        pattern = re.compile(args.filter)
        diagnostics = [d for d in diagnostics if pattern.search(d["check"])]

    if args.json:
        print(json.dumps(diagnostics, indent=2))
        return

    print_summary_report(diagnostics)
    generate_markdown_report(diagnostics)


if __name__ == "__main__":
    main()
