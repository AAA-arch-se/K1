/******************************************************************************
*
* Copyright (C) 2018 - 2028 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/******************************************************************************
*
* @file  fmsh_usb_class_storage.c
*
* This file contains header fmsh_usb_lib.h & fmsh_usb_class_storage.h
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
#include "fmsh_usb_class_storage.h"

/************************** Constant Definitions *****************************/
#define DISK_ADDRESS 0x100000
const static SCSI_INQUIRY scsiInquiry[] = {

	{
		0x00,
		0x80,
		0x00,
		0x01,
		0x1f,
		0x00,
		0x00,
		0x00,
		{"FMSH  "},		/* Vendor ID */
		{"PS USB VirtDisk"},	/* Product ID */
		{"1.00"}		/* Revision */
	},
	{
		0x00,
		0x80,
		0x02,
		0x02,
		0x1F,
		0x00,
		0x00,
		0x00,
		{"FMSH  "},		/* Vendor ID */
		{"PS USB VirtDisk"},	/* Product ID */
		{"1.00"}		/* Revision */
	}
};

/**************************** Type Definitions *******************************/

/***************** Macros (Inline Functions) Definitions *********************/
#define htonl(val)	((((u32)(val) & 0x000000FF)<<24) |	\
			 (((u32)(val) & 0x0000FF00)<<8)  |	\
			 (((u32)(val) & 0x00FF0000)>>8)  |	\
			 (((u32)(val) & 0xFF000000)>>24))

#define htons(x)	(u16) ((((u16)(x))<<8) | (((u16)(x))>>8))

/************************** Variable Definitions *****************************/
#ifdef USB_STORAGE_CASE
static  u8 aDescStr0[]=
{
	4, STRING_DESCRIPTOR, LANGID_US_L, LANGID_US_H, // codes representing languages
};

static  u8 aDescStr1[]= // Manufacturer
{
	(0x12+2), STRING_DESCRIPTOR,
	'F', 0x0, 'M', 0x0, 'S', 0x0, 'H', 0x0, '-', 0x0, 'P', 0x0, 'S', 0x0, 'O', 0x0,
	'C', 0x0,
};

static  u8 aDescStr2[]= // Product
{
	(0x30+2), STRING_DESCRIPTOR,
	'U', 0x0, 'S', 0x0, 'B', 0x0, ' ', 0x0, '2', 0x0, '.', 0x0, '0', 0x0, ' ', 0x0,
	'F', 0x0, 'l', 0x0, 'a', 0x0, 's', 0x0, 'h', 0x0, ' ', 0x0, 'D', 0x0, 'r', 0x0,
	'i', 0x0, 'v', 0x0, 'e', 0x0, ' ', 0x0, 'D', 0x0, 'i', 0x0, 's', 0x0, 'k', 0x0
};

static  u8 aDescStr3[]= // Manufacturer
{
	0x20, STRING_DESCRIPTOR,
	'2', 0x0, 'A', 0x0, '4', 0x0, '9', 0x0, '8', 0x0, '7', 0x0, '6', 0x0, 'D', 0x0,
	'9', 0x0, 'C', 0x0, 'C', 0x0, '1', 0x0, 'A', 0x0, 'A', 0x0, '4', 0x0, 
};

static  u8 aDescStr4[]= // Manufacturer
{
	(0x26+2), STRING_DESCRIPTOR,
	'M', 0x0, 'a', 0x0, 's', 0x0, 's', 0x0, ' ', 0x0, 'S', 0x0, 't', 0x0, 'o', 0x0,
	'r', 0x0, 'a', 0x0, 'g', 0x0, 'e', 0x0, ' ', 0x0, 'G', 0x0, 'a', 0x0, 'd', 0x0, 
        'g', 0x0, 'e', 0x0, 't', 0x0
};

static  u8 aDescStr5[]= // Product
{
	(0x30+2), STRING_DESCRIPTOR,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0
};
#endif

FUsbStorageDev_T g_UsbStorageDev;
static __attribute__ ((aligned(64))) u8 txBuffer[128];

u32 g_UsbStorageRbcWrOffset=0;
u32 g_UsbStorageRbcWrRxBytes=0;
/************************** Function Prototypes ******************************/
#ifdef USB_STORAGE_CASE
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
void SendCSW(u32 len)
{
     g_UsbStorageDev.csw.dCSWSignature = 0x53425355;
     g_UsbStorageDev.csw.dCSWTag = g_UsbStorageDev.cbw.dCBWTag;
     g_UsbStorageDev.csw.dCSWDataResidue = len;
     g_UsbStorageDev.csw.bCSWStatus = 0;
     g_UsbStorageDev.phase = USB_EP_STATE_STATUS;
}

void ParseCBW()
{
        u32	Offset;
        u32 block=0;
        u16 len=0;
    
        switch(g_UsbStorageDev.cbw.CBWCB[0])
        {
              case USB_RBC_INQUIRY:
                g_UsbStorageDev.phase = USB_EP_STATE_DATA_IN;
                g_UsbStorageDev.currTrans.Ptr = (u8 *) &scsiInquiry[0];
                g_UsbStorageDev.currTrans.Length = sizeof(scsiInquiry[0]);
                g_UsbStorageDev.disk=(u8*)DISK_ADDRESS;
                break;
              case USB_RBC_TEST_UNIT_READY:
                g_UsbStorageDev.phase = USB_EP_STATE_STATUS;
                g_UsbStorageDev.currTrans.Length = 0;
                break;
              case USB_UFI_GET_CAP_LIST: {
                SCSI_CAP_LIST	*CapList;
                
                CapList = (SCSI_CAP_LIST *) txBuffer;
                CapList->listLength	= 8;
                CapList->descCode	= 3;
                CapList->numBlocks	= htonl(STORAGE_NUM_BLOCKS);
                CapList->blockLength = htons(STORAGE_BLOCK_SIZE);
                g_UsbStorageDev.phase = USB_EP_STATE_DATA_IN;
                g_UsbStorageDev.currTrans.Ptr = txBuffer;
                g_UsbStorageDev.currTrans.Length =  sizeof(SCSI_CAP_LIST);
              }
              break;
             case USB_RBC_READ_CAP: {
                SCSI_READ_CAPACITY	*Cap;
                
                Cap = (SCSI_READ_CAPACITY *) txBuffer;
                Cap->numBlocks = htonl(STORAGE_NUM_BLOCKS - 1);
                Cap->blockSize = htonl(STORAGE_BLOCK_SIZE);
                g_UsbStorageDev.phase = USB_EP_STATE_DATA_IN;
                g_UsbStorageDev.currTrans.Ptr = txBuffer;
                g_UsbStorageDev.currTrans.Length = sizeof(SCSI_READ_CAPACITY);
              }
              break;
            case USB_RBC_READ:
                //Offset = htonl(((SCSI_READ_WRITE *) (g_UsbStorageDev.cbw.CBWCB))->block) *
		//	STORAGE_BLOCK_SIZE;
                
                block+=g_UsbStorageDev.cbw.CBWCB[2];
                block<<=8;
                block+=g_UsbStorageDev.cbw.CBWCB[3];
                block<<=8;
                block+=g_UsbStorageDev.cbw.CBWCB[4];
                block<<=8;
                block+=g_UsbStorageDev.cbw.CBWCB[5];
                
                len+=g_UsbStorageDev.cbw.CBWCB[7];
                len<<=8;
                len+=g_UsbStorageDev.cbw.CBWCB[8];
                
                Offset = block * STORAGE_BLOCK_SIZE;
		g_UsbStorageDev.phase = USB_EP_STATE_DATA_IN;
		g_UsbStorageDev.currTrans.Ptr = g_UsbStorageDev.disk + Offset;
		g_UsbStorageDev.currTrans.Length = len * STORAGE_BLOCK_SIZE;
		break;
             case USB_RBC_MODE_SENSE:
                memcpy(txBuffer, "\003\000\000\000", 4);
                g_UsbStorageDev.phase = USB_EP_STATE_DATA_IN;
                g_UsbStorageDev.currTrans.Ptr = txBuffer;
                g_UsbStorageDev.currTrans.Length = 4;
                break;
              case USB_RBC_MEDIUM_REMOVAL:
                g_UsbStorageDev.phase = USB_EP_STATE_STATUS;
                g_UsbStorageDev.currTrans.Length = 0;
                break;
              case USB_RBC_MODE_SELECT:
                g_UsbStorageDev.phase = USB_EP_STATE_DATA_OUT;
                g_UsbStorageDev.currTrans.Ptr = txBuffer;
                g_UsbStorageDev.currTrans.Length = 24;
                break;
              case USB_RBC_VERIFY:
                g_UsbStorageDev.phase = USB_EP_STATE_STATUS;
                g_UsbStorageDev.currTrans.Length = 0;
                break;
              case USB_RBC_WRITE:
                //Offset = htonl(((SCSI_READ_WRITE *) &dev->cbw.CBWCB)->block) *
                //  STORAGE_BLOCK_SIZE;
                 block+=g_UsbStorageDev.cbw.CBWCB[2];
                block<<=8;
                block+=g_UsbStorageDev.cbw.CBWCB[3];
                block<<=8;
                block+=g_UsbStorageDev.cbw.CBWCB[4];
                block<<=8;
                block+=g_UsbStorageDev.cbw.CBWCB[5];
                
                len+=g_UsbStorageDev.cbw.CBWCB[7];
                len<<=8;
                len+=g_UsbStorageDev.cbw.CBWCB[8];
                
                Offset = block * STORAGE_BLOCK_SIZE;
                
                g_UsbStorageDev.phase = USB_EP_STATE_DATA_OUT;
                g_UsbStorageDev.currTrans.Ptr = g_UsbStorageDev.disk + Offset;
                g_UsbStorageDev.currTrans.Length =len * STORAGE_BLOCK_SIZE;
                break;
                
              case USB_RBC_STARTSTOP_UNIT: 
              {
                u8 immed;
                
                immed = ((SCSI_START_STOP *) &(g_UsbStorageDev.cbw.CBWCB))->immed;
                /* If the immediate bit is 0 we are supposed to send
                * a success status.
                */
               if (0 == (immed & 0x01)) {
                  g_UsbStorageDev.phase = USB_EP_STATE_STATUS;
                  g_UsbStorageDev.currTrans.Length = 0;
                }
                break;
              }
              
              case USB_SYNC_SCSI:
                g_UsbStorageDev.phase = USB_EP_STATE_STATUS;
                g_UsbStorageDev.currTrans.Length = 0;
                break;
        default:
          g_UsbStorageDev.phase = USB_EP_STATE_STATUS;
          break;
        }
}
