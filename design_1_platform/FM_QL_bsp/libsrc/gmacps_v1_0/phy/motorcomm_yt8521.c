/******************************************************************************
*
* Copyright (C) 2021 - 2031 FMSH, Inc.  All rights reserved.
*
******************************************************************************/
/*****************************************************************************/
/**
* @file  motorcomm_yt8521.c
*
* motorcomm yt8521 phy driver, also be suited to JCX8211,they phys seems 
* as same as realtek rtl8211 phys.
*
* @note     None.
*
* MODIFICATION HISTORY:
*
*<pre>
* Ver   Who  Date     Changes
* ----- ---- -------- ---------------------------------------------
* 0.01   Meng Fanqiang  12/27/2021  First Release
*</pre>
******************************************************************************/

#include "motorcomm_yt8521.h"


u32 yt8521_reg_write(FGmacPs_Instance_T * pGmac,u8 page,u8 regAddr,u32 regdata)
{
    FGmacPs_MacPortMap_T *pGmacPortMap = pGmac->base_address;
    FGmacPs_PhyConfig_T *pPhyConfig = pGmac->phy_cfg;

    u32 reg = 0;
    u32 ret = 0;
    if(page == 0)
    {
        ret = fmsh_mdio_write(pGmac,regAddr,regdata);
    }
    else
    {
        ret = fmsh_mdio_write(pGmac,YT8521_PAGE_SELECT,page);
        
        ret = fmsh_mdio_write(pGmac,regAddr,regdata);
    }
    return ret;
}




u32 yt8521_reg_read(FGmacPs_Instance_T * pGmac,u8 page,u8 regAddr)
{
    FGmacPs_MacPortMap_T *pGmacPortMap = pGmac->base_address;
    FGmacPs_PhyConfig_T *pPhyConfig = pGmac->phy_cfg;

    u32 reg = 0;
    u32 ret = 0;
    if(page == 0)
    {
        reg = fmsh_mdio_read(pGmac,regAddr);
    }
    else
    {
        ret = fmsh_mdio_write(pGmac,YT8521_PAGE_SELECT,page);
        
        reg = fmsh_mdio_read(pGmac,regAddr);
    }
    return reg;
}

#define REG_DEBUG_ADDR_OFFSET           0x1e
#define REG_DEBUG_DATA                  0x1f
        
int ytphy_read_ext(FGmacPs_Instance_T * pGmac,u8 page,u16 regAddr)
{
	int ret;
	
	ret = yt8521_reg_write(pGmac, page, REG_DEBUG_ADDR_OFFSET, regAddr);
	if (ret < 0)
		goto err_handle;

	ret = yt8521_reg_read(pGmac, page, REG_DEBUG_DATA);
	if (ret < 0)
		goto err_handle;
	
err_handle:
	return ret;
}

int ytphy_write_ext(FGmacPs_Instance_T * pGmac,u8 page,u16 regAddr,u32 regdata)
{
	int ret;

	ret = yt8521_reg_write(pGmac, page, REG_DEBUG_ADDR_OFFSET, regAddr);
	if (ret < 0)
		goto err_handle;

	ret = yt8521_reg_write(pGmac, page, REG_DEBUG_DATA, regdata);
	if (ret < 0)
		goto err_handle;
	
err_handle:
	return ret;
}

u8 yt8521_reg_dump(FGmacPs_Instance_T * pGmac)
{
    u8 i=0;
    u16 reg;
    printf("yt8521 reg:\r\n");
    for(i=0;i<32;i++){
        reg=yt8521_reg_read(pGmac,PAGE0,i);
        printf("reg%d : %x\r\n",i,reg);
    }
    return ETHERNET_PHY_OK;
}


u8 yt8521_detect(FGmacPs_Instance_T * pGmac)
{
    FGmacPs_PhyConfig_T *pPhyConfig = pGmac->phy_cfg;
    u32 reg;
    u8 index=0;

    for(index=0;index<32;index++){
        pPhyConfig->mdio_address=index;
        reg = yt8521_reg_read(pGmac,PAGE0,YT8521_ID1);
        if(reg==YT8521_ID1_VAL){
            reg = yt8521_reg_read(pGmac,PAGE0,YT8521_ID2);
            if ((reg)==YT8521_ID2_VAL){
                PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "YT8521 or alike PHY detect 0x%x \r\n",pPhyConfig->mdio_address);
                return ETHERNET_PHY_OK;
            }
        }
    }
    PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "PHY detect fail \r\n");
    pPhyConfig->mdio_address=32;
    return ETHERNET_PHY_ERR;
}


u8 yt8521_init(FGmacPs_Instance_T * pGmac)
{
    FGmacPs_PhyConfig_T *pPhyConfig = pGmac->phy_cfg;
    u32 reg;
    u32 phy_timeout;
    u8 ret;

    if(pPhyConfig->auto_detect_ad_en==1){
        ret=yt8521_detect(pGmac);
        if(ret!=ETHERNET_PHY_OK){
            return ETHERNET_PHY_ERR;
        }
    } else {
#if 0
    /* read ID */
        phy_timeout=0;
        do{
            reg = yt8521_reg_read(pGmac,PAGE0,YT8521_ID2);
            //reg=mic_phy_read(pGmac,2);
            phy_timeout++;
            if(phy_timeout>_88E1111_TIME_OUT)
            {
                PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "PHY ID read timeout \r\n");
                return ETHERNET_PHY_TIMEOUT;
            }
            delay_ms(1);
        }while((reg & PHY_88E1111_ID2_MOD_MUN_MASK) != PHY_88E1111_ID2_MOD_MUN);
        PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "88e1116r ID get \r\n");
#endif
    }


    
    return ETHERNET_PHY_OK;








}



u8 yt8521_reset(FGmacPs_Instance_T * pGmac)
{
    u16 reg;
    u32 phy_timeout=0;
    reg=yt8521_reg_read(pGmac,PAGE0,YT8521_CTRL);
    SET_BIT(reg,0x8000);
    yt8521_reg_write(pGmac,PAGE0,YT8521_CTRL,reg);
    
    /* wait reset done */
    phy_timeout=0;
    do{
        reg=yt8521_reg_read(pGmac,PAGE0,YT8521_CTRL);
        phy_timeout++;
        if(phy_timeout>YT8521_PHY_TIME_OUT){
            PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "PHY reset timeout \r\n");
            return ETHERNET_PHY_TIMEOUT;
        }
        delay_ms(1);
    }while((reg&0x8000) != 0);
    PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "PHY reset ok \r\n");

    /* wait link up */
    phy_timeout=0;
    do{
        reg = yt8521_reg_read(pGmac,PAGE0,YT8521_STAT);
        phy_timeout++;
        if(phy_timeout>YT8521_PHY_LINK_TIME_OUT){
            PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "PHY YT8521 link timeout \r\n");
            return ETHERNET_PHY_TIMEOUT;
        }
        delay_ms(1);
    }while((reg&0x4) == 0);
    PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "PHY link up \r\n");
    return ETHERNET_PHY_OK;



}

void yt8521_MDIautoX(FGmacPs_Instance_T * pGmac, u8 mode)
{
    u16 reg;
    reg = mvl88e1111_reg_read(pGmac,PAGE0,PHY_88E1111_SCT);
    RESET_BIT(reg,PHY_88E1111_SCT_MDIX);
    reg|=(mode<<5);
    mvl88e1111_reg_write(pGmac,PAGE0,PHY_88E1111_SCT,reg);
}





#define YT8521_EXTREG_SLEEP_CONTROL1    0x27
#define YT8521_EN_SLEEP_SW_BIT          (1 << 15)

u8 yt8521_cfg(FGmacPs_Instance_T * pGmac)
{
    FGmacPs_PhyConfig_T *pPhyConfig = pGmac->phy_cfg;
    u32 reg;
    
    reg=yt8521_reg_read(pGmac,PAGE0,YT8521_ANA);
    reg = 0x1de1;
    yt8521_reg_write(pGmac,PAGE0,YT8521_ANA,reg);
    
    /* auto MDI crossover */
    //mvl88e1111_MDIautoX(pGmac,3);
    /* AN and speed cfg */
    if (pPhyConfig->auto_nag_en==0){
        /* AN disable */
        reg=yt8521_reg_read(pGmac,PAGE0,YT8521_CTRL);
        RESET_BIT(reg,1<<12);
        yt8521_reg_write(pGmac,PAGE0,YT8521_CTRL,reg);
        /* speed */
        reg=yt8521_reg_read(pGmac,PAGE0,YT8521_CTRL);
        RESET_BIT(reg,1<<13);
        RESET_BIT(reg,1<<6);
        if (pPhyConfig->speed==speed_10)
        {
            RESET_BIT(reg,1<<13);
            RESET_BIT(reg,1<<6);
			PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "set phy speed 10M \r\n");
        }
        if (pPhyConfig->speed==speed_100)
        {
            SET_BIT(reg,1<<13);
            RESET_BIT(reg,1<<6);
		    PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "set phy speed 100M \r\n");
        }
        if (pPhyConfig->speed==speed_1000)
        {
            RESET_BIT(reg,1<<13);
            SET_BIT(reg,1<<6);
		    PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "set phy speed 1000M \r\n");
        }
        /* loop back */
		PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "enable PHY loopback \r\n");
        SET_BIT(reg,1<<14);
        PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "Write PHY reg0 = 0x%x \r\n",reg);
        yt8521_reg_write(pGmac,PAGE0,YT8521_CTRL,reg);
    }
    else{
        reg=yt8521_reg_read(pGmac,PAGE0,YT8521_CTRL);
		/* to enable auto-negotiation */
        SET_BIT(reg,1<<12);
        
        yt8521_reg_write(pGmac,PAGE0,YT8521_CTRL,reg);
    }
	
	/* utp=>rgmii */
    reg=ytphy_read_ext(pGmac,PAGE0, 0xa001);    /* NOTE: this function should not be called more than one for each chip. */
    reg &=(~7);;
    ytphy_write_ext(pGmac,PAGE0, 0xa001, reg);
    
    /* set tx delay, rx delay no need to be tuned */
    ytphy_write_ext(pGmac,PAGE0, 0xa003, 0xff);
	
 	/* acess phy register */
    ytphy_write_ext(pGmac,PAGE0, 0xa000, 0);
    
    /* disable auto sleep */
    
    reg=ytphy_read_ext(pGmac,PAGE0, YT8521_EXTREG_SLEEP_CONTROL1);
    reg &=~YT8521_EN_SLEEP_SW_BIT;
    ytphy_write_ext(pGmac,PAGE0, YT8521_EXTREG_SLEEP_CONTROL1, reg);
    
    /* enable RXC clock when no wire plug */
    
    reg=ytphy_read_ext(pGmac,PAGE0, 0xc);
    reg &= ~(1 << 12);
    ytphy_write_ext(pGmac,PAGE0, 0xc, reg);  
   
    
    /* timing ctrl */
    ///mvl88e1111_timing_ctrl(pGmac,1,1);
    /* sw reset */
    /* 参考《YT8521SH应用说明_2.7.pdf》6.4 Loopback（回环）模式 ：
     * 注意：一般的寄存器配置不会被软复位清掉，但 UTP mii register
     * 0x0 里的 internal loopback 和 power down2 个 bit 会被软复位清掉，
     * 因此在使能这两个功能后不要做软复位。
     */
    /* do not reset again*/
    //yt8521_reset(pGmac);
    
    return ETHERNET_PHY_OK;
}










