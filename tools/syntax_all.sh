#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
# Strict compile (syntax only) of every lincp source for both roles. usage: tools/syntax_all.sh   (from the root of this tree, after tools/build_host.sh se and ev: it uses their generated configuration)
for role in se ev; do
  flags="-DCH_A_ONLY"; [ $role = ev ] && flags="$flags -DEV_CONFIG"
  for f in lincp/src/*.c; do
    out=$(cc -std=gnu99 -Wall -Wextra -Wdeclaration-after-statement -fsyntax-only $flags -I lincp/include -I host/build/$role/gen -I host/core/include -I host/core/coreapi -I host/core/transport -I open-lincp-stack/tests/stubs $f 2>&1)
    printf '%s %s: %s errors, %s warnings\n' "$role" "$(basename $f)" "$(printf '%s\n' "$out" | grep -c 'error:')" "$(printf '%s\n' "$out" | grep -c 'warning:')"
  done
done
