#!/usr/bin/env python3
"""Renders docs/banner.svg, docs/demo.svg and docs/how-it-works.svg.

    python docs/make_docs.py <path to the built rich-header>

Nothing in the pictures is typed in by hand: the terminal text is the
tool's own output for the committed fixtures (run with --color=always, and
colored the way its ANSI escapes ask), and the diagram's numbers are read
from tests/fixtures/sample64.dll and recomputed here.
"""

import re
import struct
import subprocess
import sys
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FIXTURES = ROOT / "tests" / "fixtures"
DOCS = ROOT / "docs"

FONT = ("ui-monospace, 'JetBrains Mono', 'Cascadia Code', SFMono-Regular, "
        "Consolas, 'Liberation Mono', Menlo, monospace")
BG, BAR_BG, BORDER = "#0d1117", "#161b22", "#30363d"
FG, MUTED, DIM = "#e6edf3", "#8b949e", "#6e7681"
GOLD = "#e3b341"  # rich-header's accent color

# SGR code -> color, as a dark terminal theme shows them.
SGR = {"2": DIM, "31": "#ff7b72", "32": "#7ee787", "33": GOLD, "34": "#79c0ff",
       "35": "#d2a8ff", "36": "#56d4dd"}


def run(tool, *args):
    out = subprocess.run([tool, "--color=always", *args], cwd=FIXTURES, capture_output=True, check=False)
    return out.stdout.decode("utf-8").replace("\r\n", "\n").rstrip("\n").split("\n")


def spans(line):
    """Splits a line with ANSI escapes into (text, color, bold) runs."""
    runs, color, bold = [], FG, False
    for part in re.split(r"(\x1b\[[0-9;]*m)", line):
        m = re.fullmatch(r"\x1b\[([0-9;]*)m", part)
        if m:
            for code in m.group(1).split(";"):
                if code in ("", "0"):
                    color, bold = FG, False
                elif code == "1":
                    bold = True
                elif code in SGR:
                    color = SGR[code]
        elif part:
            runs.append((part, color, bold))
    return runs


def plain(line):
    return re.sub(r"\x1b\[[0-9;]*m", "", line)


def tspans(line, recolor=None):
    out = []
    for text, color, bold in spans(line):
        if recolor:
            color = recolor.get(color, color)
        weight = ' font-weight="700"' if bold else ""
        out.append(f'<tspan fill="{color}"{weight}>{escape(text)}</tspan>')
    return "".join(out)


# ---- demo.svg: an animated terminal session --------------------------------

def demo(tool):
    session = [
        ("rich-header sample64.dll", run(tool, "sample64.dll")),
        ("rich-header --hash sample64.dll corrupt64.dll rust-link.exe rust-lld.exe",
         run(tool, "--hash", "sample64.dll", "corrupt64.dll", "rust-link.exe", "rust-lld.exe")),
    ]
    size, cw, lh = 13.2, 7.95, 19.5
    pad_x, pad_top, pad_bottom, bar = 22, 18, 20, 36
    lines = []
    for command, output in session:
        lines.append("$ " + command)
        lines += output
    cols = max(len(plain(l)) for l in lines)
    width = pad_x * 2 + cols * cw
    rows = len(lines) + 1
    height = bar + pad_top + rows * lh + pad_bottom

    css = [
        f"text {{ font-family: {FONT}; font-size: {size}px; }}",
        ".l { opacity: 0; animation: show 0.01s steps(1, end) forwards; }",
        "@keyframes show { to { opacity: 1; } }",
        "@keyframes hide { to { opacity: 0; } }",
        ".cursor { animation: blink 1.06s step-end infinite; }",
        "@keyframes blink { 50% { opacity: 0; } }",
    ]
    body, t = [], 0.6
    for i, line in enumerate(lines):
        y = bar + pad_top + (i + 1) * lh - 5
        n = len(plain(line))
        length = f' textLength="{n * cw:.1f}" lengthAdjust="spacing"' if n else ""
        if line.startswith("$ "):
            command = line[2:]
            typing = min(1.8, max(0.4, len(command) * 0.03))
            css.append(f"@keyframes type{i} {{ to {{ transform: translateX({len(command) * cw:.1f}px); }} }}")
            css.append(f".ty{i} {{ animation: type{i} {typing:.2f}s steps({len(command)}, end) {t:.2f}s both; }}")
            css.append(f".cu{i} {{ animation: hide 0.01s steps(1, end) {t + typing:.2f}s forwards; }}")
            x0 = pad_x + 2 * cw
            text = (f'<text x="{pad_x}" y="{y:.1f}"{length} xml:space="preserve">'
                    f'<tspan fill="#7ee787" font-weight="700">$ </tspan>'
                    f'<tspan fill="{FG}" font-weight="700">{escape(command)}</tspan></text>')
            body.append(
                f'<g class="l" style="animation-delay: {t:.2f}s">{text}<g class="ty{i}">'
                f'<rect class="cover" x="{x0:.1f}" y="{y - lh + 5:.1f}" width="{width - x0:.1f}" height="{lh}" fill="{BG}"/>'
                f'<rect class="cu{i} cover" x="{x0:.1f}" y="{y - lh + 8:.1f}" width="{cw:.1f}" height="{lh - 5}" fill="{FG}" opacity="0.85"/>'
                f"</g></g>")
            t += typing + 0.45
        else:
            body.append(f'<text x="{pad_x}" y="{y:.1f}"{length} class="l" style="animation-delay: {t:.2f}s" '
                        f'xml:space="preserve">{tspans(line)}</text>')
            t += 0.05
            if i + 1 < len(lines) and lines[i + 1].startswith("$ "):
                t += 0.7
    y = bar + pad_top + rows * lh - 5
    body.append(f'<g class="l" style="animation-delay: {t:.2f}s"><text x="{pad_x}" y="{y:.1f}">'
                f'<tspan fill="#7ee787" font-weight="700">$</tspan></text>'
                f'<rect class="cursor" x="{pad_x + 2 * cw:.1f}" y="{y - lh + 8:.1f}" width="{cw:.1f}" height="{lh - 5}" fill="{FG}" opacity="0.85"/></g>')
    css.append('@media (prefers-reduced-motion: reduce) { .l { animation: none; opacity: 1; } .cover { display: none; } '
               'g[class^="ty"], .cursor { animation: none; } }')
    dots = "".join(f'<circle cx="{20 + k * 18}" cy="{bar / 2}" r="5.5" fill="{c}"/>'
                   for k, c in enumerate(["#ff5f57", "#febc2e", "#28c840"]))
    title = "rich-header: the toolchain behind a DLL"
    nl = "\n  "
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="{width:.0f}" height="{height:.0f}" viewBox="0 0 {width:.1f} {height:.1f}" role="img" aria-label="{title}">
  <style>
    {(nl + "  ").join(css)}
  </style>
  <rect x="0.75" y="0.75" width="{width - 1.5:.1f}" height="{height - 1.5:.1f}" rx="12" fill="{BG}" stroke="{BORDER}" stroke-width="1.5"/>
  <path d="M0.75 {bar}V12.75a12 12 0 0 1 12-12h{width - 25.5:.1f}a12 12 0 0 1 12 12V{bar}z" fill="{BAR_BG}"/>
  <line x1="0.75" y1="{bar}" x2="{width - 0.75:.1f}" y2="{bar}" stroke="{BORDER}"/>
  {dots}
  <text x="{width / 2:.1f}" y="{bar / 2 + 4.5}" text-anchor="middle" fill="{MUTED}" font-size="12">{title}</text>
  {nl.join(body)}
</svg>
"""


# ---- banner.svg ------------------------------------------------------------

def banner(tool):
    output = run(tool, "sample64.dll")
    shown = output[:14]  # the header block and the first entries
    recolor = {FG: "#c9d1d9", DIM: "#6e7681", "#56d4dd": "#79c0ff"}
    rows = []
    for k, line in enumerate(shown):
        n = len(plain(line))
        length = f' textLength="{n * 7.1:.1f}" lengthAdjust="spacing"' if n else ""
        rows.append(f'<text x="650" y="{96 + 15.2 * k:.1f}" class="mono r r{k}" font-size="11.8"{length} '
                    f'xml:space="preserve">{tspans(line, recolor)}</text>')
    delays = " ".join(f".r{k} {{ animation-delay: {0.5 + 0.09 * k:.2f}s; }}" for k in range(len(shown)))
    chips = [("C++17", "#f34b7d", 84, 64), ("Windows", "#79c0ff", 104, 158), ("Linux", "#fcc624", 88, 272),
             ("macOS", "#c9d1d9", 88, 370)]
    chip_svg = "\n  ".join(
        f'<g transform="translate({x} 266)"><rect width="{w}" height="30" rx="15" fill="#161b22" stroke="#30363d"/>'
        f'<circle cx="18" cy="15" r="5" fill="{c}"/><text x="31" y="20" class="mono" font-size="14" fill="#c9d1d9">{t}</text></g>'
        for t, c, w, x in chips)
    nl = "\n  "
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="340" viewBox="0 0 1200 340" role="img" aria-labelledby="title desc">
  <title id="title">rich-header</title>
  <desc id="desc">Read the toolchain record that link.exe leaves in every binary.</desc>
  <style>
    .mono {{ font-family: {FONT}; }}
    .r {{ opacity: 0; animation: show 0.25s ease-out forwards; }}
    @keyframes show {{ to {{ opacity: 1; }} }}
    {delays}
    @keyframes blink {{ 0%, 49% {{ opacity: 1; }} 50%, 100% {{ opacity: 0; }} }}
    .cursor {{ animation: blink 1.1s step-end infinite; }}
    @media (prefers-reduced-motion: reduce) {{ .r {{ animation: none; opacity: 1; }} .cursor {{ animation: none; }} }}
  </style>
  <defs>
    <clipPath id="card"><rect width="1200" height="340" rx="16"/></clipPath>
    <pattern id="dots" width="22" height="22" patternUnits="userSpaceOnUse"><circle cx="2" cy="2" r="1" fill="#21262d"/></pattern>
    <radialGradient id="glow" cx="250" cy="150" r="420" gradientUnits="userSpaceOnUse">
      <stop offset="0" stop-color="{GOLD}" stop-opacity="0.14"/><stop offset="1" stop-color="{GOLD}" stop-opacity="0"/>
    </radialGradient>
    <linearGradient id="edge" x1="0" x2="1"><stop offset="0" stop-color="{GOLD}"/><stop offset="0.6" stop-color="{GOLD}" stop-opacity="0.35"/><stop offset="1" stop-color="{GOLD}" stop-opacity="0"/></linearGradient>
  </defs>
  <g clip-path="url(#card)">
    <rect width="1200" height="340" fill="#0d1117"/>
    <rect width="1200" height="340" fill="url(#dots)"/>
    <rect width="1200" height="340" fill="url(#glow)"/>
    <rect width="1200" height="3" fill="url(#edge)"/>
  </g>
  <rect x="0.75" y="0.75" width="1198.5" height="338.5" rx="15.5" fill="none" stroke="#30363d" stroke-width="1.5"/>
  <text x="64" y="92" class="mono" font-size="13.5" letter-spacing="2.2" fill="{GOLD}">MSVC RICH HEADER · TOOLCHAIN RECORD</text>
  <text x="61" y="168" class="mono" font-size="64" font-weight="700" fill="#e6edf3">rich-header</text>
  <text x="64" y="212" class="mono" font-size="19" fill="#8b949e">Read the toolchain record that</text>
  <text x="64" y="240" class="mono" font-size="19" fill="#8b949e">link.exe leaves in every binary.<tspan class="cursor" fill="{GOLD}"> &#9608;</tspan></text>
  {chip_svg}
  <rect x="628" y="30" width="536" height="282" rx="10" fill="#010409" stroke="#21262d" stroke-width="1.5"/>
  <text x="650" y="57" class="mono" font-size="12.5"><tspan fill="#7ee787">$</tspan><tspan fill="#8b949e"> rich-header sample64.dll</tspan></text>
  <line x1="628" y1="72" x2="1164" y2="72" stroke="#21262d" stroke-width="1.5"/>
  {nl.join(rows)}
</svg>
"""


# ---- how-it-works.svg --------------------------------------------------------

def rol32(v, n):
    n %= 32
    return ((v << n) | (v >> (32 - n))) & 0xFFFFFFFF if n else v


def how_it_works(tool):
    data = (FIXTURES / "sample64.dll").read_bytes()
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    rich = data.rfind(b"Rich", 0x40, e_lfanew)
    key = struct.unpack_from("<I", data, rich + 4)[0]
    dans = rich - 4
    while struct.unpack_from("<I", data, dans)[0] ^ key != 0x536E6144:
        dans -= 4
    dword = lambda off: struct.unpack_from("<I", data, off)[0]
    entries = [(dword(o) ^ key, dword(o + 4) ^ key) for o in range(dans + 16, rich, 8)]
    stub_sum = sum(rol32(data[i], i) for i in range(dans) if not 0x3C <= i < 0x40) & 0xFFFFFFFF
    entry_sum = sum(rol32(c, n) for c, n in entries) & 0xFFFFFFFF
    total = (dans + stub_sum + entry_sum) & 0xFFFFFFFF
    assert total == key, "the fixture's checksum should match its key"

    # Names and the md5 come from the tool itself.
    out = [plain(l) for l in run(tool, "sample64.dll")]
    names = {}
    for line in out:
        m = re.match(r"\s+(0x[0-9a-f]{8})\s+(\S+(?: \(0x[0-9a-f]{4}\))?)\s+(\d+)\s+(\d+)$", line)
        if m:
            names[int(m.group(1), 16)] = m.group(2)
    md5 = next(l.split(":")[1].strip() for l in out if l.strip().startswith("md5"))
    size_of_headers = struct.unpack_from("<I", data, e_lfanew + 24 + 60)[0]

    W, H = 1200, 600
    s = []
    add = s.append
    def text(x, y, t, size=12, fill=MUTED, anchor="start", weight=None, cls=None, extra=""):
        w = f' font-weight="{weight}"' if weight else ""
        c = f' class="{cls}"' if cls else ""
        add(f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}" text-anchor="{anchor}"{w}{c}{extra} xml:space="preserve">{escape(t)}</text>')

    text(40, 48, f"HOW THE RICH HEADER WORKS · sample64.dll", 13, GOLD, extra=' letter-spacing="2"')
    text(40, 76, "Real bytes from the test fixture. Every dword before “Rich” is XORed with the key, "
                 "and the key is a checksum of everything before it.", 13)

    # The file's headers drawn to scale.
    x0, x1, top, hgt = 40, 1160, 104, 40
    scale = (x1 - x0) / size_of_headers
    blocks = [(0, 0x40, "DOS header", DIM), (0x40, dans, "DOS stub", "#79c0ff"),
              (dans, rich + 8, "Rich header", GOLD), (e_lfanew, size_of_headers, "PE header, section table, padding", "#7ee787")]
    gap0, gap1 = x0 + (rich + 8) * scale, x0 + e_lfanew * scale
    add(f'<rect x="{gap0:.1f}" y="{top}" width="{gap1 - gap0:.1f}" height="{hgt}" fill="url(#hatch)" stroke="{BORDER}"/>')
    for k, (a, b, label, color) in enumerate(blocks):
        bx, bw = x0 + a * scale, (b - a) * scale
        add(f'<rect class="fade" style="animation-delay: {0.15 * k:.2f}s" x="{bx:.1f}" y="{top}" width="{bw:.1f}" height="{hgt}" '
            f'fill="{color}" fill-opacity="{0.85 if color != DIM else 0.6}" stroke="{BG}"/>')
        text(f"{bx + bw / 2:.1f}", top + 25, label, 11.5 if bw > 90 else 10, BG, "middle", 700)
        text(f"{bx + 2:.1f}", top + hgt + 14, f"{a:#x}", 10, DIM)
    text(x1, top + hgt + 14, f"{size_of_headers:#x}", 10, DIM, "end")
    text(x0, top - 8, f"first {size_of_headers:#x} bytes of the file (SizeOfHeaders), to scale", 10.5, DIM)

    # Zoom lines from the Rich block to the table.
    rx0, rx1 = x0 + dans * scale, x0 + (rich + 8) * scale
    add(f'<path d="M{rx0:.1f},{top + hgt} L40,196 M{rx1:.1f},{top + hgt} L700,196" fill="none" stroke="{GOLD}" stroke-opacity="0.35" stroke-dasharray="3 3"/>')

    # The dwords, stored and decoded.
    ty, rh = 222, 21
    add(f'<rect x="40" y="196" width="660" height="{rh * 14 + 40}" rx="8" fill="{BAR_BG}" stroke="{BORDER}"/>')
    for x, label in ((56, "offset"), (130, "stored"), (236, "^ key"), (342, "decoded"), (448, "meaning")):
        text(x, ty, label, 10.5, DIM)
    rows = [(dans, dword(dans), dword(dans) ^ key, '"DanS"', "start marker", GOLD),
            (dans + 4, dword(dans + 4), 0, "0, 0, 0", "3 padding dwords (the key itself)", MUTED)]
    shown = list(range(3)) + [None] + [len(entries) - 1]
    for k in shown:
        if k is None:
            rows.append(None)
            continue
        off = dans + 16 + 8 * k
        comp, count = entries[k]
        name = names.get(comp, "?")
        rows.append((off, dword(off), comp, f"{comp:#010x}", f"comp.id: {name}, build {comp & 0xFFFF}", FG))
        rows.append((off + 4, dword(off + 4), count, str(count), "count", MUTED))
    rows.append((rich, dword(rich), None, '"Rich"', "end marker, not masked", GOLD))
    rows.append((rich + 4, key, None, f"{key:#010x}", "the key: XOR mask and checksum", GOLD))
    y = ty + 22
    for k, row in enumerate(rows):
        delay = f"{0.5 + 0.06 * k:.2f}s"
        if row is None:
            text(56, y, f"... {len(entries) - 4} more entries ...", 11.5, DIM, cls="fade", extra=f' style="animation-delay: {delay}"')
            y += rh
            continue
        off, stored, _, decoded, meaning, color = row
        g = f' style="animation-delay: {delay}"'
        text(56, y, f"{off:#06x}", 11.5, DIM, cls="fade", extra=g)
        text(130, y, f"{stored:#010x}", 11.5, "#79c0ff", cls="fade", extra=g)
        if row[2] is not None:
            text(236, y, "→", 11.5, DIM, cls="fade", extra=g)
        text(342, y, decoded, 11.5, color, cls="fade", extra=g)
        text(448, y, meaning, 11.5, MUTED, cls="fade", extra=g)
        y += rh

    # The checksum, with the fixture's real partial sums.
    cx, cy = 740, 196
    add(f'<rect x="{cx}" y="{cy}" width="420" height="214" rx="8" fill="{BAR_BG}" stroke="{GOLD}"/>')
    add(f'<rect x="{cx}" y="{cy}" width="420" height="28" rx="8" fill="{GOLD}" fill-opacity="0.14"/>')
    text(cx + 14, cy + 19, "The checksum (= the key)", 12, FG, weight=700)
    lines = [
        ("offset of “DanS”", f"{dans:#010x}"),
        (f"+ bytes 0..{dans - 1:#x}, each rotated left", f"{stub_sum:#010x}"),
        ("  by its offset; e_lfanew skipped", ""),
        ("+ each comp.id rotated left", f"{entry_sum:#010x}"),
        ("  by its count", ""),
    ]
    yy = cy + 52
    for label, value in lines:
        text(cx + 14, yy, label, 11.5, MUTED)
        if value:
            text(cx + 406, yy, value, 11.5, "#79c0ff", "end")
        yy += 20
    add(f'<line x1="{cx + 14}" y1="{yy - 8}" x2="{cx + 406}" y2="{yy - 8}" stroke="{BORDER}"/>')
    text(cx + 14, yy + 10, "= mod 2^32", 11.5, MUTED)
    text(cx + 406, yy + 10, f"{total:#010x} = key ✓", 11.5, "#7ee787", "end", 700)
    text(cx + 14, yy + 38, "Change a count, a comp.id or a stub byte and the", 11, DIM)
    text(cx + 14, yy + 54, "sum no longer matches (corrupt64.dll).", 11, DIM)

    # The hash.
    hy = 428
    add(f'<rect x="{cx}" y="{hy}" width="420" height="98" rx="8" fill="{BAR_BG}" stroke="{BORDER}"/>')
    text(cx + 14, hy + 22, "--hash", 12, FG, weight=700)
    text(cx + 14, hy + 44, f"MD5 of the {rich - dans} decoded bytes from “DanS”", 11.5, MUTED)
    text(cx + 14, hy + 62, "up to, not including, “Rich”:", 11.5, MUTED)
    text(cx + 14, hy + 84, md5, 12, "#56d4dd")

    text(40, 560, "rich-header scans back from e_lfanew for “Rich”, reads the key after it, then walks back to the dword "
                  "that decodes to “DanS”.", 12)
    text(40, 580, "Products are named from the comp.id's high word; the low word is the tool's build number "
                  "(35230 for the fixture's own objects).", 12)

    nl = "\n  "
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" role="img" aria-labelledby="t d">
  <title id="t">How the Rich header works</title>
  <desc id="d">The Rich header of sample64.dll: where it sits in the file, its masked and decoded dwords, and the checksum that equals its key.</desc>
  <style>
    text {{ font-family: {FONT}; }}
    .fade {{ opacity: 0; animation: fade 0.6s ease-out forwards; }}
    @keyframes fade {{ to {{ opacity: 1; }} }}
    @media (prefers-reduced-motion: reduce) {{ .fade {{ animation: none; opacity: 1; }} }}
  </style>
  <defs>
    <pattern id="dots" width="22" height="22" patternUnits="userSpaceOnUse"><circle cx="2" cy="2" r="1" fill="#1c2128"/></pattern>
    <pattern id="hatch" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><line x1="0" y1="0" x2="0" y2="6" stroke="#30363d" stroke-width="2"/></pattern>
    <linearGradient id="edge" x1="0" x2="1"><stop offset="0" stop-color="{GOLD}"/><stop offset="0.6" stop-color="{GOLD}" stop-opacity="0.35"/><stop offset="1" stop-color="{GOLD}" stop-opacity="0"/></linearGradient>
    <clipPath id="card"><rect width="{W}" height="{H}" rx="16"/></clipPath>
  </defs>
  <g clip-path="url(#card)">
    <rect width="{W}" height="{H}" fill="#0d1117"/>
    <rect width="{W}" height="{H}" fill="url(#dots)"/>
    <rect width="{W}" height="3" fill="url(#edge)"/>
  </g>
  <rect x="0.75" y="0.75" width="{W - 1.5}" height="{H - 1.5}" rx="15.5" fill="none" stroke="#30363d" stroke-width="1.5"/>
  {nl.join(s)}
</svg>
"""


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    tool = str(Path(sys.argv[1]).resolve())
    for name, render in (("demo.svg", demo), ("banner.svg", banner), ("how-it-works.svg", how_it_works)):
        (DOCS / name).write_text(render(tool), encoding="utf-8", newline="\n")
        print(f"wrote docs/{name}")


if __name__ == "__main__":
    main()
