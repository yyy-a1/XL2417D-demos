/*!
 * \file      xl_drv_fmc_spi_dma.c
 *
 * \brief     Target xc fmc spi dma implementation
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
#include "xl_drv_fmc_spi_dma.h"

#if (FMC_SPI_DMA_ON)
/*------------------------------------------------------------------------------------
                                         Local Variables
 -------------------------------------------------------------------------------------*/

static volatile bool wr_tfr_flag;
static volatile bool rd_tfr_flag;
static volatile bool err_flag;

/*------------------------------------------------------------------------------------
                                         Func Prototype
 -------------------------------------------------------------------------------------*/
__RAM_CODE uint8_t xl_fmc_spi_dma_flash_read_status(void);

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
static __RAM_CODE void *ram_memcpy_byte(void *dst, const void *src, int size)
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
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_status_wait_idle(void)
{
    uint32_t reg = 0;
    do {
        __READ_REG32(BLE_COMN_AGC_REG_OUT0, reg);
    } while (!(reg & FMC_IDLE_STATUS));
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void fmc_dma_write_callback(uint8_t eCode)
{
    wr_tfr_flag = true;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void fmc_dma_read_callback(uint8_t eCode)
{
    rd_tfr_flag = true;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void fmc_dma_write_err(uint8_t eCode)
{
    // -------
    // This function is called by the IRQ handler.
    // We use this function to deal with interrupts that the DMA
    // driver is unable to cater for (these are application
    // specific). All of the interrupts handled by this function
    // are cleared by the DMA driver, so there's no need to clear here.
    // -------

    // Check the source of the interrupt

    if (eCode == DMA_IRQ_ERR) {

        // Just inform the application that this interrupt has occured.
        err_flag = true;
    }
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void fmc_dma_read_err(uint8_t eCode)
{
    // -------
    // This function is called by the IRQ handler.
    // We use this function to deal with interrupts that the DMA
    // driver is unable to cater for (these are application
    // specific). All of the interrupts handled by this function
    // are cleared by the DMA driver, so there's no need to clear here.
    // -------

    // Check the source of the interrupt

    if (eCode == DMA_IRQ_ERR) {

        // Just inform the application that this interrupt has occured.
        err_flag = true;
    }
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_dma_mem2prf_finish(void)
{
    while (wr_tfr_flag == false) {
#if (DMAC_NVIC_ENABLE == 0)
        dma_irq_handler(&DMA_Instance);
#endif
        if (err_flag == true) {
            // Wasn't expecting this !!
            RAM_DEBUG("\nERROR: Recieved an err interrupt\n");
            err_flag = false;
        }
    }
    wr_tfr_flag = false;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_dma_prf2mem_finish(void)
{
    while (rd_tfr_flag == false) {
#if (DMAC_NVIC_ENABLE == 0)
        dma_irq_handler(&DMA_Instance);
#endif
        if (err_flag == true) {
            // Wasn't expecting this !!
            RAM_DEBUG("\nERROR: Recieved an err interrupt\n");
            err_flag = false;
        }
    }
    rd_tfr_flag = false;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE uint8_t xl_fmc_spi_dma_read_config(eDMA_Ch_Num ch_num, uint16_t blockSize, uint8_t *rx_buff)
{
    DMA_Chx_Cfg_t ch_cfg;
    uint8_t errorCode       = DMA_OK;
    uint32_t fmc_prf_addr   = xl_REG_FMC_BASE_ADDR + FMC_DATA_OFFSET;

    ch_cfg.sar              = (uint32_t)fmc_prf_addr;
    ch_cfg.dar              = (uint32_t)rx_buff;

    ch_cfg.ctl_src_msize    = DMA_MSIZE_1;
    ch_cfg.ctl_dst_msize    = DMA_MSIZE_1;

    ch_cfg.ctl_sinc         = DMA_ADDR_NOCHANGE;
    ch_cfg.ctl_dinc         = DMA_ADDR_INCREMENT;

    ch_cfg.ctl_src_tr_width = DMA_TRANS_WIDTH_8;
    ch_cfg.ctl_dst_tr_width = DMA_TRANS_WIDTH_8;

    ch_cfg.ctl_tt_fc        = DMA_PRF2MEM_DMA;

    ch_cfg.ctl_block_ts     = blockSize;

    ch_cfg.cfg_hs_sel_src   = DMA_HS_HARDWARE;
    ch_cfg.cfg_hs_sel_dst   = DMA_HS_HARDWARE;

    ch_cfg.cfg_fifo_mode    = DMA_FIFO_MODE_SINGLE;

    ch_cfg.cfg_src_per      = SSI0_DMA_RX_HS_IF10;

    ch_cfg.cfg_ch_prior     = DMA_PRIORITY_1;
    // Now we can intialise the channel configuration structure for
    // DMA channel 0 by loading the structure members with the
    // contents of the DMAC's channel 0 registers.
    errorCode               = xl_dma_set_channel_config(ch_num, &ch_cfg);
    if (errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed to initialise configuration\n");
    }

    xl_dma_set_listener(ch_num, fmc_dma_read_err);

    return errorCode;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE uint8_t xl_fmc_spi_dma_write_config(eDMA_Ch_Num ch_num, uint16_t blockSize, uint8_t *tx_buff)
{
    DMA_Chx_Cfg_t ch_cfg;
    uint8_t errorCode       = DMA_OK;
    uint32_t fmc_prf_addr   = xl_REG_FMC_BASE_ADDR + FMC_DATA_OFFSET;
    
    ch_cfg.sar              = (uint32_t)tx_buff;
    ch_cfg.dar              = (uint32_t)fmc_prf_addr;

    ch_cfg.ctl_src_msize    = DMA_MSIZE_1;
    ch_cfg.ctl_dst_msize    = DMA_MSIZE_1;

    ch_cfg.ctl_sinc         = DMA_ADDR_INCREMENT;
    ch_cfg.ctl_dinc         = DMA_ADDR_NOCHANGE;

    ch_cfg.ctl_src_tr_width = DMA_TRANS_WIDTH_8;
    ch_cfg.ctl_dst_tr_width = DMA_TRANS_WIDTH_8;

    ch_cfg.ctl_tt_fc        = DMA_MEM2PRF_DMA;

    ch_cfg.ctl_block_ts     = blockSize;

    ch_cfg.cfg_hs_sel_src   = DMA_HS_HARDWARE;
    ch_cfg.cfg_hs_sel_dst   = DMA_HS_HARDWARE;

    ch_cfg.cfg_fifo_mode    = DMA_FIFO_MODE_SINGLE;

    ch_cfg.cfg_dst_per      = SSI0_DMA_TX_HS_IF2;

    ch_cfg.cfg_ch_prior     = DMA_PRIORITY_0;
    // Now we can intialise the channel configuration structure for
    // DMA channel 0 by loading the structure members with the
    // contents of the DMAC's channel 0 registers.
    errorCode               = xl_dma_set_channel_config(ch_num, &ch_cfg);
    if (errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed to initialise configuration\n");
    }

    xl_dma_set_listener(ch_num, fmc_dma_write_err);

    return errorCode;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_write_and_read(eDMA_Ch_Num w_chnum, uint16_t w_size, uint8_t *w_buff,
                                              eDMA_Ch_Num r_chnum, uint16_t r_size, uint8_t *r_buff)
{
    uint8_t errorCode;

    xl_dma_init( );

    errorCode = xl_fmc_spi_dma_read_config(r_chnum, r_size, r_buff);
    if (errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed SPI_DMAC_Recv_Cfg\n");
    }
    errorCode = xl_fmc_spi_dma_write_config(w_chnum, w_size + 1, w_buff); 
    if (errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed SPI_DMAC_Send_Cfg\n");
    }

    xl_dma_enable( );

    errorCode = xl_dma_start_transfer(r_chnum,fmc_dma_read_callback);
    if (errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed DMAC_StartTransfer read\n");
    }

    errorCode = xl_dma_start_transfer(w_chnum, fmc_dma_write_callback);
    if (errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed DMAC_StartTransfer write\n");
    }

    xl_fmc_dma_mem2prf_finish( );
    xl_fmc_dma_prf2mem_finish( );

    xl_dma_disable( );
}

/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_read_and_write(eDMA_Ch_Num w_chnum, uint16_t w_size, uint8_t *w_buff,
                                   eDMA_Ch_Num r_chnum, uint16_t r_size, uint8_t *r_buff)
{
    uint8_t errorCode;
    
    xl_dma_init( );
    
    errorCode = xl_fmc_spi_dma_read_config(r_chnum, r_size, r_buff);
    if(errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed SPI_DMAC_Recv_Cfg\n");
    }
    errorCode = xl_fmc_spi_dma_write_config(w_chnum, w_size+1, w_buff);  
    if(errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed SPI_DMAC_Send_Cfg\n");
    }

    xl_dma_enable( );

    errorCode = xl_dma_start_transfer(r_chnum, fmc_dma_read_callback);
    if(errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed DMAC_StartTransfer read\n");
    }

    errorCode = xl_dma_start_transfer(w_chnum, fmc_dma_write_callback);
    if(errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed DMAC_StartTransfer write\n");
    }

    xl_fmc_dma_prf2mem_finish( );
    xl_fmc_dma_mem2prf_finish( );

    xl_dma_disable( );
}
/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_write(eDMA_Ch_Num w_chnum, uint16_t w_size, uint8_t *w_buff)
{
    uint8_t errorCode;

    xl_dma_init( );

    errorCode = xl_fmc_spi_dma_write_config(w_chnum, w_size, w_buff);
    if (errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed SPI_DMAC_Send_Cfg\n");
    }

    xl_dma_enable( );

    errorCode = xl_dma_start_transfer(w_chnum, fmc_dma_write_callback);
    if (errorCode != 0) {
        RAM_DEBUG("\nERROR: Failed DMAC_StartTransfer write\n");
    }

    xl_fmc_dma_mem2prf_finish( );

    xl_dma_disable( );
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_init(void)
{
    cpr_bt_clk_ctl__bt_clk_en__setf(ENABLE);

    cpr_bt_modem_clk_ctl__bt_modem_clk_en__setf(ENABLE);

    cpr_ctlapbclken_grctl__bt_pclk_en__setf(ENABLE);
    cpr_ssi0_mclk_ctl__ssi_mclk_en__setf(DISABLE);
    cpr_rstctl_subrst_sw__ssi0_rstn__setf(ENABLE);
    cpr_rstctl_subrst_sw__ssi0_rstn__setf(DISABLE);

    xl_fmc_status_wait_idle( );

#if (USE_XIP != 1)
    xl_gpio_mux_ctl(35, GPIO_Mux2); // clk
    xl_gpio_mux_ctl(36, GPIO_Mux2); // cs
    xl_gpio_mux_ctl(37, GPIO_Mux2); // d0
    xl_gpio_mux_ctl(38, GPIO_Mux2); // d1
    xl_gpio_mux_ctl(33, GPIO_Mux1); // d2
    xl_gpio_mux_ctl(34, GPIO_Mux1); // d3
                   
    cpr_fmc_ctl_set(0x0503);
    delay_us(200);
    cpr_fmc_ctl_set(0x3503);
    delay_us(50);
#endif

    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_DISABLE);
    fmc_dmac_pack(FMC_SSI_DMAC_RDMAE_DISABLE, FMC_SSI_DMAC_TDMAE_DISABLE);
    fmc_dmatdl_set(1);
    fmc_dmardl_set(1);
    fmc_ctrl0__dfs__setf(0x1f);

    fmc_ctrl0__sste__setf(DISABLE);

    fmc_se_set(ENABLE);
    fmc_ie_set(DISABLE);
    fmc_baud_set(2);
    fmc_txftl_set(0);
    fmc_rxftl_set(0);

    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_ENABLE);
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_init(uint8_t dfs, uint8_t tdl, uint8_t rdl)
{
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_DISABLE);
    fmc_ctrl0__dfs__setf(dfs);
    fmc_dmatdl_set(tdl);
    fmc_dmardl_set(rdl);
    fmc_dmac_pack(FMC_SSI_DMAC_RDMAE_ENABLE, FMC_SSI_DMAC_TDMAE_ENABLE);
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_ENABLE);
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_deinit(void)
{
    fmc_dmac_pack(FMC_SSI_DMAC_RDMAE_DISABLE, FMC_SSI_DMAC_TDMAE_DISABLE);
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_DISABLE);

    fmc_ctrl0__dfs__setf(0x1f);
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_ENABLE);
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_power_down(void)
{
    xl_fmc_status_wait_idle();

    uint8_t cmd[1];

    cmd[0] = CMD_PWRDWN;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write(DMA_CHANNEL0, sizeof(cmd), cmd);

    xl_fmc_spi_dma_deinit( );
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_wake_up(void)
{
    xl_fmc_status_wait_idle();
    uint8_t cmd[1];

    cmd[0] = CMD_RELEASE_PWRDWN;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write(DMA_CHANNEL0, sizeof(cmd), cmd);

    xl_fmc_spi_dma_deinit();
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_wait_busy(void)
{
    while (xl_fmc_spi_dma_flash_read_status() & 0x01)
        ;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_write_enable(void)
{
    xl_fmc_status_wait_idle();

    uint8_t cmd[1];

    cmd[0] = CMD_WRITE_ENABLE;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write(DMA_CHANNEL0, sizeof(cmd), cmd);

    xl_fmc_spi_dma_deinit();
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_write_disable(void)
{
    xl_fmc_status_wait_idle();

    uint8_t cmd[1];

    cmd[0] = CMD_WRITE_DISABLE;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write(DMA_CHANNEL0, sizeof(cmd), cmd);

    xl_fmc_spi_dma_deinit();
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_erase_sector(uint32_t Dst_Addr)
{
    __disable_irq();
    uint8_t cmd[4] = {0};

    xl_fmc_status_wait_idle();
    xl_fmc_spi_dma_flash_wait_busy();
    xl_fmc_spi_dma_flash_write_enable();
    xl_fmc_spi_dma_flash_wait_busy();

    cmd[0] = CMD_SECTOR_ERASE;
    cmd[1] = Dst_Addr >> 16;
    cmd[2] = Dst_Addr >> 8;
    cmd[3] = Dst_Addr;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write(DMA_CHANNEL0, sizeof(cmd), cmd);

    xl_fmc_spi_dma_deinit();

    xl_fmc_spi_dma_flash_wait_busy();
    __enable_irq();
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_erase_page(uint32_t Dst_Addr)
{
    __disable_irq();
    uint8_t cmd[4] = {0};

    xl_fmc_spi_dma_flash_write_enable();
    xl_fmc_spi_dma_flash_wait_busy();
    xl_fmc_status_wait_idle();

    cmd[0] = CMD_PAGE_ERASE;
    cmd[1] = Dst_Addr >> 16;
    cmd[2] = Dst_Addr >> 8;
    cmd[3] = Dst_Addr;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write(DMA_CHANNEL0, sizeof(cmd), cmd);

    xl_fmc_spi_dma_deinit();

    xl_fmc_spi_dma_flash_wait_busy();
    __enable_irq();
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_write_page(uint32_t WriteAddr, uint8_t *data, uint16_t size)
{
    __disable_irq();
    uint8_t cmd[FLASH_PAGE_SIZE + 4] = {0};

    if (size > FLASH_PAGE_SIZE)
        return;

    xl_fmc_spi_dma_flash_write_enable();

    xl_fmc_spi_dma_flash_wait_busy();

    xl_fmc_status_wait_idle();

    cmd[0] = CMD_PAGE_PROGRAM;
    cmd[1] = WriteAddr >> 16;
    cmd[2] = WriteAddr >> 8;
    cmd[3] = WriteAddr;

    ram_memcpy_byte(&cmd[4], data, FLASH_PAGE_SIZE);

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write(DMA_CHANNEL0, size + 4, cmd);

    xl_fmc_spi_dma_deinit();

    xl_fmc_spi_dma_flash_wait_busy();
    __enable_irq();
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_read_page(uint32_t ReadAddr, uint8_t *data, uint16_t size)
{
    __disable_irq();
    uint8_t cmd[FLASH_PAGE_SIZE + 4] = {0};
    uint8_t mid[FLASH_PAGE_SIZE + 4] = {0};

    if (size > FLASH_PAGE_SIZE)
        return;

    xl_fmc_status_wait_idle();

    cmd[0] = CMD_READ_DATA;
    cmd[1] = ReadAddr >> 16;
    cmd[2] = ReadAddr >> 8;
    cmd[3] = ReadAddr;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write_and_read(DMA_CHANNEL1, (size + 4), cmd,
                                  DMA_CHANNEL0, (size + 4), mid);

    xl_fmc_spi_dma_deinit();

    ram_memcpy_byte(data, mid + 4, FLASH_PAGE_SIZE);
    __enable_irq();

}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE exl_RESULT xl_fmc_spi_dma_flash_read(uint32_t addr, uint8_t *buff, uint16_t size)
{
    exl_RESULT ret       = XR_OK;
    uint32_t cur_addr    = addr;
    uint32_t end_addr    = addr + size;
    uint16_t rd_len      = 0;
    uint16_t cur_page_num  = 0;
    uint32_t cur_start_psr = 0;
    uint8_t temp_buff[FLASH_PAGE_SIZE] = {0};
    uint16_t cur_size;

    while (cur_addr != end_addr) {
        cur_page_num  = CUR_PAGE_NUM(cur_addr);
        cur_start_psr = CUR_START_PSR(cur_addr);
        xl_fmc_spi_dma_flash_read_page(cur_page_num * FLASH_PAGE_SIZE, temp_buff,
                                FLASH_PAGE_SIZE);
        if (cur_start_psr) {
            cur_size = MIN(FLASH_PAGE_SIZE - cur_start_psr, size - rd_len);
        } else {
            cur_size = MIN(FLASH_PAGE_SIZE, size - rd_len);
        }

        ram_memcpy_byte(buff + rd_len, &temp_buff[cur_start_psr], cur_size);
        rd_len   += cur_size;
        cur_addr += cur_size;
    }

    return ret;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE exl_RESULT xl_fmc_spi_dma_flash_write(uint32_t addr, uint8_t *buff, uint16_t size)
{
    exl_RESULT ret       = XR_OK;
    uint32_t cur_addr = addr;
    uint32_t end_addr = addr + size;
    uint16_t wt_len   = 0;
    // The position occupied by this address on the current page
    uint32_t cur_start_psr = 0;
    uint16_t cur_size;
#ifndef GD_FlASH_INTEGRATION
    // The current page number occupied by this data storage
    uint16_t cur_page_num = 0;
    uint8_t temp_buff[FLASH_PAGE_SIZE];
    while (cur_addr != end_addr) {
        /* code */
        cur_page_num  = CUR_PAGE_NUM(cur_addr);
        cur_start_psr = CUR_START_PSR(cur_addr);

        xl_fmc_spi_dma_flash_read_page(cur_page_num * FLASH_PAGE_SIZE, temp_buff,
                            FLASH_PAGE_SIZE);
        xl_fmc_spi_dma_flash_erase_page(cur_page_num * FLASH_PAGE_SIZE);

        if (cur_start_psr) {
            cur_size = MIN(FLASH_PAGE_SIZE - cur_start_psr, size - wt_len);
        } else {
            cur_size = MIN(FLASH_PAGE_SIZE , size - wt_len);
        }

        ram_memcpy_byte(&temp_buff[cur_start_psr], buff + wt_len, cur_size);
        wt_len   += cur_size;
        cur_addr += cur_size;

        xl_fmc_spi_dma_flash_write_page(cur_page_num * FLASH_PAGE_SIZE, temp_buff,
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
            xl_fmc_spi_dma_flash_read_page(CUR_SECTOR_PAGE_ADDR(cur_sector_num, i), temp_buff+i*FLASH_PAGE_SIZE,
                                FLASH_PAGE_SIZE);
        }

        xl_fmc_spi_dma_flash_erase_sector(cur_sector_num * FLASH_SECTOR_SIZE);

        if (cur_start_psr) {
            cur_size = MIN(FLASH_SECTOR_SIZE - cur_start_psr, size - wt_len);
        } else {
            cur_size = MIN(FLASH_SECTOR_SIZE , size - wt_len);
        }

        ram_memcpy_byte(&temp_buff[cur_start_psr], buff + wt_len, cur_size);
        cur_addr += cur_size;
        wt_len   += cur_size;

        for(int i=0;i<FLASH_SECTOR_SIZE/FLASH_PAGE_SIZE;i++){
            xl_fmc_spi_dma_flash_write_page(CUR_SECTOR_PAGE_ADDR(cur_sector_num, i), temp_buff+i*FLASH_PAGE_SIZE,
                                     FLASH_PAGE_SIZE);
        }
    }
#endif
    return ret;
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_rdid(uint8_t *rdid)
{
    __disable_irq();
    uint8_t cmd[4] = {0};
    uint8_t id[4]  = {0};

    xl_fmc_status_wait_idle();

    cmd[0]         = CMD_RDID;
    cmd[1]         = 0xff;
    cmd[2]         = 0xff;
    cmd[3]         = 0xff;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write_and_read(DMA_CHANNEL1, sizeof(cmd), cmd,
                                  DMA_CHANNEL0, sizeof(id), id);

    xl_fmc_spi_dma_deinit();

    ram_memcpy_byte(rdid, &id[1], 3);
    __enable_irq();
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_flash_ruid(uint8_t *ruid)
{
    __disable_irq();
    uint8_t cmd[21] = {0};
    uint8_t id[21]  = {0};

    xl_fmc_status_wait_idle();

    cmd[0]          = CMD_RUID;
    cmd[1]          = 0xff;
    cmd[2]          = 0xff;
    cmd[3]          = 0xff;
    cmd[4]          = 0xff;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write_and_read(DMA_CHANNEL1, sizeof(cmd), cmd,
                                  DMA_CHANNEL0, sizeof(id), id);

    xl_fmc_spi_dma_deinit();

    ram_memcpy_byte(ruid, &id[5], 16);
    __enable_irq();
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
__RAM_CODE uint8_t xl_fmc_spi_dma_flash_read_status(void)
{
    uint8_t cmd[2] = {0};
    uint8_t sta[2] = {0xff, 0xff};

    xl_fmc_status_wait_idle();

    cmd[0]         = CMD_READ_STATUS;
    cmd[1]         = 0xff;

    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write_and_read(DMA_CHANNEL1, sizeof(cmd), cmd,
                                  DMA_CHANNEL0, sizeof(sta), sta);

    xl_fmc_spi_dma_deinit();

    return sta[1];
}

/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_write_and_read_data(
                                    uint8_t *w_data, uint16_t w_size,
                                    uint8_t *r_data, uint16_t r_size)
{
    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_write_and_read(
                              DMA_CHANNEL1, w_size, w_data,
                              DMA_CHANNEL0, r_size, r_data);  

    xl_fmc_spi_dma_deinit();
}

/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE void xl_fmc_spi_dma_read_and_write_data(
                                    uint8_t *w_data, uint16_t w_size,
                                    uint8_t *r_data, uint16_t r_size)
{
    xl_fmc_spi_dma_init(0x07, 1, 1);

    xl_fmc_spi_dma_read_and_write(
                              DMA_CHANNEL1, w_size, w_data,
                              DMA_CHANNEL0, r_size, r_data); 

    xl_fmc_spi_dma_deinit();
}

#endif //(FMC_SPI_DMA_ON)
