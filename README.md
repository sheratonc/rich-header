<p align="center">
  <img src="docs/banner.svg" width="100%" alt="rich-header: read the toolchain record that link.exe leaves in every binary">
</p>

<p align="center">
  <a href="https://github.com/sheratonc/rich-header/actions/workflows/ci.yml"><img src="https://github.com/sheratonc/rich-header/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <a href="https://github.com/sheratonc/rich-header/releases/latest"><img src="https://img.shields.io/github/v/release/sheratonc/rich-header?color=e3b341" alt="Latest release"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white" alt="C++17">
  <img src="https://img.shields.io/badge/runs%20on-Windows%20%7C%20Linux%20%7C%20macOS-30363d" alt="Runs on Windows, Linux and macOS">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue" alt="MIT license"></a>
</p>

<p align="center">
  <sub><b>Toolkit:</b> <a href="https://github.com/sheratonc/pe-walker">pe-walker</a> · <a href="https://github.com/sheratonc/pe-diff">pe-diff</a> · <a href="https://github.com/sheratonc/rtti-dump">rtti-dump</a> · <a href="https://github.com/sheratonc/vtable-dump">vtable-dump</a> · <a href="https://github.com/sheratonc/pattern-scan">pattern-scan</a> · <a href="https://github.com/sheratonc/unwind-map">unwind-map</a> · <b>rich-header</b> · <a href="https://github.com/sheratonc/insn-len">insn-len</a> · <a href="https://github.com/sheratonc/clr-meta">clr-meta</a></sub>
</p>

`rich-header` decodes the Rich header, the undocumented block that Microsoft's linker writes between the DOS stub and the PE header of the images it links. The header lists each tool that produced an object in the image (the C and C++ compilers, the assembler, the resource converter, import libraries, the linker itself) with its build number and how many objects it made, all XOR-masked with a checksum of the bytes in front of it. rich-header finds and unmasks it, recomputes the checksum to tell whether the header was edited after linking, names the tools, and prints the MD5 hash that malware analysts use to group binaries built with the same toolchain set-up.

<p align="center">
  <img src="docs/demo.svg" width="632" alt="Animated terminal demo: rich-header lists the toolchain of the x64 fixture DLL, then --hash prints the Rich header hash of four files">
</p>

## Highlights

- **Verified, not just decoded:** the key link.exe stores is a checksum, and rich-header recomputes it. It matches on 7,283 of the 7,284 headers in `System32` and `SysWOW64` (the exception is [explained below](#testing)) and catches the deliberately edited fixture.
- **The hash analysts search for:** `--hash` prints the same MD5 as pefile's `get_rich_header_hash()`; the two agreed on every comparable file in the corpus. MD5 is implemented here and tested against the RFC 1321 test suite.
- **Names only what is known:** 269 product ids are named from a cited public table, and the fixtures confirm the ones MSVC 14.44 emits. Anything else prints as `unknown (0x....)`, never as a guess.
- **Grouped by toolset:** entries are grouped into VS 2015 and later (14.x), VS 2013 (12.x), and so on back to 5.x, so old import libraries and objects stand out.
- **Made for scripts:** `--json` for structured output, several files per run, and a `--hash` mode whose first column goes straight into `sort | uniq -c`.
- **Portable and safe on hostile input:** the PE definitions are portable, with no `<windows.h>`, so it builds for Linux and macOS too; every read is bounds-checked, and the unit tests throw 50,000 randomly damaged headers at the parser.

## Example

Real output for the x64 test fixture in [`tests/fixtures`](tests/fixtures), a DLL linked from a C file, a C++ file, an ml64 file, a resource and an import library made with `lib`:

```console
$ rich-header sample64.dll
Rich header
  offset   : 0x00000080 (136 bytes)
  key      : 0xcdabfdfe
  checksum : 0xcdabfdfe (matches the key)
  md5      : 396534830a158c20249f90c36810fb41
Entries (14)
    comp.id     product              build    count
  VS 2015 and later (14.x)
    0x00ff899e  Cvtres1400           35230        1
    0x0100899e  Export1400           35230        1
    0x01018179  Implib1400           33145        2
    0x01018987  Implib1400           35207        4
    0x0101899e  Implib1400           35230        3
    0x0102899e  Linker1400           35230        1
    0x01038987  Masm1400             35207        2
    0x0103899e  Masm1400             35230        1
    0x01048987  Utc1900_C            35207        7
    0x0104899e  Utc1900_C            35230        1
    0x01058987  Utc1900_CPP          35207       16
    0x0105899e  Utc1900_CPP          35230        1
  VS 2008 (9.x)
    0x00937809  Implib900            30729        4
  No toolset version
    0x00010000  Import0                  0       42
Total: 14 entries, count 86
```

How to read it:

- **Build 35230** is the fixture's own code. The Build Tools folder is `14.44.35207`, but its `cl` reports 19.44.35230 and `ml64`, `cvtres`, `lib` and `link` report 14.44.35230, so one object each from `cl` (C and C++), `ml64` and `cvtres`, the three objects of the `lib`-made import library, and the linker's own entry all carry 35230.
- **Build 35207** entries are objects pulled in from the MSVC runtime libraries in that folder (`msvcrt.lib`, `vcruntime.lib`, `msvcprt.lib`).
- **Implib1400 build 33145** is the Windows SDK's `kernel32.lib`, and **Implib900 build 30729** is the SDK's `ucrt.lib`, whose import objects still carry a Visual Studio 2008 stamp.
- **Import0** has build 0. Adding one function from the `lib`-made import library raised its count from 41 to 42, but it is not the size of the import table: `sample64.dll` imports 34 functions.

Entries are sorted within each group here; `--json` keeps the order of the file. Each product id was checked against the fixtures by reading the `@comp.id` symbol that every MSVC object carries (`dumpbin /symbols`):

| Tool (MSVC 14.44) | Object | `@comp.id` | Product |
|---|---|---|---|
| `cl` on a `.c` file | `sample_c.obj` | `0x0104899e` | Utc1900_C |
| `cl` on a `.cpp` file | `sample_cpp.obj` | `0x0105899e` | Utc1900_CPP |
| `ml64` (and `ml` for x86) | `sample_asm.obj` | `0x0103899e` | Masm1400 |
| `rc`, then `cvtres` | `sample_res.obj` | `0x00ff899e` | Cvtres1400 |
| `lib /def` | the 3 members of `user32.lib` | `0x0101899e` | Implib1400 |
| `lib /def` | `user32.exp`; `link /export` adds the same entry | `0x0100899e` | Export1400 |
| `link` | (the linker itself) | `0x0102899e` | Linker1400 |
| `rustc` | its objects have no `@comp.id` | `0x00000000` | printed as `unknown (0x0000)` |

The edited fixture, `corrupt64.dll`, is `sample64.dll` with the first entry's count raised from 4 to 5 by [`tests/fixtures/corrupt.py`](tests/fixtures/corrupt.py). It still decodes, but the checksum gives it away:

```console
$ rich-header corrupt64.dll
Rich header
  offset   : 0x00000080 (136 bytes)
  key      : 0xcdabfdfe
  checksum : 0xd6e37e8e (MISMATCH: edited after linking)
  md5      : 5b1c5476e42016291e8e73194cb49a35
...
```

Linking the same freestanding Rust program twice shows where the header comes from: with `link.exe` it gets one, holding the linker's entry and comp.id 0 with a count of 2 (rustc hands the linker two object files, neither with a `@comp.id`); with `rust-lld` it gets none. A missing header is a normal state for a PE file, not an error:

```console
$ rich-header rust-lld.exe
no Rich header (other linkers, .NET compilers and old versions of link.exe do not write one)
$ rich-header --hash sample64.dll sample32.dll corrupt64.dll rust-link.exe rust-lld.exe
396534830a158c20249f90c36810fb41  sample64.dll
f5ef5667f528063c2f9ef1700ca2722c  sample32.dll
5b1c5476e42016291e8e73194cb49a35  corrupt64.dll
ade8ad6703406a59216daff504c08352  rust-link.exe
-                                 rust-lld.exe
```

```console
$ rich-header --json rust-link.exe
{
  "file": "rust-link.exe",
  "rich_header": {
    "offset": 128,
    "size": 40,
    "key": "0x8a54475d",
    "checksum": "0x8a54475d",
    "checksum_valid": true,
    "padding_valid": true,
    "md5": "ade8ad6703406a59216daff504c08352",
    "total_count": 3,
    "entries": [
      {"comp_id": "0x00000000", "product_id": 0, "product": null, "toolset": "unknown", "build": 0, "count": 2},
      {"comp_id": "0x0102899e", "product_id": 258, "product": "Linker1400", "toolset": "14.x", "build": 35230, "count": 1}
    ]
  }
}
```

## Install

Download a prebuilt binary for Windows x64, Linux x64 (statically linked) or macOS arm64 from the [latest release](https://github.com/sheratonc/rich-header/releases/latest), or build from source with CMake 3.15+ and any C++17 compiler (MSVC, MinGW-w64, GCC, Clang):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release      # optional: run the test suite
```

## Usage

```text
rich-header [--json | --hash] [--color auto|always|never] <file>...
```

| Flag | Effect |
|---|---|
| `--hash` | One line per file: the MD5 of the decoded header, then the file name. A file without a header gets `-`. |
| `--json` | JSON output: an object for one file, an array for several. Entries keep the order of the file, and the output is never colored. |
| `--color WHEN` | `auto` (default) colors output only on a terminal; `always` and `never` force it. Setting `NO_COLOR` turns colors off. |
| `--help`, `-h` | Print the usage line. |

With several files, the default view introduces each one with `==> name <==`.

Exit status is `0` when every file was read, which includes files without a Rich header and files whose checksum does not match; `1` if any file is unreadable, is not a PE file, or has a `Rich` marker that cannot be decoded; and `2` for a usage error. A file without a header prints `no Rich header`, `-` with `--hash` and `"rich_header": null` with `--json`; the `no-rich`, `hash` and `json-many` golden tests pin that down.

## How it works

<p align="center">
  <img src="docs/how-it-works.svg" width="100%" alt="The Rich header of sample64.dll: its place in the file, its masked and decoded dwords, and the checksum that equals its key">
</p>

1. Read `e_lfanew` from the DOS header and check for the `PE\0\0` signature there.
2. Scan backwards from `e_lfanew`, four bytes at a time, for `Rich`. The dword after it is the key.
3. Walk backwards from `Rich` to the dword that XORs with the key to `DanS`. The three dwords after `DanS` should decode to zero (they are the key itself; anything else is reported); the rest decode to `(comp.id, count)` pairs, where comp.id is `(product id << 16) | build`.
4. Recompute the checksum: start with the file offset of `DanS`; add every byte before it, zero-extended to 32 bits and rotated left by its offset, skipping `e_lfanew` at `0x3c`–`0x3f`; add every comp.id rotated left by `count % 32`; all mod 2<sup>32</sup>. link.exe stores the result as the key, so the two differ if the entries or the DOS header and stub were changed afterwards. Skipping `e_lfanew` matters: with the skip, 7,283 corpus headers match; without it, none do.
5. **The hash** is the MD5 of the decoded bytes from the start of `DanS` up to, but not including, `Rich`: `DanS`, the 12 zero bytes of padding, then 8 bytes per entry (comp.id, count, little-endian), 16 + 8n bytes in all (128 for `sample64.dll`). pefile 2024.8.26's `get_rich_header_hash()` hashes the decoded bytes from file offset `0x80` up to the first `Rich` after it, which is the same thing whenever `DanS` is at `0x80`, and link.exe puts it there with its default DOS stub. A third-party write-up describes VirusTotal's `rich_pe_header_hash` search as the same MD5; that was not checked against VirusTotal.

## What it covers

| Part | Details |
|---|---|
| Finding the header | a dword-aligned `Rich` between the DOS header and `e_lfanew`, its key, and the `DanS` that decodes with it |
| Validation | the checksum against the key, the three padding dwords, and the size of the space between the markers |
| Entries | comp.id, product id, build number and count for each, plus the totals |
| Product names | 269 ids, `0x0001`–`0x010e` except `0x00e3`, from the `prodids.py` table of [kirschju/richheader](https://github.com/kirschju/richheader), cross-checked against the fixtures for the ids MSVC 14.44 emits |
| Toolset families | the major tools version in each name (compilers carry their own version, so Utc1900 is 14.x and Utc1800 is 12.x), with Microsoft's Visual Studio name for that version from [C++ compiler versioning](https://learn.microsoft.com/en-us/cpp/overview/compiler-versions) |
| Output | text, `--json`, `--hash`, several files per run, colors |

Not covered yet:

- Build numbers are printed, not mapped to Visual Studio releases (35207 is a 14.44 build, but the tool does not say so).
- Product ids without a confirmed name print as unknown: `0x0000` (which link.exe uses for objects without a `@comp.id`, as the Rust fixture shows), `0x00e3` (the source table assigns its name to `0x00d3` by mistake), and anything above `0x010e`. None above `0x010e` appear in the corpus.
- Only the header right before the PE header is read. A header that is not dword-aligned, or one inside an image embedded in the DOS stub, is not found.
- The checksum cannot spot a header copied from another link.exe binary with the same DOS stub and header offset: `e_lfanew` is left out, so such a transplant still validates. Nor does the tool check the header against the rest of the binary (imports, code, debug info), which is what it would take to catch a forged header that keeps a valid checksum.
- No editing, stripping or rewriting of headers.

## Testing

- **Unit tests:** [`tests/test_rich.cpp`](tests/test_rich.cpp) runs the RFC 1321 test suite for MD5 (also with the input split at every offset), the checksum on a hand-built header, every way `parse()` can reject a header, the product table and toolset families, and 50,000 seeded random mutations and truncations of `sample64.dll`'s header region (30,958 still decode, 13,419 have no header, 5,623 are malformed), checking 191,794 invariants such as staying inside the buffer.
- **Golden tests:** `ctest` runs 17 more tests that compare stdout and stderr byte for byte with [`tests/expected`](tests/expected), and the exit code, for the x64 and x86 fixtures, the edited one, both Rust builds, JSON, `--hash`, several files, colors and usage errors. The fixtures are built from source with [`tests/fixtures/build.cmd`](tests/fixtures/build.cmd) using `/Brepro`; building them twice gives byte-identical files.
- **Corpus:** [`ci/corpus.py`](ci/corpus.py) ran the tool over every `*.dll` and `*.exe` in `System32` and `SysWOW64` and every `*.sys` in `System32\drivers` on Windows 11 build 26300, recomputed every checksum in Python, and compared every result with pefile 2024.8.26:

  | | Files |
  |---|--:|
  | Scanned (3,559 + 603 + 428 in `System32`, 2,421 + 310 in `SysWOW64`) | 7,321 |
  | PE files (the other 6 are 16-bit NE DLLs in `SysWOW64`) | 7,315 |
  | With a Rich header (71,501 entries) | 7,284 |
  | Checksum matches the key | 7,283 |
  | Checksum mismatch | 1 |
  | Without a Rich header | 31 |
  | Same entries and MD5 as pefile | 7,283 |
  | Crashes or hangs | 0 |

  The headers use 100 distinct product ids; the only one without a name is `0x0000`, in 3,806 files. None were malformed and none had non-zero padding. The run took under 10 seconds, and an AddressSanitizer build (MSVC `/fsanitize=address`) gave the same results with no reports.

  The **mismatch** is `tcblaunch.exe`. Its DOS stub area holds a second PE image (`0x40`–`0x2d17`) with a valid Rich header of its own, and its DOS header carries an `MLES` signature at `0x24`; the outer header, at `0x2d20`, does not match its key, so that area was changed after the outer image was linked (zeroing the `MLES` bytes alone does not restore the checksum). It is also the one header that does not start at `0x80`. pefile, which always decodes from `0x80` to the first `Rich`, returns 64 bytes of the embedded image's DOS stub followed by the embedded image's header, with a warning that it is not in Microsoft format; the script counts the file as not comparable.

  The **31 without a header** are 17 .NET assemblies, 12 DLLs whose linker version is 5.2 or older (`mfc40.dll`, `msvbvm60.dll` and others), and 2 with exactly the layout of the `rust-lld.exe` fixture: the same 56-byte DOS stub, `e_lfanew` 0x78 and linker version 14.0. MinGW, Go and Delphi binaries are expected to have none either, but none were tested.
- **Builds:** MSVC 14.44 with `/W4 /permissive-`, x64 and x86, with no warnings, and all 18 tests passing in both. CI builds and tests on Windows (MSVC), Linux (GCC) and macOS (Clang) on every push, plus a MinGW-w64 cross-build.
- **Pictures:** the terminal text and the numbers in [`docs`](docs) are rendered from the tool's output and the fixture's bytes by [`docs/make_docs.py`](docs/make_docs.py), not typed in.

## See also

- [pe-walker](https://github.com/sheratonc/pe-walker) prints the rest of the headers, the sections and the imports.
- [rtti-dump](https://github.com/sheratonc/rtti-dump) and [vtable-dump](https://github.com/sheratonc/vtable-dump) recover C++ classes from MSVC binaries.

## References

- [kirschju/richheader](https://github.com/kirschju/richheader), `prodids.py`: the product id names.
- G. D. Webster, B. Kolosnjaji, C. von Pentz, J. Kirsch, Z. D. Hanif, A. Zarras, C. Eckert, *Finding the Needle: A Study of the PE32 Rich Header and Respective Malware Triage*, DIMVA 2017.
- Daniel Pistelli, *Microsoft's Rich Signature (undocumented)*, 2008: the markers, the mask and the checksum.
- Microsoft, [C++ compiler versioning](https://learn.microsoft.com/en-us/cpp/overview/compiler-versions): tools versions and Visual Studio releases.
- [pefile](https://github.com/erocarrera/pefile), `PE.get_rich_header_hash()`.

## License

MIT, see [LICENSE](LICENSE).
