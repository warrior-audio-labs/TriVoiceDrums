#!/usr/bin/env python3
"""Generate Tri Voice Drums factory presets (design SS11).

Asserts the 51-entry defaults spec below matches the parameter
definitions parsed from src/TriVoiceDrums.cpp (names, order, defaults),
then writes Default Kit and Saturated Kit .vcvpreset files.
Build-time only; the generated presets ship with the package.
"""
import json
import math
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# (spoken name, kind, default, min_seconds, max_seconds)
# kind "plain": default is the stored parameter value.
# kind "log": default/min/max are seconds; stored value is normalised.
SPEC = [
    ("Drum main waveform", "plain", 0.0, None, None),
    ("Drum pitch", "plain", 36.0, None, None),
    ("Drum pitch envelope amount", "plain", 24.0, None, None),
    ("Drum pitch decay", "log", 0.12, 0.001, 2.0),
    ("Drum FM mode", "plain", 0.0, None, None),
    ("Drum FM amount", "plain", 0.0, None, None),
    ("Drum FM ratio", "plain", 2.0, None, None),
    ("Drum FM waveform", "plain", 0.0, None, None),
    ("Drum amp decay", "log", 0.35, 0.001, 5.0),
    ("Drum click amount", "plain", 0.2, None, None),
    ("Drum click decay", "log", 0.01, 0.001, 0.2),
    ("Drum filter type", "plain", 0.0, None, None),
    ("Drum filter cutoff", "plain", 0.8, None, None),
    ("Drum filter resonance", "plain", 0.1, None, None),
    ("Drum drive", "plain", 0.1, None, None),
    ("Drum sample rate reduction", "plain", 0.0, None, None),
    ("Drum output level", "plain", 0.8, None, None),
    ("Snare tone waveform", "plain", 0.0, None, None),
    ("Snare pitch", "plain", 52.0, None, None),
    ("Snare pitch envelope amount", "plain", 12.0, None, None),
    ("Snare pitch decay", "log", 0.08, 0.001, 1.0),
    ("Snare tone level", "plain", 0.5, None, None),
    ("Snare noise level", "plain", 0.7, None, None),
    ("Snare amp decay", "log", 0.25, 0.001, 3.0),
    ("Snare noise decay", "log", 0.18, 0.001, 3.0),
    ("Snare filter mode", "plain", 0.0, None, None),
    ("Snare filter type", "plain", 0.0, None, None),
    ("Snare filter cutoff", "plain", 0.6, None, None),
    ("Snare filter resonance", "plain", 0.2, None, None),
    ("Snare click amount", "plain", 0.15, None, None),
    ("Snare click decay", "log", 0.008, 0.001, 0.1),
    ("Snare drive", "plain", 0.15, None, None),
    ("Snare sample rate reduction", "plain", 0.0, None, None),
    ("Snare output level", "plain", 0.8, None, None),
    ("Hat pitch", "plain", 60.0, None, None),
    ("Hat decay", "log", 0.15, 0.005, 2.0),
    ("Hat FM ratio A", "plain", 1.4, None, None),
    ("Hat FM ratio B", "plain", 2.3, None, None),
    ("Hat FM amount A", "plain", 0.6, None, None),
    ("Hat FM amount B", "plain", 0.4, None, None),
    ("Hat tone", "plain", 0.6, None, None),
    ("Hat filter type", "plain", 1.0, None, None),
    ("Hat filter cutoff", "plain", 0.8, None, None),
    ("Hat filter resonance", "plain", 0.1, None, None),
    ("Hat drive", "plain", 0.1, None, None),
    ("Hat sample rate reduction", "plain", 0.0, None, None),
    ("Hat output level", "plain", 0.8, None, None),
    ("Master saturation", "plain", 0.0, None, None),
    ("Master compressor", "plain", 0.0, None, None),
    ("Master mix level", "plain", 1.0, None, None),
    ("Part outputs mode", "plain", 0.0, None, None),
]


def parse_cpp():
    text = (ROOT / "src" / "TriVoiceDrums.cpp").read_text()
    enum_block = text.split("enum ParamId {", 1)[1].split("PARAMS_LEN", 1)[0]
    id_names = re.findall(r"[A-Z][A-Z0-9_]+", enum_block)
    index = {name: i for i, name in enumerate(id_names)}
    calls = []
    pat = re.compile(
        r'config(?:Param(?:<[^>]+>)?|Switch|LogDecay)\(\s*([A-Z0-9_]+)\s*,\s*([^,]+),\s*([^,]+),\s*([^,]+),\s*"([^"]+)"'
    )
    for m in pat.finditer(text):
        id_name, _min_a, _max_a, def_a, pname = m.groups()
        if id_name not in index:
            continue
        calls.append((index[id_name], pname, float(def_a.strip().rstrip("f")), "configLogDecay" in m.group(0)))
    calls.sort(key=lambda c: c[0])
    return calls


def stored_values():
    values = []
    for _name, kind, default, lo, hi in SPEC:
        if kind == "log":
            values.append(math.log(default / lo) / math.log(hi / lo))
        else:
            values.append(float(default))
    return values


def main():
    calls = parse_cpp()
    if len(calls) != len(SPEC):
        print(f"ASSERT FAIL: parsed {len(calls)} config calls, spec has {len(SPEC)}", file=sys.stderr)
        sys.exit(1)
    for (idx, pname, cdef, is_log), (sname, skind, sdef, slo, shi) in zip(calls, SPEC):
        if pname != sname:
            print(f"ASSERT FAIL id {idx}: cpp name {pname!r} != spec {sname!r}", file=sys.stderr)
            sys.exit(1)
        if is_log != (skind == "log"):
            print(f"ASSERT FAIL id {idx} ({pname}): log/plain kind mismatch", file=sys.stderr)
            sys.exit(1)
        if abs(cdef - sdef) > 1e-9:
            print(f"ASSERT FAIL id {idx} ({pname}): cpp default {cdef} != spec {sdef}", file=sys.stderr)
            sys.exit(1)

    defaults = stored_values()
    saturated = list(defaults)
    saturated[47] = 0.4  # Master saturation
    saturated[48] = 0.3  # Master compressor
    saturated[50] = 1.0  # Part outputs mode: Post

    outdir = ROOT / "presets" / "TriVoiceDrums"
    outdir.mkdir(parents=True, exist_ok=True)
    for fname, values in [("Default Kit", defaults), ("Saturated Kit", saturated)]:
        obj = {
            "plugin": "TriVoiceDrums",
            "model": "Tri Voice Drums",
            "version": "2.0.0",
            "params": [{"id": j, "value": float(v)} for j, v in enumerate(values)],
            "data": {},
        }
        (outdir / (fname + ".vcvpreset")).write_text(json.dumps(obj, indent=2))
    print(f"assertion passed ({len(SPEC)} params); wrote 2 presets to {outdir}")


if __name__ == "__main__":
    main()
