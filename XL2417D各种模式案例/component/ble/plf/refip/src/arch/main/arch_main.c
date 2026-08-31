/**
 ****************************************************************************************
 *
 * @file arch_main.c
 *
 * @brief Main loop of the application.
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */


/*
 * INCLUDES
 ****************************************************************************************
 */
 
#include "rwip_config.h" // RW SW configuration

#include "arch.h"      // architectural platform definitions
#include <stdlib.h>    // standard lib functions
#include <stddef.h>    // standard definitions
#include <stdint.h>    // standard integer definition
#include <stdbool.h>   // boolean definition
#include "boot.h"      // boot definition
#include "rwip.h"      // RW SW initialization
#include "xc6xxx_hal_pwr.h"

#if (BLE_TEST_MODE_SUPPORT)
#include "uart.h"      // UART initialization
#endif // (BLE_TEST_MODE_SUPPORT)

#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
#include "rf.h"        // RF initialization
#endif // BLE_EMB_PRESENT || BT_EMB_PRESENT

#if (BLE_APP_PRESENT)
//#include "app.h"       // application functions
#endif // BLE_APP_PRESENT

#if PLF_DMA
#include "dma.h" // DMA initialization
#endif // PLF_DMA

#if (PLF_NVDS)
#include "nvds.h"         // NVDS definitions
#endif // PLF_NVDS

#include "reg_assert_mgr.h"
#if (PLF_PROFILING || PLF_MEM_PROTECTION)
#include "reg_sw_profiling.h"
#endif // (PLF_PROFILING || PLF_MEM_PROTECTION)
#include    "platform.h"

#include "xc6xxx.h"

/**
 ****************************************************************************************
 * @addtogroup DRIVERS
 * @{
 *
 *
 * ****************************************************************************************
 */

/*
 * DEFINES
 ****************************************************************************************
 */
/// NVDS location in FLASH : 0x000E0000 (896KB (1Mo - 128KB))
#define NVDS_FLASH_ADDRESS          (252*1024)

/// NVDS size in RAM : 0x00010000 (128KB)
#define NVDS_FLASH_SIZE             (4*1024)

//CPU early wake-up time (unit:us)
#define SLEEP_TIME_EARLY             (2100)

#define HS_TO_US(frame)      (((frame) * SLOT_SIZE) >> 1)


/*
 * STRUCTURE DEFINITIONS
 ****************************************************************************************
 */

/// Description of unloaded RAM area content
struct unloaded_area_tag
{
    // status error
    uint32_t error;
};


/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */
#if (BLE_TEST_MODE_SUPPORT)
// Creation of uart external interface api
const struct rwip_eif_api uart_api =
{
    uart_read,
    uart_write,
    uart_flow_on,
    uart_flow_off,
};
#endif // (BLE_TEST_MODE_SUPPORT)

#if (PLF_DEBUG)
/// Variable to enable infinite loop on assert
volatile int dbg_assert_block = 1;
#endif //PLF_DEBUG

/// Pointer to access unloaded RAM area
struct unloaded_area_tag* unloaded_area;

/// Variable storing the reason of platform reset
uint32_t error = RESET_NO_ERROR;

uint32_t critical_sec_cnt = 0;
/*
 * LOCAL FUNCTION DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Initialize unloaded RAM area
 *
 * The unloaded RAM area is a part of RAM data memory that is not loaded at platform boot.
 * Information written in this area is maintained until device power-off.
 ****************************************************************************************
 */
static void unloaded_area_init(void);


/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

static void unloaded_area_init(void)
{
    // Map unloaded RAM area pointer onto RAM memory
    
    // Clear value in unloaded area
    unloaded_area->error = RESET_NO_ERROR;
}


/*
 * EXPORTED FUNCTION DEFINITIONS
 ****************************************************************************************
 */

#if (PLF_DEBUG)
void assert_err(const char *condition, const char * file, int line)
{
    TRC_REQ_SW_ASS_ERR(file, line, 0, 0);

    // Trigger assert message
    rwip_assert(file, line, 0, 0, ASSERT_TYPE_ERROR);

    // Let time for the message transfer
    for(int i = 0; i<2000;i++){dbg_assert_block = 1;};

    asrt_line_set(line);
    asrt_addr_setf((uint32_t)file);
    asrt_trigg_setf(1);

    GLOBAL_INT_STOP();

    while(dbg_assert_block);
}

void assert_param(int param0, int param1, const char * file, int line)
{
    TRC_REQ_SW_ASS_ERR(file, line, param0, param1);

    // Trigger assert message
    rwip_assert(file, line, param0, param1, ASSERT_TYPE_ERROR);
    // Let time for the message transfer
    for(int i = 0; i<2000;i++){dbg_assert_block = 1;};

    asrt_line_set(line);
    asrt_addr_setf((uint32_t)file);
    asrt_params_setf(1);
    asrt_param_1_setf(param0);
    asrt_param_2_setf(param1);
    asrt_params_setf(1);
    asrt_trigg_setf(1);

    GLOBAL_INT_STOP();
    while(dbg_assert_block);
}

void assert_warn(int param0, int param1, const char * file, int line)
{
    TRC_REQ_SW_ASS_WARN(file, line, param0, param1);

    // Trigger assert message
    rwip_assert(file, line, param0, param1, ASSERT_TYPE_WARNING);

    asrt_line_set(line);
    asrt_addr_setf((uint32_t)file);
    asrt_params_setf(0);
    asrt_warn_setf(1);

    DUMP_DATA(&param0, sizeof(int));
    DUMP_DATA(&param1, sizeof(int));
}

void dump_data(uint8_t* data, uint16_t length)
{
    asrt_param_1_setf(length);
    asrt_params_setf(1);
    asrt_addr_setf((uint32_t)data);
    asrt_warn_setf(1);
}
#endif //PLF_DEBUG

#if (PLF_PROFILING)
void func_enter(const void* p_func_ptr, const void* p_func_name_ptr)
{
    sw_prof_func_name_ptr_set((uint32_t) p_func_name_ptr);
    sw_prof_func_in_ptr_set((uint32_t) p_func_ptr);
}

void func_exit(const void* p_func_ptr, const void* p_func_name_ptr)
{
    // sw_prof_func_ptr_name_set((uint32_t) p_func_name_ptr); should not be needed
    sw_prof_func_out_ptr_set((uint32_t) p_func_ptr);
}

void data_trace_alloc(const void* p_ptr)
{
    sw_prof_data_ptr_in_set((uint32_t) p_ptr);
}

void data_trace_free(const void* p_ptr)
{
    sw_prof_data_ptr_out_set((uint32_t) p_ptr);
}

void data_trace(const void* p_ptr, const void* p_name_ptr, uint8_t data_size)
{
    ASSERT_ERR((data_size == 8) || (data_size == 16) || (data_size == 32));
    sw_prof_data_size_setf((data_size == 8) ? 0 : ((data_size == 16) ? 1 : 2));
    sw_prof_data_ptr_name_set((uint32_t) p_name_ptr);
    sw_prof_data_ptr_trace_set((uint32_t) p_ptr);
}
#endif // (PLF_PROFILING)


#if (PLF_MEM_PROTECTION)
void mem_grant_access_ctrl(const void* p_mem_ptr, bool enable)
{
    GLOBAL_INT_DISABLE();
    sw_prof_mem_protect_addr_set((uint32_t) p_mem_ptr);
    sw_prof_mem_protect_ctrl_pack(/*memprotectsize*/    0,
                                  /*meminitclraccess*/  0,
                                  /*memreadaccess*/     0,
                                  /*memwriteaccess*/    0,
                                  /*memgrantaccess*/    (enable ? 1 : 0),
                                  /*meminitclrset*/     0,
                                  /*memreadset*/        0,
                                  /*memwriteset*/       0,
                                  /*memgrantset*/       1);
    GLOBAL_INT_RESTORE();
}

void mem_perm_set(const void* p_mem_ptr, uint16_t size, bool write_en, bool read_en, bool init_clr)
{
    GLOBAL_INT_DISABLE();
    sw_prof_mem_protect_addr_set((uint32_t) p_mem_ptr);

    sw_prof_mem_protect_ctrl_pack(/*memprotectsize*/    size,
                                  /*meminitclraccess*/  (init_clr ? 1 : 0),
                                  /*memreadaccess*/     (read_en ? 1 : 0),
                                  /*memwriteaccess*/    (write_en ? 1 : 0),
                                  /*memgrantaccess*/    0,
                                  /*meminitclrset*/     (init_clr ? 1 : 0),
                                  /*memreadset*/        1,
                                  /*memwriteset*/       1,
                                  /*memgrantset*/       0);
    GLOBAL_INT_RESTORE();
}

void mem_init(const void* p_mem_ptr, uint16_t size)
{
    GLOBAL_INT_DISABLE();
    sw_prof_mem_protect_addr_set((uint32_t) p_mem_ptr);

    sw_prof_mem_protect_ctrl_pack(/*memprotectsize*/    size,
                                  /*meminitclraccess*/  0,   // considere memory initialized
                                  /*memreadaccess*/     0,
                                  /*memwriteaccess*/    0,
                                  /*memgrantaccess*/    0,
                                  /*meminitclrset*/     1,
                                  /*memreadset*/        0,
                                  /*memwriteset*/       0,
                                  /*memgrantset*/       0);
    GLOBAL_INT_RESTORE();
}
#endif // (PLF_MEM_PROTECTION)

#if (RW_DEBUG_STACK_PROF)
void stack_init(void)
{
   uint8_t* ptr = (uint8_t*)&ptr;
   while ((uint32_t)ptr > (uint32_t)STACK_BASE_SVC)
       *--ptr = BOOT_PATTERN_SVC;
}

uint16_t get_stack_usage(void)
{
    uint8_t *ptr = (uint8_t*)(STACK_BASE_SVC);

    while(*ptr++ == BOOT_PATTERN_SVC);

    return (uint16_t)((uint32_t)STACK_BASE_SVC + (uint32_t)STACK_LEN_SVC - (uint32_t)ptr);
}
#endif //(RW_DEBUG_STACK_PROF)

void platform_reset(uint32_t error)
{
    void (*pReset)(void);

    // Disable interrupts
    GLOBAL_INT_STOP();

    #if PLF_UART
    // Wait UART transfer finished
    uart_finish_transfers();
    #if !(BLE_EMB_PRESENT) && !(BT_EMB_PRESENT)
    uart2_finish_transfers();
    #endif // !BLE_EMB_PRESENT && !(BT_EMB_PRESENT)
    #endif //PLF_UART

    // Store information in unloaded area
    unloaded_area->error = error;

    if(error == RESET_AND_LOAD_FW || error == RESET_TO_ROM)
    {
        // Not yet supported
    }
    else
    {
        // Restart FW
        pReset = (void * )(0x0);
        pReset();
    }
}

#if (BLE_TEST_MODE_SUPPORT)
// static bool test_mode = false;
static bool test_mode = true;

bool get_test_mode(void)
{
	return test_mode;
}

void enter_test_mode(void)
{
    DEBUG("enter_test_mode \n");
	while(1)
	{
		// schedule all pending events
		rwip_schedule();
        #if (VIRTUAL_UART_H4TL == 1)
		uart_h4tl_data_switch();
	    #endif
	}
}
#endif // (BLE_TEST_MODE_SUPPORT)

/*
 * MAIN FUNCTION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief RW main function.
 *
 * This function is called right after the booting process has completed.
 *
 * @return status   exit status
 ****************************************************************************************
 */
#define setbit(x,y) ((x) |= (1<<(y)))
#define clrbit(x,y) ((x) &= ~(1<<(y)))

#define SPI_CTL setbit(*(uint32_t volatile*)(0x40000000+0x130),0)
#define AHB_CTL clrbit(*(uint32_t volatile*)(0x40000000+0x130),0)

  
/**
 * @brief       clock_init
 * @details     
 * @param       void
 * @retval      void	
 */
void clock_init(void)
{
    CLOCK_CtrlBlock_Typedef clock_cb;
    
    clock_cb.hfclk_src = CLOCK_HFCLK_SRC_XTAL;
    clock_cb.hfclk_in  = CLOCK_HFCLK_IN_16M;
 
    #if (RC_32K )
    clock_cb.lfclk_src = CLOCK_LFCLK_SRC_RC;
    #endif //(RC_32K)

    #if (XTAL_32K)
    clock_cb.lfclk_src = CLOCK_LFCLK_SRC_XTAL;
    #endif // (XTAL_32K)

    #if (XTAL_32768K)
    clock_cb.lfclk_src = CLOCK_LFCLK_SRC_XTAL;
    #endif // (XTAL_32768K)
    
    if(clock_cb.lfclk_src == CLOCK_LFCLK_SRC_XTAL)
    {
        clock_cb.lfclk_in  = CLOCK_XTAL_LFCLK_IN_32K;
    }
    else if(clock_cb.lfclk_src == CLOCK_LFCLK_SRC_RC)
    {
        clock_cb.lfclk_in  = CLOCK_RC_LFCLK_IN_32K;
    }
    // Clock Initialization
    CLOCK_Init(clock_cb);
    // Systick Configuration
    SysTick_Config(CLOCK_HighFreq_Get() / 100);
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
}

void wakeup_timer_init(void)
{
    TIMER_BaseInitTypeDef Timer_Init;
    Timer_Init.src_clk = TIMER_CLK_SRC_32K;
    Timer_Init.mode    = TIMER_MODE_SINGLE_COUNT;
    Timer_Init.div_clk = TIMER_DIV_CLK_32000Hz;
    // Timer0 Config & Start
    TIMER_Base_Init(XC_TIMER0, &Timer_Init);
}

void sleep_wkup()
{

    PWR_InitTypeDef PWR_InitStruct = {0};

    #if (USE_XIP!=1)
    SPI_InitCfg_t spi_cfg = {0};   
    spi_cfg.Mode                 = SPI_MODE_MASTER;
    spi_cfg.DataSize             = SSI_CTRL0_DFS_LEN_8BIT;
    spi_cfg.Direction            = SSI_CTRL0_TMOD_WR;    
    spi_cfg.BaudRatePrescaler    = SPI_BAUDRATEPRESCALER_2;
    spi_cfg.CLKPolarity          = SSI_CTRL0_SCPOL_LOW;
    spi_cfg.CLKPhase             = SPI_CPHA_LEAD;
    spi_cfg.FirstBit             = SPI_FirstBit_MSB;

    xc_spi_init(XC_SPI0, &spi_cfg);  
    SPI_Flash_PowerDown(XC_SPI0);
    #endif  //(USE_XIP!=1)

    PWR_InitStruct.PWR_WakeITSrc = GPIO_IRQn_WAKE | TIMER0_IRQn_WAKE ;
    PWR_InitStruct.PWR_SleepMode = LIGHT_SLEEP_MODE;
    PWR_SleepInit(&PWR_InitStruct);
    PWR_GPIO_SleepConfig(PWR_InitStruct.PWR_SleepMode);
    PWR_BLE_SleepEnter();
}

void Turn_Off_PeripheralClk()
{
    XC_CPR->SSI0_MCLK_CTL = (((0UL << CPR_SSI_MCLK_CTL_SSI_MCLK_DIV_Pos) | CPR_SSI_MCLK_CTL_SSI_MCLK_DIV_WE) |
                            ((CPR_SSI_MCLK_CTL_SSI_MCLK_EN_DISABLE) | CPR_SSI_MCLK_CTL_SSI_MCLK_EN_WE));

    XC_CPR->CTLAPBCLKEN_GRCTL = ((CPR_CTLAPBCLKEN_GRCTL_SSI0_PCLK_EN_DISABLE)| (CPR_CTLAPBCLKEN_GRCTL_SSI0_PCLK_EN_Msk  << CPR_CTLAPBCLKEN_GRCTL_MASK_OFFSET)) << 0;
              
    XC_CPR->CTLAPBCLKEN_GRCTL = ((CPR_CTLAPBCLKEN_GRCTL_UART0_PCLK_EN_DISABLE) |
                                (CPR_CTLAPBCLKEN_GRCTL_UART0_PCLK_EN_Msk << CPR_CTLAPBCLKEN_GRCTL_MASK_OFFSET));
        
    XC_CPR->UART0_CLK_GRCTL = (((8UL << CPR_UART_CLK_GRCTL_UART0_CLK_GR_Pos) | CPR_UART_CLK_GRCTL_UART0_CLK_GR_WE) |
                              ((CPR_UART_CLK_GRCTL_UART0_CLK_GR_UPD_DISABLE) |
                              (CPR_UART_CLK_GRCTL_UART1_CLK_GR_UPD_WE)));  
}

#define _TOSTRING(s) #s
#define TOSTRING(s)  _TOSTRING(s)

//static void rom_env_init(struct rom_env_tag *api)
//{
//    memset(&rom_env,0,sizeof(struct rom_env_tag));
//    rom_env.platform_reset = platform_reset;

//}

int main(void)
{
	DEBUG("jump to main\n");

	
    clock_init();
    wakeup_timer_init(); 

    AHB_CTL;
    /*
     ************************************************************************************
     * Platform initialization
     ************************************************************************************
     */
#if 1
    DEBUG("EM_BASE_ADDR:%#x \r\n",EM_BASE_ADDR);
    DEBUG("EM_ET_OFFSET:%#x EM_ET_END:%#x\r\n",EM_ET_OFFSET, EM_ET_END);
    /// Frequency table area definition
    DEBUG("EM_FT_OFFSET:%#x EM_FT_END:%#x\r\n",EM_FT_OFFSET, EM_FT_END);
    DEBUG("EM_BLE_CS_OFFSET:%#x EM_BLE_CS_END:%#x\r\n",EM_BLE_CS_OFFSET, EM_BLE_CS_END);
    /// White list area definition
    DEBUG("EM_BLE_WPAL_OFFSET:%#x EM_BLE_WPAL_END:%#x\r\n",EM_BLE_WPAL_OFFSET, EM_BLE_WPAL_END);
    /// Resolving list area definition
    DEBUG("EM_BLE_RAL_OFFSET:%#x EM_BLE_RAL_END:%#x\r\n",EM_BLE_RAL_OFFSET, EM_BLE_RAL_END);
    /// RX Descriptors area definition
    DEBUG("EM_BLE_RX_DESC_OFFSET:%#x EM_BLE_RX_DESC_END:%#x\r\n",EM_BLE_RX_DESC_OFFSET, EM_BLE_RX_DESC_END);
    // TX Descriptors area definition
    DEBUG("EM_BLE_TX_DESC_OFFSET:%#x EM_BLE_TX_DESC_END:%#x\r\n",EM_BLE_TX_DESC_OFFSET, EM_BLE_TX_DESC_END);
    // LLCP TX BUFFERS
    DEBUG("EM_BLE_LLCPTXBUF_OFFSET:%#x EM_BLE_LLCPTXBUF_END:%#x\r\n",EM_BLE_LLCPTXBUF_OFFSET, EM_BLE_LLCPTXBUF_END);
    //ADV EXTENDED HEADERS TX BUFFER
    DEBUG("EM_BLE_ADVEXTHDRTXBUF_OFFSET:%#x EM_BLE_ADVEXTHDRTXBUF_END:%#x\r\n",EM_BLE_ADVEXTHDRTXBUF_OFFSET, EM_BLE_ADVEXTHDRTXBUF_END);
    //ADVERTISING DATA TX BUFFERS
    DEBUG("EM_BLE_ADVDATATXBUF_OFFSET:%#x EM_BLE_ADVDATATXBUF_END:%#x\r\n",EM_BLE_ADVDATATXBUF_OFFSET, EM_BLE_ADVDATATXBUF_END);
    // Aux Connect Req TX buffer area definition
    DEBUG("EM_BLE_AUXCONNECTREQTXBUF_OFFSET:%#x EM_BLE_AUXCONNECTREQTXBUF_END:%#x\r\n",EM_BLE_AUXCONNECTREQTXBUF_OFFSET, EM_BLE_AUXCONNECTREQTXBUF_END);
    // ACL RX BUFFERS
    DEBUG("EM_BLE_DATARXBUF_OFFSET:%#x EM_BLE_DATARXBUF_END:%#x\r\n",EM_BLE_DATARXBUF_OFFSET, EM_BLE_DATARXBUF_END);
    /// ACL TX buffers area definition
    DEBUG("EM_BLE_ACLTXBUF_OFFSET:%#x EM_BLE_ACLTXBUF_END:%#x\r\n",EM_BLE_ACLTXBUF_OFFSET, EM_BLE_ACLTXBUF_END);
#if (BLE_CIS | BLE_BIS)
    /// Hop Sequence Exchange memory area
    DEBUG("EM_BLE_ISO_HOP_SEQ_OFFSET:%#x EM_BLE_ISO_HOP_SEQ_END:%#x\r\n",EM_BLE_ISO_HOP_SEQ_OFFSET, EM_BLE_ISO_HOP_SEQ_END);
    /// ISO TX/RX Descriptors
    DEBUG("EM_BLE_ISO_DESC_OFFSET:%#x EM_BLE_ISO_DESC_END:%#x\r\n",EM_BLE_ISO_DESC_OFFSET, EM_BLE_ISO_DESC_END);
    /// ISO TX/RX DATA BUFFERS
    DEBUG("EM_BLE_ISO_BUF_OFFSET:%#x EM_BLE_ISO_BUF_END:%#x\r\n",EM_BLE_ISO_BUF_OFFSET, EM_BLE_ISO_BUF_END);
    /// RX DESCRIPTORS FOR DIRECTION FINDING
#endif
    DEBUG("EM_BLE_RX_CTE_DESC_OFFSET:%#x EM_BLE_RX_CTE_DESC_END:%#x\r\n",EM_BLE_RX_CTE_DESC_OFFSET, EM_BLE_RX_CTE_DESC_END);
    /// Area definition for Tx antenna IDs
    DEBUG("EM_BLE_TX_ANTENNA_ID_OFFSET:%#x EM_BLE_TX_ANTENNA_ID_END:%#x\r\n",EM_BLE_TX_ANTENNA_ID_OFFSET, EM_BLE_TX_ANTENNA_ID_END);
    /// Area definition for Rx antenna IDs
    DEBUG("EM_BLE_RX_ANTENNA_ID_OFFSET:%#x EM_BLE_RX_ANTENNA_ID_END:%#x\r\n",EM_BLE_RX_ANTENNA_ID_OFFSET, EM_BLE_RX_ANTENNA_ID_END);
    DEBUG("EM_BLE_END:%#x \r\n",EM_BLE_END);
#endif
    #if (RW_DEBUG_STACK_PROF)
    // Initialise stack memory area
    stack_init();
    #endif //(RW_DEBUG_STACK_PROF)
    
    // Initialize random process
    srand(1);

    #if (PLF_NVDS)
    // Initialize NVDS module
    nvds_init((uint8_t *)NVDS_FLASH_ADDRESS, NVDS_FLASH_SIZE);
    #endif // PLF_NVDS

    // Initialize UART component
    #if (BLE_TEST_MODE_SUPPORT)
    xc_uart_init();
    NVIC_SetPriority((IRQn_Type)UART1_IRQn,2);
    #endif // (BLE_TEST_MODE_SUPPORT)

    #if PLF_DMA
    // enable DMA
    dma_init();
    #endif // PLF_DMA

    /*
     ************************************************************************************
     * RW SW stack initialization
     ************************************************************************************
     */
     
    NVIC_SetPriority((IRQn_Type)BLE_IRQn,0);
    NVIC_EnableIRQ((IRQn_Type)BLE_IRQn);

    DEBUG("sdk version: %s build time: %s %s\n", TOSTRING(SDK_VERSION), __DATE__,__TIME__);
//	rom_env_init(&rom_env);
    #if (!HCI_TEST_NO_IP)
    // Initialize modem
    modem_init();
    #endif
    // Initialize RF
    #if (BT_EMB_PRESENT || BLE_EMB_PRESENT) 
    rf_init(&rwip_rf);   
    #endif //BT_EMB_PRESENT || BLE_EMB_PRESENT
    // Initialize RW SW stack
    rwip_init(error);
    #if (BLE_TEST_MODE_SUPPORT)
    extern bool get_test_mode(void);
    if(!get_test_mode()){
        #if (BLE_APP_PRESENT)
        // Initialize APP
        app_init();
        #endif //BLE_APP_PRESENT
    }
    #else // (BLE_TEST_MODE_SUPPORT)
        #if (BLE_APP_PRESENT)
        // Initialize APP
        app_init();
        #endif //BLE_APP_PRESENT
    #endif // (BLE_TEST_MODE_SUPPORT)
    // Move to IP first reset state
//    rwip_rst_state = RWIP_1ST_RST;
    #if ((!BLE_HOST_PRESENT && BLE_EMB_PRESENT) || BT_EMB_PRESENT)
    // Make a full initialization in split-emb mode
    rwip_reset();
    #endif // ((!BLE_HOST_PRESENT && BLE_EMB_PRESENT) || BT_EMB_PRESENT)
    // finally start interrupt handling
    GLOBAL_INT_START();

#if (BLE_TEST_MODE_SUPPORT)
    if(get_test_mode()){
        enter_test_mode();
    }
#endif // (BLE_TEST_MODE_SUPPORT)

    // Initialize sleep module
    sleep_init();
#ifdef CODE_USE_XIP
    FMC_SPI_Init();
#endif //CODE_USE_XIP

    /*
     ************************************************************************************
     * Main loop
     ************************************************************************************
     */	

    while(1)
    {
        // schedule all pending events
        rwip_schedule();

#if 0
        // Checks for sleep have to be done with interrupt disabled
        GLOBAL_INT_DISABLE();
		
		#if BLE_HOST_PRESENT
        // Check if the processor clock can be gated
        uint32_t duration = 0;
      
        switch(rwip_sleep(&duration))
        {
            case RWIP_DEEP_SLEEP:
            {
                // TO DO
                duration = (HS_TO_US(duration) - SLEEP_TIME_EARLY);
                TIMER_SetUs(XC_TIMER0, duration);
                TIMER_Start_IT(XC_TIMER0);
                sleep_wkup();
            }
            // no break
            case RWIP_CPU_SLEEP:
            {
                // Wait for interrupt             
                Turn_Off_PeripheralClk();
                __PWR_SleepSrcMask_Set(0x1e000e);
                __NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
                __WFI(); 
                __NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
            }
            break;
            case RWIP_ACTIVE:
            default:
            {
                // nothing to do.
            } break;
        }
		#endif
        // Checks for sleep have to be done with interrupt disabled
        GLOBAL_INT_RESTORE();
#endif
    }
}

#if (BLE_TEST_MODE_SUPPORT)
const struct rwip_eif_api* rwip_eif_get(uint8_t idx)
{
    const struct rwip_eif_api* ret = NULL;
    switch(idx)
    {
        case 0:
        {
            ret = &uart_api;
        }
        break;
        default:
        {
            ASSERT_INFO(0, idx, 0);
        }
        break;
    }
    return ret;
}
#endif // (BLE_TEST_MODE_SUPPORT)
/// @} DRIVERS
