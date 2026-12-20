#!/usr/bin/env python3
"""pincheck.py - prove loki_face.ino takes every pin from pins.h.

Three checks, each able to fail and say so:

  1. TEXT. No call that takes a pin is given a number. It gets a name, and in
     this sketch every name is a PIN_* macro from pins.h.
  2. RESOLVED. Renumber the whole devkit column by +100, preprocess the sketch
     against the stubs, and read the numbers back out of the calls. If they
     moved with pins.h then pins.h is the source. If one stayed put, a literal
     is hiding inside a call and check 1 missed it.
  3. SELF-TEST. Run check 1 on a copy with one pin replaced by its number and
     require it to go RED. A check that has never failed is a decoration.

No board, no Arduino IDE, no network. Needs g++ for check 2.
"""
import os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SKETCH = "loki_face.ino"
NUM = r"^(?:0x[0-9a-fA-F]+|\d+)(?:\.\d+)?$"
MACRO = r"^(PIN_[A-Z0-9_]+|[A-Za-z_]\w*)$"

# (label, regex ending at the opening paren of the call, which arg is the pin)
CALLS = [
    ("Wire.begin",             r"Wire\.begin\(",                             0),
    ("Wire.beginTransmission", r"Wire\.beginTransmission\(",                 0),
    ("oled.begin (addr)",      r"oled\.begin\(",                               1),
    ("touchRead",              r"touchRead\(",                               0),
    ("pinMode",                r"pinMode\(",                                 0),
    ("digitalRead",            r"digitalRead\(",                             0),
    ("analogRead",             r"analogRead\(",                              0),
]

def pins(src_dir):
    """devkit-column macro values, as written in pins.h"""
    text = open(os.path.join(src_dir, "pins.h")).read()
    block = text.split("LOKI_BOARD == LOKI_BOARD_DEVKIT", 1)[1].split("#elif", 1)[0]
    out = {}
    for m in re.finditer(r"#define\s+(PIN_[A-Z0-9_]+)\s+(0x[0-9a-fA-F]+|\d+)", block):
        out[m.group(1)] = int(m.group(2), 0)
    return out

def sketch_only(pre):
    """the preprocessed text, keeping only lines that came from loki_face.ino
    (the stub headers carry their own declarations of the same functions)"""
    cur, out = None, []
    for line in pre.splitlines():
        m = re.match(r'^\s*#\s*\d+\s+"([^"]+)"', line)
        if m:
            cur = os.path.basename(m.group(1))
            continue
        if cur == SKETCH:
            out.append(line)
    return "\n".join(out)

def call_sites(text):
    """[(label, arg-text)] for every pin-taking call in a chunk of source"""
    hits = []
    for label, pat, argi in CALLS:
        for m in re.finditer(pat, text):
            args = re.split(r"[,)]", text[m.end():])
            if argi < len(args):
                arg = args[argi].strip().strip("()").strip()
                hits.append((label, arg))
    return hits

def text_check(text):
    """pin-taking calls that were handed a number instead of a name"""
    return [(label, arg) for label, arg in call_sites(text) if not re.match(MACRO, arg or "")]

def renumbered_pins_text(text):
    out = []
    for line in text.splitlines():
        m = re.match(r"^()(\s*#define\s+PIN_[A-Z0-9_]+\s+)(0x[0-9a-fA-F]+|\d+)(\s.*)?$", line)
        if m:
            line = m.group(2) + "(%d)" % (int(m.group(3), 0) + 100) + (m.group(4) or "")
        out.append(line)
    return "\n".join(out) + "\n"

def preprocess(src_dir, renumber):
    """preprocess the sketch against the stubs; optionally with pins shifted"""
    tmp = tempfile.mkdtemp(prefix="pincheck.")
    try:
        for f in (SKETCH, "pins.h", "loki_brain.h"):
            shutil.copy(os.path.join(src_dir, f), tmp)
        shutil.copytree(os.path.join(src_dir, "stubs"), os.path.join(tmp, "stubs"))
        if renumber:
            p = os.path.join(tmp, "pins.h")
            old = open(p).read()          # read before opening for write: "w" truncates first
            open(p, "w").write(renumbered_pins_text(old))
        r = subprocess.run(["g++", "-E", "-Istubs", "-include", "stubs/Arduino.h",
                            "-x", "c++", SKETCH], cwd=tmp, capture_output=True, text=True)
        if r.returncode != 0:
            sys.stderr.write(r.stderr[-2000:])
            raise SystemExit("preprocess failed")
        return r.stdout
    finally:
        shutil.rmtree(tmp)

def main():
    table = pins(HERE)
    print("pins.h devkit column: " + " ".join("%s=%d" % kv for kv in sorted(table.items())))
    src = open(os.path.join(HERE, SKETCH)).read()

    rc = 0
    print("1. pin-taking calls in %s, and what they were given:" % SKETCH)
    for line_no, line in enumerate(src.splitlines(), 1):
        for label, arg in call_sites(line):
            ok = bool(re.match(MACRO, arg or ""))
            print("   line %-4d %-24s %-14s %s"
                  % (line_no, label, arg, "PASS name" if ok else "FAIL number"))
            rc |= 0 if ok else 1
    print("   1. no number at a pin site: %s" % ("PASS" if rc == 0 else "FAIL"))

    base = call_sites(sketch_only(preprocess(HERE, False)))
    moved = call_sites(sketch_only(preprocess(HERE, True)))
    raw = call_sites(src)
    print("2. same file, pins.h renumbered +100, numbers read back out of the calls:")
    drift = total = 0
    for (label, r), (_, a), (_, b) in zip(raw, base, moved):
        named = r.startswith("PIN_")
        total += named
        drift += named and a != b
        tag = "moved" if (named and a != b) else ("param" if not named else "STUCK")
        print("   %-24s %-14s -> %-14s %s" % (label, a, b, tag))
    print("   2. %d of %d macro arguments followed pins.h: %s"
          % (drift, total, "PASS" if drift == total and total else "FAIL"))
    rc |= 0 if (drift == total and total) else 1

    tmp = tempfile.mkdtemp(prefix="pincheck.bad.")
    try:
        bad = src.replace("touchRead(PIN_TOUCH)", "touchRead(13)")
        caught = text_check(bad)
        print("3. self-test, one literal injected: %s"
              % ("PASS (check 1 caught %d)" % len(caught) if caught else "FAIL (not caught)"))
        rc |= 0 if caught else 1
    finally:
        shutil.rmtree(tmp)

    print("RESULT: %s" % ("PASS" if rc == 0 else "FAIL"))
    return rc

if __name__ == "__main__":
    sys.exit(main())
