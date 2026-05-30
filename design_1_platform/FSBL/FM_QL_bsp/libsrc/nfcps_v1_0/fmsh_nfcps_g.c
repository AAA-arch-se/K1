#include "fmsh_ps_parameters.h"
#include "fmsh_nfcps_lib.h"

/******************************************************************************
* This table contains configuration information for each NFC
* device in the system.
******************************************************************************/
FNfcPs_Config_T FNfcPs_ConfigTable[FPS_NFC_NUM_INSTANCES] =
{
    {
        FPS_NFC_S_DEVICE_ID,
        FPS_NFC_S_BASEADDR,
        FPS_NFC_S_FLASHWIDTH
    }
}; 