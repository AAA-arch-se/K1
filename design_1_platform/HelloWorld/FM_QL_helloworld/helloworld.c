/*
 * helloworld.c: simple test application
 *
 * This application configures UART 16550 to baud rate 9600.
 * PS7 UART (JFM_QL_PS) is not initialized by this application, since
 * bootrom/bsp configures it to baud rate 115200
 *
 * ------------------------------------------------
 * | UART TYPE   BAUD RATE                        |
 * ------------------------------------------------
 *   uartns550   9600
 *   uartlite    Configurable only in HW design
 *   ps7_uart    115200 (configured by bsp)
 */
/*
#include <stdio.h>
#include "platform.h"
#include "fmsh_common.h"
#include "ps_init.h"
#include "fmsh_print.h"

int main()
{
    init_platform();

    fmsh_print("Hello World\n\r");

    return 0;
}
*/



#include <stdio.h>
#include "platform.h"
#include "fmsh_print.h"
#include "fmsh_common.h"
#include "platform.h"
#include "fmsh_parameters.h"
#include "ff.h"
#include "xdevcfg.h"
#include "math.h"

//#include "fmsh_common_io.h"
#include "fmsh_gic.h"
#include "fmsh_qspips_lib.h"

//#define AXI_BASEADDR      XPAR_DDR_MEM_BASEADDR
#define AXI_BASEADDR 0x43c00000
// #define FILE "pulse_cnt.txt"
#define FILE "pulsenum.txt"
#define ATMOS 101300
static FATFS fatfs;

//added for qspiboot,240703
#define BOOT_MODES_MASK         0x00000007 /**< FLASH types */
#define JTAG_BOOT_MODE          0x00000000 /**< JTAG Boot Mode */
#define QSPI_BOOT_MODE          0x00000001 /**< QSPI Boot Mode */
#define SD_BOOT_MODE                    0x00000005 /**< SD Boot Mode */

#define QSPI_DEVICE_ID      FPS_QSPI0_DEVICE_ID
#define INTC_DEVICE_ID      0
#define QSPI_INTR_ID        46

/*
* Flash address to which data is ot be written.
*/
#define CNT_ADDRESS     0xf00000
#define CNT_LEN         0x4
#define UNIQUE_VALUE        5

#define VER_ADDRESS     0x00000000
/*
* The following constants specify the max amount of data and the size of the
* the buffer required to hold the data and overhead to transfer the data to
* and from the FLASH.
*/
#define MAX_DATA        4096


#define VER_FILE_NEW "BOOT_NEW.bin"
#define VER_FILE_OLD "BOOT.bin"
#define MAX_FLASH_LEN 14*1024*1024
#define DDR_MEM_ADDR 0x10000000
#define CUR_VERSION 1

#define DNA_ADDRESS     0x0f60000  // 空闲区域起始地址

/*
* The following variables are used to read and write to the flash and they
* are global to avoid having large buffers on the stack
*/
static u8 ReadBuffer[CNT_LEN];
static u8 WriteBuffer[CNT_LEN];

static FQspiPs_T qspi;

QSPI_CAPS(qspiboot) = {
    .hasIntr = 1, /* if using interrupt */
    .hasDma = 0, /* if using dma */
    .hasXIP = 0, /* if using xip */
    .txEmptyLvl = 32,
    .rxFullLvl = 480,
    .rdMode = QOR_CMD, /* read mode x1/x2/x4, here using quad output to read data(0x6B) */
    .baudRate = 4, /* clock divisor */
    .addressBytes = 3, /* can be 3/4 bytes, using 4 if flash support 4B address commands */
};
//******* added end *******

int SD_Init()
{
    FRESULT rc;
    TCHAR *Path = "0:/";
    rc = f_mount(&fatfs,Path,0);
    if(rc)
    {
        fmsh_print("ERROR: f_mount returned %d\r\n",rc);
        return XST_FAILURE;
    }
    return XST_SUCCESS;
}
static int SD_Eject()
{
    FRESULT rc;
    TCHAR *Path = "0:/";
    /* Unmount the drive */
    rc = f_mount(0,Path,0);
    if (rc) {
        printf(" ERROR : f_mount returned %d\r\n", rc);
        return XST_FAILURE;
    }
    return XST_SUCCESS;
}


int SD_Transfer_read(char *FileName,u32 DestinationAddress,u32 ByteLength)
{
    FIL fil;
    FRESULT rc;
    UINT br;

    rc=f_open(&fil,FileName,FA_READ);
    if(rc)
    {
        fmsh_print("ERROR:f_open returned %d\r\n",rc);
        return XST_FAILURE;
    }
    rc = f_lseek(&fil,0);
    if(rc)
    {
        fmsh_print("ERROR:f_open returned %d\r\n",rc);
        return XST_FAILURE;
    }
    rc = f_read(&fil,(void*)DestinationAddress,ByteLength,&br);
    if(rc)
    {
        fmsh_print("ERROR:f_open returned %d\r\n",rc);
        return XST_FAILURE;
    }
    rc = f_close(&fil);
    if(rc)
    {
        fmsh_print("ERROR:f_open returned %d\r\n",rc);
        return XST_FAILURE;
    }
    return XST_SUCCESS;
}

int SD_Transfer_write(char *FileName,u32 SourceAddress,u32 ByteLength)
{
    FIL fil;
    FRESULT rc;
    UINT bw;

    rc = f_open(&fil,FileName,FA_CREATE_ALWAYS | FA_WRITE);
    if(rc)
    {
        fmsh_print("ERROR : f_open returned %d\r\n",rc);
        return XST_FAILURE;
    }
    rc = f_lseek(&fil, 0);
    if(rc)
    {
        fmsh_print("ERROR : f_lseek returned %d\r\n",rc);
        return XST_FAILURE;
    }
    rc = f_write(&fil,(void*) SourceAddress,ByteLength,&bw);
    if(rc)
    {
        fmsh_print("ERROR : f_write returned %d\r\n", rc);
        return XST_FAILURE;
    }
    rc = f_close(&fil);
    if(rc){
        fmsh_print("ERROR : f_close returned %d\r\n",rc);
        return XST_FAILURE;
    }
    return XST_SUCCESS;
}

// ******added for  qspiboot,in 240703 **********
/******************************************************************************
* @description: this function is to check qspi nor flash status if 
*               FQspiPs_example fail.
*   
*
******************************************************************************/
int FQspiPs_check(void)
{
    int status;
    FQspiPs_T* qspiPtr;
    FQspiPs_Config_T* qspiConfig;
    
    qspiPtr = &qspi;
    /*
    * Initialize the QSPI driver so that it's ready to use
    */
    qspiConfig = FQspiPs_LookupConfig(FPS_QSPI0_DEVICE_ID);         //
    if (NULL == qspiConfig) 
    {
        return FMSH_FAILURE;
    }
    
    status = FQspiPs_CfgInitialize(qspiPtr, qspiConfig);
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    
    FQspiPs_Reset(qspiPtr);
    
    FQspiPs_InitHw(qspiPtr, GET_QSPI_CAPS(qspiboot));
    
    /*
        check device id
    */
    u8 id[8];
    FQspiPs_ReadId(qspiPtr, (void*)id);
    fmsh_print("QSPI Flash ID is 0x%02x 0x%02x 0x%02x 0x%02x 0x%02x 0x%02x 0x%02x 0x%02x\r\n", \
              id[0], id[1], id[2], id[3], id[4], id[5], id[6], id[7]);
    return FMSH_SUCCESS;
        
}
int FQspiPs_wr_ver(u8 *ver_writedata,u32 ver_len,u64 ver_addr)
{
    int status,i;
    u64 star_ver_addr;
    u32 cur_ver_len;
    FQspiPs_T* qspiPtr;
    FQspiPs_Config_T* qspiConfig;
    u32 count, uniqueValue;
    
    qspiPtr = &qspi;
    qspiConfig = FQspiPs_LookupConfig(FPS_QSPI0_DEVICE_ID);
    if (NULL == qspiConfig) 
    {
        return FMSH_FAILURE;
    }
    
    status = FQspiPs_CfgInitialize(qspiPtr, qspiConfig);
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    
 
    FQspiPs_Reset(qspiPtr);

    status = FQspiPs_SelfTest(qspiPtr);
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    status = FQspiPs_InitHw(qspiPtr, GET_QSPI_CAPS(qspiboot));
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    } 
    // star_ver_addr = ver_addr;
    // cur_ver_len = ver_len;   
    // while(1) {
        // if(cur_ver_len <= 4096) {
            // status = FQspiPs_Erase(qspiPtr, star_ver_addr, (u32)4096, qspiPtr->sectorSize); 
            // if (status != FMSH_SUCCESS) 
                // {
                    // fmsh_print("flash write error: %d\r\n",status);
                // }
            // break;
        // }
        // else {
            // status = FQspiPs_Erase(qspiPtr, star_ver_addr, (u32)4096, qspiPtr->sectorSize); 
            // star_ver_addr = star_ver_addr + 4096;
            // cur_ver_len = cur_ver_len - 4096;
            // if (status != FMSH_SUCCESS) 
                // {
                    // fmsh_print("flash write error: %d\r\n",status);
                // }            
        // }
    // }
    // status = FQspiPs_Erase(qspiPtr, ver_addr, (u32)0xe00000, qspiPtr->sectorSize);
    status = FQspiPs_Erase(qspiPtr, ver_addr, (u32)0xe00000, qspiPtr->sectorSize);    
    if (status != FMSH_SUCCESS) 
    {
        fmsh_print("flash erase error: %d\r\n",status);
    }
    else {
        
        fmsh_print("flash erase done: %d\r\n",status);
    }
    // FQspiPs_check();
    delay_ms(10000);
    fmsh_print("flash up data star addr: %d\r\n",ver_addr);
    fmsh_print("flash up data len: %d\r\n",ver_len);
    status = FQspiPs_Write(qspiPtr, ver_addr, ver_len, ver_writedata);    
    if (status != FMSH_SUCCESS) 
    {
        fmsh_print("flash write error: %d\r\n",status);
    }
    else {
        
        fmsh_print("flash write done: %d\r\n",status);
    }    
    // star_ver_addr = ver_addr;
    // cur_ver_len = ver_len;     
    // while(1) {
        // if(cur_ver_len <= 256) {
            // status = FQspiPs_Write(qspiPtr, star_ver_addr, (u32)cur_ver_len, ver_writedata); 
            // if (status != FMSH_SUCCESS) 
                // {
                    // fmsh_print("flash write error: %d\r\n",status);
                // }
            // break;
        // }
        // else {
            // status = FQspiPs_Write(qspiPtr, star_ver_addr, (u32)256, ver_writedata); 
            // star_ver_addr = star_ver_addr + 256;
            // ver_writedata = ver_writedata + 256;
            // cur_ver_len = cur_ver_len - 256;            
            // if (status != FMSH_SUCCESS) 
                // {
                    // fmsh_print("flash write error: %d\r\n",status);
                // }            
        // }
    // }

    return FMSH_SUCCESS;
}
int FQspiPs_wr_cnt(u8 cnt_writedata[CNT_LEN] )
{
    int status,i;
    FQspiPs_T* qspiPtr;
    FQspiPs_Config_T* qspiConfig;
    u32 count, uniqueValue;
    
    qspiPtr = &qspi;
    /*
    * Initialize the QSPI driver so that it's ready to use
    */
    qspiConfig = FQspiPs_LookupConfig(FPS_QSPI0_DEVICE_ID);
    if (NULL == qspiConfig) 
    {
        return FMSH_FAILURE;
    }
    
    status = FQspiPs_CfgInitialize(qspiPtr, qspiConfig);
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    
    /* 
    * reset controller
    */  
    FQspiPs_Reset(qspiPtr);
    
    /*
    * preform a self-test to check hardware build
    */
    status = FQspiPs_SelfTest(qspiPtr);
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    /* 
    * Initialize controller
    */
    status = FQspiPs_InitHw(qspiPtr, GET_QSPI_CAPS(qspiboot));
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    /* 
    * Unlock flash & enable quad if needed
    * enable QSPI_CONFIG_TOUCH_NONVOLATILE in fmsh_qspips.h first
    */
    //FQspiPs_Unlock(qspiPtr);
    //FQspiPs_EnableQuad(qspiPtr);
/*    
    for(i=0;i<CNT_LEN;i++)
    {
        fmsh_print("writeddata[%d] is 0x%02x\r\n",i,cnt_writedata[i]);
    }*/ 
    /*
    * Erase data
    */  
    FQspiPs_Erase(qspiPtr, CNT_ADDRESS, MAX_DATA, qspiPtr->sectorSize);
    /*
    * Write & Read data
    */
    FQspiPs_Write(qspiPtr, CNT_ADDRESS, CNT_LEN, cnt_writedata);    
//  FQspiPs_Read(qspiPtr, CNT_ADDRESS, CNT_LEN, ReadBuffer);
//  fmsh_print("first_write_readback_data=0x%08x\r\n", (u32)ReadBuffer[0]+(u32)ReadBuffer[1]*0x100+(u32)ReadBuffer[2]*0x10000+(u32)ReadBuffer[3]*0x1000000 ); 

    FQspiPs_Erase(qspiPtr, CNT_ADDRESS + 0x20000, MAX_DATA, qspiPtr->sectorSize);           //增加三次写，取2次有效处理流程，第二次写入数据
    FQspiPs_Write(qspiPtr, CNT_ADDRESS + 0x20000, CNT_LEN, cnt_writedata);                          
//  FQspiPs_Read(qspiPtr, CNT_ADDRESS, CNT_LEN, ReadBuffer);
//  fmsh_print("Scenod_write_readback_data=0x%08x\r\n", (u32)ReadBuffer[0]+(u32)ReadBuffer[1]*0x100+(u32)ReadBuffer[2]*0x10000+(u32)ReadBuffer[3]*0x1000000 ); 

    FQspiPs_Erase(qspiPtr, CNT_ADDRESS + 0x40000, MAX_DATA, qspiPtr->sectorSize);           //增加三次写，取2次有效处理流程，第三次写入数据
    FQspiPs_Write(qspiPtr, CNT_ADDRESS + 0x40000, CNT_LEN, cnt_writedata);                           


    //FQspiPs_Read(qspiPtr, TEST_ADDRESS, MAX_DATA, ReadBuffer);
        
    return FMSH_SUCCESS;
}

u32 FQspiPs_rd_cnt( )
{
    int status;
    FQspiPs_T* qspiPtr;
    FQspiPs_Config_T* qspiConfig;
    u32 count, uniqueValue;
    u8 ReadBuffer1[CNT_LEN];
    u8 ReadBuffer2[CNT_LEN];
    u8 ReadBuffer3[CNT_LEN];
    u32 readdata1;
    u32 readdata2;
    u32 readdata3;
    u32 readdata;
   
    qspiPtr = &qspi;
    /*
    * Initialize the QSPI driver so that it's ready to use
    */
    qspiConfig = FQspiPs_LookupConfig(FPS_QSPI0_DEVICE_ID);
    if (NULL == qspiConfig) 
    {
        return FMSH_FAILURE;
    }
    
    status = FQspiPs_CfgInitialize(qspiPtr, qspiConfig);
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    
    /* 
    * reset controller
    */  
    FQspiPs_Reset(qspiPtr);
    
    /*
    * preform a self-test to check hardware build
    */
    status = FQspiPs_SelfTest(qspiPtr);
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    /* 
    * Initialize controller
    */
    status = FQspiPs_InitHw(qspiPtr, GET_QSPI_CAPS(qspiboot));
    if (status != FMSH_SUCCESS) 
    {
        return FMSH_FAILURE;
    }  
    /* 
    * Unlock flash & enable quad if needed
    * enable QSPI_CONFIG_TOUCH_NONVOLATILE in fmsh_qspips.h first
    */
    //FQspiPs_Unlock(qspiPtr);
    //FQspiPs_EnableQuad(qspiPtr);
    
    /*
    * Erase data
    */
    //FQspiPs_Erase(qspiPtr, CNT_ADDRESS, MAX_DATA, qspiPtr->sectorSize);
    /*
    * Write & Read data
    */
    //FQspiPs_Write(qspiPtr, CNT_ADDRESS_ADDRESS, CNT_LEN, Writedata);
    FQspiPs_Read(qspiPtr, CNT_ADDRESS, CNT_LEN, ReadBuffer1);
    readdata1 = (u32)ReadBuffer1[0]+(u32)ReadBuffer1[1]*0x100+(u32)ReadBuffer1[2]*0x10000+(u32)ReadBuffer1[3]*0x1000000;
//  fmsh_print("record_cnt1=0x%08x\r\n", readdata1 ); 
    
    FQspiPs_Read(qspiPtr, CNT_ADDRESS + 0x20000, CNT_LEN, ReadBuffer2);                                 //增加三次写，取2次有效处理流程，读第2次数据
    readdata2 = (u32)ReadBuffer2[0]+(u32)ReadBuffer2[1]*0x100+(u32)ReadBuffer2[2]*0x10000+(u32)ReadBuffer2[3]*0x1000000;
//  fmsh_print("record_cnt2=0x%08x\r\n",readdata2 );  
    
    FQspiPs_Read(qspiPtr, CNT_ADDRESS + 0x40000, CNT_LEN, ReadBuffer3);                                         //增加三次写，取2次有效处理流程，读第3次数据
    readdata3 = (u32)ReadBuffer3[0]+(u32)ReadBuffer3[1]*0x100+(u32)ReadBuffer3[2]*0x10000+(u32)ReadBuffer3[3]*0x1000000;
//  fmsh_print("record_cnt3=0x%08x\r\n",readdata3 );  
    
/*  if(first_powerup == 1)
    {*/
        if((readdata2 == 0xffffffff) && (readdata3 == 0xffffffff))              //新老版本切换，第一次可能存在2，3次数据为空情况
        {
            readdata = readdata1;           
        }
        else if((readdata1 == readdata2) || (readdata1 == readdata3))
        {
            readdata = readdata1;
        }
        else if (readdata2 == readdata3)
        {
            readdata = readdata2;
        }
        else 
        {
            readdata = 0;
        }       
/*  }
    else
    {   
        if((readdata1 == readdata2) || (readdata1 == readdata3))
        {
            readdata = readdata1;
        }
        else if (readdata2 == readdata3)
        {
            readdata = readdata2;
        }
        else 
        {
            readdata = 0;
        }
    }*/     
//    return ReadBuffer[0]+ReadBuffer[1]*0x100+ReadBuffer[1]*0x10000+ReadBuffer[3]*0x1000000;
//  fmsh_print("record_cnt=0x%08x\r\n",readdata );  

    return readdata;
}


void Float_HEX (float fdata, unsigned char *hdata)
{
    unsigned char* tdata = (unsigned char*)(&fdata);
    hdata[0] = tdata[0];
    hdata[1] = tdata[1];
    hdata[2] = tdata[2];
    hdata[3] = tdata[3];
}
void Ad_data_handle ()
{
    u32 vacuum_rd_data;
    float vacuum_wr_data;
    float vacuum_volt;
    float vacuum_volt_index;
    u32    ratio;
    u32    point;
    u32    index;
    u32    up_pc_vacumm_data;
    unsigned char ad_data[4] = {0,0,0,0};   
    u32    ad_status_ctr;
    
    vacuum_rd_data = FMSH_ReadReg(AXI_BASEADDR, 0x010); 

    if(vacuum_rd_data >= 32768){
        vacuum_volt = ((((float)vacuum_rd_data)-65536)*10/32768);   
    }
    else {
        
        vacuum_volt = (((float)vacuum_rd_data)*10/32768);
    }
    vacuum_volt_index = 1.22*(vacuum_volt-5.909); 
    vacuum_wr_data = (pow(10,vacuum_volt_index))*0.9;
        
    Float_HEX(vacuum_wr_data,ad_data);  
    up_pc_vacumm_data = (ad_data[3]<<24) + (ad_data[2]<<16) + (ad_data[1]<<8) + ad_data[0]; 
    FMSH_WriteReg(AXI_BASEADDR, 0x060, up_pc_vacumm_data);  
    if(vacuum_wr_data < 0.08) {
            ad_status_ctr = 1;
    }
    else {
            ad_status_ctr = 0;
    }
    
    if(vacuum_wr_data > 0.0005 && vacuum_wr_data < 100000) {
            ad_status_ctr = ad_status_ctr | 0x2;
    }
    else {
            ad_status_ctr = ad_status_ctr;
    }
    
    if(vacuum_wr_data < 300) {
            ad_status_ctr = ad_status_ctr | 0x4;
    }
    else {
            ad_status_ctr = ad_status_ctr;
    }
    
    FMSH_WriteReg(AXI_BASEADDR, 0x010, ad_status_ctr);
}

//DNA逻辑加密
void DNA_Logic_encryption(void)
{
    int status;
    FQspiPs_T* qspiPtr = &qspi;
    FQspiPs_Config_T* qspiConfig;

    u8 DNA_DATA_EN;//判断dna是否需要写入
    u32 DNA_WRDATA;//写入数据
    u32 DNA_WRDATA_T;
    u32 DNA_RDDATA;//读取数据
    u32 DNA_RDDATA_T;
    
    u8 wrDNAdata[8];
    u8 rdDNAdata[8];

    DNA_WRDATA = FMSH_ReadReg(AXI_BASEADDR, 0x070);//读取DNA写入数据寄存器
    DNA_WRDATA_T = FMSH_ReadReg(AXI_BASEADDR, 0x080);
    DNA_DATA_EN = FMSH_ReadReg(AXI_BASEADDR, 0x090);//读取DNA写入使能寄存器
    fmsh_print("DNA_WRDATA   = 0x%08x\r\n", DNA_WRDATA);
    fmsh_print("DNA_WRDATA_T = 0x%08x\r\n", DNA_WRDATA_T);
    fmsh_print("DNA_DATA_EN = 0x%08x\r\n", DNA_DATA_EN);

    //将u32转换为u8数组
    wrDNAdata[0] = (u8)(DNA_WRDATA & 0xFF);
    wrDNAdata[1] = (u8)((DNA_WRDATA >> 8) & 0xFF);
    wrDNAdata[2] = (u8)((DNA_WRDATA >> 16) & 0xFF);
    wrDNAdata[3] = (u8)((DNA_WRDATA >> 24) & 0xFF);
    wrDNAdata[4] = (u8)(DNA_WRDATA_T & 0xFF);
    wrDNAdata[5] = (u8)((DNA_WRDATA_T >> 8) & 0xFF);
    wrDNAdata[6] = (u8)((DNA_WRDATA_T >> 16) & 0xFF);
    wrDNAdata[7] = (u8)((DNA_WRDATA_T >> 24) & 0xFF);

    //获取QSPI配置信息
    qspiConfig = FQspiPs_LookupConfig(FPS_QSPI0_DEVICE_ID);
    //初始化QSPI驱动
    FQspiPs_CfgInitialize(qspiPtr, qspiConfig);
    //复位控制器
    FQspiPs_Reset(qspiPtr);
    //初始化硬件
    FQspiPs_InitHw(qspiPtr,GET_QSPI_CAPS(qspiboot));
/* DNA_RDDATA = DNA_WRDATA;
   DNA_RDDATA_T = DNA_WRDATA_T; */
    if(DNA_DATA_EN)
    {
/*     FMSH_WriteReg(AXI_BASEADDR, 0x054, DNA_RDDATA);
    FMSH_WriteReg(AXI_BASEADDR, 0x058, DNA_RDDATA_T); */
        //擦扇区
        FQspiPs_Erase(qspiPtr, DNA_ADDRESS, 8, qspiPtr->sectorSize);
        //写入数据
        FQspiPs_Write(qspiPtr, DNA_ADDRESS, 8, wrDNAdata);  
    }
    //读取数据
    FQspiPs_Read(qspiPtr, DNA_ADDRESS, 8, rdDNAdata);

    //将u8数组转换为u32
    DNA_RDDATA = (u32)rdDNAdata[0]|
                 ((u32)rdDNAdata[1] << 8)|
                 ((u32)rdDNAdata[2] << 16)|
                 ((u32)rdDNAdata[3] << 24);
    DNA_RDDATA_T = (u32)rdDNAdata[4]|
                 ((u32)rdDNAdata[5] << 8)|
                 ((u32)rdDNAdata[6] << 16)|
                 ((u32)rdDNAdata[7] << 24); 
                 
    //写入寄存器
    FMSH_WriteReg(AXI_BASEADDR, 0x054, DNA_RDDATA);
    FMSH_WriteReg(AXI_BASEADDR, 0x058, DNA_RDDATA_T);
}

//防拆卸擦除flash
void EraseFlash(void)
{
    int status;
    FQspiPs_T* qspiPtr = &qspi;
    FQspiPs_Config_T* qspiConfig;

    u8 Erase_Flash_EN;//判断是否需要擦除flash

    Erase_Flash_EN = FMSH_ReadReg(AXI_BASEADDR, 0x600);//读取防拆卸擦除flash寄存器

    //获取QSPI配置信息
    qspiConfig = FQspiPs_LookupConfig(FPS_QSPI0_DEVICE_ID);
    //初始化QSPI驱动
    FQspiPs_CfgInitialize(qspiPtr, qspiConfig);
    //复位控制器
    FQspiPs_Reset(qspiPtr);
    //初始化硬件
    FQspiPs_InitHw(qspiPtr,GET_QSPI_CAPS(qspiboot));

    //防拆卸擦除flash
    if(Erase_Flash_EN)//条件待修改
    {
        //芯片擦除flash
        FQspiFlash_ChipErase(qspiPtr,CE_CMD);
        fmsh_print("Flash cleared to 0xFF\r\n");
    }

}

int main()
{   
    FMSH_WriteReg(FPS_SLCR_BASEADDR, 0x008, 0xDF0D767BU);   //unlock
    FMSH_WriteReg(FPS_SLCR_BASEADDR, 0x838, 0xf);            //Open USER_LVL_SHFTR_EN_A and USER_LVL_SHFTR_EN_5
    FMSH_WriteReg(FPS_SLCR_BASEADDR, 0x004, 0xDF0D767BU);  //lock
    init_platform();


    int rc;
    int i ;
    int j ;
    int rd_sd_cnt;
    int compare_ok;
    u32 write_data = 0;
    u32 all_cnt_read ;  
    u32 readback_data = 0;
        
    u32 BootModeRegister = 0;
    u32 BootDevice;
    char src_str[12];//修复："0x00000015S\0"需要12字节
    unsigned char ad_data[4] = {0,0,0,0}; 
    // while(1){        
        // fmsh_print("APP STAR_MAIN\r\n"); 
        // delay_ms(2000);
    // }      
    // uint8_t buffer[16*1024*1024] = {0};
    uint32_t *src_addr = (uint32_t *)0x18000000;
    u8 *ddr_src_addr = (u8 *)0x18000000;
    // memset(buffer, 0, sizeof(buffer));
    
    u32 ver_updata_ini = 0 ;
    u32 ver_updata_len = 0 ;
    u32 base_addr = 0;
    u32 ver_fifo_status;
    u32 ver_rd_status;
    u32 trig_status;
    u32 power_times;
    u32 power_times_s;
    //read bootmoderegister
    i = 0;
    while(1){        
        fmsh_print("APP STAR_MAIN\r\n"); 
        delay_ms(2000);
        i = i +1;
        if(i == 2){ 
           break;              
        }
    }    
    BootModeRegister = FMSH_ReadReg(FPS_SLCR_BASEADDR, 0x404U);
    fmsh_print("BootMode Register is : 0x%08x\r\n",BootModeRegister);
    BootDevice=BootModeRegister & BOOT_MODES_MASK;
    base_addr = 0x10000000;
    i = 0;
    while(1){
        
        fmsh_print("APP STAR_MAIN_SWITCH\r\n"); 
        delay_ms(2000);
        i = i +1;
        if(i == 2){ 
           break;              
        }
    }

    //dna逻辑加密
    //DNA_Logic_encryption();
    //防拆卸擦除flash
    //EraseFlash();

    switch(BootDevice)
     {
        case QSPI_BOOT_MODE:
        {
            FQspiPs_check();
//          first_powerup = 1;
            write_data=FQspiPs_rd_cnt();
//          first_powerup = 0;
            fmsh_print("store_cnt is %d\r\n",write_data);
            if(write_data==0xffffffff)
            {
//              fmsh_print("frist read cnt 0x%08x\r\n",write_data);
                write_data=0x0;
                WriteBuffer[0]=write_data & 0xff;
                WriteBuffer[1]=(write_data>>8) & 0xff;
                WriteBuffer[2]=(write_data>>16) & 0xff;
                WriteBuffer[3]=(write_data>>24) & 0xff;
                FQspiPs_wr_cnt(WriteBuffer);                
            }
            else
            {
                write_data=write_data;
            }   
            delay_ms(500);
            
            FMSH_WriteReg(AXI_BASEADDR, 0x000, write_data); 

            delay_ms(500);
        } 
        break;
        case SD_BOOT_MODE:
        {   
            // const char src_str[] = "bsp test sd card write and read!";
            
            src_str[0] = '0';
            src_str[1] = 'x';   
            src_str[2] = '0';
            src_str[3] = '0';
            src_str[4] = '0';
            src_str[5] = '0';
            src_str[6] = '0';
            src_str[7] = '0';
            src_str[8] = '1';
            src_str[9] = '5';
            src_str[10] = 'S';
            u32 len = strlen(src_str);
            // SD_Init();
            // delay_ms(500);
            // rc = SD_Transfer_write(FILE,(u32)src_str,len);
            // SD_Eject(&fatfs);
            // delay_ms(500);
            
            char dest_str[] = "0x00000000000000000";
            char dest_str_temp[] = "0x00000000000000000";
            u32  desc_data[20] ;
            u32  read_sucess = 0x00000000;
            SD_Init();
            i = 0;
            while(1){

                fmsh_print("APP STAR_MAIN\r\n");
                delay_ms(2000);
                i = i+1;
                if(i == 2){
                   break;
                }
            }            
            while(1){
                rd_sd_cnt = 0;
                for(i=0;i<10;i=i+1){
                    SD_Transfer_read(FILE,(u32)dest_str,len);       
                    SD_Transfer_read(FILE,(u32)dest_str_temp,len);
                    compare_ok = 0;
                    for(j=0;j<11;j=j+1){
                        dest_str[j] = dest_str_temp[j];
                        compare_ok = compare_ok + 1;
                    }
                    if(compare_ok == 11){
                        rd_sd_cnt = rd_sd_cnt + 1;
                        fmsh_print("rd_sd_cnt=%d\r\n",rd_sd_cnt);   
                    }
                }
                if(rd_sd_cnt == 10) {
                    break;
                }
            }
            rc = SD_Transfer_read(FILE,(u32)dest_str,len);
            
            if(rc == XST_SUCCESS)//rc值从上一行获取，之前被注释，已打开
            {
                //修改：write_data先清零，在同一循环下累加
                read_sucess = 0x55aa55aa ;
                write_data = 0;
                for(i = 2 ; i < 11 ; i = i+1)
                {
                    desc_data[i] = dest_str[i] ;
                    desc_data[i] = (desc_data[i]<0x41)?((desc_data[i] - 0x30)<<(28-(i-2)*4)):((desc_data[i] - 0x37)<<(28-(i-2)*4));
                    write_data = desc_data[i] + write_data;
                }
            }
            
            SD_Eject(&fatfs);   
            
            
            
            delay_ms(500);
            
            // if(dest_str[10]=='S')
            // {
                // for(i = 2 ; i < 11 ; i = i+1)        
                // write_data = (dest_str[i] - 0x30)<<(28-(i-2)*4) + write_data;
            // }
            // for(i = 2 ; i < 11 ; i = i+1)
            // {
                // write_data = (dest_str[i] - 0x30)<<(28-(i-2)*4) + write_data;
            // }
                
            
            delay_ms(500);
            FMSH_WriteReg(AXI_BASEADDR, 0x000, write_data); 
            delay_ms(500);
            // FMSH_WriteReg(AXI_BASEADDR, 0x000, 0x00000000f); 
            delay_ms(500);  

            SD_Init();
        }
        break;
        
        default:
        {
            fmsh_print("BOOT ERROR: UNSUPPORTED BOOT MODE\r\n");
        } 
        break;
     }
    fmsh_print("app_star\r\n");
    all_cnt_read = FMSH_ReadReg(AXI_BASEADDR, 0x004);
    fmsh_print("app_star_write_data:%d\r\n",write_data); 
    delay_ms(100);
    fmsh_print("app_star_all_cnt_read:%d\r\n",all_cnt_read); 
    delay_ms(100);
    // while(all_cnt_read <= write_data)
    // {   
        // Ad_data_handle();
        // delay_ms(500);
        // all_cnt_read = FMSH_ReadReg(AXI_BASEADDR, 0x004);
    // }   
    while(1)
    {   
        DNA_Logic_encryption();
        delay_ms(1000);
        // BootModeRegister = FMSH_ReadReg(FPS_SLCR_BASEADDR, 0x404U);
        // fmsh_print("BootMode Register is : 0x%08x\r\n",BootModeRegister);
        // BootDevice=BootModeRegister & BOOT_MODES_MASK;
        switch(BootDevice)
        {
            case QSPI_BOOT_MODE:
            {               
                all_cnt_read = FMSH_ReadReg(AXI_BASEADDR, 0x004);
                trig_status =  FMSH_ReadReg(AXI_BASEADDR, 0x060);
                power_times = FMSH_ReadReg(AXI_BASEADDR, 0x014);
                readback_data=FQspiPs_rd_cnt();         
                fmsh_print("current_cnt is:%d ; write_data is:%d\r\n",all_cnt_read,readback_data);
                delay_ms(1000);
                fmsh_print("current_version is:0x%d.0\r\n",CUR_VERSION);
                delay_ms(1000);
                // fmsh_print("current_version is:%d.0\r\n",readback_data);
                //if(((readback_data!= 0xffffffff)?all_cnt_read > readback_data:1) && trig_status == 0)
                if(power_times)
                {   
                    fmsh_print("all_cnt is:%d\r\n",all_cnt_read);
                    WriteBuffer[0]=all_cnt_read & 0xff;
                    WriteBuffer[1]=(all_cnt_read>>8) & 0xff;
                    WriteBuffer[2]=(all_cnt_read>>16) & 0xff;
                    WriteBuffer[3]=(all_cnt_read>>24) & 0xff;
                    FQspiPs_wr_cnt(WriteBuffer);

                    /*readback_data = FQspiPs_rd_cnt();
                    while (readback_data != all_cnt_read)
                    {
                        FQspiPs_wr_cnt(WriteBuffer);
                        readback_data = FQspiPs_rd_cnt();
                    }*/
                    

                }
                
                for(i=0;i<10;i=i+1){
                    Ad_data_handle();
                    delay_ms(500);
                }
                
                delay_ms(100);
            /*         DNA_Logic_encryption(); */
                // ver_updata_ini = FMSH_ReadReg(AXI_BASEADDR, 0x050);
                // fmsh_print("ver_up_status_rd\r\n");
                // delay_ms(500);
                // ver_updata_ini = ver_updata_ini & 0x80000000;
                ver_updata_len = FMSH_ReadReg(AXI_BASEADDR, 0x050);
                fmsh_print("ver_up_status_rd:%x\r\n",ver_updata_len);
                delay_ms(500);
                ver_updata_ini = ver_updata_len & 0x80000000;
                ver_fifo_status = ver_updata_len & 0x20000000;
                ver_updata_len = ver_updata_len & 0x1fffffff;
                fmsh_print("ver_up_status_rd:%x\r\n",ver_fifo_status);
                if(ver_updata_len != 0){
                    while(1){
                        ver_updata_len = FMSH_ReadReg(AXI_BASEADDR, 0x050);
                        fmsh_print("ver_up_status_rd:%x\r\n",ver_updata_len);
                        ver_updata_ini = ver_updata_len & 0x80000000;
                        ver_updata_len = ver_updata_len & 0x1fffffff;
                        if(ver_updata_len != 0 && ver_updata_ini != 0){
                            fmsh_print("ver_up_receive_done\r\n");
                            // delay_ms(30000); 
                            break;
                        }
                        delay_ms(6000);
                    }
                    /*
                    while(1){
                        if(ver_updata_ini == 0 && ver_updata_len != 0){
                            // delay_ms(30000);
                            ver_rd_status = FMSH_ReadReg(AXI_BASEADDR, 0x050);
                            ver_updata_ini = ver_rd_status & 0x80000000;
                            fmsh_print("wait_ver_up_status_rd:%x\r\n",ver_rd_status);
                            // ver_fifo_status = ver_rd_status & 0x40000000;
                            ver_updata_len = ver_rd_status & 0x1fffffff;
                            // fmsh_print("wait_ver_up_status_rd:%x\r\n",ver_fifo_status);
                            delay_ms(5000);                         
                        }
                        else {
                            break;
                        }
                    }
                    */
  
                    FQspiPs_wr_ver(ddr_src_addr,ver_updata_len,0x0);
                    fmsh_print("ver_up_star\r\n");
                    fmsh_print("ver_up_msg:%d\r\n",ver_updata_len);                  
                    // SD_Init();
                    // rc = SD_Transfer_write(VER_FILE_NEW,(u32)src_addr,ver_updata_len);                                  
                    // rc = SD_Eject(&fatfs);                    
                    delay_ms(5000);
                    FMSH_WriteReg(AXI_BASEADDR, 0x050, 1);
                    fmsh_print("ver_up_done\r\n");                    
                }

            } 
            break;
            case SD_BOOT_MODE:
            {       
                char dest_str[] = "0x00000000000000000";
                char dest_str_temp[] = "0x00000000000000000";
                u32  desc_data[20] ;
                u32  read_sucess = 0x00000000;
                all_cnt_read = FMSH_ReadReg(AXI_BASEADDR, 0x004); 
                trig_status =  FMSH_ReadReg(AXI_BASEADDR, 0x060); 
                power_times_s = FMSH_ReadReg(AXI_BASEADDR, 0x014);              
                fmsh_print("SD_rd_1\r\n");
                fmsh_print("current_version is:0x%d.0\r\n",CUR_VERSION);                
                if(rc == XST_SUCCESS)
                {
                    read_sucess = 0x55aa55aa ;
                    for(i = 2 ; i < 11 ; i = i+1)
                    {
                        desc_data[i] = dest_str[i] ;
                        desc_data[i] = (desc_data[i]<0x41)?((desc_data[i] - 0x30)<<(28-(i-2)*4)):((desc_data[i] - 0x37)<<(28-(i-2)*4));
                    }
                    
                    for(i = 2 ; i < 11 ; i = i+1)
                    {
                        write_data = desc_data[i] +  write_data;
                    }       
                }
                fmsh_print("SD_rd_2\r\n");
                SD_Eject(&fatfs);
                
                //if(all_cnt_read > write_data && trig_status == 0)
                if(power_times_s)
                {   
                    
                    fmsh_print("all_cnt_read=%d\r\n",all_cnt_read);
                    SD_Init();
                    // const char src_str[] = "bsp test sd card write and read!";
                    u8 read_data[8];
                    
                    read_data[0] = all_cnt_read & 0xf;
                    read_data[1] = (all_cnt_read>>4 )& 0xf;
                    read_data[2] = (all_cnt_read>>8 )& 0xf;
                    read_data[3] = (all_cnt_read>>12)& 0xf;
                    read_data[4] = (all_cnt_read>>16)& 0xf;
                    read_data[5] = (all_cnt_read>>20)& 0xf;
                    read_data[6] = (all_cnt_read>>24)& 0xf;
                    read_data[7] = (all_cnt_read>>28)& 0xf;
                    
                    src_str[0] = '0' ;
                    src_str[1] = 'x';   
                    src_str[2] = (read_data[7]<10)?(read_data[7] + 0x30):(read_data[7] + 0x37) ;
                    src_str[3] = (read_data[6]<10)?(read_data[6] + 0x30):(read_data[6] + 0x37) ;
                    src_str[4] = (read_data[5]<10)?(read_data[5] + 0x30):(read_data[5] + 0x37) ;
                    src_str[5] = (read_data[4]<10)?(read_data[4] + 0x30):(read_data[4] + 0x37) ;
                    src_str[6] = (read_data[3]<10)?(read_data[3] + 0x30):(read_data[3] + 0x37) ;
                    src_str[7] = (read_data[2]<10)?(read_data[2] + 0x30):(read_data[2] + 0x37) ;
                    src_str[8] = (read_data[1]<10)?(read_data[1] + 0x30):(read_data[1] + 0x37) ;
                    src_str[9] = (read_data[0]<10)?(read_data[0] + 0x30):(read_data[0] + 0x37) ;
                    src_str[10] = 'S';
                    u32 len = strlen(src_str);
                    
                    rc = SD_Transfer_write(FILE,(u32)src_str,len);
                    
                    rc = SD_Eject(&fatfs);
                }
                fmsh_print("SD_rd_3\r\n");
                for(i=0;i<10;i=i+1){
                    Ad_data_handle();
                    delay_ms(500);
                }
/*                     DNA_Logic_encryption(); */
                /******up ver ********/             
                ver_updata_len = FMSH_ReadReg(AXI_BASEADDR, 0x050);
                fmsh_print("ver_up_status_rd:%x\r\n",ver_updata_len);
                delay_ms(500);
                ver_updata_ini = ver_updata_len & 0x80000000;
                ver_fifo_status = ver_updata_len & 0x20000000;
                ver_updata_len = ver_updata_len & 0x1fffffff;
                fmsh_print("ver_up_status_rd:%x\r\n",ver_fifo_status);
                if(ver_updata_len != 0){
                    while(1){
                        ver_updata_len = FMSH_ReadReg(AXI_BASEADDR, 0x050);
                        fmsh_print("ver_up_status_rd:%x\r\n",ver_updata_len);
                        ver_updata_ini = ver_updata_len & 0x80000000;
                        ver_updata_len = ver_updata_len & 0x1fffffff;
                        fmsh_print("ver_up_receive_star\r\n");
                        if(ver_updata_len != 0 && ver_updata_ini !=0){
                            fmsh_print("ver_up_receive_done\r\n");
                            // delay_ms(30000);
                            break;
                        }
                        delay_ms(6000);
                    }
                    /*
                    while(1){
                        if(ver_updata_ini == 0 && ver_updata_len != 0){
                            // delay_ms(30000);
                            ver_rd_status = FMSH_ReadReg(AXI_BASEADDR, 0x050);
                            ver_updata_ini = ver_rd_status & 0x80000000;
                            fmsh_print("wait_ver_up_status_rd:%x\r\n",ver_rd_status);
                            // ver_fifo_status = ver_rd_status & 0x40000000;
                            ver_updata_len = ver_rd_status & 0x1fffffff;
                            // fmsh_print("wait_ver_up_status_rd:%x\r\n",ver_fifo_status);
                            delay_ms(2000);                         
                        }
                        else {
                            break;
                        }
                    }
                    */   
                    // FQspiPs_wr_ver(ddr_src_addr,ver_updata_len,0x0);
                    fmsh_print("ver_up_star\r\n");
                    fmsh_print("ver_up_msg:%d\r\n",ver_updata_len);                  
                    SD_Init();
                    rc = SD_Transfer_write(VER_FILE_NEW,(u32)src_addr,ver_updata_len);                                  
                    rc = SD_Eject(&fatfs);                    
                    delay_ms(5000);
                    FMSH_WriteReg(AXI_BASEADDR, 0x050, 1);
                    fmsh_print("ver_up_done\r\n");                    
                }               
                SD_Init();
                
            }
            break;
        
            default:
            {
                fmsh_print("BOOT ERROR: UNSUPPORTED BOOT MODE\r\n");
            } 
            break;
        }
    }       
  }




