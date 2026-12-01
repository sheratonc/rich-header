#!/usr/bin/env python3
"""Runs rich-header over a corpus of PE files and checks every result.

    python ci/corpus.py <rich-header> [--report report.json] [pattern ...]

The default patterns are the Windows system binaries:

    C:\\Windows\\System32\\*.dll   C:\\Windows\\System32\\*.exe
    C:\\Windows\\System32\\drivers\\*.sys
    C:\\Windows\\SysWOW64\\*.dll   C:\\Windows\\SysWOW64\\*.exe

The tool runs on batches of files with --json and a timeout. A batch that
crashes, hangs or prints something that is not JSON is re-run one file at
a time, so the culprit is named. For every file the script then checks:

    checksum  the checksum, recomputed here independently of the C++ code
    pefile    if the pefile package is installed: the same header found
              (or not), the same (comp.id, count) pairs, and
              get_rich_header_hash() equal to the tool's md5. pefile always
              decodes from offset 0x80, so headers that start elsewhere are
              counted as not comparable instead.

and it counts headers, checksum matches and mismatches, headers whose
"DanS" is not at 0x80, and product ids the tool has no name for. The exit
status is 1 if anything crashed, hung, or disagreed.
"""

import argparse
import collections
import glob
import json
import os
import struct
import subprocess
import sys
import time

DEFAULT_PATTERNS = [
    r"C:\Windows\System32\*.dll",
    r"C:\Windows\System32\*.exe",
    r"C:\Windows\System32\drivers\*.sys",
    r"C:\Windows\SysWOW64\*.dll",
    r"C:\Windows\SysWOW64\*.exe",
]
BATCH = 100
BATCH_TIMEOUT = 120  # seconds
FILE_TIMEOUT = 10

try:
    import pefile  # optional cross-check
except ImportError:
    pefile = None


def rol32(value, shift):
    shift %= 32
    return ((value << shift) | (value >> (32 - shift))) & 0xFFFFFFFF if shift else value


def checksum(data, offset, entries):
    """The Rich header checksum, written from the description in the README."""
    total = offset
    for i in range(offset):
        if 0x3C <= i < 0x40:
            continue
        total += rol32(data[i], i)
    for comp_id, count in entries:
        total += rol32(comp_id, count)
    return total & 0xFFFFFFFF


def run(tool, files, timeout):
    """Returns (results, problem); problem is None if the run was clean."""
    try:
        proc = subprocess.run([tool, "--json", *files], capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return None, "hang"
    if proc.returncode not in (0, 1):
        return None, f"exit code {proc.returncode:#x}"
    try:
        out = json.loads(proc.stdout.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as e:
        return None, f"bad JSON: {e}"
    results = out if isinstance(out, list) else [out]
    if len(results) != len(files):
        return None, f"{len(results)} results for {len(files)} files"
    return results, None


def pefile_view(path):
    """(found, [(comp.id, count)], md5) as pefile sees it, or None if pefile rejects the file."""
    try:
        pe = pefile.PE(path, fast_load=True)
    except Exception:
        return None
    try:
        rich = pe.parse_rich_header()
        if not rich:
            return False, [], ""

        class RichHeader:  # what PE.full_load() stores
            pass

        pe.RICH_HEADER = RichHeader()
        for key in ("checksum", "values", "key", "raw_data", "clear_data"):
            setattr(pe.RICH_HEADER, key, rich.get(key))
        values = rich["values"]
        pairs = [(values[i], values[i + 1]) for i in range(0, len(values) - 1, 2)]
        return True, pairs, pe.get_rich_header_hash()
    finally:
        pe.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("tool")
    parser.add_argument("patterns", nargs="*", default=DEFAULT_PATTERNS)
    parser.add_argument("--report", help="write per-file results to this JSON file")
    args = parser.parse_args()
    args.tool = os.path.abspath(args.tool)

    files = []
    for pattern in args.patterns:
        files += sorted(p for p in glob.glob(pattern) if os.path.isfile(p))
    print(f"{len(files)} files from {len(args.patterns)} pattern(s)")

    started = time.time()
    results, problems = {}, {}
    for start in range(0, len(files), BATCH):
        batch = files[start:start + BATCH]
        out, problem = run(args.tool, batch, BATCH_TIMEOUT)
        if problem is None:
            results.update(zip(batch, out))
            continue
        for path in batch:  # find the file that caused it
            out, problem = run(args.tool, [path], FILE_TIMEOUT)
            if problem is None:
                results[path] = out[0]
            else:
                problems[path] = problem
    elapsed = time.time() - started

    stats = collections.Counter()
    errors = collections.Counter()
    unknown_ids = collections.Counter()      # product id -> files
    product_ids = collections.Counter()      # product id -> files
    mismatches, disagreements, odd_offsets = [], [], []
    for path, r in results.items():
        if "error" in r:
            errors[r["error"].split(" (")[0].split(":")[0]] += 1
            stats["error"] += 1
            if r["error"].startswith("malformed"):
                disagreements.append((path, "tool reports a malformed header: " + r["error"]))
            continue
        stats["pe"] += 1
        h = r["rich_header"]
        if h is None:
            stats["absent"] += 1
        else:
            stats["rich"] += 1
            entries = [(int(e["comp_id"], 16), e["count"]) for e in h["entries"]]
            stats["entries"] += len(entries)
            if h["offset"] != 0x80:
                odd_offsets.append((path, h["offset"]))
            with open(path, "rb") as f:
                ours = checksum(f.read(h["offset"]), h["offset"], entries)
            if ours != int(h["checksum"], 16):
                disagreements.append((path, f"checksum: tool {h['checksum']}, script {ours:#010x}"))
            if h["checksum_valid"]:
                stats["checksum ok"] += 1
            else:
                stats["checksum mismatch"] += 1
                mismatches.append((path, h["key"], h["checksum"]))
            if not h["padding_valid"]:
                stats["padding not zero"] += 1
            for pid in {e["product_id"] for e in h["entries"]}:
                product_ids[pid] += 1
            for pid in {e["product_id"] for e in h["entries"] if e["product"] is None}:
                unknown_ids[pid] += 1

        if pefile is not None:
            view = pefile_view(path)
            if view is None:
                stats["pefile rejects"] += 1
                continue
            stats["pefile compared"] += 1
            found, pairs, digest = view
            if found != (h is not None):
                disagreements.append((path, f"pefile found={found}, tool found={h is not None}"))
            elif found and h["offset"] != 0x80:
                # pefile decodes from 0x80 up to the first "Rich" after it,
                # so it only describes headers that start there.
                stats["pefile not comparable"] += 1
            elif found:
                if pairs != entries:
                    disagreements.append((path, "pefile decodes different entries"))
                elif digest != h["md5"]:
                    disagreements.append((path, f"md5: pefile {digest}, tool {h['md5']}"))
                else:
                    stats["pefile agrees (header)"] += 1
            else:
                stats["pefile agrees (no header)"] += 1

    print(f"ran in {elapsed:.1f} s; crashes or hangs: {len(problems)}")
    for path, problem in problems.items():
        print(f"  {problem}: {path}")
    print(f"PE files: {stats['pe']}, not analysed: {stats['error']} {dict(errors)}")
    print(f"with a Rich header: {stats['rich']} ({stats['entries']} entries), without: {stats['absent']}")
    print(f"checksum matches: {stats['checksum ok']}, mismatches: {stats['checksum mismatch']}, "
          f"padding not zero: {stats['padding not zero']}")
    for path, key, computed in mismatches:
        print(f"  mismatch: key {key}, computed {computed}: {path}")
    print(f"'DanS' not at 0x80: {len(odd_offsets)}")
    for path, offset in odd_offsets[:20]:
        print(f"  {offset:#x}: {path}")
    print(f"distinct product ids: {len(product_ids)}, unknown to the tool: {len(unknown_ids)}")
    for pid, n in sorted(unknown_ids.items()):
        print(f"  unknown product id {pid:#06x} in {n} file(s)")
    if pefile is not None:
        print(f"pefile {pefile.__version__}: compared {stats['pefile compared']}, "
              f"agrees on {stats['pefile agrees (header)']} headers and "
              f"{stats['pefile agrees (no header)']} files without one, rejects {stats['pefile rejects']}, "
              f"not comparable ('DanS' not at 0x80) {stats['pefile not comparable']}")
    else:
        print("pefile not installed: skipped the pefile cross-check")
    print(f"disagreements: {len(disagreements)}")
    for path, what in disagreements[:50]:
        print(f"  {what}: {path}")

    if args.report:
        with open(args.report, "w", encoding="utf-8") as f:
            json.dump({"results": results, "problems": problems,
                       "product_ids": {f"{k:#06x}": v for k, v in sorted(product_ids.items())}}, f, indent=1)
    return 1 if problems or disagreements else 0


if __name__ == "__main__":
    sys.exit(main())
