/*!
 * \file      XL24xx_fmc_spi.c
 *
 * \brief     Target XL24xx hal fmc spi implementation
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 *
 *
 *
 *
 * \author     深圳市芯岭技术有限公司
 *
 * \author     ( xinlinggo.com )
 */
/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "xl_drv_fmc_spi.h"




#if (FMC_SPI_ON)
/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
/**
 ****************************************************************************************
 * @brief		xl_ram_memcpy_bytes
 * @details     Copy data
 * @param[in]	*src
 * @param[in]	size
 * @param[out]	*dst
 * @retval      void   
 ****************************************************************************************
 */
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
#else
__RAM_CODE static void *ram_memcpy_bytes(void *dst, const void *src, int size)
{
    if (dst == NULL || src == NULL || size <= 0)
        return NULL;

    char *pdst = (char *)dst;
    char *psrc = (char *)src;

    if (pdst > psrc && pdst < psrc + size) {
        pdst = pdst + size - 1;
        psrc = psrc + size - 1;
        while (size--)
            *pdst-- = *psrc--;
    } else {
        while (size--)
            *pdst++ = *psrc++;
    }

    return dst;
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_status_wait_idle
 * @details     Wait until the fmc is idle
 * @param[in]	void
 * @param[in]	void
 * @param[out]	void
 * @retval      void   
 ****************************************************************************************
 */
__RAM_CODE static void xl_fmc_status_wait_idle(void)
{
    uint32_t reg = 0;
    do {
        __READ_REG32(BLE_COMN_AGC_REG_OUT0, reg);
    } while (!(reg & FMC_IDLE_STATUS));
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_write_nbyte
 * @details     The fmc spi writes multiple bytes consecutively to the flash
 * @param[in]	*txdata
 * @param[in]	size
 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
#ifndef FAST_SPI
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
#else
__RAM_CODE static void xl_fmc_spi_write_nbyte(uint8_t *txdata, uint16_t size)
{
    if (size == 0)
        return;

    uint16_t n;
    uint8_t remain            = size % 4;
    uint16_t cnt              = size / 4;
    uint32_t mid_data[64 + 1] ;
    
    for(int i=0;i<65;i++){
        mid_data[i] = 0;
    }

    if (cnt != 0) {
        for (n = 0; n < cnt; n++) {
            mid_data[n] = ((txdata[n * 4] << 24) | (txdata[n * 4 + 1] << 16) |
                           (txdata[n * 4 + 2] << 8) | txdata[n * 4 + 3]);
        }
    }

    if (remain != 0) {
        for (n = 0; n < remain; n++) {
            mid_data[cnt] |= (txdata[cnt * 4 + n] << (24 - 8 * n));
        }
    }

    if (cnt != 0) {
        if (remain != 0)
            cnt = cnt + 1;
        for (n = 0; n < cnt; n++)
            fmc_data__fmc_dr__setf(mid_data[n]);
    } else {
        fmc_data__fmc_dr__setf(mid_data[0]);
    }

    while (!(fmc_sts_get() & FMC_SSI_STS_TFE_SET) ||
           (fmc_sts_get() & FMC_SSI_STS_BUSY_SET))
        ;
}
#endif
#else
__RAM_CODE static void xl_fmc_spi_write_nbyte(uint8_t *txdata, uint16_t size)
{
    uint32_t temp_data=0;
    uint16_t idx_8bit = 0;
    uint16_t idx_32bit = 0;
    uint8_t  remain_size       = size %  4;
    uint16_t allign_32bit_size = size >> 2;
    uint8_t tmp[4];
    if (size == 0)
        return ;

    while(!(fmc_sts_get()&FMC_SSI_STS_TFE_SET));

    while(idx_32bit < allign_32bit_size)
    {
        temp_data =  (txdata[idx_8bit++] << 24);
        temp_data |=  (txdata[idx_8bit++] << 16);
        temp_data |=  (txdata[idx_8bit++] << 8);
        temp_data |=  (txdata[idx_8bit++]);

        while (!(fmc_sts_get() & FMC_SSI_STS_TFNF_SET));
        fmc_data__fmc_dr__setf(temp_data);

        idx_32bit++;
    }

    if (remain_size != 0 ){

        for (uint8_t i = 0; i < remain_size; i++){
            temp_data |= (txdata[idx_8bit + i] << (24 - 8 * i));
        }
        while (!(fmc_sts_get() & FMC_SSI_STS_TFNF_SET));
        fmc_data__fmc_dr__setf(temp_data);
    }

    while (!(fmc_sts_get() & FMC_SSI_STS_TFE_SET) ||
           (fmc_sts_get() & FMC_SSI_STS_BUSY_SET))
        ;
}
#endif
/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_read_nbyte
 * @details     The fmc spi reads multiple bytes of data in the flash continuously
 * @param[in]	void
 * @param[in]	size
 * @param[out]	*rxdata
 * @retval      void 
 ****************************************************************************************
 */
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
#else
__RAM_CODE static void xl_fmc_spi_read_nbyte(uint8_t *rxdata, uint16_t size)
{
    if (size == 0)
        return;

    uint16_t n;
    uint8_t remain    = size % 4;
    uint16_t cnt      = size / 4;
    uint32_t mid_data = 0;

    if (cnt != 0) {
        for (n = 0; n < cnt; n++) {
            mid_data          = fmc_data__fmc_dr__getf();

            rxdata[n * 4]     = mid_data >> 24;
            rxdata[n * 4 + 1] = mid_data >> 16;
            rxdata[n * 4 + 2] = mid_data >> 8;
            rxdata[n * 4 + 3] = mid_data;
        }
    }

    if (remain != 0) {
        mid_data = fmc_data__fmc_dr__getf();

        for (n = 0; n < remain; n++) {
            rxdata[cnt * 4 + n]     = mid_data >> 24;
            rxdata[cnt * 4 + 1 + n] = mid_data >> 16;
            rxdata[cnt * 4 + 2 + n] = mid_data >> 8;
            rxdata[cnt * 4 + 3 + n] = mid_data;
        }
    }

    while (fmc_sts_get() & FMC_SSI_STS_RFNE_SET) {
        mid_data = fmc_data__fmc_dr__getf();
    }
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_enable
 * @details     The fmc spi is enabled
 * @param[in]	dfs
 * @param[in]	void
 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE static void xl_fmc_spi_enable(uint8_t dfs)
{
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_DISABLE);
    if (dfs != FMC_SSI_CTRL0_DFS_LEN_32BIT) {
        fmc_ctrl0__dfs__setf(dfs);
    }

    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_ENABLE);
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_enable
 * @details     Disable the fmc spi
 * @param[in]	void
 * @param[in]	void
 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE static void xl_fmc_spi_disable(void)
{
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_DISABLE);
    fmc_ctrl0__dfs__setf(FMC_SSI_CTRL0_DFS_LEN_32BIT);
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_ENABLE);
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_init_oprt
 * @details     
 * @param[in]	void
 * @param[in]	void
 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_init_oprt(void)
{
    cpr_bt_clk_ctl__bt_clk_en__setf(ENABLE);

    cpr_bt_modem_clk_ctl__bt_modem_clk_en__setf(ENABLE);

    cpr_ctlapbclken_grctl__bt_pclk_en__setf(ENABLE);
    cpr_ssi0_mclk_ctl__ssi_mclk_en__setf(DISABLE);
    cpr_rstctl_subrst_sw__ssi0_rstn__setf(RSTCTL_ENABLE);
    cpr_rstctl_subrst_sw__ssi0_rstn__setf(RSTCTL_DISABLE);

    xl_fmc_status_wait_idle();

    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_DISABLE);

    fmc_ctrl0__sste__setf(FMC_SSI_CTRL0_SSTE_DISABLE);

    fmc_ctrl0__dfs__setf(FMC_SSI_CTRL0_DFS_LEN_32BIT);

    fmc_ctrl0__slv_oe__setf(FMC_SSI_CTRL0_SLV_OE_ENABLE);

    fmc_se__ss0__setf(FMC_SSI_EN_SEN_ENABLE);

    fmc_ie_set(FMC_SSI_IE_TXEIE_DISABLE | FMC_SSI_IE_TXOIE_DISABLE |
               FMC_SSI_IE_RXUIE_DISABLE | FMC_SSI_IE_RXOIE_DISABLE |
               FMC_SSI_IE_RXFIE_DISABLE);

    fmc_baud__sckdv__setf(FMC_SSI_BAUD_DIV_2);
    fmc_txftl__tft__setf(FMC_SSI_TXFTL_FIFO_0);
    fmc_rxftl__rft__setf(FMC_SSI_RXFTL_FIFO_0);
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_ENABLE);
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_power_down
 * @details     Example Close the fmc spi flash,  power down

 * @param[in]	void
 * @param[in]	void

 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_flash_power_down(void)
{
    xl_fmc_status_wait_idle();

    uint8_t cmd[4];

    cmd[0] = 0;
    cmd[1] = 0;
    cmd[2] = 0;
    cmd[3] = CMD_PWRDWN;

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_8BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));
    xl_fmc_spi_disable();
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_power_down
 * @details     Wake up the fmc spi flash

 * @param[in]	void
 * @param[in]	void

 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_flash_wake_up(void)
{
    xl_fmc_status_wait_idle();

    uint8_t cmd[4];

    cmd[0] = 0;
    cmd[1] = 0;
    cmd[2] = 0;
    cmd[3] = CMD_RELEASE_PWRDWN;

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_8BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));

    xl_fmc_spi_disable();
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_status
 * @details     Obtain the fmc flash status

 * @param[in]	void
 * @param[in]	void

 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE static uint8_t xl_fmc_spi_flash_status(void)
{
    xl_fmc_status_wait_idle();

    uint8_t cmd[2] = {0};
    uint8_t sta[4] = {0xff, 0xff, 0xff, 0xff};

    cmd[0]         = CMD_READ_STATUS;
    cmd[1]         = 0xff;

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));
    xl_fmc_spi_read_nbyte(sta, sizeof(sta));
    xl_fmc_spi_disable();

    return sta[1];
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_wait_busy
 * @details     Wait until the fmc flash exits the busy state

 * @param[in]	void
 * @param[in]	void

 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE static void xl_fmc_spi_flash_wait_busy(void)
{
    while ((xl_fmc_spi_flash_status() & PUYA_FLASH_STATUS_WIP_SET))
        ;
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_write_enable
 * @details     The fmc flash write function is enabled

 * @param[in]	void
 * @param[in]	void

 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE static void xl_fmc_spi_flash_write_enable(void)
{
    xl_fmc_status_wait_idle();

    uint8_t cmd[4] = {0};

    cmd[0]         = 0;
    cmd[1]         = 0;
    cmd[2]         = 0;
    cmd[3]         = CMD_WRITE_ENABLE;

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_8BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));
    xl_fmc_spi_disable();
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_erase_sector
 * @details     fmc flash sector erasure

 * @param[in]	addr	: erase address
 * @param[in]	void

 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
__RAM_CODE void xl_fmc_spi_flash_erase_sector(uint32_t addr)
{
    __disable_irq();
    typedef uint32_t (*rom_function)(uint32_t rom_addr);
    rom_function xl_fmc_spi_flash_erase_sector_rom = (rom_function)(0xb45);
    xl_fmc_spi_flash_erase_sector_rom(addr);
    __enable_irq();
}
#else
__RAM_CODE void xl_fmc_spi_flash_erase_sector(uint32_t addr)
{
    __disable_irq();
    xl_fmc_status_wait_idle();

    xl_fmc_spi_flash_wait_busy();
    xl_fmc_spi_flash_write_enable();
    xl_fmc_spi_flash_wait_busy();

    uint8_t cmd[4] = {0};

    cmd[0]         = CMD_SECTOR_ERASE;
    cmd[1]         = addr >> 16;
    cmd[2]         = addr >> 8;
    cmd[3]         = addr;

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));
    xl_fmc_spi_disable();

    xl_fmc_spi_flash_wait_busy();
    __enable_irq();
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_erase_page
 * @details     fmc flash page erase

 * @param[in]	addr	: erase address
 * @param[in]	void

 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
__RAM_CODE void xl_fmc_spi_flash_erase_page(uint32_t addr)
{
    __disable_irq();
    typedef uint32_t (*rom_function)(uint32_t rom_addr);
    rom_function xl_fmc_spi_flash_erase_page_rom = (rom_function)(0xbcb);
    xl_fmc_spi_flash_erase_page_rom(addr);
    __enable_irq();
}
#else
__RAM_CODE void xl_fmc_spi_flash_erase_page(uint32_t addr)
{
    __disable_irq();
    xl_fmc_status_wait_idle();

    xl_fmc_spi_flash_wait_busy();
    xl_fmc_spi_flash_write_enable();
    xl_fmc_spi_flash_wait_busy();

    uint8_t cmd[4] = {0};

    cmd[0]         = CMD_PAGE_ERASE;
    cmd[1]         = addr >> 16;
    cmd[2]         = addr >> 8;
    cmd[3]         = addr;

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));
    xl_fmc_spi_disable();

    xl_fmc_spi_flash_wait_busy();
    __enable_irq();
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_write_page
 * @details     fmc flash write one page

 * @param[in]	addr	: write page address ( flash Indicates the start address of each page )
 * @param[in]	*data
 * @param[in]	size

 * @param[out]	void
 * @retval      void 
 ****************************************************************************************
 */
#ifndef FAST_SPI
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
__RAM_CODE void xl_fmc_spi_flash_write_page(uint32_t addr, uint8_t *data,
                                         uint16_t size)
{
    __disable_irq();
    typedef uint32_t (*rom_function)(uint32_t rom_addr, uint8_t *rom_data, uint16_t rom_size);
    rom_function xl_fmc_spi_flash_write_page_rom = (rom_function)(0xc1b);
    xl_fmc_spi_flash_write_page_rom(addr, data, size);
    __enable_irq();
}
#else
__RAM_CODE void xl_fmc_spi_flash_write_page(uint32_t addr, uint8_t *data,
                                         uint16_t size)
{
    __disable_irq();
    if (size > FLASH_PAGE_SIZE)
        return;

    uint8_t cmd[16 + 4] = {0};

    for (uint8_t i = 0; i < 16; i++) {
        xl_fmc_spi_flash_wait_busy();
        xl_fmc_spi_flash_write_enable();
        xl_fmc_spi_flash_wait_busy();

        cmd[0] = CMD_PAGE_PROGRAM;
        cmd[1] = addr >> 16;
        cmd[2] = addr >> 8;
        cmd[3] = addr;

        ram_memcpy_bytes(&cmd[4], data + i * 16, 16);

        xl_fmc_status_wait_idle();

        xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
        xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));

        addr += 16;
    }

    xl_fmc_spi_flash_wait_busy();
    xl_fmc_spi_disable();
    __enable_irq();
}
#endif
#else
__RAM_CODE void xl_fmc_spi_flash_write_page(uint32_t addr, uint8_t *data,
                                         uint16_t size)
{
    __disable_irq();
    if (size > FLASH_PAGE_SIZE)
        return;
    
    uint8_t cmd[256 + 4];

    xl_fmc_spi_flash_wait_busy();
    xl_fmc_spi_flash_write_enable();
    xl_fmc_spi_flash_wait_busy();

    cmd[0] = CMD_PAGE_PROGRAM;
    cmd[1] = addr >> 16;
    cmd[2] = addr >> 8;
    cmd[3] = addr;

    ram_memcpy_bytes(&cmd[4], data, size);

    xl_fmc_status_wait_idle();

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));

    xl_fmc_spi_flash_wait_busy();
    xl_fmc_spi_disable();
    __enable_irq();
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_read_page
 * @details     Read a page of fmc flash data

 * @param[in]	addr	: read page address ( flash Indicates the start address of each page )
 * @param[in]	size

 * @param[out]	*data
 * @retval      void 
 ****************************************************************************************
 */
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
__RAM_CODE void xl_fmc_spi_otp_read_page(uint32_t addr, uint8_t *data,
                                        uint16_t size)
{
    __disable_irq();
    typedef uint32_t (*rom_function)(uint32_t rom_addr, uint8_t *rom_data, uint16_t rom_size);
    rom_function xl_fmc_spi_otp_read_page_rom = (rom_function)(0xc9d);
    xl_fmc_spi_otp_read_page_rom(addr, data, size);
    __enable_irq();
}
#else
__RAM_CODE void xl_fmc_spi_otp_read_page(uint32_t addr, uint8_t *data,
                                        uint16_t size)
{
    __disable_irq();
    uint8_t temp_buff[FLASH_PAGE_SIZE] = {0};
    if (size > FLASH_PAGE_SIZE)
        return;

    uint8_t cmd[16 + 5] = {0};
    uint8_t mid[16 + 5] = {0};
    uint16_t rx_idx     = 0;
    
    uint8_t address_h = 0;
    uint8_t address_l = 0;
    uint32_t addr_offset=0;

    xl_fmc_status_wait_idle();

    for (uint8_t i = 0; i < 3; i++) {

        address_h = ((addr_offset) & 0x100) >> 8;
        address_l = addr_offset & 0xff;   

        cmd[0] = CMD_READ_SECURITY_REG;
        cmd[1] = 0X00;
        cmd[2] = addr & 0xFE | address_h;
        cmd[3] = address_l;
        cmd[4] = 0xff;

        xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
        xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));
        xl_fmc_spi_read_nbyte(mid, sizeof(cmd));

        ram_memcpy_bytes(&temp_buff[rx_idx], mid + 5, 16);
        addr_offset   += 16;
        rx_idx += 16;
    }
    xl_fmc_spi_disable();
    
    ram_memcpy_bytes(data,temp_buff,size);
    __enable_irq();
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_read_page
 * @details     Read a page of fmc flash data

 * @param[in]	addr	: read page address ( flash Indicates the start address of each page )
 * @param[in]	size

 * @param[out]	*data
 * @retval      void 
 ****************************************************************************************
 */
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
__RAM_CODE void xl_fmc_spi_flash_read_page(uint32_t addr, uint8_t *data,
                                        uint16_t size)
{
    __disable_irq();
    typedef uint32_t (*rom_function)(uint32_t rom_addr, uint8_t *rom_data, uint16_t rom_size);
    rom_function xl_fmc_spi_flash_read_page_rom = (rom_function)(0xd2f);
    xl_fmc_spi_flash_read_page_rom(addr, data, size);
    __enable_irq();
}
#else
__RAM_CODE void xl_fmc_spi_flash_read_page(uint32_t addr, uint8_t *data,
                                        uint16_t size)
{
    __disable_irq();
    if (size > FLASH_PAGE_SIZE)
        return;

    uint8_t cmd[16 + 4] = {0};
    uint8_t mid[16 + 4] = {0};
    uint16_t rx_idx     = 0;

    xl_fmc_status_wait_idle();

    for (uint8_t i = 0; i < 16; i++) {
        cmd[0] = CMD_READ_DATA;
        cmd[1] = addr >> 16;
        cmd[2] = addr >> 8;
        cmd[3] = addr;

        xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
        xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));
        xl_fmc_spi_read_nbyte(mid, sizeof(cmd));

        ram_memcpy_bytes(&data[rx_idx], mid + 4, 16);
        addr   += 16;
        rx_idx += 16;
    }

    xl_fmc_spi_disable();
    __enable_irq();
}
#endif

#if !defined(NO_SUPPORT_ROM_FMC_SPI)
#else
__RAM_CODE uint8_t xl_fmc_spi_flash_write(uint32_t addr, uint8_t *buff,
                                       uint16_t size)
{
    uint32_t cur_addr = addr;
    uint32_t end_addr = addr + size;
    uint16_t wt_len   = 0;
    // The current page number occupied by this data storage
    // The position occupied by this address on the current page
    uint32_t cur_start_psr = 0;
    uint16_t cur_size;

#ifndef GD_FlASH_INTEGRATION
    uint16_t cur_page_num = 0;
    uint8_t temp_buff[FLASH_PAGE_SIZE];
    while (cur_addr != end_addr) {
        /* code */
        cur_page_num  = CUR_PAGE_NUM(cur_addr);
        cur_start_psr = CUR_START_PSR(cur_addr);

        xl_fmc_spi_flash_read_page(cur_page_num * FLASH_PAGE_SIZE, temp_buff,
                            FLASH_PAGE_SIZE);
        xl_fmc_spi_flash_erase_page(cur_page_num * FLASH_PAGE_SIZE);

        if (cur_start_psr) {
            cur_size = MIN(FLASH_PAGE_SIZE - cur_start_psr, size - wt_len);
        } else {
            cur_size = MIN(FLASH_PAGE_SIZE, size - wt_len);
        }
        ram_memcpy_bytes(&temp_buff[cur_start_psr], buff + wt_len, cur_size);
        wt_len   += cur_size;
        cur_addr += cur_size;

        xl_fmc_spi_flash_write_page(cur_page_num * FLASH_PAGE_SIZE, temp_buff,
                                 FLASH_PAGE_SIZE);
    }
#else
    uint16_t cur_sector_num = 0;
    uint8_t temp_buff[FLASH_SECTOR_SIZE] = {0};
    while (cur_addr != end_addr) {
        /* code */
        cur_sector_num  = CUR_SECTOR_NUM(cur_addr);
        cur_start_psr = CUR_START_PSR(cur_addr);
        
        for(int i=0;i<FLASH_SECTOR_SIZE/FLASH_PAGE_SIZE;i++){
            xl_fmc_spi_flash_read_page(CUR_SECTOR_PAGE_ADDR(cur_sector_num, i), temp_buff+i*FLASH_PAGE_SIZE,
                                FLASH_PAGE_SIZE);
        }

        xl_fmc_spi_flash_erase_sector(cur_sector_num * FLASH_SECTOR_SIZE);

        if (cur_start_psr) {
            cur_size = MIN(FLASH_SECTOR_SIZE - cur_start_psr, size - wt_len);
        } else {
            cur_size = MIN(FLASH_SECTOR_SIZE, size - wt_len);
        }

        ram_memcpy_bytes(&temp_buff[cur_start_psr], buff + wt_len, cur_size);
        wt_len   += cur_size;
        cur_addr += cur_size;
        
        for(int i=0;i<FLASH_SECTOR_SIZE/FLASH_PAGE_SIZE;i++){
            xl_fmc_spi_flash_write_page(CUR_SECTOR_PAGE_ADDR(cur_sector_num, i), temp_buff+i*FLASH_PAGE_SIZE,
                                     FLASH_PAGE_SIZE);
        }
    }
#endif

    return 0;
}

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_read
 * @details     fmc flash read operation of any length

 * @param[in]	addr	: read flash  address 
 * @param[in]	size

 * @param[out]	*buff
 * @retval      void 
 ****************************************************************************************
 */
__RAM_CODE uint8_t xl_fmc_spi_flash_read(uint32_t addr, uint8_t *buff,
                                      uint16_t size)
{
    uint32_t cur_addr    = addr;
    uint32_t end_addr    = addr + size;
    uint16_t rd_len      = 0;
    uint16_t cur_page_num = 0;
    uint32_t cur_start_psr = 0;
    uint8_t temp_buff[FLASH_PAGE_SIZE] = {0};
    uint16_t cur_size;

    while (cur_addr != end_addr) {
        cur_page_num  = CUR_PAGE_NUM(cur_addr);
        cur_start_psr = CUR_START_PSR(cur_addr);
        xl_fmc_spi_flash_read_page(cur_page_num * FLASH_PAGE_SIZE, temp_buff,
                                FLASH_PAGE_SIZE);
        if (cur_start_psr) {
            cur_size = MIN(FLASH_PAGE_SIZE - cur_start_psr, size - rd_len);
        } else {
            cur_size = MIN(FLASH_PAGE_SIZE, size - rd_len);
        }
        
        ram_memcpy_bytes(buff + rd_len, &temp_buff[cur_start_psr], cur_size);
        cur_addr += cur_size;
        rd_len   += cur_size;
    }

    return 0;
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_ruid
 * @details     The fmc flash ruid was read

 * @param[in]	void
 * @param[in]	void

 * @param[out]	*ruid
 * @retval      void 
 ****************************************************************************************
 */
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
__RAM_CODE void xl_fmc_spi_flash_ruid(uint8_t *ruid)
{
    __disable_irq();
    typedef uint32_t (*rom_function)(uint8_t *rom_ruid);
    rom_function xl_fmc_spi_flash_ruid_rom = (rom_function)(0xeff);
    xl_fmc_spi_flash_ruid_rom(ruid);
    __enable_irq();
}
#else
__RAM_CODE void xl_fmc_spi_flash_ruid(uint8_t *ruid)
{
    __disable_irq();
    uint8_t cmd[21] = {0};
    uint8_t id[21]  = {0};
    xl_fmc_status_wait_idle();
    xl_fmc_spi_flash_wait_busy();

    cmd[0]          = CMD_RUID;
    cmd[1]          = 0x00;
    cmd[2]          = 0x00;
    cmd[3]          = 0x00;
    cmd[4]          = 0x00;

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));

    xl_fmc_spi_read_nbyte(id, sizeof(id));
    xl_fmc_spi_disable();

    ram_memcpy_bytes(ruid, &id[5], 16);
    __enable_irq();
}
#endif
/**
 ****************************************************************************************
 * @brief		xl_fmc_spi_flash_rdid
 * @details     The fmc flash rdid was read

 * @param[in]	void
 * @param[in]	void

 * @param[out]	*rdid
 * @retval      void 
 ****************************************************************************************
 */
#if !defined(NO_SUPPORT_ROM_FMC_SPI)
__RAM_CODE void xl_fmc_spi_flash_rdid(uint8_t *rdid)
{
    __disable_irq();
    typedef uint32_t (*rom_function)(uint8_t *rom_rdid);
    rom_function xl_fmc_spi_flash_rdid_rom = (rom_function)(0xb85);
    xl_fmc_spi_flash_rdid_rom(rdid);
    __enable_irq();
}
#else
__RAM_CODE void xl_fmc_spi_flash_rdid(uint8_t *rdid)
{
    __disable_irq();

    uint8_t cmd[4] = {0};
    uint8_t id[4]  = {0};

    xl_fmc_status_wait_idle();
    xl_fmc_spi_flash_wait_busy();

    cmd[0]         = CMD_RDID;
    cmd[1]         = 0x0;
    cmd[2]         = 0x0;
    cmd[3]         = 0x0;

    xl_fmc_spi_enable(FMC_SSI_CTRL0_DFS_LEN_32BIT);
    xl_fmc_spi_write_nbyte(cmd, sizeof(cmd));

    xl_fmc_spi_read_nbyte(id, sizeof(id));

    xl_fmc_spi_disable();

    ram_memcpy_bytes(rdid, &id[1], 3);
    __enable_irq();
}
#endif

 /**
 ****************************************************************************************
 * @brief		flash_size_and_type_get
 * @details    get flash size and type 

 * @param[in]	void

 * @param[out]	flash_size flash_type
 * @retval      true or false 
 ****************************************************************************************
 */
bool flash_size_and_type_get(uint32_t *flash_size, uint16_t *flash_type)
{
    uint32_t mid = 0;
    uint8_t flash_flag =0;
    xl_fmc_spi_init_oprt( );
    xl_fmc_spi_flash_wake_up( );
    xl_fmc_spi_flash_rdid((uint8_t*)&mid);
    
    flash_flag  = (mid >> 16) & 0xff;
    *flash_type = (mid & 0xffff);
    switch(flash_flag)
    {
        case FLASH_128K_FLAG:
           *flash_size = FLASH_128K_SIZE;
            break;
        case FLASH_256K_FLAG:
           *flash_size = FLASH_256K_SIZE;
            break;
        case FLASH_512K_FLAG:
           *flash_size = FLASH_512K_SIZE;
            break;
        case FLASH_1M_FLAG:
           *flash_size = FLASH_1M_SIZE;
            break;
        case FLASH_2M_FLAG:
           *flash_size = FLASH_2M_SIZE;
            break;
        default:
            return false ;
    }
    return true;
}

 /**
 ****************************************************************************************
 * @brief		extract32_16
 * @details    extract big-endian 16-bit data 

 * @param[in]	value

 * @param[out]	void
 * @retval      result is dest value 
 ****************************************************************************************
 */
uint16_t extract32_16(uint32_t val) {  
    return  ((val >> 8) & 0x0000FF00) |  
           (val >> 24);   
}

 /**
 ****************************************************************************************
 * @brief		reverse_verif_is_true
 * @details    Data validity judgment 

 * @param[in]	value
 * @param[in]	value_reverse_verif 

 * @param[out]	void
 * @retval      bool (true or false) 
 ****************************************************************************************
 */

bool reverse_verif_is_true(uint32_t value, uint32_t value_reverse_verif)
{  
   if(value == ~value_reverse_verif) 
	 {  
	     return true;
	 }
   else	 
	 {   
	     return false;
	 }
}	
 /**
 ****************************************************************************************
 * @brief		xl_adc_2v4_calibrate_read
 * @details    The adc 2.48v reference for calibration 

 * @param[in]	void

 * @param[out]	*adc_calibrate
 * @retval      bool (true or false) 
 ****************************************************************************************
 */
bool xl_adc_2v4_calibrate_read(uint16_t * adc_calibrate)
{
    uint32_t flash_size;
    uint16_t flash_type;
    board_card_t board_card;
    GLOBAL_INT_DISABLE( );
    xl_fmc_spi_init_oprt( );
    xl_fmc_spi_flash_wake_up( );
    
    if(false == flash_size_and_type_get(&flash_size, &flash_type))
    {
        return false;
    }

    if(flash_type == GD25WD40_512K_FLASH)
    {
        xl_fmc_spi_flash_read(flash_size - FLASH_SECTOR_SIZE, (uint8_t *)&board_card, sizeof(board_card));
    }
    else
    {
        xl_fmc_spi_flash_read(flash_size - FLASH_PAGE_SIZE, (uint8_t *)&board_card, sizeof(board_card));
    }

    GLOBAL_INT_RESTORE( );

    if(reverse_verif_is_true(board_card.adc2v4_cail, board_card.adc2v4_reverse_verif))
    {
        *adc_calibrate = extract32_16(board_card.adc2v4_cail);
        return true ;
    }
    else
    {
        GLOBAL_INT_DISABLE( );
        if(flash_type == GD25WD40_512K_FLASH)
        {
            xl_fmc_spi_otp_read_page(OTP_PROGRAM_PAGE_0,(uint8_t *)&board_card, sizeof(board_card));
        }
        else
        {
            xl_fmc_spi_otp_read_page(OTP_PROGRAM_PAGE_1,(uint8_t *)&board_card, sizeof(board_card));
        }
        GLOBAL_INT_RESTORE( );

        if(reverse_verif_is_true(board_card.adc2v4_cail, board_card.adc2v4_reverse_verif))
        {
            *adc_calibrate = extract32_16(board_card.adc2v4_cail)  ;
            return true ;
        }
    }
    return false;
}


 /**
 ****************************************************************************************
 * @brief		xl_unique_identification_read
 * @details    Get The 48bit Unique Identification ID

 * @param[in]	void

 * @param[out]	*unique_id
 * @retval      bool (true or false) 
 ****************************************************************************************
 */
bool xl_unique_identification_read(uint8_t *unique_id)
{
    uint32_t flash_size;
    uint16_t flash_type;
    board_card_t board_card;
    GLOBAL_INT_DISABLE( );
    xl_fmc_spi_init_oprt( );
    xl_fmc_spi_flash_wake_up( );
    
    if(false == flash_size_and_type_get(&flash_size, &flash_type))
    {
        return false;
    }
    
    if(flash_type == GD25WD40_512K_FLASH)
    {
        xl_fmc_spi_flash_read(flash_size - FLASH_SECTOR_SIZE, (uint8_t *)&board_card, sizeof(board_card));
    }
    else
    {
        xl_fmc_spi_flash_read(flash_size - FLASH_PAGE_SIZE, (uint8_t *)&board_card, sizeof(board_card));
    }
    GLOBAL_INT_RESTORE( );

    if((reverse_verif_is_true(board_card.flash_id, board_card.flash_id_reverse_verif))\
        &&(reverse_verif_is_true(board_card.ft_rest, board_card.ft_rest_reverse_verif))\
        &&(reverse_verif_is_true(board_card.chip_cnt, board_card.chip_cnt_reverse_verif)))
    {
        *(uint16_t *)&unique_id[0] = extract32_16(board_card.flash_id);
            *(uint16_t *)&unique_id[2] = extract32_16(board_card.ft_rest);
            *(uint16_t *)&unique_id[4] = extract32_16(board_card.chip_cnt);
            
        return true ;
    }
    else
    {
        GLOBAL_INT_DISABLE( );
        if(flash_type == GD25WD40_512K_FLASH)
        {
            xl_fmc_spi_otp_read_page(OTP_PROGRAM_PAGE_0,(uint8_t *)&board_card, sizeof(board_card));
        }
        else
        {
            xl_fmc_spi_otp_read_page(OTP_PROGRAM_PAGE_1,(uint8_t *)&board_card, sizeof(board_card));
        }
        GLOBAL_INT_RESTORE( );
            
        if((reverse_verif_is_true(board_card.flash_id, board_card.flash_id_reverse_verif))\
            &&(reverse_verif_is_true(board_card.ft_rest, board_card.ft_rest_reverse_verif))\
            &&(reverse_verif_is_true(board_card.chip_cnt, board_card.chip_cnt_reverse_verif)))
        {
                    *(uint16_t *)&unique_id[0] = extract32_16(board_card.flash_id);
                    *(uint16_t *)&unique_id[2] = extract32_16(board_card.ft_rest);
                    *(uint16_t *)&unique_id[4] = extract32_16(board_card.chip_cnt);
                
            return true ;
        }
    }
    return false;
}
#endif //(FMC_SPI_ON)
