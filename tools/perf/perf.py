#!/usr/bin/env python3
"""Freesbee's performance measurements (standard library only).

    perf.py measure --build build --out result.json [--runs 5] [--build-seconds N]
        Runs `freesbee-desktop-preview --measure` several times, keeps the median of
        every number, adds binary sizes, the commit and the date.

    perf.py compare baseline.json result.json
        Prints a Markdown table: each metric, the baseline, this run and the
        change. A missing baseline prints this run alone.

Timings on shared CI machines vary a lot, so the numbers are recorded and
compared, never used to fail a build (see the performance notes).
"""
import argparse
import datetime
import json
import os
import statistics
import subprocess
import sys
import tempfile

# Installed files whose size is tracked. Libraries only exist when Mahina and
# FreesbeeUI are built shared; missing files are skipped.
BINARIES = {
    "freesbee-shell": "shell/freesbee-shell",
    "freesbee-calculator": "apps/calculator/freesbee-calculator",
    "freesbee-desktop-preview": "tools/desktop-preview/freesbee-desktop-preview",
    "libFreesbeeUI.so": "ui/libFreesbeeUI.so",
    "libMahina.so": "_deps/mahina-build/libMahina.so",
}

# Metrics renamed since a baseline was stored: the old path is read when the
# new one is missing (the desktop preview was freesbee-preview until 0.46).
RENAMED = {
    "size_kib/freesbee-desktop-preview": "size_kib/freesbee-preview",
}

# Metrics shown by `compare`, in order: (path in the JSON, "/"-separated since
# file names have dots, label, unit).
METRICS = [
    ("startup_ms/app", "Startup: application object", "ms"),
    ("startup_ms/engine", "Startup: QML engine ready", "ms"),
    ("startup_ms/qml", "Startup: QML loaded", "ms"),
    ("startup_ms/first_frame", "Startup: first frame", "ms"),
    ("memory_kib/resident", "Memory: resident", "KiB"),
    ("memory_kib/peak", "Memory: peak", "KiB"),
    ("objects/qobjects", "QObjects", ""),
    ("objects/items", "Visual items", ""),
    ("size_kib/freesbee-shell", "Size: freesbee-shell", "KiB"),
    ("size_kib/freesbee-calculator", "Size: freesbee-calculator", "KiB"),
    ("size_kib/freesbee-desktop-preview", "Size: freesbee-desktop-preview", "KiB"),
    ("size_kib/libFreesbeeUI.so", "Size: libFreesbeeUI.so", "KiB"),
    ("size_kib/libMahina.so", "Size: libMahina.so", "KiB"),
    ("build_s", "Build time", "s"),
]


def git(*args):
    try:
        return subprocess.run(["git", *args], capture_output=True, text=True, check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return ""


def stripped_kib(path):
    """Size without symbols, as a package installs it (ports strip binaries).
    Falls back to the file size when `strip` is missing."""
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, "stripped")
        try:
            subprocess.run(["strip", "-o", out, path], check=True, capture_output=True)
            path = out
        except (OSError, subprocess.CalledProcessError):
            pass
        return round(os.path.getsize(path) / 1024)


def median_of(samples):
    """Median of every number across the samples; other values from the first."""
    first = samples[0]
    if isinstance(first, dict):
        return {k: median_of([s[k] for s in samples if k in s]) for k in first}
    if isinstance(first, (int, float)) and not isinstance(first, bool):
        value = statistics.median(samples)
        return round(value, 2) if isinstance(value, float) else value
    return first


def measure(args):
    preview = os.path.join(args.build, BINARIES["freesbee-desktop-preview"])
    env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
    env.setdefault("XDG_RUNTIME_DIR", tempfile.mkdtemp())
    samples = []
    with tempfile.TemporaryDirectory() as tmp:
        for i in range(args.runs):
            out = os.path.join(tmp, f"run-{i}.json")
            subprocess.run([preview, "--measure", out], env=env, check=True, timeout=120,
                           stdout=subprocess.DEVNULL)
            with open(out) as f:
                samples.append(json.load(f))

    result = median_of(samples)
    result["runs"] = args.runs
    result["size_kib"] = {name: stripped_kib(os.path.join(args.build, path))
                          for name, path in BINARIES.items()
                          if os.path.exists(os.path.join(args.build, path))}
    if args.build_seconds is not None:
        result["build_s"] = args.build_seconds
    result["commit"] = git("rev-parse", "HEAD")
    result["subject"] = git("log", "-1", "--format=%s")
    result["date"] = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")

    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "w") as f:
        json.dump(result, f, indent=2, sort_keys=True)
        f.write("\n")
    print(f"perf: {args.runs} runs, median written to {args.out}")


def lookup(data, path):
    for key in path.split("/"):
        if not isinstance(data, dict) or key not in data:
            return None
        data = data[key]
    return data


def fmt(value, unit):
    if value is None:
        return "–"
    text = f"{value:,.1f}" if isinstance(value, float) else f"{value:,}"
    return f"{text} {unit}".strip()


def compare(args):
    with open(args.result) as f:
        result = json.load(f)
    baseline = None
    if args.baseline and os.path.exists(args.baseline):
        with open(args.baseline) as f:
            baseline = json.load(f)

    print("### Performance\n")
    print(f"{result.get('os', '?')}, Qt {result.get('qt', '?')}, "
          f"median of {result.get('runs', '?')} runs, `{result.get('platform', '?')}` platform.\n")
    if baseline:
        print(f"Compared with `{baseline.get('commit', '?')[:7]}` "
              f"({baseline.get('subject', '')}, {baseline.get('date', '')}).\n")
        print("| Metric | Baseline | This run | Change |")
        print("| --- | ---: | ---: | ---: |")
    else:
        print("No baseline yet: this run starts it.\n")
        print("| Metric | This run |")
        print("| --- | ---: |")
    for path, label, unit in METRICS:
        now = lookup(result, path)
        if now is None:
            continue
        if not baseline:
            print(f"| {label} | {fmt(now, unit)} |")
            continue
        before = lookup(baseline, path)
        if before is None and path in RENAMED:
            before = lookup(baseline, RENAMED[path])
        change = "–"
        if isinstance(before, (int, float)) and before:
            change = f"{(now - before) / before * 100:+.1f}%"
        print(f"| {label} | {fmt(before, unit)} | {fmt(now, unit)} | {change} |")
    print("\nTimings on shared CI machines vary by tens of percent between runs; "
          "memory, counts and sizes are the stable numbers.")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    m = sub.add_parser("measure")
    m.add_argument("--build", default="build")
    m.add_argument("--out", required=True)
    m.add_argument("--runs", type=int, default=5)
    m.add_argument("--build-seconds", type=float)
    c = sub.add_parser("compare")
    c.add_argument("baseline", nargs="?")
    c.add_argument("result")
    args = parser.parse_args()
    measure(args) if args.command == "measure" else compare(args)


if __name__ == "__main__":
    sys.exit(main())
