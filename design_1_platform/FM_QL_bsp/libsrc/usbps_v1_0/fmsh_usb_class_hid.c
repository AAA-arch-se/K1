/******************************************************************************
*
* Copyright (C) 2018 - 2028 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/******************************************************************************
*
* @file  fmsh_usb_class_hid.c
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
#include "fmsh_usb_class_hid.h"

/************************** Constant Definitions *****************************/


/**************************** Type Definitions *******************************/
#ifdef USB_HID_CASE
static const u8 aDescStr0[]=
{
	4, STRING_DESCRIPTOR, LANGID_US_L, LANGID_US_H, // codes representing languages
};

static const u8 aDescStr1[]= // Manufacturer
{
	(0x12+2), STRING_DESCRIPTOR,
	'F', 0x0, 'M', 0x0, 'S', 0x0, 'H', 0x0, '-', 0x0, 'P', 0x0, 'S', 0x0, 'O', 0x0,
	'C', 0x0,
};

static const u8 aDescStr2[]= // Product
{
	(0x30+2), STRING_DESCRIPTOR,
	'U', 0x0, 'S', 0x0, 'B', 0x0, ' ', 0x0, '2', 0x0, '.', 0x0, '0', 0x0, ' ', 0x0,
	'H', 0x0, 'I', 0x0, 'D', 0x0, ' ', 0x0, 'K', 0x0, 'e', 0x0, 'y', 0x0, 'b', 0x0,
	'o', 0x0, 'a', 0x0, 'r', 0x0, 'd', 0x0, '7', 0x0, '0', 0x0, '4', 0x0, '5', 0x0
};

static const u8 aDescStr3[]= // Manufacturer
{
	(0x1E+2), STRING_DESCRIPTOR,
	'2', 0x0, 'A', 0x0, '4', 0x0, '9', 0x0, '8', 0x0, '7', 0x0, '6', 0x0, 'D', 0x0,
	'9', 0x0, 'C', 0x0, 'C', 0x0, '1', 0x0, 'A', 0x0, 'A', 0x0, '4', 0x0, 
};

static const u8 aDescStr4[]= // Manufacturer
{
	(0x1E+2), STRING_DESCRIPTOR,
	'K', 0x0, 'e', 0x0, 'y', 0x0, 'b', 0x0, 'o', 0x0, 'a', 0x0, 'r', 0x0, 'd', 0x0,
	' ', 0x0, 'G', 0x0, 'a', 0x0, 'd', 0x0, 'g', 0x0, 'e', 0x0, 't', 0x0
};

static const u8 aDescStr5[]= // Product
{
	(0x30+2), STRING_DESCRIPTOR,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0,
	'7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0, '7', 0x0, 'A', 0x0, 'B', 0x0, 'C', 0x0
};
#endif
/***************** Macros (Inline Functions) Definitions *********************/

/************************** Variable Definitions *****************************/

u8 report_desc[REPORT_DESC_SIZE] = {
//	 0x05, 0x01,     /* USAGE_PAGE (Generic Desktop)           */
//	 0x09, 0x06,     /* USAGE (Keyboard)                       */
//	 0xa1, 0x01,     /* COLLECTION (Application)               */
//	 0x05, 0x07,     /*   USAGE_PAGE (Keyboard)                */
//	 0x19, 0xe0,     /*   USAGE_MINIMUM (Keyboard LeftControl) */
//	 0x29, 0xe7,     /*   USAGE_MAXIMUM (Keyboard Right GUI)   */
//	 0x15, 0x00,     /*   LOGICAL_MINIMUM (0)                  */
//	 0x25, 0x01,     /*   LOGICAL_MAXIMUM (1)                  */
//	 0x75, 0x01,     /*   REPORT_SIZE (1)                      */
//	 0x95, 0x08,     /*   REPORT_COUNT (8)                     */
//	 0x81, 0x02,     /*   INPUT (Data,Var,Abs)                 */
//	 0x95, 0x01,     /*   REPORT_COUNT (1)                     */
//	 0x75, 0x08,     /*   REPORT_SIZE (8)                      */
//	 0x81, 0x03,     /*   INPUT (Cnst,Var,Abs)                 */
//	 0x95, 0x05,     /*   REPORT_COUNT (5)                     */
//	 0x75, 0x01,     /*   REPORT_SIZE (1)                      */
//	 0x05, 0x08,     /*   USAGE_PAGE (LEDs)                    */
//	 0x19, 0x01,     /*   USAGE_MINIMUM (Num Lock)             */
//	 0x29, 0x05,     /*   USAGE_MAXIMUM (Kana)                 */
//	 0x91, 0x02,     /*   OUTPUT (Data,Var,Abs)                */
//	 0x95, 0x01,     /*   REPORT_COUNT (1)                     */
//	 0x75, 0x03,     /*   REPORT_SIZE (3)                      */
//	 0x91, 0x03,     /*   OUTPUT (Cnst,Var,Abs)                */
//	 0x95, 0x06,     /*   REPORT_COUNT (6)                     */
//	 0x75, 0x08,     /*   REPORT_SIZE (8)                      */
//	 0x15, 0x00,     /*   LOGICAL_MINIMUM (0)                  */
//	 0x25, 0x65,     /*   LOGICAL_MAXIMUM (101)                */
//	 0x05, 0x07,     /*   USAGE_PAGE (Keyboard)                */
//	 0x19, 0x00,     /*   USAGE_MINIMUM (Reserved)             */
//	 0x29, 0x65,     /*   USAGE_MAXIMUM (Keyboard Application) */
//	 0x81, 0x00,     /*   INPUT (Data,Ary,Abs)                 */
//	 0xc0            /* END_COLLECTION                         */
  	 0x05, 0x01,     /* USAGE_PAGE (Generic Desktop)           */
	 0x09, 0x02,     /* USAGE (Keyboard)                       */
	 0xa1, 0x01,     /* COLLECTION (Application)               */
	 0x09, 0x01,     /*   USAGE_PAGE (Keyboard)                */
	 0xA1, 0x00,     /*   USAGE_MINIMUM (Keyboard LeftControl) */
	 0x05, 0x09,     /*   USAGE_MAXIMUM (Keyboard Right GUI)   */
	 0x19, 0x01,     /*   LOGICAL_MINIMUM (0)                  */
	 0x29, 0x03,     /*   LOGICAL_MAXIMUM (1)                  */
	 0x15, 0x00,     /*   REPORT_SIZE (1)                      */
	 0x25, 0x01,     /*   REPORT_COUNT (8)                     */
	 0x75, 0x01,     /*   INPUT (Data,Var,Abs)                 */
	 0x95, 0x03,     /*   REPORT_COUNT (1)                     */
	 0x81, 0x02,     /*   REPORT_SIZE (8)                      */
	 0x75, 0x05,     /*   INPUT (Cnst,Var,Abs)                 */
	 0x95, 0x01,     /*   REPORT_COUNT (5)                     */
	 0x81, 0x01,     /*   REPORT_SIZE (1)                      */
	 0x05, 0x01,     /*   USAGE_PAGE (LEDs)                    */
	 0x09, 0x30,     /*   USAGE_MINIMUM (Num Lock)             */
	 0x09, 0x31,     /*   USAGE_MAXIMUM (Kana)                 */
	 0x09, 0x38,     /*   OUTPUT (Data,Var,Abs)                */
	 0x15, 0x81,     /*   REPORT_COUNT (1)                     */
	 0x25, 0x7F,     /*   REPORT_SIZE (3)                      */
	 0x75, 0x08,     /*   OUTPUT (Cnst,Var,Abs)                */
	 0x95, 0x03,     /*   REPORT_COUNT (6)                     */
	 0x81, 0x06,     /*   REPORT_SIZE (8)                      */
	 0xC0, 0xC0
};

/************************** Function Prototypes ******************************/
#ifdef USB_HID_CASE
u32 FUsbPs_Ch9StringReply(u8 *BufPtr,u8 indx)
{
    u32 Len=0;
    switch(indx)
    {
        case 0:
            Len=sizeof(aDescStr0);
            memcpy(BufPtr, aDescStr0,2);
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


