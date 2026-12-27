#!/usr/bin/env python3
"""pincheck.py - prove loki_sensors.ino takes every pin from pins.h.

Four checks, each able to fail and say so:

  1. TEXT. No call that takes a pin is given a number. It gets a name, and in
     this sketch every name is a PIN_* macro from pins.h.
  2. RESOLVED. Renumber the devkit column by +100, preprocess the sketch
     against the stubs, and read the numbers back out of the calls. Pair each
     call with its own twin per label - zipping two whole lists is how a check
     prints green while the call it claims to follow was dropped by a #if.
     Run twice: once as shipped (LDR_HAS_AO 0) and once with LDR_HAS_AO 1, so
     the analog branch is traced instead of skipped.
  3. SELF-TEST, text. Put a literal in place of a name and require check 1 to go
     red.
  4. SELF-TEST, resolved. Put a literal inside a live call, renumber pins.h, and
     require exactly one value to stay put. A check that has never failed is a
     decoration.

No board, no Arduino IDE, no network. Needs g++ for checks 2 and 4.
"""
import os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SKETCH = "loki_sensors.ino"
MACRO = r"^(PIN_[A-Z0-9_]+|[A-Za-z_]\w*)$"

# (label, regex ending at the opening paren of the call, which arg is the pin)
CALLS = [
    ("Wire.begin",             r"Wire\.begin\(",                             0),
    ("Wire.begin (scl)",       r"Wire\.begin\(",                             1),
    ("Wire.beginTransmission", r"Wire\.beginTransmission\(",                 0),
    ("oled.begin (addr)",      r"oled\.begin\(",                             1),
    ("touchRead",              r"touchRead\(",                               0),
    ("pinMode",                r"pinMode\(",                                 0),
    ("digitalRead",            r"digitalRead\(",                             0),
    ("analogRead",             r"analogRead\(",                              0),
    ("DHT ctor",               r"DHT\s+\w+\(",                               0),
]

SRC = ""          # the sketch text, filled in main()

def pins(src_dir):
    """devkit-column macro values, as written in pins.h"""
    text = open(os.path.join(src_dir, "pins.h")).read()
    block = text.split("LOKI_BOARD == LOKI_BOARD_DEVKIT", 1)[1].split("#elif", 1)[0]
    out = {}
    for m in re.finditer(r"#define\s+(PIN_[A-Z0-9_]+)\s+(0x[0-9a-fA-F]+|\d+)", block):
        out[m.group(1)] = int(m.group(2), 0)
    return out

def sketch_only(pre):
    """the preprocessed text, keeping only lines that came from the sketch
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

def args_at(text, start):
    """top-level arguments of the call whose '(' ends at `start`.

    Splitting on [,)] is how a macro that expands to (121) came back as an
    empty string: the first token was '((121' and the second was ''. Walk the
    parentheses instead."""
    depth, args, cur = 1, [], ""
    for ch in text[start:]:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                args.append(cur.strip().strip("()").strip())
                return args
        elif ch == "," and depth == 1:
            args.append(cur.strip().strip("()").strip())
            cur = ""
            continue
        cur += ch
    return args

def call_sites(text):
    """[(label, arg-text)] for every pin-taking call in a chunk of source"""
    hits = []
    for label, pat, argi in CALLS:
        for m in re.finditer(pat, text):
            args = args_at(text, m.end())
            if argi < len(args):
                hits.append((label, args[argi]))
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

def preprocess(renumber, mutate=None):
    """preprocess the sketch against the stubs; optionally with pins shifted"""
    tmp = tempfile.mkdtemp(prefix="pincheck.")
    try:
        for f in (SKETCH, "pins.h"):
            shutil.copy(os.path.join(HERE, f), tmp)
        shutil.copytree(os.path.join(HERE, "stubs"), os.path.join(tmp, "stubs"))
        if mutate:
            p = os.path.join(tmp, SKETCH)
            txt = open(p).read()
            new = mutate(txt)
            assert new != txt, "mutation changed nothing"
            open(p, "w").write(new)
        if renumber:
            p = os.path.join(tmp, "pins.h")
            old = open(p).read()
            open(p, "w").write(renumbered_pins_text(old))
        r = subprocess.run(["g++", "-E", "-Istubs", "-include", "stubs/Arduino.h",
                            "-x", "c++", SKETCH], cwd=tmp, capture_output=True, text=True)
        if r.returncode != 0:
            sys.stderr.write(r.stderr[-2000:])
            raise SystemExit("preprocess failed")
        return r.stdout
    finally:
        shutil.rmtree(tmp)

def by_label(text):
    out = {}
    for label, arg in call_sites(text):
        out.setdefault(label, []).append(arg)
    return out

def compare(base_pre, other_pre):
    """[(label, base, other, verdict)] per call site, paired per label.

    verdict: 'moved' (the value followed pins.h), 'held' (same value, so the
    number was a literal), 'param' (the argument was never a macro), or
    'count' (the two lists disagree, so the #if changed which calls exist)."""
    base, other = by_label(base_pre), by_label(other_pre)
    raw = by_label(SRC)
    rows = []
    for label in base:
        b, o = base[label], other.get(label, [])
        if len(b) != len(o):
            rows.append((label, len(b), len(o), "count"))
            continue
        for i, (x, y) in enumerate(zip(b, o)):
            arg = raw.get(label, [])[i] if i < len(raw.get(label, [])) else ""
            if not arg.startswith("PIN_"):
                rows.append((label, x, y, "param"))
            else:
                rows.append((label, x, y, "moved" if x != y else "held"))
    return rows

def main():
    global SRC
    table = pins(HERE)
    print("pins.h devkit column: " + " ".join("%s=%d" % kv for kv in sorted(table.items())))
    SRC = open(os.path.join(HERE, SKETCH)).read()

    rc = 0
    print("1. pin-taking calls in %s, and what they were given:" % SKETCH)
    for line_no, line in enumerate(SRC.splitlines(), 1):
        for label, arg in call_sites(line):
            ok = bool(re.match(MACRO, arg or ""))
            print("   line %-4d %-24s %-14s %s"
                  % (line_no, label, arg, "PASS name" if ok else "FAIL number"))
            rc |= 0 if ok else 1
    print("   1. no number at a pin site: %s" % ("PASS" if rc == 0 else "FAIL"))

    ao_on = lambda t: t.replace("#define LDR_HAS_AO      0", "#define LDR_HAS_AO      1")
    traced, bad = set(), []
    for tag, mutate in (("as shipped", None), ("LDR_HAS_AO 1", ao_on)):
        rows = compare(sketch_only(preprocess(False, mutate)),
                       sketch_only(preprocess(True, mutate)))
        print("2. pins.h +100, %s:" % tag)
        for label, x, y, v in rows:
            print("   %-24s %-10s -> %-10s %s" % (label, x, y, v))
            if v in ("moved", "param"):
                if v == "moved":
                    traced.add(int(y) - 100)
            else:
                bad.append((tag, label, x, y, v))
    used = {a for _, a in call_sites(SRC) if a.startswith("PIN_")}
    byval = {v: n for n, v in table.items()}
    covered = {byval[v] for v in traced if v in byval}
    ok2 = not bad and used and used <= covered
    print("   every PIN_* handed to a call followed pins.h (%d used, %d traced, "
          "%d stray): %s"
          % (len(used), len(used & covered), len(bad), "PASS" if ok2 else "FAIL"))
    rc |= 0 if ok2 else 1

    caught = text_check(SRC.replace("digitalRead(PIN_IR)", "digitalRead(23)"))
    print("3. self-test, a literal in place of a name: %s"
          % ("PASS (check 1 caught %d)" % len(caught) if caught else "FAIL (not caught)"))
    rc |= 0 if caught else 1

    rows = compare(sketch_only(preprocess(False)),
                   sketch_only(preprocess(True,
                       lambda t: t.replace("digitalRead(PIN_PIR)", "digitalRead(19)"))))
    pin_rows = [r for r in rows if r[3] in ("moved", "held")]
    held = [r for r in pin_rows if r[3] == "held"]
    ok4 = len(held) == 1 and held[0][0] == "digitalRead" and int(held[0][1]) == table["PIN_PIR"]
    print("4. self-test, a literal inside a live call: %d of %d reads followed pins.h, "
          "%d held: %s" % (len(pin_rows) - len(held), len(pin_rows), len(held),
                           "PASS" if ok4 else "FAIL"))
    rc |= 0 if ok4 else 1

    print("RESULT: %s" % ("PASS" if rc == 0 else "FAIL"))
    return rc

if __name__ == "__main__":
    sys.exit(main())
