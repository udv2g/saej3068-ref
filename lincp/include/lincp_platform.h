/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * lincp_platform.h - the types and spellings the ported reference sources use, in one place, so that no source file includes a
 * device or compiler-supplied header (the reference's hidef.h / derivative.h / types.h). C90 plus <stdint.h> and <stdbool.h>.
 */
#ifndef LINCP_PLATFORM_H
#define LINCP_PLATFORM_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef _FAR_
#define _FAR_            /* the HC12 compiler's far-pointer qualifier: a port that needs it defines it before including this file */
#endif

/* The reference's boolean and level spellings. */
#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif
#ifndef ON
#define ON  1
#define OFF 0
#endif
#ifndef OUTPUT
#define OUTPUT 1
#define INPUT  0
#endif

#endif /* LINCP_PLATFORM_H */
