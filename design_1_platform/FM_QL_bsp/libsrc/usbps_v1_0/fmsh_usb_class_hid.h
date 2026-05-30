/******************************************************************************
*
* Copyright (C) 2018 - 2028 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/******************************************************************************
*
* @file  fmsh_usb_class_hid.h
*
* This file contains header fmsh_usb_lib.h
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

#ifndef FMSH_USB_CLASS_HID_H
#define FMSH_USB_CLASS_HID_H

#ifdef __cplusplus
extern "C" {
#endif

/***************************** Include Files *********************************/
#include "fmsh_ps_parameters.h"
#include "fmsh_common.h"
#include "fmsh_usb_lib.h"

/************************** Constant Definitions *****************************/
#define CONFIG_DESC_TOTAL_SIZE   	(CONFIG_DESC_SIZE+INTERFACE_DESC_SIZE+HID_DESC_SIZE+ENDPOINT_DESC_SIZE)

#define REPORT_DESC_SIZE 52
  
enum HID_REQUEST_CODE
{
	HID_SET      = 0x0A,
	HID_GETREPORT     = 0x06
};
extern u8 report_desc[REPORT_DESC_SIZE];
/************************** Function Prototypes ******************************/
u32 FUsbPs_Ch9StringReply(u8 *BufPtr,u8 indx);


#ifdef __cplusplus
}
#endif

#endif /* XUSB_CLASS_STORAGE_H */
