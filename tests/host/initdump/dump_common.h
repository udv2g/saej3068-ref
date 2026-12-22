/* SPDX-License-Identifier: BSD-3-Clause */
/* Host test support: each dump_<file>.c includes one lincp source file (so it can see the file's static objects) and reports the bytes of
   every object that has a non-zero initial value (or had one in the reference port). tools/dump_initial_values.py builds and runs it. */
#ifndef DUMP_COMMON_H
#define DUMP_COMMON_H
typedef void (*dump_emit_fn)(const char *name, const void *p, unsigned n);
#define DUMP(file, obj) emit(file ":" #obj, (const void *)&(obj), (unsigned)sizeof(obj))
#endif
