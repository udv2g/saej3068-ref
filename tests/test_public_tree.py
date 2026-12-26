# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The tree as it is published: its file rules, and that what its documents point at exists.

  * the content rules of tools/tree_files.py hold for every file of the tree (no home-directory path, no mixed line endings, and, in a working
    copy that has a publish-rules.json, none of its forbidden texts)
  * .gitignore keeps out what the tools fetch or generate, and the matcher reads its patterns the way git does for this tree's patterns
  * every relative link of every Markdown file leads to a file or directory of the tree, and every #anchor to a heading of its target
  * every tree path a Markdown file names in backticks exists, or is one .gitignore keeps out (something a tool makes), or, for the paths the
    documents name inside the open LIN stack, exists in its export (open-lincp-stack/; without the export those few are not checked)
"""
import json
import os
import re
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, "tools"))
import tree_files  # noqa: E402

TREE = tree_files.tree_files(ROOT)
TREE_SET = set(TREE)
TREE_DIRS = {"/".join(p.split("/")[:i]) for p in TREE for i in range(1, p.count("/") + 1)}
MARKDOWN = [p for p in TREE if p.endswith(".md")]
LINK = re.compile(r"\]\(([^)\s]+)\)")
CODE_PATH = re.compile(r"`((?:lincp|j1939|ports|tools|tests|oracle|lin|docs)/[A-Za-z0-9_./-]+)`")
STACK = os.path.join(ROOT, "open-lincp-stack")


def _read(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8") as fh:
        return fh.read()


def anchors(text):
    """The anchors GitHub gives the headings of a Markdown text."""
    out = set()
    for line in text.splitlines():
        m = re.match(r"^#{1,6}\s+(.*?)\s*$", line)
        if m:
            h = m.group(1).replace("`", "").lower()
            h = re.sub(r"[^\w\- ]", "", h)
            out.add(h.replace(" ", "-"))
    return out


class ContentRules(unittest.TestCase):
    def test_no_file_breaks_a_content_rule(self):
        hits = tree_files.scan(ROOT)
        self.assertEqual(hits, [], "\n".join("%s:%d: %s" % h for h in hits))

    def test_the_rules_file_is_never_part_of_the_tree(self):
        self.assertNotIn(tree_files.RULES_FILE, TREE_SET)

    def test_a_forbidden_text_and_an_excluded_file_are_handled(self):
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(d, ".gitignore"), "w") as fh:
                fh.write("/made/\n*.tmp\n")
            with open(os.path.join(d, tree_files.RULES_FILE), "w") as fh:
                json.dump({"exclude": ["/notes.md"], "forbidden": ["SYNTHETIC-TOKEN-Q7"], "hold": ["SYNTHETIC-HOLD-Q7"]}, fh)
            for rel, text in (("a.md", "fine\nSYNTHETIC-TOKEN-Q7 here\n"), ("notes.md", "SYNTHETIC-TOKEN-Q7\n"), ("made/x.c", "SYNTHETIC-TOKEN-Q7\n"),
                              ("b.tmp", "x"), ("c.c", "one\r\ntwo\n"), ("e.md", "SYNTHETIC-HOLD-Q7\n"), ("d.py", "p = '/" + "home/someone/x'\n")):
                os.makedirs(os.path.dirname(os.path.join(d, rel)), exist_ok=True)
                with open(os.path.join(d, rel), "w", newline="") as fh:
                    fh.write(text)
            self.assertEqual(tree_files.tree_files(d), [".gitignore", "a.md", "c.c", "d.py", "e.md"])
            whats = sorted((rel, what.split(" (")[0]) for rel, _n, what in tree_files.scan(d))
            self.assertEqual(whats, [("a.md", "matches a rule of publish-rules.json"), ("c.c", "mixed line endings"),
                                     ("d.py", "a path into a home directory")])
            self.assertIn("e.md", [rel for rel, _n, _w in tree_files.scan(d, holds=True)])     # a held section stops the export, not the tests
            with self.assertRaises(SystemExit):
                tree_files.export(os.path.join(d, "out"), root=d)


class Ignore(unittest.TestCase):
    def test_what_the_tools_make_is_kept_out(self):
        pats, _ = tree_files.rules(ROOT)
        for rel in ("open-lincp-stack", "host", "lin/out", "std"):
            self.assertTrue(tree_files.excluded(rel, True, pats), rel)
        for rel in ("tools/__pycache__", "tests/__pycache__"):
            self.assertTrue(tree_files.excluded(rel, True, pats), rel)
        for rel in ("lincp", "j1939", "ports", "tools", "tests", "oracle", "lin", "lin/ldf", "docs"):
            self.assertFalse(tree_files.excluded(rel, True, pats), rel)

    def test_the_pattern_forms_this_tree_uses(self):
        ex = tree_files.excluded
        self.assertTrue(ex("host", True, ["/host/"]))
        self.assertFalse(ex("tests/host", True, ["/host/"]))       # anchored
        self.assertFalse(ex("host", False, ["/host/"]))            # a directory pattern does not take a file
        self.assertTrue(ex("a/b/x.pyc", False, ["*.pyc"]))          # unanchored: any directory
        self.assertTrue(ex("lin/out", True, ["/lin/out/"]))
        self.assertTrue(ex("cw-x", True, ["/cw-*/"]))


class DocumentsPointAtTheTree(unittest.TestCase):
    def test_every_relative_link_and_anchor_resolves(self):
        bad = []
        for md in MARKDOWN:
            base = os.path.dirname(md)
            for target in LINK.findall(_read(md)):
                if re.match(r"^[a-z]+:", target):
                    continue
                path, _, anchor = target.partition("#")
                rel = os.path.normpath(os.path.join(base, path)).replace(os.sep, "/") if path else md
                if rel not in TREE_SET and rel not in TREE_DIRS:
                    bad.append("%s: %s (no such file in the tree)" % (md, target))
                    continue
                if anchor and rel.endswith(".md") and anchor not in anchors(_read(rel)):
                    bad.append("%s: %s (no such heading)" % (md, target))
        self.assertEqual(bad, [], "\n".join(bad))

    def test_every_tree_path_a_document_names_exists(self):
        pats, _ = tree_files.rules(ROOT)
        bad = []
        for md in MARKDOWN:
            for p in CODE_PATH.findall(_read(md)):
                rel = p.rstrip("/").rstrip(".")
                if rel in TREE_SET or rel in TREE_DIRS:
                    continue
                parts = rel.split("/")
                if any(tree_files.excluded("/".join(parts[:i]), True, pats) or tree_files.excluded("/".join(parts[:i]), False, pats)
                       for i in range(1, len(parts) + 1)):
                    continue        # something a tool makes (lin/out/...)
                bad.append((md, p, rel))
        if os.path.isdir(STACK):
            bad = [b for b in bad if not os.path.exists(os.path.join(STACK, b[2]))]     # a path inside the open LIN stack
        elif bad:
            self.skipTest("open-lincp-stack/ is not fetched: %d path(s) not checked" % len(bad))
        self.assertEqual(bad, [], "\n".join("%s: `%s`" % b[:2] for b in bad))

    def test_every_markdown_file_carries_the_licence_line(self):
        missing = [md for md in MARKDOWN if "SPDX-License-Identifier: BSD-3-Clause" not in _read(md)[:300]]
        self.assertEqual(missing, [])


if __name__ == "__main__":
    unittest.main()
