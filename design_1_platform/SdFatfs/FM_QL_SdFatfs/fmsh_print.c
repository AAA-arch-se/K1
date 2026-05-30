/******************************************************************************
*
* Copyright (C) 2018 - 2028 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/*****************************************************************************/
/**
* @file  fmsh_print.c
*
* This file contains 
*
* @note		None.
*
* MODIFICATION HISTORY:
*
*<pre>
* Ver   Who  Date     Changes
* ----- ---- -------- ---------------------------------------------
* 0.01   wfb  11/23/2018  First Release
*</pre>
******************************************************************************/

/***************************** Include Files *********************************/
#include <stdio.h>
#include "fmsh_print.h"
#include "fmsh_ps_parameters.h"
#include "fmsh_common_delay.h"

/************************** Constant Definitions *****************************/

/**************************** Type Definitions *******************************/

/***************** Macros (Inline Functions) Definitions *********************/

/************************** Function Prototypes ******************************/

/************************** Variable Definitions *****************************/
FUartPs_T g_UART;
static void SendData(FUartPs_T *dev,char *UartBuffer,u32 NumBytes);
void fmsh_print(const char *ptr,...) ;

void fmsh_print(const char *ptr,...)                               
{
#ifdef STDOUT_BASEADDRESS
  va_list ap;
  char string[256];
  va_start(ap,ptr);
  vsnprintf(string,256,ptr,ap);
  SendData(&g_UART,string,strlen(string));  	
  va_end(ap);
#else
    printf(ptr);
#endif
    return ;
}

static void SendData(FUartPs_T *dev,char *UartBuffer,u32 NumBytes)
{
  for(u16 i=0; i<NumBytes; i++) {
    FUartPs_write(dev,*UartBuffer);
    while((FUartPs_getLineStatus(dev) & Uart_line_thre) != Uart_line_thre);
      UartBuffer++;
  }
}

void read_data_burst_uart(char *DstBuffer,u32 NumBytes)
{
   FUartPs_burstRead(&g_UART,(uint8_t*)DstBuffer,NumBytes);
   return;
}

void uart_putc(char x)
{
    while((FUartPs_getLineStatus(&g_UART) & Uart_line_thre) != Uart_line_thre);
    FUartPs_write(&g_UART,x);
    
    return;
}

/*1:有数据，0：无数据*/
int tstc(void)
{
  return (0 == FUartPs_isRxFifoEmpty(&g_UART))? 1 : 0;
}

char uart_getc(void)
{
    while(!tstc());
    return FUartPs_read(&g_UART);
}

void drain_uart_rx(void)
{
    while(tstc())
    {
      FUartPs_read(&g_UART);
    }
    return;
}

char getc_timeout(u32 mseconds)
{
    u32 cnt = 0;
    do
    {
      delay_1ms();
      cnt++;
      if(cnt>=mseconds)
      {
        return '\r';
      }
    }while(!tstc());
    return FUartPs_read(&g_UART);
}
