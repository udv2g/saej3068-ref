#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
# Host build of lincp against the stub HAL, for one role. usage: tools/build_host.sh se|ev [extra cc flags]   (from the root of this tree)
# Needs: python3, cc, patch, and the open LIN stack (python3 -I tools/open_stack.py fetch). Output: host/build/<role>/test_seam (run it), host/build/<role>/objs/*.o
set -e
role=$1; shift || true
case "$role" in se|ev) ;; *) echo "usage: $0 se|ev" >&2; exit 2;; esac
b=host/build/$role; rm -rf "$b"; mkdir -p "$b/gen" "$b/objs"
# 1. the open core with the open LIN stack's patches applied (a copy; the export, open-lincp-stack/, stays verbatim). tools/open_stack.py
#    checks the export is the pinned commit and rebuilds the copy when it was patched from another one.
python3 -I tools/open_stack.py core host/core >/dev/null
# 2. generated configuration for the role, and the identifier header for the guard
PYTHONPATH=open-lincp-stack/src python3 -m lingen --config lin/ref-$role.toml --out "$b/gen" >/dev/null
python3 -I tools/frames_json_to_ids_h.py "$b/gen/frames.json" "$b/gen/lincp_frame_ids_gen.h"
python3 -I tools/lin_cfg_split_init.py "$b/gen"   # the start-up has no copy-down: initial frame data in ROM, copied by lin_cfg_init_data()
# 3. compile: core (unmodified upstream + patches, our driver stub), generated tables, lincp, host HAL, test
roleflag=""; [ $role = ev ] && roleflag="-DEV_CONFIG -DROLE_EV"
inc="-Ilincp/include -Iports/host -I$b/gen -Ihost/core/include -Ihost/core/coreapi -Ihost/core/transport -Iopen-lincp-stack/tests/stubs"
san="-fsanitize=address,undefined -fno-omit-frame-pointer"
objs=""
for f in host/core/coreapi/*.c host/core/transport/*.c host/core/diagnostic/*.c host/core/lowlevel/lin.c open-lincp-stack/tests/stubs/lin_port_stub.c; do
  o=$b/objs/core_$(basename "$f").o; cc -std=c99 -w $san $inc -c "$f" -o "$o"; objs="$objs $o"
done
cc -std=c99 -w $san $inc -c "$b/gen/lin_cfg.c" -o "$b/objs/lin_cfg.o"; objs="$objs $b/objs/lin_cfg.o"
for f in lincp/src/*.c; do
  o=$b/objs/lincp_$(basename "$f").o
  cc -std=gnu99 -Wall -Wextra -Wno-unused-parameter -Wdeclaration-after-statement $san -DCH_A_ONLY $roleflag $inc "$@" -c "$f" -o "$o"; objs="$objs $o"
done
cc -std=c99 -Wall -Wextra $san $inc -c ports/host/hal_host.c -o "$b/objs/hal_host.o"; objs="$objs $b/objs/hal_host.o"
cc -std=gnu99 -Wall -Wextra -Wno-unused-parameter $san -DCH_A_ONLY $roleflag $inc "$@" tests/host/test_seam.c $objs -o "$b/test_seam"
echo "built $b/test_seam"
