/*****************************************************************************/
/**
*
* @file bspconfig.h
*
* </pre>
* MODIFICATION HISTORY:
*
* Ver   Who     Date     Changes
* ----- ------- -------- ---------------------------------------------------
* 1.00  hzq     2022/11/14 first release
* </pre>
*
* @note
*
* None.
*
******************************************************************************/

#ifndef BSPCONFIG_H  /* prevent circular inclusions */
#define BSPCONFIG_H  /* by using protection macros */

/*********************************************************************
*
*  PSOC_DCACHE_ENABLE should be set to 1 if using dcache 
*
*********************************************************************/
#define PSOC_CACHE_ENABLE       1

/*********************************************************************
*
*  USE_AMP should be set to 1 if project is used in AMP application to 
*  avoid from clean L2 Cache 
*
*********************************************************************/
#define USE_AMP                 0

#define USE_DDR                 (1)
//#define DDR_SIZE_256M
//#define DDR_SIZE_512M
#define DDR_SIZE_1G

/*********************************************************************
*
*  PS_PREINITED should be set to 1 if ps is pre-inited 
*  in fsbl or ps_init.mac..., otherwise this value should keep 0
*
*********************************************************************/
#define PS_PREINITED        (0)

#endif /*end of __BSPCONFIG_H_*/
