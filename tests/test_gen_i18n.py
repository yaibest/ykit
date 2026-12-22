#!/usr/bin/env python3
"""tools/gen-i18n.py refuses what it must: run with python3 -I tests/test_gen_i18n.py (from anywhere)."""
import os
import subprocess
import sys
import tempfile

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = os.path.join(KIT, "tools", "gen-i18n.py")
fails = 0


def catalog(d, files):
    for rel, text in files.items():
        p = os.path.join(d, "src", rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "w", encoding="utf-8") as f:
            f.write(text)


def run(d, *extra):
    return subprocess.run([sys.executable, "-I", GEN, "--src", os.path.join(d, "src"), "--ids", os.path.join(d, "ids.h"),
                           "--table", os.path.join(d, "table.c"), "--name", "t", "--prefix", "T_", *extra],
                          capture_output=True, text=True)


def expect(name, files, ok, want=None, extra=()):
    global fails
    with tempfile.TemporaryDirectory() as d:
        catalog(d, files)
        r = run(d, *[x.replace("$D", d) for x in extra])
        good = (r.returncode == 0) == ok and (want is None or want in r.stderr)
        print(("ok    " if good else "FAIL  ") + name + ("" if good else f": exit {r.returncode}, {r.stderr.strip()}"))
        fails += not good


EN = "en-US/a.ftl"
expect("a plain catalog", {EN: "a = A\nb = { $n ->\n    [one] one\n   *[other] many\n}\n"}, True)
expect("an id twice", {EN: "a = A\na = B\n"}, False, "twice")
expect("an id in two files", {EN: "a = A\n", "en-US/b.ftl": "a = B\n"}, False, "another file")
expect("a message English lacks", {EN: "a = A\n", "zh-CN/a.ftl": "b = B\n"}, False, "not in en-US")
expect("a variable English lacks", {EN: "a = A\n", "zh-CN/a.ftl": "a = { $x }\n"}, False, "does not")
expect("a select with no default", {EN: "a = { $n ->\n    [one] one\n    [other] many\n}\n"}, False, "default")
expect("a language with rules it has no group for", {EN: "a = A\n", "fr-FR/a.ftl": "a = A\n"}, False, "add it to LANGS")
expect("a pseudo language as a folder", {EN: "a = A\n", "en-XA/a.ftl": "a = A\n"}, False, "add it to LANGS")
expect("the program's own languages", {EN: "a = A\n", "ja-JP/a.ftl": "a = J\n", "de-DE/a.ftl": "a = D\n"}, True)
expect("no English", {"zh-CN/a.ftl": "a = A\n"}, False, "no en-US")
expect("a stray }", {EN: "a = A }\n"}, False, "no {")
expect("an unreadable line", {EN: "a = A\nnot a message\n"}, False, "cannot read")
expect("an id in another catalog (--also)", {EN: "a = A\n", "../other/en-US/o.ftl": "a = O\n"}, False, "both have",
       ("--also", "$D/other"))
OWN = os.path.join(KIT, "src", "i18n", "locales")
expect("a pack", {"ja-JP/kit.ftl": "kit-reset = R\n"}, True, extra=("--for", OWN))
expect("a pack with a message YKit lacks", {"ja-JP/kit.ftl": "kit-nothing = R\n"}, False, "is not in", ("--for", OWN))
expect("a pack with a variable YKit's lacks", {"ja-JP/kit.ftl": "kit-reset = { $x }\n"}, False, "does not", ("--for", OWN))
expect("an empty pack", {}, False, "no such folder", ("--for", OWN))
with tempfile.TemporaryDirectory() as d:   # --check: fresh, then stale
    catalog(d, {EN: "a = A\n"})
    first = run(d).returncode == 0 and run(d, "--check").returncode == 0
    with open(os.path.join(d, "src", EN), "a", encoding="utf-8") as f:
        f.write("b = B\n")
    stale = run(d, "--check").returncode != 0
    print(("ok    " if first and stale else "FAIL  ") + "--check sees a stale table")
    fails += not (first and stale)
# YKit's own and the tests' catalogs are what their .ftl files make
for args in ([], ["--src", os.path.join(KIT, "tests", "i18n", "locales"), "--ids", os.path.join(KIT, "tests", "i18n", "test_tr_ids.h"),
              "--table", os.path.join(KIT, "tests", "i18n", "test_tr_table.c"), "--name", "test", "--prefix", "T_", "--drop", "t-",
              "--also", os.path.join(KIT, "src", "i18n", "locales"), "--pseudo"],
             ["--for", os.path.join(KIT, "src", "i18n", "locales"), "--src", os.path.join(KIT, "tests", "i18n", "pack"),
              "--table", os.path.join(KIT, "tests", "i18n", "test_pack.c"), "--name", "test"]):
    r = subprocess.run([sys.executable, "-I", GEN, "--check", *args], capture_output=True, text=True, cwd=KIT)
    good = r.returncode == 0
    print(("ok    " if good else "FAIL  ") + (("the tests' pack" if "--for" in args else "the tests' catalog") if args else "YKit's catalog") + " is current" + ("" if good else ": " + r.stderr.strip()))
    fails += not good
print("ok" if not fails else f"FAIL: {fails}")
sys.exit(1 if fails else 0)
