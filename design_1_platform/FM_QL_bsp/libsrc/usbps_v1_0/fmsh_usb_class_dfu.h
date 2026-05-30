/******************************************************************************
*
* Copyright (C) 2018 - 2028 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/******************************************************************************
*
* @file  fmsh_usb_class_dfu.h
*
* This file contains header 
*
* @note		None.
*
* MODIFICATION HISTORY:
*
*<pre>
* Ver   Who  Date     Changes
* ----- ---- -------- ---------------------------------------------
* 0.01   lq  1/26/2021  First Release
*</pre>
******************************************************************************/

#ifndef FMSH_USB_CLASS_DFU_H
#define FMSH_USB_CLASS_DFU_H

#ifdef __cplusplus
extern "C" {
#endif

/***************************** Include Files *********************************/
#include "fmsh_ps_parameters.h"
#include "fmsh_common.h"
#include "fmsh_usb_lib.h"
#include "fmsh_usb_dev.h"

/************************** Constant Definitions *****************************/
#define CONFIG_DESC_TOTAL_SIZE   	(CONFIG_DESC_SIZE+INTERFACE_DESC_SIZE+ENDPOINT_DESC_SIZE*2+INTERFACE_DESC_SIZE+DFU_DESCFUNC_SIZE)

/* DFU status */
#define DFU_STATUS_OK               0x00U
/* DFU alternate setting value when in run-time mode */
#define DFU_ALT_SETTING 			0x1U
  
enum DFU_STATES
{
        STATE_APP_IDLE=0x00U,
        STATE_APP_DETACH= 0x01U,
        STATE_DFU_IDLE=0x02U,
        STATE_DFU_DOWNLOAD_SYNC=0x03U,
        STATE_DFU_DOWNLOAD_BUSY=0x04U,
        STATE_DFU_DOWNLOAD_IDLE=0x05U,
        STATE_DFU_ERROR=0x0AU
};

/**************************** Type Definitions ******************************/
typedef struct{
	u8 CurrState;
	u8 NextState;
	u8 CurrStatus;
	u8 GotReset;
	u32 CurrentInf; /* current interface */
	u8 GotDnloadRqst;
	u32 TotalBytesDnloaded;
	u8 DfuWaitForInterrupt;
	u8 RuntimeToDfu;
        u8* DfuVirtFlash;
        u8 DfuDownloadDone;
        //u32 DfuDownloadLen;
}DfuIf;


extern DfuIf DfuObj;


/************************** Function Prototypes ******************************/
u32 FUsbPs_Ch9StringReply(u8 *BufPtr,u8 indx);

void FUsbPs_DfuClassReq(FUsbDevPs_T* usbDev);

void FUsbPs_DfuSetIntf(DEVICE_REQUEST *SetupData);

u32 FUsbPs_DfuGetStatusReply(u8 *BufPtr);

u32 FUsbPs_DfuDownload(u32 fifoCntByte);

#ifdef __cplusplus
}
#endif

#endif /* XUSB_CLASS_STORAGE_H */
