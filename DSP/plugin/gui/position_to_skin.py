"""position_to_skin.py  —  position.txt -> skin.json (no AI, deterministic). Python >= 3.8, no extra packages.

USAGE   python position_to_skin.py <skin_folder> [--params params.json]
        reads <skin_folder>/position.txt, checks every PNG, writes <skin_folder>/skin.json
        exit 0 = OK, 1 = errors (printed with line numbers)

POSITION.TXT SYNTAX (1 line = 1 item; '#' = comment; file names with spaces in "quotes")
  PAGE   <name> <background.png>                       starts a page (one per program); first page = default
  KNOB   <param> <strip.png> <x> <y> [+N | +xWyH] [REVERSE] [INVERT_DRAG]  filmstrip; frame NxN or WxH (default: square = strip width)
  SWITCH <param> <strip.png> <x> <y> +xWyH             same, discrete param: frames must = choices
  BYPASS <on.png> <off.png> <x> <y>                    on image = bypass engaged
  SELECT <param> <index> <btn.png> <x> <y> +xWyH [XOR]  select a choice; XOR toggles bit 1 or 2 on a four-step choice
  STEPBTN <param> <btn.png> <x> <y> +xWyH              momentary push button, 2 frames (up, down); each click = next step of a
                                                       bool/choice param, wraps to the first step (Distressor-style mode button)
  LAMP   <param> <name*.png> <x> <y>                   image sequence driven by a param (e.g. ratio lamps)
  LAMP   <param> <strip.png> <x> <y> +xWyH             same, from ONE vertical strip (frame WxH; frames = steps, or 2N-1)
  METER  <source> <name*.png> <x> <y> <f=dB> ...       image sequence driven by a level; f = file number
         source: in in_l in_r out out_l out_r gr       (in/out = dBFS; gr = gain reduction dB, 0 = none, -30 = 30 dB)
         f=dB pairs: calibration points; frames between are interpolated linearly in frame number
  '*' in a file name = the frame number (needle*.png matches needle01.png ... needle256.png).
  <x> <y> = top-left on the background, in pixels.
"""
import json, re, shlex, struct, sys
from pathlib import Path

SOURCES = {"in", "in_l", "in_r", "out", "out_l", "out_r", "gr"}

def png_size(p: Path):
    with open(p, "rb") as f:
        h = f.read(24)
    if len(h) < 24 or h[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"not a PNG: {p.name}")
    return struct.unpack(">II", h[16:24])

class Skin:
    def __init__(self, folder: Path):
        self.dir, self.errors, self.pages = folder, [], []
        self.files = {p.name.lower(): p for p in folder.iterdir() if p.is_file()}

    def err(self, ln, msg): self.errors.append(f"line {ln}: {msg}")

    def file(self, ln, name):
        p = self.files.get(name.lower())
        if p is None: self.err(ln, f"missing file '{name}'"); return None, None
        try: return p.name, png_size(p)
        except ValueError as e: self.err(ln, str(e)); return None, None

    def sequence(self, ln, pattern):
        if pattern.count("*") != 1: self.err(ln, f"'{pattern}' needs exactly one '*'"); return None
        rx = re.compile(re.escape(pattern.lower()).replace(r"\*", r"(\d+)") + "$")
        found = sorted((int(m.group(1)), n) for n in self.files if (m := rx.match(n)))
        if not found: self.err(ln, f"no files match '{pattern}'"); return None
        nums = [k for k, _ in found]
        if len(set(nums)) != len(nums) or nums != list(range(nums[0], nums[0] + len(nums))):
            self.err(ln, f"'{pattern}': frame numbers not continuous ({nums[0]}..{nums[-1]}, {len(nums)} files)")
        frames, size = [], None
        for k, n in found:
            name, s = self.file(ln, n)
            if s is None: continue
            if size is None: size = s
            elif s != size: self.err(ln, f"{name} is {s[0]}x{s[1]}, others {size[0]}x{size[1]}")
            frames.append(name)
        return {"first": nums[0], "frames": frames, "size": size}

    def inside(self, ln, x, y, w, h):
        bw, bh = self.pages[-1]["bg_size"]
        if x < 0 or y < 0 or x + w > bw or y + h > bh:
            self.err(ln, f"{x},{y} {w}x{h} is outside the background ({bw}x{bh})")

def parse_frame(tok, strip_w):
    if tok is None: return strip_w, strip_w
    m = re.fullmatch(r"\+(\d+)", tok) or re.fullmatch(r"\+x(\d+)y(\d+)", tok)
    if not m: raise ValueError(f"bad frame size '{tok}' (use +70 or +x35y45)")
    g = [int(v) for v in m.groups()]
    if min(g) < 1: raise ValueError("frame dimensions must be positive")
    return (g[0], g[0]) if len(g) == 1 else (g[0], g[1])

def interpolate(points, first, count, ln, skin):
    pts = sorted(points)
    if pts[0][0] != first or pts[-1][0] != first + count - 1:
        skin.err(ln, f"calibration must start at frame {first} and end at {first + count - 1}")
        return None
    vals = [v for _, v in pts]
    if not (all(a < b for a, b in zip(vals, vals[1:])) or all(a > b for a, b in zip(vals, vals[1:]))):
        skin.err(ln, "calibration dB values must be strictly increasing or strictly decreasing")
        return None
    out = []
    for f in range(first, first + count):
        for (f0, v0), (f1, v1) in zip(pts, pts[1:]):
            if f0 <= f <= f1:
                out.append(round(v0 + (v1 - v0) * (f - f0) / (f1 - f0), 3)); break
    return out

def build(folder: Path):
    skin = Skin(folder)
    pos = folder / "position.txt"
    if not pos.exists(): skin.errors.append(f"missing {pos}"); return skin
    for ln, raw in enumerate(pos.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line: continue
        if not line.isascii(): skin.err(ln, "non-ASCII character"); continue
        try: t = shlex.split(line)
        except ValueError as e: skin.err(ln, f"cannot split line: {e}"); continue
        kind, a = t[0].upper(), t[1:]
        try:
            if kind == "PAGE":
                name, bg = a[0], a[1]
                fn, s = skin.file(ln, bg)
                skin.pages.append({"name": name, "background": fn, "bg_size": s or (0, 0), "items": [], "_ids": set()})
                continue
            if not skin.pages: skin.err(ln, "item before the first PAGE line"); continue
            page = skin.pages[-1]
            if kind in ("KNOB", "SWITCH"):
                pid, strip, x, y = a[0], a[1], int(a[2]), int(a[3])
                fn, s = skin.file(ln, strip)
                if s is None: continue
                w, h = parse_frame(a[4] if len(a) > 4 else None, s[0])
                if s[0] != w: skin.err(ln, f"{fn} is {s[0]} wide, frame is {w}")
                if s[1] % h: skin.err(ln, f"{fn} height {s[1]} is not a multiple of frame height {h}")
                if kind == "SWITCH" and len(a) < 5: skin.err(ln, "SWITCH needs its frame size (+xWyH)")
                skin.inside(ln, x, y, w, h)
                item = {"type": kind.lower(), "param": pid, "image": fn, "x": x, "y": y, "w": w, "h": h, "frames": s[1] // h}
                options = a[5:]
                allowed = {"REVERSE", "INVERT_DRAG"} if kind == "KNOB" else {"REVERSE"}
                if set(options) - allowed or len(set(options)) != len(options):
                    skin.err(ln, f"invalid {kind} options: {' '.join(options)}")
                if "REVERSE" in options: item["reverse"] = True
                if "INVERT_DRAG" in options: item["invertDrag"] = True
            elif kind in ("STEPBTN", "SELECT"):
                xor = kind == "SELECT" and len(a) == 7 and a[-1] == "XOR"
                if xor: a.pop()
                if kind == "SELECT" and len(a) != 6:
                    skin.err(ln, "SELECT needs <param> <index> <btn.png> <x> <y> +xWyH")
                    continue
                index = int(a.pop(1)) if kind == "SELECT" else None
                if len(a) != 5:
                    skin.err(ln, "STEPBTN needs <param> <btn.png> <x> <y> +xWyH")
                    continue
                pid, strip, x, y = a[0], a[1], int(a[2]), int(a[3])
                fn, s = skin.file(ln, strip)
                if s is None: continue
                w, h = parse_frame(a[4], s[0])
                if s[0] != w: skin.err(ln, f"{fn} is {s[0]} wide, frame is {w}")
                if s[1] % h: skin.err(ln, f"{fn} height {s[1]} is not a multiple of frame height {h}")
                elif s[1] // h != 2: skin.err(ln, f"STEPBTN strip must have exactly 2 frames (up, down), {fn} has {s[1] // h}")
                skin.inside(ln, x, y, w, h)
                item = {"type": "stepbtn", "param": pid, "image": fn, "x": x, "y": y, "w": w, "h": h, "frames": s[1] // h}
                if index is not None:
                    if index < 0: skin.err(ln, "SELECT index must be non-negative")
                    item["select"] = index
                    if xor: item["selectXor"] = True
            elif kind == "LAMP" and "*" not in a[1]:      # strip lamp: ONE vertical strip, frame size given
                if len(a) < 5: skin.err(ln, "LAMP from a single strip needs +xWyH (or use name*.png for a sequence)"); continue
                pid, strip, x, y = a[0], a[1], int(a[2]), int(a[3])
                fn, s = skin.file(ln, strip)
                if s is None: continue
                w, h = parse_frame(a[4], s[0])
                if s[0] != w: skin.err(ln, f"{fn} is {s[0]} wide, frame is {w}")
                if s[1] % h: skin.err(ln, f"{fn} height {s[1]} is not a multiple of frame height {h}")
                elif s[1] // h < 2: skin.err(ln, f"{fn} has only 1 frame")
                skin.inside(ln, x, y, w, h)
                item = {"type": "lamp", "param": pid, "image": fn, "x": x, "y": y, "w": w, "h": h, "frames": s[1] // h}
            elif kind == "BYPASS":
                on, s1 = skin.file(ln, a[0]); off, s2 = skin.file(ln, a[1]); x, y = int(a[2]), int(a[3])
                if s1 and s2 and s1 != s2: skin.err(ln, f"on/off images differ in size {s1} vs {s2}")
                if s1: skin.inside(ln, x, y, *s1)
                item = {"type": "bypass", "on": on, "off": off, "x": x, "y": y}
            elif kind in ("LAMP", "METER"):
                key, x, y = a[0], int(a[2]), int(a[3])
                seq = skin.sequence(ln, a[1])
                if seq is None or seq["size"] is None: continue
                skin.inside(ln, x, y, *seq["size"])
                item = {"type": kind.lower(), "frames": seq["frames"], "x": x, "y": y}
                if kind == "LAMP":
                    item["param"] = key
                else:
                    if key not in SOURCES: skin.err(ln, f"unknown meter source '{key}' (use {' '.join(sorted(SOURCES))})")
                    pts = []
                    for tok in a[4:]:
                        f, _, v = tok.partition("=")
                        pts.append((int(f), float(v)))
                    if len(pts) < 2: skin.err(ln, "METER needs at least 2 calibration points f=dB"); continue
                    item["source"] = key
                    item["calibration"] = sorted(pts)
                    item["db"] = interpolate(pts, seq["first"], len(seq["frames"]), ln, skin)
            else:
                skin.err(ln, f"unknown keyword '{t[0]}'"); continue
        except (IndexError, ValueError) as e:
            skin.err(ln, f"{kind}: {e if str(e) else 'missing value'}"); continue
        ident = item.get("param") or item.get("source") or "bypass"
        key = (item["type"], ident, item.get("select"))
        if item["type"] == "lamp": key += (item["x"], item["y"])
        if key in page["_ids"]: skin.err(ln, f"{item['type']} '{ident}' defined twice on page {page['name']}")
        page["_ids"].add(key)
        item["line"] = ln
        page["items"].append(item)
    return skin

def cross_check(skin, params_file):
    data = json.loads(Path(params_file).read_text(encoding="utf-8"))
    params = {p["id"]: p for p in data.get("params", [])}
    for page in skin.pages:
        selected = {it["param"] for it in page["items"] if "select" in it}
        for it in page["items"]:
            if it["type"] in ("knob", "switch") and it.get("param") in selected:
                skin.err(it["line"], f"cannot mix SELECT and a SWITCH or KNOB for '{it['param']}'")
            if "param" not in it: continue
            p = params.get(it["param"])
            if p is None: skin.err(it["line"], f"param '{it['param']}' not in params.json"); continue
            if it["type"] == "stepbtn":      # 2-frame button: frames are up/down, not steps; param must be stepped
                if p.get("type") not in ("choice", "bool"): skin.err(it["line"], f"stepbtn '{p['id']}' needs a choice or bool param")
                if "select" in it and (p.get("type") != "choice" or not 0 <= it["select"] < p.get("choices", 0)):
                    skin.err(it["line"], f"SELECT index outside choice parameter '{p['id']}'")
                if it.get("selectXor") and (p.get("choices") != 4 or it["select"] not in (1, 2)):
                    skin.err(it["line"], "SELECT XOR requires a four-step choice and index 1 or 2")
                continue
            n = it.get("frames") if isinstance(it.get("frames"), int) else len(it.get("frames", []))
            if p.get("type") in ("choice", "bool"):
                need = p.get("choices", 2) if p.get("type") == "choice" else 2
                if n not in (need, 2 * need - 1):   # Nebula half-frame convention: 2N-1 frames for N steps
                    skin.err(it["line"], f"{n} frames but '{p['id']}' has {need} steps (need {need} or {2 * need - 1})")
            elif it["type"] == "switch":
                skin.err(it["line"], f"switch '{p['id']}' needs a choice or bool param")

def main():
    if len(sys.argv) < 2: print(__doc__); return 1
    folder = Path(sys.argv[1])
    skin = build(folder)
    if "--params" in sys.argv:
        cross_check(skin, sys.argv[sys.argv.index("--params") + 1])
    elif (folder / "params.json").is_file():
        cross_check(skin, folder / "params.json")
    if skin.errors:
        print("\n".join(skin.errors)); print(f"FAIL  {len(skin.errors)} error(s), skin.json not written"); return 1
    for p in skin.pages:
        p.pop("_ids"); p["bg_size"] = list(p["bg_size"])
        for it in p["items"]: it.pop("line")
    used = {"skin.json"}
    for pg in skin.pages:
        used.add(pg["background"])
        for it in pg["items"]:
            for k in ("image", "on", "off"):
                if k in it: used.add(it[k])
            if isinstance(it.get("frames"), list): used.update(it["frames"])
    (folder / "skin.files").write_text("\n".join(sorted(used)) + "\n", encoding="utf-8")
    out = folder / "skin.json"
    out.write_text(json.dumps({"format": "vdl-skin", "version": 1, "pages": skin.pages}, indent=1), encoding="utf-8")
    n = sum(len(p["items"]) for p in skin.pages)
    print(f"OK  {len(skin.pages)} page(s), {n} item(s) -> {out}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
