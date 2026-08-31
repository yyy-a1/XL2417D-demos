/**
****************************************************************************************
*
* @file rwip_driver.c
*
* @brief RW IP Driver SW module used to manage common IP features.
*
* Copyright (C) RivieraWaves 2009-2015
*
****************************************************************************************
*/

/**
 ****************************************************************************************
 * @addtogroup RW IP SW main module
 * @ingroup ROOT
 * @brief The RW IP SW main module.
 *
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"     // RW SW configuration

#include <string.h>          // for mem* functions
#include "rwip.h"            // RW definitions
#include "rwip_int.h"        // RW internal definitions
#include "arch.h"            // Platform architecture definition
#include "co_bt.h"           // Bluetooth defines

#if (NVDS_SUPPORT)
#include "nvds.h"            // NVDS definitions
#endif // NVDS_SUPPORT

#if (H4TL_SUPPORT)
#include "h4tl.h"            // H4TL definition
#endif //H4TL_SUPPORT

#include "dbg.h"             // debug definition
#include "ke_mem.h"          // for AES client management

#include "ke.h"              // To check if a kernel event is programmed
#include "ke_event.h"

#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
#include "sch_alarm.h"       // for the half slot target ISR
#include "sch_arb.h"         // for the half us target ISR
#include "sch_prog.h"        // for the fifo/clock ISRs
#include "reg_ipcore.h"
#if (BLE_EMB_PRESENT)
#include "reg_ipcore_bts.h"  // ISO Bluetooth timestamp registers
#endif // (BLE_EMB_PRESENT)
#include "aes.h"             // AES result function

#if (BLE_EMB_PRESENT)
#include "rwble.h"           // for sleep and wake-up specific functions
#include "lld.h"             // for AES encryption handler
#endif // (BLE_EMB_PRESENT)
#if (BT_EMB_PRESENT)
#include "rwbt.h"            // for sleep and wake-up specific functions
#include "ld.h"              // for clock interrupt handler
#include "reg_btcore.h"      // for PCA cntl
#endif // (BT_EMB_PRESENT)
#elif  (BLE_HOST_PRESENT)
#include "timer.h"
#endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

#include "co_math.h"         // min/max macros
#include "co_utils.h"        // Clock Diff


/*
 * DEFINES
 ****************************************************************************************
 */
#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
/// Sleep Duration Value in periodic wake-up mode in Half slots
#define MAX_SLEEP_DURATION_PERIODIC_WAKEUP      0x0640  // 0.5s

/// Sleep Duration Value in external wake-up mode
#define MAX_SLEEP_DURATION_EXTERNAL_WAKEUP      0x7D00  //10s
#endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */
/// Scheduling Arbiter Environment
struct sch_arb_env_tag
{
    /// List of pending element to program
    struct co_list elt_wait;
    /// element programmed
    struct sch_arb_elt_tag *elt_prog;
    /// List of element canceled
    struct co_list elt_canceled;
    /// Immediate scheduling
    bool immediate_sched;
};
/// RW SW environment
extern struct rwip_env_tag        rwip_env;
extern struct rom_env_tag         rom_env;
extern struct sch_arb_env_tag     sch_arb_env;
extern void lld_adv_evt_start_cbk(struct sch_arb_elt_tag* evt);
extern void rwip_timer_alarm_handler(void);
extern void rwip_timer_arb_handler(void);
extern void rwip_timer_co_handler(void);

uint16_t rom_rwip_get_prevent_sleep(void)
{
    uint16_t sleep = 0;
    GLOBAL_INT_DISABLE();
    sleep = rwip_env.prevent_sleep;
    GLOBAL_INT_RESTORE();

    return sleep;
}

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */
#if (ADV_LOW_POWER)
void rom_rwip_wakeup_end(void)
{
    DBG_SWDIAG(SLEEP, WAKEUP_END, 1);DBG_CTR(3);

    // get current time
    rwip_time_t current_time = rwip_time_get();

    // Disable clock interrupt
    ip_intcntl1_clknintmsk_setf(0);

    if(rwip_env.timer_alarm_target != RWIP_INVALID_TARGET_TIME)
    {
        // check if alarm timer target is reach
        if((current_time.hs == rwip_env.timer_alarm_target))
        {
            rwip_timer_alarm_handler();
        }
    }

    if(rwip_env.timer_arb_target != RWIP_INVALID_TARGET_TIME)
    {
        struct sch_arb_elt_tag *next_elt = (struct sch_arb_elt_tag *)co_list_pick(&sch_arb_env.elt_wait);
        // After powering up, the first event to wait for is the advert event.
        if(next_elt != NULL && next_elt->cb_start == &lld_adv_evt_start_cbk)
        {
            rwip_env.timer_arb_target = current_time.hs;
            next_elt->time.hs = rwip_env.timer_arb_target + rwip_prog_delay+1;
        }

        // check if arbiter timer target is reach
        if((current_time.hs == rwip_env.timer_arb_target))
        {
            rwip_timer_arb_handler();
        }
    }

    if(rwip_env.timer_co_target != RWIP_INVALID_TARGET_TIME)
    {
        // check if common target is reached
        if((current_time.hs == rwip_env.timer_co_target))
        {
            rwip_timer_co_handler();
        }
    }

    // Wake up is complete now, so we allow the deep sleep again
    rwip_prevent_sleep_clear(RW_WAKE_UP_ONGOING);
    #if (CONFIG_BT_WAKEUP_VIA_GPIO)
    uint32_t value = (*(volatile uint32_t *)(0x53022044));
    value &= ~(1<<14);
    ((*(volatile uint32_t *)(0x53022044))) = value;
    #endif

    DBG_SWDIAG(SLEEP, WAKEUP_END, 0);DBG_CTR(4);
}
#endif // (ADV_LOW_POWER)

#if (CONFIG_XIP_OPT_HIGH_LEVEL)
__RAM_CODE void rf_afc_switch(void)
{
    volatile uint32_t ival = readl(0x53022054); // BLEMISC_INT

    // 0x53022058
    if(ival & 2) {          /*TX ON interrupt.*/
         for(volatile int i=0;i<(700+52*60);i++);
    } else if(ival & 1) {     /*RX ON interrupt.*/

    }
    writel(0x53022054, ival);       /*Clear interrupt.*/
}

__RAM_CODE void rom_BLE_Handler(void)
{
    // if(PATCH_FUN[BLE_HANDLER_ID]){
    //     ((void (*)(void))PATCH_FUN[BLE_HANDLER_ID])();
    //     return;
    // }
    rf_afc_switch();
    rwble_isr();
    rwip_isr();
}
#endif

///@} RW
