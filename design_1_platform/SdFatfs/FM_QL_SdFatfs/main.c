
#include <stdio.h>
#include <stdlib.h>
#include "platform.h"
#include "fmsh_common.h"
#include "ps_init.h"
#include "fmsh_print.h"

#include "fmsh_ps_parameters.h"
#include "fmsh_gic.h"
#include "fmsh_gic_hw.h"
#include "fmsh_dmac_lib.h"
#include "cache.h"

#include "diskio.h"
#include "ff.h"

/*************************************************************/
#define FWRITE_READ_BUFFER_SIZE_MAX (8*1024*1024)  
#define CONFIG_VOLUMES_NUM (4)  
#define MANUAL_FORCE_FDISK_EN  0  

/****************************************************************************/
FATFS fatfs[FF_VOLUMES];
BYTE f_mkfsBuff[FF_VOLUMES][FF_MAX_SS];

BYTE work[FF_MAX_SS] __attribute__ ((aligned (CONFIG_SYS_CACHELINE_SIZE)));  

char m_dir_buffer[256] __attribute__ ((aligned (CONFIG_SYS_CACHELINE_SIZE)));


/* Volume mapping table (FF_MULTI_PARTITION == 1) */

PARTITION VolToPart[FF_VOLUMES] = {
    {0, 1},    /* "0:" ==> 1st partition in PD#0 */
    {0, 2},    /* "1:" ==> 2nd partition in PD#0 */
    {0, 3},    /* "2:" ==> 3nd partition in PD#0 */
    {0, 4},    /* "3:" ==> 4th partition in PD#0 */
    {1, 1},    /* "4:" ==> 1st partition in PD#1 */
    {1, 2},    /* "5:" ==> 2nd partition in PD#1 */
    {1, 3},    /* "6:" ==> 3nd partition in PD#1 */
    {1, 4}     /* "7:" ==> 4th partition in PD#1 */    
};


FDmaPs_T g_DMA_dmac;
FDmaPs_Param_T g_DMA_param;
FDmaPs_Instance_T g_DMA_instance;

/***********************************************************************************************/
u32 fmsh_SdEmmcInitPartFAT32(u32 ulPhyDriveNo,u32 ulPartitionNum,DWORD plist[]);
FRESULT scan_files (TCHAR* path);
FRESULT scan_dirs (TCHAR* path);
void fdisk_physicaldrive (u32 ulPhyDriveNo);
FRESULT remove_file(TCHAR* path);
FRESULT rm_all_files_in_dir(TCHAR* path);
FRESULT rm_all_empty_dir(TCHAR* path);
void show_all_file_info_of_dir(TCHAR* path);
void show_all_dir_of_partition(TCHAR* path);
void remove_all_dirs(TCHAR* path);
void remove_one_dir_or_file(TCHAR* path);
FRESULT show_partition_usage(u32 ulPhyDriveNo,u32 ulPartitionNum);
u32 upload_bin_to_sdmmc(char* host_file,char* dst_path);
u32 sdmmc_wr_rd_test(u32 ulPhyDriveNo,u32 ulPartitionNum);

void FDmaPs_IRQ (void *InstancePtr);

/******************************************************************************/

void FDmaPs_IRQ (void *InstancePtr)
{
	FDmaPs_irqHandler((FDmaPs_T *)InstancePtr);
}

/****************************************************************************************************************
* u32 ulPhyDriveNo---physical drive number : 0 or 1
* u32 ulPartitionNum----logical partition number of a physical drive:1,2,3 or 4
* DWORD plist[]----List of partition size to create on the physical drive eg:
              {50, 50, 0, 0};  Divide the drive into two equal partitions 
              {0x10000000,50,50,0}; 256M sectors for 1st partition and 50% of the left for 2nd partition and 3nd partition each
              {20, 20, 20, 0}; 20% for 3 partitions each and remaing space is left not allocated
              {25, 25, 25, 25}; 25% for 4 partitions each
              {100, 0, 0, 0}; only one partition,all allocated to this partition
*****************************************************************************************************************/
u32 fmsh_SdEmmcInitPartFAT32(u32 ulPhyDriveNo,u32 ulPartitionNum,DWORD plist[])
{
	FRESULT Res = FR_OK;
	TCHAR *Path[] = {"0:","1:","2:","3:","4:","5:","6:","7:"};/*Logical drive number */
	u32 i;

	if(CONFIG_VOLUMES_NUM < ulPartitionNum)
	{
		return FMSH_FAILURE;  
	}

	if(SDMMCPS_0_DEVICE_ID == ulPhyDriveNo)
	{

		FDmaPs_T *pDmac = &g_DMA_dmac;
		FDmaPs_Instance_T *pInstance = &g_DMA_instance;
		FDmaPs_Param_T *pParam = &g_DMA_param;
		FDmaPs_Config *pDmaCfg;
		s32 Status;
		
		FGicPs_SetupInterruptSystem(&IntcInstance);
		FMSH_ExceptionRegisterHandler(FMSH_EXCEPTION_ID_IRQ_INT,(FMSH_ExceptionHandler)FGicPs_InterruptHandler_IRQ,&IntcInstance); 

		/*Initialize the DMA Driver */
		pDmaCfg = FDmaPs_LookupConfig(FPAR_DMAPS_DEVICE_ID);
		if (pDmaCfg == NULL) {
		  return FMSH_FAILURE;
		}
		FDmaPs_initDev(pDmac, pInstance, pParam, pDmaCfg);
		Status = FGicPs_registerInt(&IntcInstance, DMA_INT_ID,
				(FMSH_InterruptHandler)FDmaPs_IRQ, pDmac);
		if (Status != FMSH_SUCCESS)
		{
		  return FMSH_FAILURE;
		}
		Status = FDmaPs_autoCompParams(pDmac);
		if (Status != FMSH_SUCCESS)
		{
		  return FMSH_FAILURE;
		}

		set_sdmmc_workmode(sdmmc_trans_mode_dw_dma);
	}

	for(i=0;i < ulPartitionNum;i++)
	{
		/* Try to mount FAT file system */
		Res |= f_mount(&fatfs[i+4*ulPhyDriveNo], Path[i+4*ulPhyDriveNo], 1);
	}
	if (Res != FR_OK) 
	{        
		fmsh_print("Volume is not FAT formatted, formatting FAT32,please waiting......\r\n");
		Res = f_fdisk(ulPhyDriveNo, plist, work);  /* Divide physical drive */
		if (Res != FR_OK) 
		{
		  fmsh_print("f_fdisk err[%d]!\r\n",Res);
		  return FMSH_FAILURE;
		}
		else
		{
		  fmsh_print("f_fdisk OK!\r\n");
		}

		for(i=0;i < ulPartitionNum;i++)
		{
		  /*make FAT32 fs for each partition*/
		  Res = f_mkfs(Path[i+4*ulPhyDriveNo], FM_FAT32, 0, f_mkfsBuff[i+4*ulPhyDriveNo], sizeof(f_mkfsBuff[i+4*ulPhyDriveNo]));
		  if (Res != FR_OK) 
		  {
		    fmsh_print("Unable to format FATfs[%d],err[%d]\r\n",i,Res);
		    return FMSH_FAILURE;
		  }
		  else
		  {
			fmsh_print("partition[%d],mkfs FAT32 OK!\r\n",i);
		  }

		  Res = f_mount(&fatfs[i+4*ulPhyDriveNo], Path[i+4*ulPhyDriveNo], 1);
		  if (Res != FR_OK) 
		  {
		    fmsh_print("Unable to mount FATfs[%d],err[%d]\r\n",i,Res);
		    return FMSH_FAILURE;
		  }
		  else
		  {
			fmsh_print("partition[%d],mount FAT32 OK!\r\n",i);
		  }
		}
	}

	(void)show_partition_usage(ulPhyDriveNo,ulPartitionNum);
	fmsh_print("File system initialization successful\r\n");
	return FMSH_SUCCESS;
}

FRESULT scan_files (TCHAR* path)
{
    FRESULT rc;	 /* Result code */
	DIR dir;
	static FILINFO fno;
	UINT i;
	
	rc = f_opendir (&dir,path);
	if(FR_OK == rc)
	{
		for (;;) 
		{
			rc = f_readdir(&dir, &fno); /* Read a directory item */
			if (rc != FR_OK || fno.fname[0] == 0) 
				break;  /* Break on error or end of dir */
			if (fno.fattrib & AM_DIR) 
			{   /* It is a directory */
			    i = strlen(path);
			    sprintf(&path[i], "/%s", fno.fname);
			    rc = scan_files(path);  /* Enter the directory */
			    if (rc != FR_OK) 
                  break;
			    path[i] = 0;
			} else 
			{   /* It is a file. */
			    fmsh_print("%s/%s Size: %lu  Timestamp: %u/%02u/%02u, %02u:%02u Attributes: %c%c%c%c%c\r\n",\
					path, fno.fname,fno.fsize,(fno.fdate >> 9) + 1980, fno.fdate >> 5 & 15, fno.fdate & 31,\
	               fno.ftime >> 11, fno.ftime >> 5 & 63,\
	               (fno.fattrib & AM_DIR) ? 'D' : '-',\
	               (fno.fattrib & AM_RDO) ? 'R' : '-',\
	               (fno.fattrib & AM_HID) ? 'H' : '-',\
	               (fno.fattrib & AM_SYS) ? 'S' : '-',\
	               (fno.fattrib & AM_ARC) ? 'A' : '-');
			}
		}
		f_closedir(&dir);
	}
	else
	{
		fmsh_print("directory [%s] not exist!\r\n",path);
		return FR_NO_PATH;
	}
    return rc;
}

FRESULT scan_dirs (TCHAR* path)
{
    FRESULT rc;	 /* Result code */
	DIR dir;
	static FILINFO fno;
	UINT i;
	
	rc = f_opendir (&dir,path);
	if(FR_OK == rc)
	{
		for (;;) 
		{
			rc = f_readdir(&dir, &fno); /* Read a directory item */
			if (rc != FR_OK || fno.fname[0] == 0) 
				break;  /* Break on error or end of dir */
			if (fno.fattrib & AM_DIR) 
			{   /* It is a directory */
				fmsh_print("%s/%s Size: %lu  Timestamp: %u/%02u/%02u, %02u:%02u Attributes: %c%c%c%c%c\r\n",\
					path, fno.fname,fno.fsize,(fno.fdate >> 9) + 1980, fno.fdate >> 5 & 15, fno.fdate & 31,\
	               fno.ftime >> 11, fno.ftime >> 5 & 63,\
	               (fno.fattrib & AM_DIR) ? 'D' : '-',\
	               (fno.fattrib & AM_RDO) ? 'R' : '-',\
	               (fno.fattrib & AM_HID) ? 'H' : '-',\
	               (fno.fattrib & AM_SYS) ? 'S' : '-',\
	               (fno.fattrib & AM_ARC) ? 'A' : '-');
			    i = strlen(path);
			    sprintf(&path[i], "/%s", fno.fname);
			    rc = scan_dirs(path);  /* Enter the directory */
			    if (rc != FR_OK) 
                  break;
			    path[i] = 0;
			} else 
			{   /* It is a file. */
			}
		}
		f_closedir(&dir);
	}
	else
	{
		fmsh_print("directory [%s] not exist!\r\n",path);
		return FR_NO_PATH;
	}
    return rc;
}


void fdisk_physicaldrive (u32 ulPhyDriveNo)
{
	DWORD force_fdisk_plist[] = {0, 0, 0, 0}; 
	FRESULT rc;	 /* Result code */
	 
	fmsh_print("warning!!!,data on disk will lost!\r\n");
	rc = f_fdisk(ulPhyDriveNo, force_fdisk_plist, work);  /* Divide physical drive */
	if (rc != FR_OK) 
	{
	  fmsh_print("force f_fdisk err[%d]!\r\n",rc);
	  return ;
	}
	else
	{
	  fmsh_print("force f_fdisk OK!\r\n");
	  return ;
	}
}

FRESULT remove_file(TCHAR* path)
{
	FRESULT rc; 	/* Result code */

	rc = f_unlink(path);
	if (rc != FR_OK) 
	{
	  fmsh_print("remove %s err[%d]!\r\n",path,rc);
	}
	else
	{
	  fmsh_print("remove %s OK!\r\n",path);
	}
	return rc;
}

TCHAR path_buf[256]={0};

FRESULT rm_all_files_in_dir(TCHAR* path)
{
    FRESULT rc;	 /* Result code */
	DIR dir;
	static FILINFO fno;
	UINT i;
	TCHAR* pfname_buf;
	u32 ulPathlen;

	strcpy(path_buf,path);
	
	rc = f_opendir (&dir,path);
	if(FR_OK == rc)
	{
		for (;;) 
		{
			rc = f_readdir(&dir, &fno); /* Read a directory item */
			if (rc != FR_OK || fno.fname[0] == 0) 
				break;  /* Break on error or end of dir */
			if (fno.fattrib & AM_DIR) 
			{   /* It is a directory */
			    i = strlen(path_buf);
			    sprintf(&path_buf[i], "/%s", fno.fname);
			    rc = rm_all_files_in_dir(path_buf);  /* Enter sub directory */
			    if (rc != FR_OK) 
                  break;
			    path_buf[i] = 0;
			} 
			else 
			{   /* It is a file,delete the file*/
				ulPathlen = strlen(path_buf);
				pfname_buf = strcat(path_buf,"/");
			    pfname_buf = strcat(pfname_buf,fno.fname);
				rc = f_unlink(pfname_buf);
				if (rc != FR_OK) 
				{
				  fmsh_print("remove %s err[%d]!\r\n",pfname_buf,rc);
				}
				else
				{
				  fmsh_print("remove %s OK!\r\n",pfname_buf);
                  path_buf[ulPathlen]= 0x0;
				}
			}
		}
		f_closedir(&dir);
	}
	else
	{
		fmsh_print("directory [%s] not exist!\r\n",path);
		return FR_NO_PATH;
	}
    return rc;
}


FRESULT rm_all_empty_dir(TCHAR* path)
{
    FRESULT rc;	 /* Result code */
	DIR dir;
	static FILINFO fno;
	UINT i;
	TCHAR* pfname_buf = path_buf;
	
	strcpy(pfname_buf,path);
	
	rc = f_opendir (&dir,path);
	if(FR_OK == rc)
	{
		for (;;) 
		{
			rc = f_readdir(&dir, &fno); /* Read a directory item */
			if (rc == FR_OK)
			{
				if(fno.fname[0] == 0)
				{
					f_closedir(&dir);

					rc = f_unlink(pfname_buf);
					if (rc != FR_OK) 
					{
					  fmsh_print("remove %s err[%d]!\r\n",pfname_buf,rc);
					}
					else
					{
					  fmsh_print("remove %s OK!\r\n",pfname_buf);
	                  //path_buf[ulPathlen]= 0x0;
					}
					return rc;
				}
				else
				{
					if (fno.fattrib & AM_DIR) 
					{	/* It is a directory */
						i = strlen(pfname_buf);
						sprintf(&pfname_buf[i], "/%s", fno.fname);
						rc = rm_all_empty_dir(pfname_buf);  /* Enter sub directory */
						if (rc != FR_OK) 
						  break;
						pfname_buf[i] = 0;
					} 
					else 
					{	/* It is a file,skip*/
					   fmsh_print("directory [%s] not empty!\r\n",fno.fname);
					   return FR_DENIED;
					
					}
				}
			}
			else
			{
				break;  /* Break on error or end of dir */
			}
		}
		
		f_closedir(&dir);
	}
	else
	{
		fmsh_print("directory [%s] not exist!\r\n",path);
		return FR_NO_PATH;
	}
    return rc;
}


void show_all_file_info_of_dir(TCHAR* path)
{
	scan_files(path);
	return;
}


void show_all_dir_of_partition(TCHAR* path)
{
	scan_dirs(path);
	return;
}



void remove_all_dirs(TCHAR* path)
{
	if(FR_OK == rm_all_files_in_dir(path))
	{
		rm_all_empty_dir(path);
	}

	return;
}


void remove_one_dir_or_file(TCHAR* path)
{
    FRESULT rc;	 /* Result code */
	rc = f_unlink(path);
	if (rc != FR_OK) 
	{
	  fmsh_print("remove %s err[%d]!\r\n",path,rc);
	}
	else
	{
	  fmsh_print("remove %s OK!\r\n",path);
	}

	return;
}



FRESULT show_partition_usage(u32 ulPhyDriveNo,u32 ulPartitionNum)
{
	FRESULT Res = FR_OK;
	TCHAR *Path[] = {"0:","1:","2:","3:","4:","5:","6:","7:"};/*Logical drive number */
	u32 i;
	DWORD fre_clust, fre_sect, tot_sect;
	FATFS *fs;

	for(i=0;i < ulPartitionNum;i++)
	{	
		/* Get total sectors and free sectors */
		Res = f_getfree(Path[i+4*ulPhyDriveNo], &fre_clust, &fs);
		if (Res)
		{
		  fmsh_print("f_getfree err[%d]!\r\n",Res);
		  continue;
		}
		tot_sect = (fs->n_fatent - 2) * fs->csize;
		fre_sect = fre_clust * fs->csize;
		/*(tot_sect*fs->ssize)/ 1024, (fre_sect*fs->ssize) / 1024);*/
		fmsh_print("partition [%d] :%10lu KiB total space.%10lu KiB available.\r\n", i,tot_sect/2, fre_sect/2);/*sector size = 512 bytes*/
	}
	return Res;
}


u32 upload_bin_to_sdmmc(char* host_file,char* dst_path)
{
    FILE *fptr = NULL;
	size_t rdsize;
	long fileLen;
	char *pbuf;
	
    FIL fileinst;
    FIL *fp = &fileinst;
	FRESULT rc;	 /* Result code */
	u32 ulbw;
	
	fptr = fopen(host_file,"rb");
	if(NULL != fptr)
	{
	    fseek(fptr,0,SEEK_END);
		fileLen = ftell(fptr);
		fseek(fptr,0,SEEK_SET);
		if(-1 != fileLen)
		{
			pbuf = malloc(fileLen);
			rdsize = fread(pbuf,1,fileLen,fptr);
			if(rdsize == fileLen)
			{
				rc = f_open(fp, dst_path, FA_CREATE_ALWAYS|FA_WRITE);
				if (rc) 
				{
				  fmsh_print("Unable to create file %s: %d\r\n", dst_path, rc);
				  fclose(fptr);
				  free(pbuf);
				  return FMSH_FAILURE;
				}	
				
				rc= f_write(fp,(void*)pbuf, fileLen, &ulbw);
				if(rc || (fileLen != ulbw))
				{
					fmsh_print("update bin %s failed.\r\n",host_file);
					fclose(fptr);
				    free(pbuf);
					f_close(fp);
					return FMSH_FAILURE;
				}
			}
			else
			{
				fmsh_print("read bin %s failed.\r\n",host_file);
				fclose(fptr);
				free(pbuf);
				return FMSH_FAILURE;
			}
		}
		else
		{
			fmsh_print("get bin %s length failed.\r\n",host_file);
			fclose(fptr);
			return FMSH_FAILURE;
		}
	}
	else
	{
		fmsh_print("open bin %s failed.\r\n",host_file);
	    return FMSH_FAILURE;		
	}
	
	fclose(fptr);
	free(pbuf);
	f_close(fp);
	fmsh_print("update bin %s OK!\r\n",host_file);
	return FMSH_SUCCESS;
}


u32 sdmmc_wr_rd_test(u32 ulPhyDriveNo,u32 ulPartitionNum)
{
    FIL fileinst;
    FIL *fp = &fileinst;
    FRESULT rc;	 /* Result code */
	//u32 ulret = FMSH_SUCCESS;
    char *pwbuf = NULL;
    char *pwbuf_AlignStart;
	char *pwbuf_AlignEnd;
    char *prbuf = NULL;
    char *prbuf_AlignStart;
    char *prbuf_AlignEnd;
    u32 ulbw,ulbr;
    FSIZE_t fileLen;
	TCHAR *Path[] = {"0:","1:","2:","3:","4:","5:","6:","7:"};/*Logical drive number */
    char filename[32]={0};
    u32 i,j,k;
    u64 Pretime = 0;
    u64 Curtime = 0;
    u64 timeUsed = 0;
	FSIZE_t  fp_offset;

	DWORD fre_clust, fre_sect;
	FATFS *fs;
	TCHAR *subdir[FF_VOLUMES] = {"/subdir0","/subdir1","/subdir2","/subdir3","/subdir4","/subdir5","/subdir6","/subdir7"};
	FILINFO finfo;

	if(CONFIG_VOLUMES_NUM < ulPartitionNum)
	{
		return FMSH_FAILURE;  
	}

	pwbuf = malloc(FWRITE_READ_BUFFER_SIZE_MAX + 2*CONFIG_SYS_CACHELINE_SIZE);
	if(NULL == pwbuf)
	{
		fmsh_print("pwbuf malloc err\r\n");
		return FMSH_FAILURE;
	}
	
	pwbuf_AlignStart = (char *)(((u32)pwbuf + CONFIG_SYS_CACHELINE_SIZE) & (~((u32)CONFIG_SYS_CACHELINE_SIZE - 1)));
	pwbuf_AlignEnd = (char *)(((u32)pwbuf_AlignStart +FWRITE_READ_BUFFER_SIZE_MAX+ CONFIG_SYS_CACHELINE_SIZE) & (~((u32)CONFIG_SYS_CACHELINE_SIZE - 1)));

	prbuf = malloc(FWRITE_READ_BUFFER_SIZE_MAX + 2*CONFIG_SYS_CACHELINE_SIZE);
	if(NULL == prbuf)
	{
		fmsh_print("prbuf malloc err\r\n");
		free(pwbuf);
		return FMSH_FAILURE;
	}
	
	prbuf_AlignStart = (char *)(((u32)prbuf + CONFIG_SYS_CACHELINE_SIZE) & (~((u32)CONFIG_SYS_CACHELINE_SIZE - 1)));
	prbuf_AlignEnd = (char *)(((u32)prbuf_AlignStart +FWRITE_READ_BUFFER_SIZE_MAX+ CONFIG_SYS_CACHELINE_SIZE) & (~((u32)CONFIG_SYS_CACHELINE_SIZE - 1)));

	fmsh_print("sdmmc%d FAT32 baremetal test start.....\r\n",ulPhyDriveNo);
	for(i=0;i < 3;i++)
	{	 
		fmsh_print("%d round test in progress.....\r\n",i+1);
		for(k = 0;k < ulPartitionNum;k++)
		{
		  
		  f_chdrive(Path[k+4*ulPhyDriveNo]);/*Change Current Drive*/
		  strcpy(m_dir_buffer,subdir[k+4*ulPhyDriveNo]);
		  
		  if(FR_OK != f_stat(m_dir_buffer, &finfo))
		  {
			  rc = f_mkdir(m_dir_buffer);
			  if (rc)
			  {
				  free(pwbuf);
				  free(prbuf);
				  return FMSH_FAILURE;
			  }
		  }
		  //scan_files(subdir[k]);

		  if(FR_OK != f_chdir(m_dir_buffer))
		  {
			  free(pwbuf);
			  free(prbuf);
			  return FMSH_FAILURE;
		  }
		  
		  for(j=0;j < 100;j++)
		  {
			  /* Get volume information and free clusters of drive */
			  rc = f_getfree(Path[k+4*ulPhyDriveNo], &fre_clust, &fs);
			  if (rc)
			  {
				  free(pwbuf);
				  free(prbuf);
				  return FMSH_FAILURE;
			  }
			  
			  /* Get free sectors */
			  fre_sect = fre_clust * fs->csize;
			  
			  if(fre_sect < (FWRITE_READ_BUFFER_SIZE_MAX/512))/*sector size = 512 bytes */
			  {
				fmsh_print("partition[%d]:left space not enough to write:%10lu KiB available.\r\n",k,fre_sect/2);
				 break;
			  } 		  

			sprintf(filename, "test%d.bin",j);
			rc = f_open(fp, filename, FA_OPEN_APPEND|FA_READ|FA_WRITE);
			if (rc) 
			{
			  fmsh_print("Unable to open file %s: %d\r\n", filename, rc);
			  free(pwbuf);
			  free(prbuf);
			  return FMSH_FAILURE;
			}	
			
			memset(pwbuf_AlignStart,0x5a+j+i+k,FWRITE_READ_BUFFER_SIZE_MAX);
	#if PSOC_CACHE_ENABLE
			flush_dcache_range((u32)pwbuf_AlignStart,(u32)pwbuf_AlignEnd);
	#endif
			
			Pretime = get_current_time();		  
			rc= f_write(fp,(void*)pwbuf_AlignStart, FWRITE_READ_BUFFER_SIZE_MAX, &ulbw);
			if(rc || (FWRITE_READ_BUFFER_SIZE_MAX != ulbw))
			{
				fmsh_print("Write File To SD EMMC Card Failed[%d].\r\n",rc);
				f_close(fp);
				free(pwbuf);
				free(prbuf);
				return FMSH_FAILURE;
			}			 
			//f_sync(fp);/*flush cached data into file*/
				
			fileLen = f_size(fp);

			Curtime = get_current_time();
			timeUsed = (u64)((Curtime - Pretime)/GTC_CLK_FREQ/1000);
			fmsh_print("FAT32 partition[%d]: write file[%d]--size[0x%x],Use time: %lldms,speed:%fKiB/s\r\n",k,j,fileLen,timeUsed,(double)(FWRITE_READ_BUFFER_SIZE_MAX)/timeUsed/1.024);

			fp_offset = f_tell(fp);
			f_close(fp);
			
			rc = f_open(fp, filename, FA_READ);
			if (rc) 
			{
			  fmsh_print("Unable to open file %s: %d\r\n", filename, rc);
			  free(pwbuf);
			  free(prbuf);
			  return FMSH_FAILURE;
			} 

			
			fp_offset = fp_offset - FWRITE_READ_BUFFER_SIZE_MAX;
			rc = f_lseek(fp,fp_offset);
			if(rc)
			{
			  fmsh_print("f_lseek err Failed[%d],fp_offset:%d\r\n",rc,fp_offset);
				f_close(fp);
				free(pwbuf);
				free(prbuf);
				return FMSH_FAILURE;
			}		
			rc = f_read(fp,prbuf_AlignStart,ulbw,&ulbr);
			if(rc || (ulbr != ulbw))
			{
				fmsh_print("read FAT32 partition[%d] file[%d] err\r\n",k,j);
			}
	#if PSOC_CACHE_ENABLE
			flush_dcache_range((u32)prbuf_AlignStart,(u32)prbuf_AlignEnd);
    #endif
			if(0 != memcmp(prbuf_AlignStart,pwbuf_AlignStart,FWRITE_READ_BUFFER_SIZE_MAX))
			{
				fmsh_print("FAT32 partition[%d] file[%d] readback check err\r\n",k,j);
				free(pwbuf);
				free(prbuf);
				f_close(fp);
				return FMSH_FAILURE;				
			}
			else
			{
				fmsh_print("FAT32 partition[%d] file[%d]--size[0x%x] readback check OK!\r\n",k,j,fileLen);
			}
			
			rc= f_close(fp);
			if(rc)
			{
				free(pwbuf);
				free(prbuf);
				return FMSH_FAILURE;
			}
		  }
		}
		fmsh_print("%d round test finish.....\r\n",i+1);
	}	
	fmsh_print("sdmmc%d FAT32 baremetal demo works good!!!\r\n",ulPhyDriveNo);
	free(pwbuf);
	free(prbuf);
	
	return FMSH_SUCCESS;

}


int main()
{
	u32 ulret = FMSH_SUCCESS;
    u64 Pretime = 0;
    u64 Curtime = 0;
    u64 timeUsed = 0;
	DWORD plist1[] = {25, 25, 25, 25}; /* 25% for 4 partitions each */
    __attribute__((unused)) DWORD plist2[] = {30, 20, 30, 20}; /* 30% for 1st partition,20% for 2nd,30% for 3rd,20% for 4th*/
    
    global_timer_enable();
    
    init_platform();
	/* cache & mmu */
	icache_enable();
#if PSOC_CACHE_ENABLE
	dcache_enable();
#else
	dcache_disable();
	mmu_setup();
#endif

  /*******************************************************************************************/
#if MANUAL_FORCE_FDISK_EN

#ifdef SDMMCPS_0_DEVICE_ID
	fdisk_physicaldrive(SDMMCPS_0_DEVICE_ID);
#endif

#ifdef SDMMCPS_1_DEVICE_ID
	fdisk_physicaldrive(SDMMCPS_1_DEVICE_ID);
#endif
    return FMSH_SUCCESS;
#endif

#ifdef SDMMCPS_0_DEVICE_ID
    Pretime = get_current_time();
    ulret = fmsh_SdEmmcInitPartFAT32(SDMMCPS_0_DEVICE_ID,4,plist1);
    if (ulret) 
    {
      fmsh_print("fmsh_SdEmmcInitPartFAT32 sdmmc0 err\r\n");
      return FMSH_FAILURE;
    }
	
	Curtime = get_current_time();
	timeUsed = (u64)((Curtime - Pretime)/GTC_CLK_FREQ/1000);
	fmsh_print("sdmmc0 format FAT32 time Used:%lldms\r\n",timeUsed);
#endif

#ifdef SDMMCPS_1_DEVICE_ID
    Pretime = get_current_time();
    ulret = fmsh_SdEmmcInitPartFAT32(SDMMCPS_1_DEVICE_ID,4,plist2);
    if (ulret) 
    {
      fmsh_print("fmsh_SdEmmcInitPartFAT32 sdmmc0 err\r\n");
      return FMSH_FAILURE;
    }
	
	Curtime = get_current_time();
	timeUsed = (Curtime - Pretime)/GTC_CLK_FREQ/1000;
	fmsh_print("sdmmc0 format FAT32 time Used:%lldms\r\n",timeUsed);
#endif

#ifdef SDMMCPS_0_DEVICE_ID
	if(FMSH_SUCCESS != sdmmc_wr_rd_test(SDMMCPS_0_DEVICE_ID,4))
	{
		fmsh_print("sdmmc%d wr_rd_test err\r\n",SDMMCPS_0_DEVICE_ID);
	}
#endif

#ifdef SDMMCPS_1_DEVICE_ID
	if(FMSH_SUCCESS != sdmmc_wr_rd_test(SDMMCPS_1_DEVICE_ID,4))
	{
		fmsh_print("sdmmc%d wr_rd_test err\r\n",SDMMCPS_1_DEVICE_ID);
	}
#endif

	//upload_bin_to_sdmmc("D:\\BOOT.bin","0:/BOOT.bin");
    return 0;
}
