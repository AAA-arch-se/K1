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

#include "realtek8211.h"

#define MII_BMCR	    0x00	/* Basic mode control register */

#define BMCR_RESET		0x8000	/* Reset the DP83840	       */
#define BMCR_RESV		0x003f	/* Unused...		       */
#define BMCR_SPEED1000		0x0040	/* MSB of Speed (1000)	       */
#define BMCR_ANRESTART		0x0200	/* Auto negotiation restart    */

#define BMCR_FULLDPLX		0x0100	/* Full duplex		       */


u32 rtl8211_reg_write(FGmacPs_Instance_T * pGmac, u8 page,u8 regAddr,u32 regdata)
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

u32 rtl8211_reg_read(FGmacPs_Instance_T * pGmac,u8 page,u8 regAddr)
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

u8 rtl8211_init(FGmacPs_Instance_T * pGmac)
{
    fmsh_mdio_init(pGmac);
    return ETHERNET_PHY_OK;
}

u8 rtl8211_cfg(FGmacPs_Instance_T * pGmac)
{
	u16 reg;

	//phy_write(phydev, MDIO_DEVAD_NONE, MII_BMCR, BMCR_RESET);
        rtl8211_reg_write(pGmac, 0, MII_BMCR, BMCR_RESET);

	//phy_write(phydev, MDIO_DEVAD_NONE, MIIM_RTL8211F_PAGE_SELECT, 0xd08);
        rtl8211_reg_write(pGmac, 0, MIIM_RTL8211F_PAGE_SELECT, 0xd08);
        
	//reg = phy_read(phydev, MDIO_DEVAD_NONE, 0x11);
        reg = rtl8211_reg_read(pGmac, 0, 0x11);

	/* enable TX-delay for rgmii-id and rgmii-txid, otherwise disable it */
        /*
	if (phydev->interface == PHY_INTERFACE_MODE_RGMII_ID ||
	    phydev->interface == PHY_INTERFACE_MODE_RGMII_TXID)
		reg |= MIIM_RTL8211F_TX_DELAY;
	else
		reg &= ~MIIM_RTL8211F_TX_DELAY;
        */
        reg |= MIIM_RTL8211F_TX_DELAY;

	//phy_write(phydev, MDIO_DEVAD_NONE, 0x11, reg);
        rtl8211_reg_write(pGmac, 0, 0x11, reg);
	/* restore to default page 0 */
	//phy_write(phydev, MDIO_DEVAD_NONE, MIIM_RTL8211F_PAGE_SELECT, 0x0);
        rtl8211_reg_write(pGmac, 0, MIIM_RTL8211F_PAGE_SELECT, 0x0);

	/* Set green LED for Link, yellow LED for Active */
	//phy_write(phydev, MDIO_DEVAD_NONE, MIIM_RTL8211F_PAGE_SELECT, 0xd04);
        rtl8211_reg_write(pGmac, 0, MIIM_RTL8211F_PAGE_SELECT, 0xd04);
	//phy_write(phydev, MDIO_DEVAD_NONE, 0x10, 0x617f);
        rtl8211_reg_write(pGmac, 0, 0x10, 0x617f);
	//phy_write(phydev, MDIO_DEVAD_NONE, MIIM_RTL8211F_PAGE_SELECT, 0x0);
        rtl8211_reg_write(pGmac, 0, MIIM_RTL8211F_PAGE_SELECT, 0x0);

	//genphy_config_aneg(phydev);
        int ctl = BMCR_ANRESTART;
	ctl |= BMCR_SPEED1000;
	ctl |= BMCR_FULLDPLX;

	rtl8211_reg_write(pGmac, 0, MII_BMCR, ctl);


    /* wait link up */
    u32 phy_timeout=0;
    do{
		reg = fmsh_mdio_read(pGmac,ENET_PHY_STS);
		phy_timeout++;
		if(phy_timeout>FMSH_ENET_PHY_LINK_TIMEOUT){
            PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "PHY link timeout \r\n");
			return ETHERNET_PHY_TIMEOUT;
		}
        delay_ms(1);
	}while((reg&ENET_PHY_STS_LNK_STAT) == 0);
    PHY_TRACE_OUT(FMSH_ENET_PHY_DEBUG, "PHY link up \r\n");

    return ETHERNET_PHY_OK;
}

u8 rtl8211_reset(FGmacPs_Instance_T * pGmac)
{
    return fmsh_mdio_reset(pGmac);
    //return ETHERNET_PHY_OK;
}

u8 rtl8211_reg_dump(FGmacPs_Instance_T * pGmac)
{
    fmsh_mdio_reg_dump(pGmac);
    return ETHERNET_PHY_OK;
}










