/******************************************************************************
*
* Copyright (C) 2018 - 2028 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/******************************************************************************
*
* @file  fmsh_usb_class_dfu.c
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

/***************************** Include Files *********************************/
#include <string.h>           
#include "fmsh_ps_parameters.h"
#include "fmsh_usb_lib.h" 
#include "fmsh_usb_class_dfu.h"




/************************** Constant Definitions *****************************/

/**************************** Type Definitions *******************************/

/***************** Macros (Inline Functions) Definitions *********************/

/************************** Variable Definitions *****************************/
DfuIf DfuObj;

const u8 aDescStr0[]=
{
	4, STRING_DESCRIPTOR, LANGID_US_L, LANGID_US_H, // codes representing languages
};

const u8 aDescStr1[]= // Manufacturer
{
	(0x12+2), STRING_DESCRIPTOR,
	'F', 0x0, 'M', 0x0, 'S', 0x0, 'H', 0x0, '-', 0x0, 'P', 0x0, 'S', 0x0, 'O', 0x0,
	'C', 0x0,
};

const u8 aDescStr2[]= // Product
{
	0x30, STRING_DESCRIPTOR,
	'F', 0x0, 'M', 0x0, 'S', 0x0, 'H', 0x0, '-', 0x0, 'F', 0x0, 'M', 0x0, 'Q', 0x0,
	'L', 0x0, '1', 0x0, '0', 0x0, '0', 0x0, 'T', 0x0, 'A', 0x0, 'I', 0x0, 'D', 0x0,
	'e', 0x0, 'm', 0x0, 'o', 0x0, ' ', 0x0, 'D', 0x0, 'F', 0x0, 'U', 0x0,
};

const u8 aDescStr3[]=
{
	(0x2c+2), STRING_DESCRIPTOR,
	'D', 0x0, 'F', 0x0, 'U', 0x0, ' ', 0x0, '2', 0x0, '.', 0x0, '0', 0x0, ' ', 0x0,
	'e', 0x0, 'm', 0x0, 'u', 0x0, 'l', 0x0, 'a', 0x0, 't', 0x0, 'i', 0x0, 'o', 0x0,
	'n', 0x0, ' ', 0x0, 'v', 0x0, '1', 0x0, '.', 0x0, '1', 0x0
};

const u8 aDescStr4[]= // Manufacturer
{
	0x20, STRING_DESCRIPTOR,
	'2', 0x0, 'A', 0x0, '4', 0x0, '9', 0x0, '8', 0x0, '7', 0x0, '6', 0x0, 'D', 0x0,
	'9', 0x0, 'C', 0x0, 'C', 0x0, '1', 0x0, 'A', 0x0, 'A', 0x0, '4', 0x0, 
};

const u8 aDescStr5[]= // Product
{
	(0x30+2), STRING_DESCRIPTOR,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0
};

/************************** Function Prototypes ******************************/
#ifdef USB_DFU_CASE
u32 FUsbPs_Ch9StringReply(u8 *BufPtr,u8 indx)
{
    u32 Len=0;
    switch(indx)
    {
        case 0:
            Len=sizeof(aDescStr0);
            memcpy(BufPtr, aDescStr0,Len);
            break;
         case 1:
            Len=sizeof(aDescStr1);
            memcpy(BufPtr, aDescStr1,Len);
            break;
         case 2:
            Len=sizeof(aDescStr2);
            memcpy(BufPtr, aDescStr2,Len);
            break;
         case 3:
            Len=sizeof(aDescStr3);
            memcpy(BufPtr, aDescStr3,Len);
            break;
         case 4:
            Len=sizeof(aDescStr4);
            memcpy(BufPtr, aDescStr4,Len);
            break;
         case 5:
            Len=sizeof(aDescStr5);
            memcpy(BufPtr, aDescStr5,Len);
            break;
    }
    return Len;
}
#endif

/*****************************************************************************
 * This function handles setting of DFU state.
 *
 * @param	dfu_state is a value of the DFU state to be set
 *
 * @return
 *				None.
 *
 * @note		None.
 *
 ******************************************************************************/
static void DfuSetState(u32 DfuState) 
{
	switch (DfuState) {

		case STATE_APP_IDLE:
		{
			DfuObj.CurrState = STATE_APP_IDLE;
			DfuObj.NextState = STATE_APP_DETACH;
			DfuObj.CurrStatus = DFU_STATUS_OK;
			DfuObj.RuntimeToDfu = 0U;
		}
		break;

		case STATE_APP_DETACH:
		{
			if (DfuObj.CurrState == STATE_APP_IDLE) {

				DfuObj.CurrState = STATE_APP_DETACH;
				DfuObj.NextState = STATE_DFU_IDLE;

				/* Set this flag to indicate we are going from runtime to dfu mode */
				DfuObj.RuntimeToDfu = 1U;

				/* fall through */
			} else if (DfuObj.CurrState == STATE_DFU_IDLE) {
				/* Wait For USB Reset to happen */
				DfuObj.CurrState = STATE_APP_IDLE;
				DfuObj.NextState = STATE_APP_DETACH;
				DfuObj.CurrStatus = DFU_STATUS_OK;
				break;
			} else {
				goto stall;
			}
		}

		case STATE_DFU_IDLE:
		{
			DfuObj.CurrState = STATE_DFU_IDLE;
			DfuObj.NextState = STATE_DFU_DOWNLOAD_SYNC;
		}
		break;
		case STATE_DFU_DOWNLOAD_SYNC:
		{
			DfuObj.CurrState = STATE_DFU_DOWNLOAD_SYNC;
		}
		break;

		case STATE_DFU_DOWNLOAD_BUSY:
		case STATE_DFU_DOWNLOAD_IDLE:
		case STATE_DFU_ERROR:
		default:
		{
		stall:
			 /* Unsupported command. Stall the end point.*/
			DfuObj.CurrState = STATE_DFU_ERROR;
		}
	}

}


/*****************************************************************************
 * This function set dfu download address.
 *
 * @param	addr is a value of download address.
 *
 * @return
 *				None.
 *
 * @note		None.
 *
 ******************************************************************************/
void FUsbPs_SetDownLoadAddr(u32 addr)
{
    DfuObj.DfuVirtFlash = (u8*)addr;
    return ;
}

/*****************************************************************************
 * This function get dfu download completed flag.
 *
 * @param	
 *
 * @return
 *		        download completed flag.
 *
 * @note		None.
 *
 ******************************************************************************/
u8 FUsbPs_GetDownLoadComplete()
{
   return DfuObj.DfuDownloadDone;
}

void FUsbPs_SetDownLoadComplete(u8 value)
{
   DfuObj.DfuDownloadDone=value;
}

void FUsbPs_DfuSetIntf(DEVICE_REQUEST *SetupData)
{
	/* Setting the alternate setting requested */
	DfuObj.CurrentInf = SetupData->wValue_H*256+SetupData->wValue_L;
	if ((DfuObj.CurrentInf >= DFU_ALT_SETTING) || (DfuObj.RuntimeToDfu == 1U)) {

		/* Clear the flag , before entering into DFU mode from runtime mode */
		if (DfuObj.RuntimeToDfu == 1U)
			DfuObj.RuntimeToDfu = 0U;

		/* Entering DFU_IDLE state */
		DfuSetState(STATE_DFU_IDLE);
	} else {
		/* Entering APP_IDLE state */
		DfuSetState(STATE_APP_IDLE);
	}
}

void FUsbPs_DfuClassReq(FUsbDevPs_T* usbDev)
{
            switch (usbDev->m_oDeviceRequest.bRequest)
            {
                case DFU_DETACH:
                  usbDev->m_uDeviceRequestLength = (u32)((usbDev->m_oDeviceRequest.wLength_H << 8) |
						usbDev->m_oDeviceRequest.wLength_L);
		  usbDev->m_uEp0State = EP0_STATE_GD_DEV_0;
                  break;
                case DFU_DNLOAD:
                  usbDev->m_uDeviceRequestLength = (u32)((usbDev->m_oDeviceRequest.wLength_H << 8) | usbDev->m_oDeviceRequest.wLength_L);
                  if( (DfuObj.TotalBytesDnloaded>0) && (usbDev->m_uDeviceRequestLength==0) )
                  {  
                      DfuObj.TotalBytesDnloaded=0;
                      DfuObj.DfuDownloadDone=TRUE;
                      usbDev->m_uEp0State = EP0_STATE_INIT;
                  }
                  else
                      usbDev->m_uEp0State = EP0_STATE_DFU_DOWNLOAD;
                  break;
                case DFU_GETSTATUS:
                  usbDev->m_uDeviceRequestLength = (u32)((usbDev->m_oDeviceRequest.wLength_H << 8) |
						usbDev->m_oDeviceRequest.wLength_L);
                  usbDev->m_uEp0State = EP0_STATE_DFU_GD_STATUS;
                  break;
                  
                default:
                  break;
            
            }
}

u32 FUsbPs_DfuGetStatusReply(u8 *BufPtr)
{
      static u8 DfuReply[6]={0,};
      u8 i;
      if(DfuObj.CurrState == STATE_DFU_IDLE )
      {
        DfuObj.CurrState = STATE_DFU_DOWNLOAD_SYNC;
        //++DownloadDone;
      }
      else if (DfuObj.CurrState == STATE_DFU_DOWNLOAD_SYNC)
      {
        DfuObj.CurrState = STATE_DFU_DOWNLOAD_BUSY;
      }
      else
      {
        /*Misra C compliance*/
      }
      DfuReply[0] = DfuObj.CurrStatus;
      DfuReply[4] = DfuObj.CurrState;
      for(i=0;i<6;i++)
      {
          *BufPtr++=DfuReply[i];
      }
      return 6;
}

/*****************************************************************************
 *  This function handles EP0 control out transfer.
 *
 * @param
 *   usbDev is usb handle
 *
 * @return
 *
 * @note		None.
 *
 ******************************************************************************/
u32 FUsbPs_DfuDownload(u32 fifoCntByte)
{
     u32 RxBytesLeft = fifoCntByte;
     u32 DownLoadAddr=0;
	if(RxBytesLeft > 0U) 
        {
                //FUsbPs_RdPktEp0(usbDev,&DfuObj.DfuVirtFlash[DfuObj.TotalBytesDnloaded],fifoCntByte);
                //FUsbPs_SetOutEpXferSize(usbDev,EP_TYPE_CONTROL, 1, g_UsbDev.m_uBulkOutEPMaxPktSize);
                DownLoadAddr=(u32)&DfuObj.DfuVirtFlash[DfuObj.TotalBytesDnloaded];
		DfuObj.TotalBytesDnloaded += fifoCntByte;
		DfuObj.CurrState = STATE_DFU_DOWNLOAD_IDLE;
		DfuObj.GotDnloadRqst = 0U;
        } else {/*if (RxBytesLeft == 0U)*/
		DfuObj.CurrState = STATE_DFU_IDLE;
		DfuObj.GotDnloadRqst = 0U;
		//Result = FMSH_FAILURE;
	}
        return DownLoadAddr;
}

