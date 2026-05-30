/******************************************************************************
*
* Copyright (C) 2009 - 2019 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/*****************************************************************************/
/**
* @file mmu_table.s
*
*
* The overview of translation table memory attributes is described below.
*
*|                       | Memory Range            | Definition in Translation Table   |
*|-----------------------|-------------------------|-----------------------------------|
*| ROM & AXI_SRAM        | 0x00000000 - 0x00100000 | Normal write-back Cacheable       |
*| DDR                   | 0x00100000 - 0x001FFFFF | UnCacheable                       |
*| DDR                   | 0x00200000 - 0x3FFFFFFF | Normal write-back Cacheable       |
*| PL                    | 0x40000000 - 0xBFFFFFFF | Strongly Ordered                  |
*| Reserved              | 0xC0000000 - 0xDFFFFFFF | Unassigned                        |
*| Memory mapped devices | 0xE0000000 - 0xE1EFFFFF | Device Memory                     |
*| AHB_SRAM              | 0xE1F00000 - 0xE1FFFFFF | UnCacheable                       |
*| Linear QSPI - XIP     | 0xE2000000 - 0xE5FFFFFF | Normal write-through cacheable    |
*| Memory mapped devices | 0xE6000000 - 0xFFFFFFFF | Device Memory                     |
*
* <pre>
* MODIFICATION HISTORY:
*
* Ver   Who     Date     Changes
* ----- ------- -------- ---------------------------------------------------
* 1.00 hzq      22/1114 add  DDR size selection support
* </pre>

* @note
*
* For region 0x00000000 - 0x00100000, a system where AXI_SRAM is less than 1MB,
* region after DDR and before PL is marked as undefined/reserved in translation
* table. Some region are reserved  but due to granual size of 1MB, it is not
* possible to define separate regions for them.

**************************************************************************************/

#include "bspconfig.h"

#define DDR_START   (0x00100000)
#if defined(DDR_SIZE_256M)
  #define DDR_END     (0x0fffffff)
#elif defined(DDR_SIZE_512M)
  #define DDR_END     (0x1fffffff) 
#elif defined(DDR_SIZE_1G)
  #define DDR_END     (0x3fffffff)
#endif
#define DDR_SIZE    ((DDR_END - DDR_START) + 1)
#define DDR_REG     (DDR_SIZE / 0x100000)
#define DDR_REG_CACHE   DDR_REG
#define DDR_RESERVE     (0x3FF - DDR_REG)

    SECTION .mmu_tbl:CODE:NOROOT(2)
    PUBLIC MMUTable
    ARM

MMUTable:
    /* Each table entry occupies one 32-bit word and there are
     * 4096 entries, so the entire table takes up 16KB.
     * Each entry covers a 1MB section.
     */
SECT    set     0
                                    /* 0x00000000 - 0x00100000 (cacheable )*/
        DC32    SECT + 0x15de6      /* S=b1 TEX=b101 AP=b11, Domain=b1111, C=b0, B=b1 */
/*
SECT    set     SECT+0x100000       //  (DDR UnCacheable)
#if (USE_DDR == 1)
        DC32    SECT + 0xc02        // S=b1 TEX=b101 AP=b11, Domain=b1111, C=b0, B=b0
#else
        DC32    SECT + 0
#endif*/

SECT    set     SECT+0x100000
        rept    DDR_REG_CACHE       /*  (DDR Cacheable) */
#if (USE_DDR == 1)
        DC32    SECT + 0x15de6      /* S=b1 TEX=b101 AP=b11, Domain=b1111, C=b0, B=b1 */
#else
        DC32    SECT + 0
#endif
SECT    set     SECT+0x100000
        endr

        rept    DDR_RESERVE       /*  (DDR reserve) */
        DC32    SECT + 0
SECT    set     SECT+0x100000
        endr

        rept    0x0400          /* 0x40000000 - 0x7fffffff (FPGA slave0) */
        DC32    SECT + 0xc02        /* S=b0 TEX=b000 AP=b11, Domain=b0, C=b0, B=b0 */
SECT    set     SECT+0x100000
        endr

        rept    0x0400          /* 0x80000000 - 0xbfffffff (FPGA slave1) */
        DC32    SECT + 0xc02        /* S=b0 TEX=b000 AP=b11, Domain=b0, C=b0, B=b0 */
SECT    set     SECT+0x100000
        endr

        rept    0x0200          /* 0xc0000000 - 0xdfffffff (unassigned/reserved).
                                    * Generates a translation fault if accessed */
        DC32    SECT + 0       /* S=b0 TEX=b000 AP=b00, Domain=b0, C=b0, B=b0 */
SECT    set     SECT+0x100000
        endr

        rept    0x001F              /* 0xE0000000 - 0xE1EFFFFF Device Memory */
        DC32    SECT + 0xc06        /* S=b0 TEX=b000 AP=b11, Domain=b0, C=b0, B=b1 */
SECT    set     SECT+0x100000
        endr

                                    /* 0xE1F00000 - 0xE1FFFFFF  (AHB_SRAM )*/
        DC32    SECT + 0xc02      /* S=b1 TEX=b101 AP=b11, Domain=b1111, C=b0, B=b1 */
SECT    set     SECT+0x100000

        rept    0x0040              /* 0xE2000000 - 0xE5FFFFFF (Linear QSPI - XIP) */
        DC32    SECT + 0xc0a        /* S=b0 TEX=b000 AP=b11, Domain=b0, C=b1, B=b0 */
SECT    set     SECT+0x100000
        endr

        rept    0x01A0              /* 0xE6000000 - 0xFFFFFFFF Device Memory */
        DC32    SECT + 0xc06        /* S=b0 TEX=b000 AP=b11, Domain=b0, C=b0, B=b1 */
SECT    set     SECT+0x100000
        endr

    END
