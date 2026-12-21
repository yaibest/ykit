#!/usr/bin/env python3
"""Generate a text catalog for ykit/i18n.h from Fluent files, <src>/<tag>/*.ftl.

    tools/gen-i18n.py                YKit's own catalog (src/i18n/locales -> src/i18n/kit_tr_*), and the languages'
                                     header (include/ykit/i18n_locales.h, from src/i18n/locales.txt)
    tools/gen-i18n.py --check        fail when the files are not what the .ftl files make

    A program's catalog (its own words; it links ykit):
    gen-i18n.py --src <dir> --ids <file.h> --table <file.c> --name <c name> --prefix <ENUM_> [--drop <id prefix>]
                [--include <header the table includes>] [--skip <file.ftl>]... [--also <another catalog's src>]...
                [--check]

The subset of Fluent (https://projectfluent.org/fluent/guide/), the way Winc writes its locales (crates/winc-i18n/
locales, Apache-2.0; taken from ycode's tools/gen-i18n.py on 2026-12-21):

    # a comment, ## a section
    id = text with { $name } in it
    id =
        a text over
        several lines
    id = { $n ->
        [one] one file
       *[other] { $n } files
    }

Placeables are a variable ({ $name }), a quoted literal ({ "{" }) or a select on a variable, whose keys are a number, a
plural category (the language's rules: i18n.c kit_tr_plural) or any word (the built-in $platform is macos, windows or
linux); one key, starred, is the default. No terms, attributes or functions.

en-US is the source: every message is there. Another language may leave one out (the English text is used) but may
not have one English lacks or use a variable English's does not. The languages and their order are YKit's
(src/i18n/locales.txt); a catalog's folder may have fewer, never another. --also: another catalog the same program
links; no id may be in both.

A pattern goes into C as a string: text as it is, then for a placeable \\x01name\\x02 (a variable) or \\x03name\\x02 (a
select), each variant \\x04key\\x02 ... \\x05, the select closed by \\x06.

Two pseudo languages are made from en-US, for testing only (built when KIT_TR_PSEUDO is 1: YKIT_PSEUDO_LOCALES):
en-XA, every letter accented, the text 40 % longer and in [brackets] (cut, overflowing, pieced together or never
translated text shows); ar-XB, every word right to left (U+202E ... U+202C) and the language's direction RTL.
"""
import argparse
import math
import os
import re
import sys

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(KIT, "src", "i18n", "locales.txt")
SOURCE = "en-US"
PLURALS = {"one-other": "KIT_PLURAL_ONE_OTHER", "other": "KIT_PLURAL_OTHER"}   # i18n.h's kit_plural
PSEUDO = [("en-XA", "[Éñĝļîšĥ]", "one-other", "ltr"),
          ("ar-XB", "‮RTL‬ pseudo", "one-other", "rtl")]

ID_RE = re.compile(r"^([a-z][a-z0-9-]*)\s*=\s?(.*)$")


class FtlError(Exception):
    pass


def read_manifest(path=MANIFEST):
    """[(tag, native name, plural, direction)] in order"""
    out = []
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            parts = line.split(None, 3)
            if len(parts) != 4 or parts[1] not in PLURALS or parts[2] not in ("ltr", "rtl"):
                raise FtlError(f"{path}:{n}: expected: tag plural ltr|rtl name")
            out.append((parts[0], parts[3].strip(), parts[1], parts[2]))
    if not out or out[0][0] != SOURCE:
        raise FtlError(f"{path}: {SOURCE} must come first")
    return out


def parse_file(path):
    """{id: pattern source text (joined lines)} for one .ftl file, in order"""
    out = {}
    cur = None
    lines = []
    with open(path, encoding="utf-8") as f:
        raw = f.read().split("\n")

    def finish():
        if cur is None:
            return
        if not lines[0].strip() and not any(l.strip() for l in lines[1:]):
            raise FtlError(f"{path}: {cur} has no text")
        # Fluent: a multiline value drops the common indent; trailing blank lines go
        while lines and not lines[-1].strip():
            lines.pop()
        first, rest = lines[0], lines[1:]
        indent = min((len(l) - len(l.lstrip(" ")) for l in rest if l.strip()), default=0)
        rest = [l[indent:] for l in rest]
        text = "\n".join(([first] if first.strip() else []) + rest)
        out[cur] = text

    for n, line in enumerate(raw, 1):
        if line.startswith("#"):
            finish()
            cur, lines = None, []
            continue
        m = ID_RE.match(line)
        if m:
            finish()
            cur = m.group(1)
            if cur in out:
                raise FtlError(f"{path}:{n}: {cur} twice")
            lines = [m.group(2)]
            continue
        if cur is None:
            if line.strip():
                raise FtlError(f"{path}:{n}: cannot read: {line!r}")
            continue
        if line.strip() and not line.startswith(" ") and not line.startswith("}"):
            raise FtlError(f"{path}:{n}: cannot read: {line!r}")
        lines.append(line)
    finish()
    return out


class Pattern:
    """a parsed pattern: list of parts; a part is str, ("var", name) or ("sel", name, [(key, default, parts)])"""

    def __init__(self, src, where, parts=None):
        self.src, self.i, self.where = src, 0, where
        self.parts = self.parse(top=True) if parts is None else parts
        self.vars = set()
        self.collect(self.parts)

    def err(self, msg):
        raise FtlError(f"{self.where}: {msg} at {self.src[self.i:self.i + 20]!r}")

    def parse(self, top=False):
        parts, text = [], ""
        while self.i < len(self.src):
            c = self.src[self.i]
            if c == "{":
                if text:
                    parts.append(text)
                    text = ""
                self.i += 1
                parts.append(self.placeable())
            elif c == "}":
                if top:
                    self.err("a } with no {")
                break
            elif not top and c == "\n":
                # a variant's text ends at its line's end, unless the next line is indented more
                # than the variant keys (Fluent's multiline variant)
                rest = self.src[self.i + 1:]
                if re.match(r"\s*(\*?\[|})", rest):
                    break
                text += "\n"
                self.i += 1
                while self.i < len(self.src) and self.src[self.i] == " ":
                    self.i += 1
            else:
                if c in "\x01\x02\x03\x04\x05\x06":
                    self.err("a control character")
                text += c
                self.i += 1
        if text:
            parts.append(text)
        return parts

    def skip_space(self):
        while self.i < len(self.src) and self.src[self.i] in " \n":
            self.i += 1

    def placeable(self):
        self.skip_space()
        if self.src.startswith('"', self.i):
            j = self.src.index('"', self.i + 1)
            lit = self.src[self.i + 1:j]
            self.i = j + 1
            self.skip_space()
            self.expect("}")
            return lit
        m = re.compile(r"\$([a-z][a-z0-9_]*)").match(self.src, self.i)
        if not m:
            self.err("expected $name or a literal")
        name = m.group(1)
        self.i = m.end()
        self.skip_space()
        if self.src.startswith("}", self.i):
            self.i += 1
            return ("var", name)
        if not self.src.startswith("->", self.i):
            self.err("expected } or ->")
        self.i += 2
        variants = []
        while True:
            self.skip_space()
            if self.src.startswith("}", self.i):
                self.i += 1
                break
            default = False
            if self.src.startswith("*", self.i):
                default = True
                self.i += 1
            m = re.compile(r"\[\s*([A-Za-z0-9_-]+)\s*\]").match(self.src, self.i)
            if not m:
                self.err("expected [key]")
            self.i = m.end()
            while self.i < len(self.src) and self.src[self.i] == " ":
                self.i += 1
            variants.append((m.group(1), default, self.parse()))
        if sum(1 for v in variants if v[1]) != 1:
            self.err("a select needs one default (*[key])")
        return ("sel", name, variants)

    def expect(self, s):
        if not self.src.startswith(s, self.i):
            self.err(f"expected {s}")
        self.i += len(s)

    def collect(self, parts):
        for p in parts:
            if isinstance(p, tuple):
                self.vars.add(p[1])
                if p[0] == "sel":
                    for _, _, sub in p[2]:
                        self.collect(sub)

    def encode(self, parts=None):
        parts = self.parts if parts is None else parts
        out = ""
        for p in parts:
            if isinstance(p, str):
                out += p
            elif p[0] == "var":
                out += "\x01" + p[1] + "\x02"
            else:
                out += "\x03" + p[1] + "\x02"
                for key, default, sub in p[2]:
                    out += "\x04" + ("*" if default else "") + key + "\x02" + self.encode(sub) + "\x05"
                out += "\x06"
        return out


# ---- the pseudo languages ----

ACCENT = dict(zip("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ",
                  "åƀçðéƒĝĥîĵķļɱñöþ"
                  "ǫŕšţûṽŵẋýž"
                  "ÅƁÇÐÉƑĜĤÎĴĶĻḾÑÖÞ"
                  "ǪŔŠŢÛṼŴẊÝŽ"))
PAD = "öñé ţŵö ţĥŕéé ƒöûŕ ƒîṽé " \
      "šîẋ šéṽéñ éîĝĥţ ñîñé ţéñ "
FORMAT_RE = re.compile(r"(%[a-zA-Z%])")   # CUI's own formats in a few messages ("%d unchanged lines", "%M %Y")


def _letters(parts):
    n = 0
    for p in parts:
        if isinstance(p, str):
            n += sum(1 for ch in FORMAT_RE.sub("", p) if not ch.isspace())
        elif p[0] == "sel":
            n += max((_letters(sub) for _, _, sub in p[2]), default=0)
    return n


def _map_text(parts, fn):
    out = []
    for p in parts:
        if isinstance(p, str):
            out.append("".join(piece if FORMAT_RE.fullmatch(piece) else fn(piece) for piece in FORMAT_RE.split(p) if piece))
        elif p[0] == "sel":
            out.append(("sel", p[1], [(k, d, _map_text(sub, fn)) for k, d, sub in p[2]]))
        else:
            out.append(p)
    return out


def pseudo_long(p):
    parts = _map_text(p.parts, lambda s: "".join(ACCENT.get(ch, ch) for ch in s))
    pad = math.ceil(_letters(p.parts) * 0.4)
    tail = (" " + (PAD * (pad // len(PAD) + 1))[:pad].rstrip()) if pad else ""
    return Pattern("", p.where + " (en-XA)", ["["] + parts + [tail + "]"])


def pseudo_rtl(p):
    def flip(s):
        return re.sub(r"(\S+)", lambda m: "‏‮" + m.group(1) + "‬‏", s)
    return Pattern("", p.where + " (ar-XB)", _map_text(p.parts, flip))


# ---- generating ----

def c_string(s):
    out = '"'
    for ch in s.encode("utf-8"):
        c = chr(ch)
        if c == '"':
            out += '\\"'
        elif c == "\\":
            out += "\\\\"
        elif c == "\n":
            out += "\\n"
        elif ch < 0x20 or ch >= 0x7f:
            out += "\\%03o" % ch
        else:
            out += c
    return out + '"'


def load(src, tags, skip=()):
    """{tag: {id: Pattern}} for the tags that have a folder under src (en-US must)"""
    locales = {}
    for tag in tags:
        d = os.path.join(src, tag)
        if not os.path.isdir(d):
            if tag == SOURCE:
                raise FtlError(f"{src}: no {SOURCE}")
            continue
        msgs = {}
        for name in sorted(os.listdir(d)):
            if not name.endswith(".ftl") or name in skip:
                continue
            for k, v in parse_file(os.path.join(d, name)).items():
                if k in msgs:
                    raise FtlError(f"{tag}/{name}: {k} is in another file too")
                msgs[k] = Pattern(v, f"{tag}/{name}: {k}")
        locales[tag] = msgs
    for name in sorted(os.listdir(src)):
        if os.path.isdir(os.path.join(src, name)) and name not in tags:
            raise FtlError(f"{src}/{name}: not a language YKit knows (src/i18n/locales.txt)")
    source = locales[SOURCE]
    for tag, msgs in locales.items():
        for k, p in msgs.items():
            if k not in source:
                raise FtlError(f"{tag}: {k} is not in {SOURCE}")
            extra = p.vars - source[k].vars - {"platform"}
            if extra:
                raise FtlError(f"{tag}: {k} uses {sorted(extra)}, which {SOURCE} does not")
    return locales


def enum_name(prefix, drop, k):
    if drop and k.startswith(drop):
        k = k[len(drop):]
    return prefix + k.replace("-", "_")


def gen_locales_header(manifest, rel):
    h = [f"/* Generated by YKit's tools/gen-i18n.py from {rel}: do not edit. The languages, in their order. */",
         "#ifndef KIT_I18N_LOCALES_H", "#define KIT_I18N_LOCALES_H", "",
         "#ifndef KIT_TR_PSEUDO", "#define KIT_TR_PSEUDO 0   /* 1 (YKIT_PSEUDO_LOCALES): en-XA and ar-XB too, for testing */",
         "#endif", ""]
    for i, (tag, *_rest) in enumerate(manifest):
        h.append(f"#define KIT_LOCALE_{tag.replace('-', '_').upper()} {i}")
    h.append(f"#define KIT_LOCALES_REAL {len(manifest)}")
    for i, (tag, *_rest) in enumerate(PSEUDO):
        h.append(f"#define KIT_LOCALE_{tag.replace('-', '_').upper()} {len(manifest) + i}   /* only when KIT_TR_PSEUDO */")
    h += [f"#define KIT_TR_LOCALES (KIT_LOCALES_REAL + (KIT_TR_PSEUDO ? {len(PSEUDO)} : 0))", "", "#endif", ""]
    return "\n".join(h)


def gen_catalog(a, manifest):
    tags = [m[0] for m in manifest]
    locales = load(a.src, tags, set(a.skip or ()))
    source = locales[SOURCE]
    ids = sorted(source)
    for other in a.also or ():
        theirs = load(other, tags)[SOURCE]
        both = sorted(set(ids) & set(theirs))
        if both:
            raise FtlError(f"{a.src} and {other} both have {', '.join(both[:8])}")
    enums = [enum_name(a.prefix, a.drop, k) for k in ids]
    if len(set(enums)) != len(enums):
        raise FtlError(f"{a.src}: two ids make the same name with --drop {a.drop!r}")
    sym = f"kit_tr_{a.name}"
    guard = re.sub(r"[^A-Z0-9]", "_", os.path.basename(a.ids).upper())
    rel = os.path.relpath(a.src, a.root)
    h = [f"/* Generated by YKit's tools/gen-i18n.py from {rel}: do not edit. */",
         f"#ifndef {guard}", f"#define {guard}", "", '#include "ykit/i18n.h"', "", "enum {"]
    h += [f"    {e}," for e in enums]
    h += [f"    {a.prefix}COUNT", "};", "", f"extern const kit_tr_catalog {sym};", "", "#endif", ""]

    n = len(ids)
    c = [f"/* Generated by YKit's tools/gen-i18n.py from {rel}: do not edit. */",
         f'#include "{a.include or os.path.basename(a.ids)}"', ""]
    if a.locales_info:
        c += ["/* the languages (src/i18n/locales.txt), then the pseudo ones */",
              "const kit_tr_locale_info kit_tr_locale_table[KIT_TR_LOCALES] = {"]
        for tag, native, plural, d in manifest:
            c.append(f"    {{ {c_string(tag)}, {c_string(native)}, {PLURALS[plural]}, {str(d == 'rtl').lower()} }},")
        c.append("#if KIT_TR_PSEUDO")
        for tag, native, plural, d in PSEUDO:
            c.append(f"    {{ {c_string(tag)}, {c_string(native)}, {PLURALS[plural]}, {str(d == 'rtl').lower()} }},")
        c += ["#endif", "};", ""]
    c += ["/* the ids in order (sorted: kit_tr_find searches them) */", f"static const char *const names[{n}] = {{"]
    c += [f"    {c_string(k)}," for k in ids]
    c += ["};", "", "/* 0 plain text, 1 only $platform in it, 2 other variables */", f"static const unsigned char kinds[{n}] = {{"]
    kinds = []
    for k in ids:
        vs = set(source[k].vars)
        for tag in locales:
            if k in locales[tag]:
                vs |= locales[tag][k].vars
        kinds.append(0 if not vs else 1 if vs == {"platform"} else 2)
    c += ["    " + ", ".join(str(x) for x in kinds[i:i + 32]) + "," for i in range(0, n, 32)]
    c += ["};", ""]
    missing = {}

    def table(tag, pats, note):
        c.append(f"/* {tag}{note} */")
        c.append(f"static const char *const t_{tag.replace('-', '_')}[{n}] = {{")
        for k in ids:
            p = pats.get(k)
            c.append(f"    {c_string(p.encode())}," if p is not None else "    NULL,")
        c.extend(["};", ""])

    for tag in tags:
        if tag not in locales:
            continue
        for k in ids:
            if k not in locales[tag]:
                missing.setdefault(tag, []).append(k)
        table(tag, locales[tag], "" if tag == SOURCE else ": NULL where it has none (the English text is used)")
    c.append("#if KIT_TR_PSEUDO")
    table("en-XA", {k: pseudo_long(p) for k, p in source.items()}, ": made from en-US (accented, 40 % longer, bracketed)")
    table("ar-XB", {k: pseudo_rtl(p) for k, p in source.items()}, ": made from en-US (each word right to left)")
    c += ["#endif", "", "/* by language (locales.txt's order); NULL: a language this catalog has nothing in */",
          "static const char *const *const tables[KIT_TR_LOCALES] = {"]
    c += [f"    {('t_' + t.replace('-', '_')) if t in locales else 'NULL'}," for t in tags]
    c += ["#if KIT_TR_PSEUDO", "    t_en_XA,", "    t_ar_XB,", "#endif", "};", "",
          f"static char *cache[KIT_TR_LOCALES * {n}];   /* (kit_tr: a message with only $platform in it, formatted once) */", "",
          f"const kit_tr_catalog {sym} = {{ {c_string(a.name)}, {n}, names, kinds, tables, cache }};", ""]
    return "\n".join(h), "\n".join(c), missing


def main():
    ap = argparse.ArgumentParser(description="ykit/i18n.h catalogs from Fluent files")
    ap.add_argument("--src", default=os.path.join(KIT, "src", "i18n", "locales"))
    ap.add_argument("--ids", default=os.path.join(KIT, "src", "i18n", "kit_tr_ids.h"))
    ap.add_argument("--table", default=os.path.join(KIT, "src", "i18n", "kit_tr_table.c"))
    ap.add_argument("--include", help="what the table includes for the ids (default: the ids header's name)")
    ap.add_argument("--name", default="kit", help="the catalog: kit_tr_<name>")
    ap.add_argument("--prefix", default="KIT_TR_")
    ap.add_argument("--drop", default=None, help="an id prefix left out of the enum's names")
    ap.add_argument("--skip", action="append", help="a .ftl file name that is not this catalog's")
    ap.add_argument("--also", action="append", help="another catalog's src: no id in both")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    own = os.path.abspath(a.src) == os.path.abspath(os.path.join(KIT, "src", "i18n", "locales"))
    if own and a.drop is None:
        a.drop = "kit-"
    a.locales_info = own
    a.root = KIT if own else os.getcwd()
    try:
        manifest = read_manifest()
        h, c, missing = gen_catalog(a, manifest)
    except FtlError as e:
        print(f"gen-i18n: {e}", file=sys.stderr)
        return 1
    paths = {a.ids: h, a.table: c}
    if own:
        paths[os.path.join(KIT, "include", "ykit", "i18n_locales.h")] = gen_locales_header(manifest, "src/i18n/locales.txt")
    if a.check:
        stale = [p for p, text in paths.items() if not os.path.exists(p) or open(p, encoding="utf-8").read() != text]
        if stale:
            print("gen-i18n: out of date, run gen-i18n.py: " + ", ".join(os.path.relpath(p) for p in stale), file=sys.stderr)
            return 1
    else:
        for p, text in paths.items():
            with open(p, "w", encoding="utf-8") as f:
                f.write(text)
    for tag, ks in missing.items():
        print(f"gen-i18n: {tag} has no text for {len(ks)}: {', '.join(ks[:8])}{' ...' if len(ks) > 8 else ''}",
              file=sys.stderr if a.check else sys.stdout)
    return 0


if __name__ == "__main__":
    sys.exit(main())
