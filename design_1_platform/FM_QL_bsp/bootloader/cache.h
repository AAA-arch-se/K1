/*****************************************************************************/
/**
*
* @file cache.h
*
* This header file contains specific exception related APIs.
* For exception related functions that can be used across all FMSH supported
* processors, please use FMSH_exception.h.
*
* </pre>
* MODIFICATION HISTORY:
*
* Ver   Who     Date     Changes
* ----- ------- -------- ---------------------------------------------------
* 1.00  hzq     2022/11/14 macro PSOC_CACHE_ENABLE and USE_AMP are now in bspconfig.h
* </pre>
*
* @note
*
* None.
*
******************************************************************************/

#ifndef FMSH_CACHE_H /* prevent circular inclusions */
#define FMSH_CACHE_H /* by using protection macros */

#include "bspconfig.h"

#define CONFIG_SYS_CACHELINE_SIZE  (64)  // unit: Byte
#define CACHELINE_SIZE_ALIGN_MASK (~((unsigned long)CONFIG_SYS_CACHELINE_SIZE-1))

void invalidate_icache_all(void);
void icache_disable(void);
void icache_enable(void);

/*
 * Invalidates range in all levels of D-cache/unified cache used:
 * Affects the range [start, stop - 1]
 */
void invalidate_dcache_range(unsigned long start, unsigned long stop);

/*
 * Flush range(clean & invalidate) from all levels of D-cache/unified
 * cache used:
 * Affects the range [start, stop - 1]
 */
void flush_dcache_range(unsigned long start, unsigned long stop);

void flush_dcache_all(void);
void invalidate_dcache_all(void);

void dcache_disable(void);
void dcache_enable(void);

#endif
