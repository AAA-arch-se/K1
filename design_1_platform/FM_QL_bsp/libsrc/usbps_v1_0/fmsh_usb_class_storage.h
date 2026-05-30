/******************************************************************************
*
* Copyright (C) 2018 - 2028 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/******************************************************************************
*
* @file  fmsh_usb_class_storage.h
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

#ifndef FMSH_USB_CLASS_STORAGE_H
#define FMSH_USB_CLASS_STORAGE_H

#ifdef __cplusplus
extern "C" {
#endif

/***************************** Include Files *********************************/
#include "fmsh_ps_parameters.h"
#include "fmsh_common.h"
#include "fmsh_usb_lib.h"
#include "fmsh_usb_dev.h"
  
/************************** Constant Definitions *****************************/
#define CONFIG_DESC_TOTAL_SIZE   	(CONFIG_DESC_SIZE+INTERFACE_DESC_SIZE+ENDPOINT_DESC_SIZE*2)
/*
 * Mass storage opcodes.
 */
#define USB_RBC_TEST_UNIT_READY		0x00
#define USB_RBC_REQUEST_SENSE		0x03
#define USB_RBC_FORMAT				0x04
#define USB_RBC_INQUIRY				0x12
#define USB_RBC_MODE_SELECT			0x15
#define USB_RBC_MODE_SENSE			0x1a
#define USB_RBC_STARTSTOP_UNIT		0x1b
#define USB_RBC_MEDIUM_REMOVAL		0x1e
#define USB_UFI_GET_CAP_LIST		0x23
#define USB_RBC_READ_CAP			0x25
#define USB_RBC_READ				0x28
#define USB_RBC_WRITE				0x2a
#define USB_RBC_VERIFY				0x2f
#define USB_SYNC_SCSI				0x35

/* Virtual Flash memory related definitions.
 */

#define VFLASH_SIZE			0x10000000	/* 256MB space */

#define VFLASH_BLOCK_SIZE	0x200
#define VFLASH_NUM_BLOCKS	(VFLASH_SIZE/VFLASH_BLOCK_SIZE)

/* Class request opcodes.
 */
#define USB_CLASSREQ_MASS_STORAGE_RESET	0xFF
#define USB_CLASSREQ_GET_MAX_LUN		0xFE

/* SCSI machine states
 */
#define USB_EP_STATE_COMMAND		0
#define USB_EP_STATE_DATA_IN		1
#define USB_EP_STATE_DATA_OUT		2
#define USB_EP_STATE_STATUS			3
   

/* Virtual Flash memory related definitions */
#define STORAGE_SIZE			0x10000	/* 64KB space */
#define STORAGE_BLOCK_SIZE		0x200
#define STORAGE_NUM_BLOCKS		(STORAGE_SIZE/STORAGE_BLOCK_SIZE)
   
/**************************** Type Definitions ******************************/

/*
 * The following structures define USB storage class requests. The details of
 * the contents of those structures are not important in the context of this
 * example.
 */
typedef struct {
	u32 dCBWSignature;
	u32 dCBWTag;
	u32 dCBWDataTransferLength;
	u8  bmCBWFlags;
	u8  cCBWLUN;
	u8  bCBWCBLength;
	u8  CBWCB[16];
} USB_CBW;

typedef struct {
	u32 dCSWSignature;
	u32 dCSWTag;
	u32 dCSWDataResidue;
	u8  bCSWStatus;
} USB_CSW;

typedef	struct {
	u8 deviceType;
	u8 rmb;
	u8 version;
	u8 blah;
	u8 additionalLength;
	u8 sccs;
	u8 info0;
	u8 info1;
	u8 vendorID[8];
	u8 productID[16];
	u8 revision[4];
} SCSI_INQUIRY;

typedef struct {
	u8  reserved[3];
	u8  listLength;
	u32 numBlocks;
	u8  descCode;
	u8  blockLengthMSB;
	u16 blockLength;
} SCSI_CAP_LIST;

typedef struct {
	u32 numBlocks;
	u32 blockSize;
} SCSI_READ_CAPACITY;

typedef struct {
	u8  opCode;
	u8  reserved1;
	u32 block;
	u8  reserved2;
	u16 length;
	u8  control;
} SCSI_READ_WRITE;

typedef struct {
	u8  opCode;
	u8  immed;
	u8  reserved1;
	u8  reserved2;
	u8  start;
	u8  control;
} SCSI_START_STOP;


typedef struct {
	u8	*Ptr;
	u32	Length;
}USB_TRANS;

typedef struct FUsbStorageDev {
	u8			*disk;
	u8			*diskptr;
	u32			disksize;
	u32			bytesleft;
	u8			phase;
       
 __attribute__ ((aligned(32))) 	USB_CBW cbw;
 __attribute__ ((aligned(32)))	USB_CSW csw;
        USB_TRANS		currTrans;
}FUsbStorageDev_T;

extern FUsbStorageDev_T g_UsbStorageDev;

/************************** Function Prototypes ******************************/
u32 FUsbPs_Ch9StringReply(u8 *BufPtr,u8 indx);

void SendCSW(u32 len);

void ParseCBW();

#ifdef __cplusplus
}
#endif

#endif /* XUSB_CLASS_STORAGE_H */
