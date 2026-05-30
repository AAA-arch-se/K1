/*
 * Uncomment one of the following two lines, depending on the target,
 * if ps7/psu init source files are added in the source directory for
 * compiling example outside of IAR.
 */
#include "ps_init.h"
#include "fmsh_common.h"

void init_platform()
{
    /*
     * If you want to run this example outside of IAR,
     * uncomment one of the following two lines and also #include "ps7_init.h"
     * or #include "ps7_init.h" at the top, depending on the target.
     * Make sure that the ps7/psu_init.c and ps7/psu_init.h files are included
     * along with this example source files for compilation.
     */
    u32 Status = PS_INIT_SUCCESS;
    Status = ps_init();    
    if (Status != PS_INIT_SUCCESS) 
    {
      fmsh_print("PS7_INIT_FAIL!\n\r");
      while(1){};
    } 
}

void cleanup_platform()
{
}
