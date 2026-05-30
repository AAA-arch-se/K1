/*****************************************************************************/
/**
*
* @file main.c
*
* This is the main file which contains code for the FSBL.
*
* <pre>
* MODIFICATION HISTORY:
*
* Ver   Who  Date        Changes
* ----- ---- -------- -------------------------------------------------------
* 3.0   lq   19/10/24 Added the modification log.
* 3.1   lq   19/10/25 Fix for qspips_v1_0
*                     Added slcrps_v1_0.   
* 3.2   lq   19/10/28 Fix the function CheckValidMemoryAddress in the fmsh_header.c. 
* 3.3   lq   19/11/1  Update NFC driver.   
* 3.4   lq   19/11/7  Update Uart driver.    
* 3.5   lq   19/12/13  Fix QSPI dummy_clk.    
*                      Delete the define of FSBL_PERF.
*                      Fix FDevcPs_recoverFreq() function.
* 3.6   lq   19/12/13  Fix division factor to 4 in the FQspiPs_Initialize() function.    
*                      Fix FmshFsbl_PartitionValidation() function.
* 3.7   lq   20/3/25   Added XIP MODE support.    
*                      Fix some bug.
* 3.8   lq   20/9/27   Fix adjust frequency function.
*                      Add partition detail log.
* 3.9   lq   20/10/29  Fix disable cache of the fmash_exit.s.
*                      Add some error code.
*                      Fix AesSm4() function.
* 3.10  lq   20/12/15  Fix qspi x4 init funcion.
*                      Update NFC driver.
* 3.11  lq   21/03/29  Update QSPI driver.
*                      Add DUMMY_CLOCK_COUNT for poll fpga cfg done.
* 3.12  lq   21/03/29  Update SD driver for EMMC suport.             
*                      Add SHA verify.    
* 3.13  lq   21/12/07  Update QSPI driver for high address suport.             
*                      Full mask revision cancel adjust frequency.        
* 3.14  lq   21/12/16  Fix division factor to 4 in the FQspiPs_Initialize() function.           
*                      Add build data and procise version in the FmshFsbl_SystemInit() function.
* 3.15  lq   22/03/11  Enable i-cache. 
* 3.16  lq   22/06/22  Polling power status of PL. 
* 3.17  lq   22/08/28  Add code annotation.       
* 3.18  lq   22/10/11  Add select jtag fuction when emio jtag enabled. 
*                      Add fclk reset fuction.
*                      Add mig ddr address valid.
* 3.19  lq   22/11/01  Fix select jtag fuction when emio jtag enabled. 
* 3.20  lq   22/11/11  Fix devc use qspi dma bug. 
* 3.21  lq   22/11/28  Reduce CSU frequency to 30M, and logout.
* 3.22  lq   23/02/14  Fix sha2 checksum bug when multiboot.
* 3.23  lq   23/03/06  Fix nfc driver for the domestic nand flash.
* 3.24  lq   23/05/18  Fix init.s for MPW close usrlvlshifter in the independent jtag mode.
*                      Fix fmsh_common_delay.h for the define of GTC_CLK_FREQ.
*                      Fix fdevcps.c for FDevcPs_fabricInit function Prog_B anytime by DEVC_PROGRAM_B_FORCE.
* 3.25  lq   23/08/24  Fix QSPI driver for Quad mode to Dual mode when the Quad mode initialize failed.
*                      Delete goto.
*                      Add suport id for 7015.
* 4.00  lq   23/10/13  Update version from V3.25.
* 4.01  lq   23/10/13  Update code after static testing.
* 4.02  lq   23/11/08  Update code after dynamic testing.
* 4.03  lq   24/03/25  Update code after static testing.
* 4.04  lq   24/04/23  Update code after static testing V02.
* 4.05  lq   24/05/16  Update code after static testing V03.
* 4.06  lq   24/07/17  Fix POR and NOR POR condition. 
*                      Update code after static testing.
* </pre>
*
* @note
*
******************************************************************************/

/***************************** Include Files *********************************/
#include "boot_main.h"

#include "fmsh_qspi.h"//擦除flash

/************************** Constant Definitions *****************************/

/**************************** Type Definitions *******************************/

/***************** Macros (Inline Functions) Definitions *********************/

/************************** Function Prototypes ******************************/

/************************** Variable Definitions *****************************/
extern u32 FlashReadBaseAddress ;

extern FQspiPs_T* QspiInstancePtr;//QSPI实例指针，用于擦除flash需要

u64 gtc_count0, gtc_count1;
double gtc_time;
BootPs BootInstance={4.06, 0x100U};

//读取MIO30引脚电平状态
u32 GetMio30Pin(void)
{
    u32 gpio_base = FPS_GPIO_BASEADDR;  //0xE0003000
    u32 ext_port_reg = 0x50;            //读取引脚电平 (EXT_PORT)
    u32 dirm_reg = 0x04;                //方向寄存器 (swport_ddr)
    u32 opaen_reg = 0x08;               //输出使能寄存器 (swport_inten)
    u32 gpio_data;
    u32 status;

    //将MIO30引脚设置为输入模式
    u32 dirm_val = FMSH_ReadReg(gpio_base, dirm_reg);
    dirm_val &= ~(1U << 30);//DIRM[30] = 0(输入)
    FMSH_WriteReg(gpio_base, dirm_reg, dirm_val);

    u32 opaen_val = FMSH_ReadReg(gpio_base, opaen_reg);
    opaen_val &= ~(1U << 30);//OPAEN[30] = 0(禁用输出)
    FMSH_WriteReg(gpio_base, opaen_reg, opaen_val);

    //读取MIO30引脚状态
    gpio_data = FMSH_ReadReg(gpio_base, ext_port_reg);
    status = (gpio_data >> 30) & 0x1U;

    return status;
}

//设置MIO31高电平
void SetMio31High(void)
{
  u32 gpio_base = FPS_GPIO_BASEADDR;//0xE0003000

  //设置MIO31为输出模式（DDR[31]）
  u32 ddr_val = FMSH_ReadReg(gpio_base,0x04);
  ddr_val |= (1U << 31);//DDR[31]=1(输出)
  FMSH_WriteReg(gpio_base,0x04,ddr_val);

  //设置MIO31输出高电平（DR[31]）
  u32 dr_val = FMSH_ReadReg(gpio_base,0x00);
  dr_val |= (1U << 31);//DR[31]=1(高电平)
  FMSH_WriteReg(gpio_base,0x00,dr_val);
}

//设置MIO31低电平
void SetMio31Low(void)
{
  u32 gpio_base = FPS_GPIO_BASEADDR;//0xE0003000

  //设置MIO31为输出模式（DDR[31]）
  u32 ddr_val = FMSH_ReadReg(gpio_base,0x04);
  ddr_val |= (1U << 31);//DDR[31]=1(输出)
  FMSH_WriteReg(gpio_base,0x04,ddr_val);

  //设置MIO31输出低电平（DR[31]）
  u32 dr_val = FMSH_ReadReg(gpio_base,0x00);
  dr_val &= ~(1U << 31);//DR[31]=0(低电平)
  FMSH_WriteReg(gpio_base,0x00,dr_val);
}

//检测MIO30信号序列（低-高-低-高）
//单片机连续翻转电平很快，需要连续读取，不使用延时
u32 CheckMio30Signal(void)
{
  u32 expected[4] = {0, 1, 0, 1};  //期望的信号序列
  u32 timeout = 100000;  //第一步超时计数（连续读取次数）
  u32 timeout2 = 10000;  //第二步超时计数
  u32 check_index = 0;
  u32 state;

  //第一步：连续读取等待检测到低电平
  while(check_index == 0)
  {
    state = GetMio30Pin();

    if(state == expected[0])  //检测到低电平
    {
      check_index = 1;  //开始检测后续序列
    }

    timeout--;
    if(timeout == 0) return 0;  //超时，检测失败
  }

  //第二步：连续读取检测后续的高-低-高序列
  while(check_index > 0 && check_index < 4)
  {
    state = GetMio30Pin();

    if(state == expected[check_index])
    {
      check_index++;  //匹配，继续下一次检测
    }
    else
    {
      return 0;  //不匹配，检测失败
    }

    timeout2--;
    if(timeout2 == 0) return 0;  //超时，检测失败
  }

  return 1;  //检测成功，信号序列匹配
}

/*****************************************************************************/
/** This is the FSBL main function and is implemented stage wise.
 *
 * @param	None
 *
 * @return	None
 *
 *****************************************************************************/
u32 main(void)
{
  
#if DEBUG_PERF
    global_timer_enable();  
    gtc_count0 = *(u64*)(FPS_GTC_BASEADDR + 0x8); 
#endif

    /**
     * Local variables
     */
    u32 BootStatus = FMSH_SUCCESS;
    u32 BootStage =  BOOT_STAGE1; 
    u32 PartitionNum=0U;

    //在启动前让MIO31先低
    SetMio31Low();

    //等待3s，确保系统稳定
    delay_ms(3000);

    while (BootStage <= BOOT_STAGE_DEFAULT) 
    {
        switch (BootStage)
        {
          case BOOT_STAGE1:
          {
            LOG_OUT(DEBUG_INFO,"======= In BootStage 1 ======= \r\n");
            /* Initialize the system*/
            BootStatus = FmshFsbl_BootInitialize(&BootInstance);          
            if(BootStatus != FMSH_SUCCESS)
            {
              BootStage = BOOT_STAGE_ERR;
            } 
            else 
            {

              SetMio31Low();//MIO31输出低电平
              if(CheckMio30Signal() == 1)//检测MIO30信号序列
              {
                LOG_OUT(DEBUG_INFO,"MIO30 signal detected!\r\n");
                LOG_OUT(DEBUG_INFO,"Flash is erasing...\r\n");
                FmshFsbl_InitQspi();  //QSPI初始化
                FQspiPs_EraseChip(QspiInstancePtr);//擦除flash
                LOG_OUT(DEBUG_INFO,"Flash erase done!\r\n");
                BootStage = BOOT_STAGE_ERR;
                LOG_OUT(DEBUG_INFO,"WARNING!WARNING!ERROR!ERROR!\r\n");
              }
              else
              {
                BootStage = BOOT_STAGE2;
                LOG_OUT(DEBUG_INFO,"MIO30 signal not detected, continue boot...\r\n");
              }
            }

            
          }break;

          case BOOT_STAGE2:
	  {
             LOG_OUT(DEBUG_INFO,"======= In BootStage 2 ======= \r\n");
             /**
	      *  boot device
	      *  DeviceOps
	      *  image header
	      */
             BootStatus = FmshFsbl_BootDeviceInitAndValidate(&BootInstance);
             
	     if ( (FMSH_SUCCESS != BootStatus) && (BOOT_STATUS_JTAG != BootStatus) )
	     {
                LOG_OUT(DEBUG_INFO,"Boot Device Initialization and validate failed!!!\r\n");
		BootStage = BOOT_STAGE_ERR;
	     }
             else if (BOOT_STATUS_JTAG == BootStatus) 
             {
                /**
		 * This is JTAG boot mode, go to the handoff BootStage
	         */
                BootStage = BOOT_STAGE4;
	     } 
             else 
             {
               /**
		* Start the partition loading from 1
		* 0th partition will be FSBL
		*/
		PartitionNum = 0x1U;
#if MMC_SUPPORT
                PartitionNum = 0x0U;
                BootStage = BOOT_STAGE3;
#else
                if(BootInstance.ImageHeader.ImageHeaderTable.NoOfPartitions==1)
                {
                  LOG_OUT(DEBUG_INFO,"None valid Partition in the BOOT.bin!! \n\r");
                  BootStage = BOOT_STAGE4;
                }
                else{
                  BootStage = BOOT_STAGE3;
                }
#endif                
	     }
	} break;

        case BOOT_STAGE3:
	{
             LOG_OUT(DEBUG_INFO,"======= In BootStage 3 ======= \r\n");
             
             /**
	      * Load the partitions
	      *  image header
	      *  partition header
	      *  partition parameters
	      */
	     BootStatus = FmshFsbl_PartitionLoad(&BootInstance,PartitionNum);
	     if (FMSH_SUCCESS != BootStatus)
	     {
               if(PARTITION_SKIP_LOAD == BootStatus)
               {
                  /* skip load*/
                 LOG_OUT(DEBUG_INFO,"Partition Load Skip ,PartitionNum=0x%d!!\r\n",PartitionNum);
                  BootStage = BOOT_STAGE4;
               }
               else
               {
                  /* Error*/
                  LOG_OUT(DEBUG_INFO,"Partition  Load Failed,PartitionNum=0x%d!!\r\n",PartitionNum);
                  BootStage = BOOT_STAGE_ERR;
               }
	     } 
             else 
             {
		LOG_OUT(DEBUG_INFO,"Partition Load Success \r\n");
                /**
		 * Check loading all partitions is completed
		 */
                //BootStatus = Fsbl_CheckEarlyHandoff(&BootInstance, PartitionNum);
                if (PartitionNum <(BootInstance.ImageHeader.ImageHeaderTable.NoOfPartitions-1U))
		{
                    PartitionNum++;
		} else {
		       /**
			* No more partitions present, go to handoff stage
		        */
			LOG_OUT(DEBUG_INFO,"All Partitions Loaded \n\r");
                        BootStage = BOOT_STAGE4;
                }
	     }/* End of else loop for Load Success */
				 
	} break;

	case BOOT_STAGE4:
	{
             LOG_OUT(DEBUG_INFO,"================= In BootStage 4 ============ \r\n");
              /**
              * Handoff to the applications
              * Handoff address
              * xip
              * ps7 post config
              */
             LOG_OUT(DEBUG_INFO,"Handoff control to JTAG or FSBL...... \r\n");
	     BootStatus = BootHandoff(&BootInstance);
             if (FMSH_SUCCESS != BootStatus)
             {
                  BootInstance.ErrorCode = BootStatus;
                  BootStage = BOOT_STAGE_ERR;
             }
	} break;

	case BOOT_STAGE_ERR:
	{
	     LOG_OUT(DEBUG_INFO,"================= In BootStage Error ============ \r\n");
             ErrorLockDown();
	     BootStage = BOOT_STAGE_DEFAULT;
        }break;

	case BOOT_STAGE_DEFAULT:
	default:
	{
	     /** 
	      * we should never be here
	      */
            LOG_OUT(DEBUG_INFO,"In default BootStage: We should never be here \r\n");			
            /* Exit FSBL*/
	    DefaultHandoffExit();
        }break;
            
      }/* End of switch(FsblBootStage) */
      if(BootStage==BOOT_STAGE_DEFAULT) {
          break;
      }
    } /* End of while() */

    /**
     * We should never be here
     */
    LOG_OUT(DEBUG_INFO,"In default BootStage: We should never be here \r\n");
    /**
     * Exit FSBL
     */
    DefaultHandoffExit();

    return 0;
        
}
        
        
       
        





