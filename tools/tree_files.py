#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The files of this tree: what git tracks and what is published, in one definition.

    python3 -I tools/tree_files.py list                 every file of the tree, one path per line (relative to the root)
    python3 -I tools/tree_files.py scan                 the file-content rules (below); exit status 1 with every hit listed
    python3 -I tools/tree_files.py export OUTDIR        copy the tree's files into OUTDIR (new or empty), after a scan that passes

A file belongs to the tree unless a pattern of .gitignore excludes it. A working copy may also hold a file named publish-rules.json (it is
never part of the tree itself): its "exclude" list adds patterns of the same kind for the working copy's own notes and tools, and its "forbidden"
list holds regular expressions that no file of the tree may contain; its "hold" list, markers of a section that is not ready (the tests
accept them, the scan command and the export do not). Without that file, only .gitignore applies and the scan checks the rules
every copy of the tree keeps (tests/test_public_tree.py):

  * no absolute path into a home directory, and no path that starts at one ("~/")
  * no text file mixes line endings (the description files keep the reference's CRLF; everything else is LF)

Patterns (the part of .gitignore's syntax this tree uses): a pattern that starts with "/" is anchored at the root; one that ends with "/" matches
a directory and everything below it; "*" and "?" match within one path component; a pattern without "/" in its middle matches in any directory.
"""
import fnmatch
import json
import os
import re
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RULES_FILE = "publish-rules.json"
ALWAYS_OUT = {".git", RULES_FILE}

HOME_PATH = re.compile(r"(/Users/[A-Za-z]|/home/[a-z]|(?<![\w.])~/[A-Za-z])")
TEXT_SUFFIX = (".c", ".h", ".py", ".sh", ".toml", ".inc", ".md", ".json", ".txt", ".ldf", ".cff", ".prm", "")


def _patterns(path):
    if not os.path.exists(path):
        return []
    out = []
    with open(path, encoding="utf-8") as fh:
        for line in fh:
            line = line.strip()
            if line and not line.startswith("#"):
                out.append(line)
    return out


def rules(root=ROOT, holds=False):
    """(exclude patterns, forbidden regular expressions) for the tree at root; with holds, the hold markers count as forbidden too."""
    pats = _patterns(os.path.join(root, ".gitignore"))
    forbidden = []
    extra = os.path.join(root, RULES_FILE)
    if os.path.exists(extra):
        with open(extra, encoding="utf-8") as fh:
            data = json.load(fh)
        pats += list(data.get("exclude", []))
        forbidden = [re.compile(p) for p in data.get("forbidden", []) + (data.get("hold", []) if holds else [])]
    return pats, forbidden


def _match(pattern, rel, is_dir):
    """Does one pattern exclude the path rel (a directory if is_dir)?"""
    dir_only = pattern.endswith("/")
    p = pattern.rstrip("/")
    anchored = p.startswith("/") or "/" in p
    p = p.lstrip("/")
    if dir_only and not is_dir:
        return False
    if anchored:
        return fnmatch.fnmatchcase(rel, p)
    return fnmatch.fnmatchcase(rel.rsplit("/", 1)[-1], p)


def excluded(rel, is_dir, patterns):
    return any(_match(p, rel, is_dir) for p in patterns)


def tree_files(root=ROOT):
    """Every file of the tree, as paths relative to root with "/" separators, sorted."""
    patterns, _ = rules(root)
    out = []
    for dirpath, dirnames, filenames in os.walk(root):
        reldir = os.path.relpath(dirpath, root).replace(os.sep, "/")
        reldir = "" if reldir == "." else reldir + "/"
        keep = []
        for d in sorted(dirnames):
            rel = reldir + d
            if d in ALWAYS_OUT or excluded(rel, True, patterns):
                continue
            keep.append(d)
        dirnames[:] = keep
        for f in sorted(filenames):
            rel = reldir + f
            if f in ALWAYS_OUT or excluded(rel, False, patterns) or os.path.islink(os.path.join(dirpath, f)):
                continue
            out.append(rel)
    return sorted(out)


def is_text(rel):
    base = rel.rsplit("/", 1)[-1]
    suffix = os.path.splitext(base)[1]
    return suffix in TEXT_SUFFIX or base in (".gitignore", "LICENSE")


def scan(root=ROOT, holds=False):
    """Every breach of the content rules: a list of (path, line number, what). holds: a section waiting to be finished is a breach too."""
    _, forbidden = rules(root, holds)
    hits = []
    for rel in tree_files(root):
        if not is_text(rel):
            continue
        with open(os.path.join(root, rel), "rb") as fh:
            raw = fh.read()
        text = raw.decode("utf-8", errors="replace")
        lines = text.split("\n")
        crlf = sum(1 for l in lines[:-1] if l.endswith("\r"))
        if 0 < crlf < len(lines) - 1:
            hits.append((rel, 0, "mixed line endings (%d of %d lines end in CRLF)" % (crlf, len(lines) - 1)))
        for n, line in enumerate(lines, 1):
            if HOME_PATH.search(line):
                hits.append((rel, n, "a path into a home directory"))
            for rx in forbidden:
                if rx.search(line):
                    hits.append((rel, n, "matches a rule of %s (#%d)" % (RULES_FILE, forbidden.index(rx) + 1)))
    return hits


def export(outdir, root=ROOT):
    hits = scan(root, holds=True)
    if hits:
        raise SystemExit("not exported: %d breach(es) of the content rules (python3 -I tools/tree_files.py scan)" % len(hits))
    if os.path.exists(outdir) and os.listdir(outdir):
        raise SystemExit("not exported: %s is not empty" % outdir)
    files = tree_files(root)
    for rel in files:
        dst = os.path.join(outdir, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(os.path.join(root, rel), dst)
    return files


def main(argv):
    if not argv or argv[0] not in ("list", "scan", "export") or (argv[0] == "export" and len(argv) != 2):
        print(__doc__)
        return 2
    if argv[0] == "list":
        for rel in tree_files():
            print(rel)
        return 0
    if argv[0] == "scan":
        hits = scan(holds=True)
        for rel, n, what in hits:
            print("%s:%d: %s" % (rel, n, what))
        print("%d file(s) scanned, %d hit(s)" % (len([f for f in tree_files() if is_text(f)]), len(hits)))
        return 1 if hits else 0
    files = export(os.path.abspath(argv[1]))
    print("%d files copied to %s" % (len(files), argv[1]))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
