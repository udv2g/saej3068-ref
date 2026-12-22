#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The open LIN stack this tree is built with: where it comes from, the pinned commit, and how its parts are put together.

    python3 -I tools/open_stack.py fetch [--from GIT_DIR_OR_URL]     export the pinned commit into open-lincp-stack/ (not committed)
    python3 -I tools/open_stack.py check                             is open-lincp-stack/ the pinned commit, with its patches intact?
    python3 -I tools/open_stack.py core DEST                         the open core with the stack's patches applied, as a copy in DEST
    python3 -I tools/open_stack.py assemble OUTDIR                   OUTDIR/LIN_Open/core and OUTDIR/LIN_Open/port for the S12 firmware

The stack is the public repository udv2g/open-lincp-stack (BSD-3-Clause), pinned below to one commit. `fetch` takes that commit with
`git archive`, from a local clone (`--from DIR`) or from the public URL (the default; needs the network and git), into `open-lincp-stack/`
at the root of this tree and writes the commit id to its `.ARCHIVE-REV`. Nothing of it is edited here.

What this tree takes from it:
  upstream/mcux-lin_stack   the BSD-3-Clause LIN core of the MCUXpresso SDK, unmodified in the stack;
  patches/0*.patch          the stack's changes to that core (checked against patches/SHA256SUMS, applied in order with `patch -p1`);
  src/lingen                the generator of the LIN configuration (lin/ref-*.toml in, lin_cfg.c/.h and frames.json out);
  ports/s12-sci, ports/common/engine, ports/common/hal, ports/shims/hc12
                            the open S12 SCI LIN driver, its shared byte engine and register sequences, and the two standard-header shims of
                            the 8/16-bit compiler;
  tests/stubs, tests/bench, tests/ports/s12-sci/sim
                            host-test material only (a stub low-level driver, the virtual LIN bus, register-level models of the S12 SCI).

`core` is what tools/build_host.sh and tools/build_pair.py compile on the host. `assemble` is the same core plus the S12 SCI port, laid out
for a firmware project:
  LIN_Open/core/            the patched core (its own LICENSE and notices travel with it; lowlevel/lin_driver.c, the UART wrapper the port
                            replaces, is copied but not built)
  LIN_Open/port/            s12-sci/{include,src}, common/engine/{include,src}, common/hal, shims/hc12, with the port's MANIFEST.toml,
                            INTEGRATION.md and README.md
  LIN_Open/LICENSE, LIN_Open/THIRD-PARTY.md   the stack's licence and third-party list
  LIN_Open/SOURCE.json      the repository, the commit, and the sha256 of every file put there
The include directories go on the compiler's path in the order of the stack's port contract v1, row P4 (docs/PORT-CONTRACT.md at the pinned
commit): PORT_INCLUDES below. tools/s12g96_build.py `prepare` calls `assemble`.
"""
import argparse
import hashlib
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

REPO = "udv2g/open-lincp-stack"
URL = "https://github.com/udv2g/open-lincp-stack.git"
REV = "b88ea8807009f9c4948391d7e35798c3c8db1ce0"   # main of 2026-12-13, the first public commit

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STACK = os.path.join(ROOT, "open-lincp-stack")

NEEDED = ("upstream/mcux-lin_stack", "patches/SHA256SUMS", "src/lingen", "ports/s12-sci", "ports/common/engine", "ports/common/hal",
          "ports/shims/hc12", "tests/stubs", "tests/bench/vbus.c", "tests/ports/s12-sci/sim")

# contract v1 P4: the port's include/, the shared engine's include/, the shared S12SCIV5 sequences, then the source directories the wrapper units
# include from (the port's src/, the shared engine's src/); the shims stand in for <stdint.h> and <stdbool.h>. Paths under ports/ of the stack,
# and under LIN_Open/port/ of an assembled tree.
PORT_INCLUDES = ["s12-sci/include", "common/engine/include", "common/hal", "s12-sci/src", "common/engine/src", "shims/hc12"]
PORT_DIRS = ["s12-sci/include", "s12-sci/src", "common/engine/include", "common/engine/src", "common/hal", "shims/hc12"]
PORT_DOCS = ["s12-sci/MANIFEST.toml", "s12-sci/INTEGRATION.md", "s12-sci/README.md"]


def stack_dir(path=None):
    return os.path.abspath(path or os.environ.get("OPEN_LINCP_STACK") or STACK)


def revision(stack=None):
    try:
        with open(os.path.join(stack_dir(stack), ".ARCHIVE-REV"), encoding="utf-8") as fh:
            return fh.read().strip()
    except OSError:
        return None


def problems(stack=None):
    """What is wrong with the export: an empty list when it is the pinned commit, complete, and its patches are the listed ones."""
    s = stack_dir(stack)
    if not os.path.isdir(s):
        return ["%s is missing: run python3 -I tools/open_stack.py fetch" % s]
    out = []
    rev = revision(s)
    if rev != REV:
        out.append("%s is commit %s, the pin is %s" % (s, rev, REV))
    out += ["missing %s" % n for n in NEEDED if not os.path.exists(os.path.join(s, n))]
    if not out:
        listed = {}
        with open(os.path.join(s, "patches", "SHA256SUMS"), encoding="utf-8") as fh:
            for line in fh:
                if line.strip():
                    digest, name = line.split()
                    listed[name] = digest
        for name in patch_names(s):
            if listed.get(name) != sha256(os.path.join(s, "patches", name)):
                out.append("patches/%s does not match patches/SHA256SUMS" % name)
        out += ["patches/%s is listed but missing" % n for n in listed if not os.path.exists(os.path.join(s, "patches", n))]
    return out


def require(stack=None):
    p = problems(stack)
    if p:
        raise SystemExit("open LIN stack not ready:\n  " + "\n  ".join(p))
    return stack_dir(stack)


def sha256(path):
    with open(path, "rb") as fh:
        return hashlib.sha256(fh.read()).hexdigest()


def patch_names(stack=None):
    d = os.path.join(stack_dir(stack), "patches")
    return sorted(p for p in os.listdir(d) if re.match(r"0\d+.*\.patch$", p))


def fetch(source=None, stack=None):
    """git archive of the pinned commit into the stack directory; the previous export, if any, is replaced."""
    dest = stack_dir(stack)
    tmp = tempfile.mkdtemp(prefix="open-lincp-stack-")
    try:
        if source and os.path.isdir(source):
            repo = source
        else:
            repo = os.path.join(tmp, "repo.git")
            subprocess.run(["git", "init", "-q", "--bare", repo], check=True)
            subprocess.run(["git", "-C", repo, "fetch", "-q", "--depth", "1", source or URL, REV], check=True)
        got = subprocess.run(["git", "-C", repo, "rev-parse", "--verify", REV + "^{commit}"], capture_output=True, text=True)
        if got.returncode != 0 or got.stdout.strip() != REV:
            raise SystemExit("commit %s is not in %s" % (REV, source or URL))
        data = subprocess.run(["git", "-C", repo, "archive", "--format=tar", REV], check=True, capture_output=True).stdout
        new = dest + ".new"
        shutil.rmtree(new, True)
        os.makedirs(new)
        with tarfile.open(fileobj=io.BytesIO(data)) as tf:
            for m in tf.getmembers():
                if m.name.startswith("/") or ".." in m.name.split("/") or not (m.isfile() or m.isdir()):
                    raise SystemExit("unexpected archive member: %s" % m.name)
            if hasattr(tarfile, "data_filter"):
                tf.extractall(new, filter="data")
            else:
                tf.extractall(new)
        with open(os.path.join(new, ".ARCHIVE-REV"), "w", encoding="utf-8") as fh:
            fh.write(REV + "\n")
        shutil.rmtree(dest, True)
        os.rename(new, dest)
    finally:
        shutil.rmtree(tmp, True)
    return require(dest)


def core(dest, stack=None):
    """The core with the stack's patches applied, as a copy in dest. Kept when dest was made from the same commit (dest/.patched)."""
    s = require(stack)
    dest = os.path.abspath(dest)
    try:
        with open(os.path.join(dest, ".patched"), encoding="utf-8") as fh:
            if fh.read().strip() == REV:
                return dest
    except OSError:
        pass
    shutil.rmtree(dest, True)
    shutil.copytree(os.path.join(s, "upstream", "mcux-lin_stack"), dest)
    for name in patch_names(s):
        with open(os.path.join(s, "patches", name), "rb") as fh:
            r = subprocess.run(["patch", "-p1", "-s", "--no-backup-if-mismatch"], cwd=dest, stdin=fh, capture_output=True)
        if r.returncode != 0:
            raise SystemExit("patch %s did not apply: %s" % (name, (r.stdout + r.stderr).decode(errors="replace")[-600:]))
    with open(os.path.join(dest, ".patched"), "w", encoding="utf-8") as fh:
        fh.write(REV + "\n")
    return dest


def assemble(outdir, stack=None):
    """OUTDIR/LIN_Open: the patched core, the S12 SCI port, the stack's licence and third-party list, and SOURCE.json."""
    s = require(stack)
    top = os.path.join(os.path.abspath(outdir), "LIN_Open")
    shutil.rmtree(top, True)
    os.makedirs(top)
    core(os.path.join(top, "core"), s)
    os.remove(os.path.join(top, "core", ".patched"))
    for d in PORT_DIRS:
        shutil.copytree(os.path.join(s, "ports", d), os.path.join(top, "port", d))
    for f in PORT_DOCS:
        shutil.copy2(os.path.join(s, "ports", f), os.path.join(top, "port", f))
    for f in ("LICENSE", "THIRD-PARTY.md"):
        shutil.copy2(os.path.join(s, f), os.path.join(top, f))
    files = {}
    for dirpath, _, names in os.walk(top):
        for n in names:
            p = os.path.join(dirpath, n)
            files[os.path.relpath(p, top).replace(os.sep, "/")] = sha256(p)
    record = {"repository": REPO, "url": URL, "commit": REV, "patches": patch_names(s), "include_order": ["port/" + d for d in PORT_INCLUDES] + ["core/include"],
              "files": dict(sorted(files.items()))}
    with open(os.path.join(top, "SOURCE.json"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(json.dumps(record, indent=1) + "\n")
    return top


def main(argv=None):
    p = argparse.ArgumentParser(description="the pinned open LIN stack (%s at %s)" % (REPO, REV[:7]))
    sub = p.add_subparsers(dest="cmd", required=True)
    f = sub.add_parser("fetch")
    f.add_argument("--from", dest="source", help="a local clone (directory) or a git URL; default %s" % URL)
    sub.add_parser("check")
    c = sub.add_parser("core")
    c.add_argument("dest")
    a = sub.add_parser("assemble")
    a.add_argument("outdir")
    args = p.parse_args(argv)
    if args.cmd == "fetch":
        print("open LIN stack %s exported to %s" % (REV[:7], fetch(args.source)))
    elif args.cmd == "check":
        bad = problems()
        print("\n".join(bad) if bad else "open LIN stack %s at %s: ok" % (REV[:7], stack_dir()))
        return 1 if bad else 0
    elif args.cmd == "core":
        print(core(args.dest))
    else:
        print(assemble(args.outdir))
    return 0


if __name__ == "__main__":
    sys.exit(main())
