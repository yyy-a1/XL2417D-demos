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

/// RW SW environment
struct rwip_env_tag        rwip_env;
struct rom_env_tag rom_env;
/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
/**
 ****************************************************************************************
 * @brief Converts a duration in lp cycles into a duration in half us.
 *
 * The function converts a duration in lp cycles into a duration is half us, according to the
 * low power clock frequency (32768Hz or 32000Hz).
 *
 * To do this the following formula are applied:
 *
 *   Tus = (x*30.517578125)*2 = (30*x + x/2 + x/64 + x/512)*2 = (61*x + (x*8 + x)/256) for a 32.768kHz clock or
 *   Tus = (x*31.25)*2        = (31*x + x/4) * 2              = (62*x + x/2)           for a 32kHz clock
 *
 * @param[in]     lpcycles    duration in lp cycles
 * @param[in|out] error_corr  Insert and retrieve error created by truncating the LP Cycle Time to a half us (32kHz: 1/2 half us | 32.768kHz: 1/256 half-us)
 *
 * @return duration in half us
 ****************************************************************************************
 */
 uint32_t rwip_lpcycles_2_hus(uint32_t lpcycles, uint32_t *error_corr)
{
    uint32_t res;

    // Sanity check: The number of lp cycles should not be too high to avoid overflow
    ASSERT_ERR(lpcycles < 2000000);

    if(rom_env.clck_rc32k){
		// Compute the sleep duration in us - case of a 32kHz clock and insert previous computed error
		*error_corr = lpcycles + *error_corr;
		// get the truncated value
		res = *error_corr >> 1;
		// retrieve new inserted error
		*error_corr = *error_corr - (res << 1);
		// finish computation
		res = 62 * lpcycles + res;
	}else{
		// Compute the sleep duration in half us - case of a 32.768kHz clock and insert previous computed error
		*error_corr = (lpcycles << 3) + lpcycles + *error_corr;
		// get the truncated value
		res = *error_corr >> 8;
		// retrieve new inserted error
		*error_corr = *error_corr - (res << 8);
		// finish computation
		res = 61 * lpcycles + res;
	}


    return(res);
}

/**
 ****************************************************************************************
 * @brief Converts a duration in half slots into a number of low power clock cycles.
 * The function converts a duration in half slots into a number of low power clock cycles.
 * Sleep clock runs at either 32768Hz or 32000Hz, so this function divides the value in
 * slots by 10.24 or 10 depending on the case.
 * To do this the following formulae are applied:
 *
 *   N = x * 10.24 = (1024 * x)/100 for a 32.768kHz clock or
 *   N = x * 10                     for a 32kHz clock
 *
 * @param[in] hs_cnt    The value in half slot count
 *
 * @return The number of low power clock cycles corresponding to the slot count
 *
 ****************************************************************************************
 */
 int32_t rwip_slot_2_lpcycles(int32_t hs_cnt)
{
    int32_t lpcycles;

    if(rom_env.clck_rc32k){
		// Sanity check: The number of slots should not be too high to avoid overflow
		ASSERT_ERR(hs_cnt < (0xFFFFFFFF / 10));

		// Compute the low power clock cycles - case of a 32kHz clock
		lpcycles = hs_cnt * 10;
	}else{
		// Sanity check: The number of slots should not be too high to avoid overflow
		ASSERT_ERR(hs_cnt < (0xFFFFFFFF >> 10));

		// Compute the low power clock cycles - case of a 32.768kHz clock
		lpcycles = (hs_cnt << 10)/100;
	}

    // So reduce little bit sleep duration in order to allow fine time compensation
    // Note compensation will be in range of [1 , 2[ lp cycles if there is no external wake-up
    lpcycles--;

    return(lpcycles);
}



/**
 ****************************************************************************************
 * @brief Converts a duration in us into a duration in lp cycles.
 *
 * The function converts a duration in us into a duration is lp cycles, according to the
 * low power clock frequency (32768Hz or 32000Hz).
 *
 * @param[in] us    duration in us
 *
 * @return duration in lpcycles
 ****************************************************************************************
 */
 uint32_t rwip_us_2_lpcycles(uint32_t us)
{
    uint32_t lpcycles;

    if(rom_env.clck_rc32k){
		// Compute the low power clock cycles - case of a 32kHz clock
		lpcycles = ((us * 32) + (999)) / 1000;
    }else{ //HZ32000
		// Compute the low power clock cycles - case of a 32.768kHz clock
		lpcycles = ((us * 32768) + (999999)) / 1000000;
	}

    return(lpcycles);
}

/**
 ****************************************************************************************
 * @brief Handles the Alarm timer target
 ****************************************************************************************
 */
 void rwip_timer_alarm_handler(void)
{
    // disable the timer driver
    rwip_env.timer_alarm_target = RWIP_INVALID_TARGET_TIME;
    ip_intcntl1_timestamptgt2intmsk_setf(0);

    // call the default half slot call-back
    sch_alarm_timer_isr();
}

/**
 ****************************************************************************************
 * @brief Handles the Arbiter timer target
 ****************************************************************************************
 */
 void rwip_timer_arb_handler(void)
{
    // disable the timer driver
    rwip_env.timer_arb_target = RWIP_INVALID_TARGET_TIME;
    ip_intcntl1_timestamptgt1intmsk_setf(0);

    // call the default half slot call-back
    sch_arb_event_start_isr();
}

#endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

/**
 ****************************************************************************************
 * @brief Handles the Common timer target
 ****************************************************************************************
 */
 void rwip_timer_co_handler(void)
{
    // disable the timer driver
    rwip_env.timer_co_target = RWIP_INVALID_TARGET_TIME;

    #if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
    ip_intcntl1_timestamptgt3intmsk_setf(0);
    #elif (BLE_HOST_PRESENT)
    // Stop timer
    timer_set_timeout(0, NULL);
    #endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)
    // Mark that Common timer is over
    ke_event_set(KE_EVENT_TIMER);
}
#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)

/**
 ****************************************************************************************
 * @brief Handles crypto event (to provide results out of interrupt context
 ****************************************************************************************
 */
 void rwip_crypt_evt_handler(void)
{
    uint8_t aes_result[KEY_LEN];

    // Clear event
    ke_event_clear(KE_EVENT_AES_END);

    // Load AES result
    em_rd(aes_result, EM_ENC_OUT_OFFSET, KEY_LEN);

    // inform AES result handler
    aes_result_handler(CO_ERROR_NO_ERROR, aes_result);
}

/**
 ****************************************************************************************
 * @brief Handles crypto interrupt
 ****************************************************************************************
 */
 void rwip_crypt_isr_handler(void)
{
    // Prevent going to deep sleep during encryption
    rwip_prevent_sleep_clear(RW_CRYPT_ONGOING);

    // Clear interrupt mask
    ip_intcntl1_cryptintmsk_setf(0);

    // mark that AES is done
    ke_event_set(KE_EVENT_AES_END);
}

/**
 ****************************************************************************************
 * @brief Handles Software requested interrupt
 ****************************************************************************************
 */
 void rwip_sw_int_handler(void)
{
    // Disable interrupt
    ip_intcntl1_swintmsk_setf(0);

    // call the SW interrupt handler
    sch_arb_sw_isr();
}

/**
 ****************************************************************************************
 * @brief Wake-up from Core sleep.
 *
 * Compute and apply the clock correction according to duration of the deep sleep.
 ****************************************************************************************
 */
 void rwip_wakeup(void)
{
    if(PATCH_FUN[RWIP_WAKEUP_ID]){
        ((void (*)(void))PATCH_FUN[RWIP_WAKEUP_ID])();
        return;
    }
    uint16_t fintetime_correction;
    // duration in half us
    uint32_t dur_hus;
    // duration in half slot
    uint32_t dur_hslot;
    // Get the number of low power sleep period
    uint32_t slp_period = ip_deepslstat_get();

    DBG_SWDIAG(SLEEP, SLEEP, 0);DBG_CTR(2);

    // Sleep is over now
    rwip_prevent_sleep_clear(RW_DEEP_SLEEP);

    // Prevent going to deep sleep until a slot interrupt is received
    rwip_prevent_sleep_set(RW_WAKE_UP_ONGOING);

    // Compensate the base time counter and fine time counter by the number of slept periods
    dur_hus = rwip_lpcycles_2_hus(slp_period, &(rwip_env.sleep_acc_error));
    // Compute the sleep duration (based on number of low power clock cycles)
    dur_hslot = dur_hus / HALF_SLOT_SIZE;

    // retrieve halfslot sleep duration
    fintetime_correction = (HALF_SLOT_SIZE-1) - (dur_hus - dur_hslot*HALF_SLOT_SIZE);

    // The correction values are then deduced from the sleep duration in us
    ip_clkncntcorr_pack(/*absdelta*/ 1, /*clkncntcorr*/ dur_hus / HALF_SLOT_SIZE);

    // The correction values are then deduced from the sleep duration in us
    ip_finecntcorr_setf(fintetime_correction);
    #if (BLE_EMB_PRESENT)
    // set the correction as an absolute delta in microseconds
    ip_isocntcntl_isocorrmode_setf(1);
    ip_isocntcorr_setf(dur_hus >> 1);
    #endif // (BLE_EMB_PRESENT)

    // Start the correction
    ip_deepslcntl_deep_sleep_corr_en_setf(1);

    // Enable the RWBT slot interrupt
    ip_intcntl1_clknintsrmsk_setf(0);
    ip_intcntl1_clknintmsk_setf(1);
    ip_intack1_clear(IP_CLKNINTACK_BIT);

    #if (H4TL_SUPPORT)
    // Restart the flow on the TL
    h4tl_start();
    #endif //H4TL_SUPPORT

    TRC_REQ_WAKEUP();
}



/**
 ****************************************************************************************
 * @brief Restore the core processing after the clock correction
 *
 * Enable the core and check if some timer target has been reached.
 ****************************************************************************************
 */
 void rwip_wakeup_end(void)
{
    if(PATCH_FUN[RWIP_WAKEUP_END_ID]){
        ((void (*)(void))PATCH_FUN[RWIP_WAKEUP_END_ID])();
        return;
    }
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

    DBG_SWDIAG(SLEEP, WAKEUP_END, 0);DBG_CTR(4);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

#endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)
rwip_time_t rwip_time_get(void)
{

    if(PATCH_FUN[RWIP_TIME_GET_ID]){
        return ((rwip_time_t (*)(void))PATCH_FUN[RWIP_TIME_GET_ID])();
    }
    rwip_time_t res;

    #if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
    //Sample the base time count
    ip_slotclk_samp_setf(1);
    while (ip_slotclk_samp_getf());
    // get base time and offset - must be read atomically
    GLOBAL_INT_DISABLE();
    res.hs  = ip_slotclk_sclk_getf();
    res.hus = HALF_SLOT_INV(ip_finetimecnt_get());
	res.bts = rwip_bt_time_to_bts(res.hs, res.hus);
    #if (BLE_EMB_PRESENT)
//    res.bts = ip_isocntsamp_get();
    #else  // (BT_EMB_PRESENT)
    {
        // compute time in half microseconds between last sampled time and BT time provided in parameters
        int32_t clk_diff_hus       = CLK_DIFF(rwip_env.last_samp_time.hs, res.hs) * HALF_SLOT_SIZE;
        clk_diff_hus              += (int32_t)res.hus - (int32_t)rwip_env.last_samp_time.hus + rwip_env.samp_hus_residual;
        rwip_env.samp_hus_residual = (clk_diff_hus & 0x1);
        res.bts                    = rwip_env.last_samp_time.bts + (clk_diff_hus >> 1);
    }
    #endif // (BLE_EMB_PRESENT)
    GLOBAL_INT_RESTORE();
    #elif (BLE_HOST_PRESENT)
    // get base time (1us unit)
    res.bts = timer_get_time();
    rwip_bts_to_bt_time(res.bts, &res.hs, &res.hus);
    #endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

    // keep last sampled time to perform a clock conversion
    rwip_env.last_samp_time = res;

    return res;
}

#if (BT_EMB_PRESENT)
void rwip_time_set(uint32_t clock)
{
    #if !(BLE_EMB_PRESENT)
    // Sample current BTS time
    uint32_t samp_bts;
    rwip_time_get();
    samp_bts = rwip_env.last_samp_time.bts;
    #endif // !(BLE_EMB_PRESENT)

    // update clock
    ip_slotclk_pack(IP_SAMP_RST, 1 /* clk_upd */, clock & 0x0FFFFFFF);
    while(ip_slotclk_clkn_upd_getf());

    #if !(BLE_EMB_PRESENT)
    // Get time again to sample new clockN
    rwip_time_get();
    // restore previous sampled BTS clock value
    rwip_env.last_samp_time.bts = samp_bts;
    #endif // !(BLE_EMB_PRESENT)
}

void rwip_time_adj(int16_t clk_adj_us)
{
    #if !(BLE_EMB_PRESENT)
    // Sample current BTS time
    uint32_t samp_bts;
    rwip_time_get();
    samp_bts = rwip_env.last_samp_time.bts;
    #endif // !(BLE_EMB_PRESENT)

    // Write down the clock us adjustment, cut sign extension to 11 bit register size
    bt_pcacntl1_clock_shift_setf(clk_adj_us & 0x7FF);
    bt_pcacntl1_clock_shift_en_setf(1);
    while(bt_pcacntl1_clock_shift_en_getf());

    #if !(BLE_EMB_PRESENT)
    // Get time again to sample new clockN
    rwip_time_get();
    // restore previous sampled BTS clock value
    rwip_env.last_samp_time.bts = samp_bts;
    #endif // !(BLE_EMB_PRESENT)
}
#endif // (BT_EMB_PRESENT)
uint8_t rwip_sleep(uint32_t *duration, uint8_t wake_up_early, uint32_t max_sleep_time, uint8_t min_duratin)

{
    if(PATCH_FUN[RWIP_SLEEP_ID]){
        return ((uint8_t (*)(uint32_t *duration, uint8_t wake_up_early, uint32_t max_sleep_time, uint8_t min_duratin))PATCH_FUN[RWIP_SLEEP_ID])(duration, wake_up_early, max_sleep_time, min_duratin);
    }
    uint8_t sleep_res = RWIP_ACTIVE;

    DBG_SWDIAG(SLEEP, FUNC, 1);DBG_CTR(5);

    DBG_SWDIAG(SLEEP, ALGO, 0);DBG_CTR(6);

    do
    {
        #if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
        int32_t sleep_duration;
     
        rwip_time_t current_time;
        #endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

        /************************************************************************
         **************            CHECK KERNEL EVENTS             **************
         ************************************************************************/
        // Check if some kernel processing is ongoing (during wakeup, kernel events are not processed)
        if (((rwip_env.prevent_sleep & RW_WAKE_UP_ONGOING) == 0) && !ke_sleep_check())
            break;

        // Processor sleep can be enabled
        sleep_res = RWIP_CPU_SLEEP;
		
		//DEBUG("1:%x\r\n",rwip_env.prevent_sleep);

        DBG_SWDIAG(SLEEP, ALGO, 1);DBG_CTR(7);

        /************************************************************************
         **************              CHECK RW FLAGS                **************
         ************************************************************************/
        // First check if no pending procedure prevent from going to sleep
        if (rwip_env.prevent_sleep != 0)
            break;

        #if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
        DBG_SWDIAG(SLEEP, ALGO, 2);DBG_CTR(8);

        /************************************************************************
         **************           Retrieve Current time            **************
         ************************************************************************/
        current_time = rwip_time_get();
        current_time.hs += wake_up_early;
        // Consider 2 half-slots for clock correction (worst case: 1 half-slot before correction, 1 half-slot after correction)
        #if (BLE_EMB_PRESENT)
        current_time.bts += SLOT_SIZE;
        #endif // (BLE_EMB_PRESENT)

        // Remove 1 more slot because next slot will be started at end of function
        if((HALF_SLOT_INV(current_time.hus)) < rwip_env.sleep_algo_dur)
        {
            current_time.hs += 1;
            #if (BLE_EMB_PRESENT)
            current_time.bts += (HALF_SLOT_SIZE >> 1);
            #endif // (BLE_EMB_PRESENT)
        }
        // Be sure that we don't exceed the clock wrapping time
        current_time.hs &= RWIP_MAX_CLOCK_TIME;



        /************************************************************************
         ******* COMPUTE SLEEP TIME ACCORDING TO 1 MS AND HALF SLOT TIMER ******
         ************************************************************************/

        // put sleep duration to maximum value
        //sleep_duration = (rwip_env.ext_wakeup_enable) ? MAX_SLEEP_DURATION_EXTERNAL_WAKEUP : MAX_SLEEP_DURATION_PERIODIC_WAKEUP;
        sleep_duration = max_sleep_time;
        

        // check if Common timer is active
        if(rwip_env.timer_co_target != RWIP_INVALID_TARGET_TIME)
        {
            int32_t duration = CLK_DIFF(current_time.hs, rwip_env.timer_co_target);
            // update sleep duration to minimum value
            sleep_duration = co_min_s(sleep_duration, duration);
        }

        // check if alarm timer is active
        if(rwip_env.timer_alarm_target != RWIP_INVALID_TARGET_TIME)
        {
            int32_t duration = CLK_DIFF(current_time.hs, rwip_env.timer_alarm_target);
            // update sleep duration to minimum value
            sleep_duration = co_min_s(sleep_duration, duration);
        }

        // check if arbiter timer is active
        if(rwip_env.timer_arb_target != RWIP_INVALID_TARGET_TIME)
        {
            int32_t duration = CLK_DIFF(current_time.hs, rwip_env.timer_arb_target);
            // update sleep duration to minimum value
            sleep_duration = co_min_s(sleep_duration, duration);
        }

        #if (BLE_EMB_PRESENT && BLE_ISO_PRESENT)
        // check if an ISO timer is active
        if(rwip_env.iso_timer.prog_nb > 0)
        {
            int32_t duration = (int32_t) (rwip_env.iso_timer.tgt_bts[rwip_env.iso_timer.curr_idx] - current_time.bts);

            // update sleep duration to minimum value
            sleep_duration = co_min_s(sleep_duration, (duration << 1) / SLOT_SIZE);
        }
        #endif // (BLE_EMB_PRESENT && BLE_ISO_PRESENT)
		//DEBUG("2:%d\r\n",sleep_duration);
        // A timer ISR is not yet handled or will be raised soon
        // note the sleep duration could be negative, that's why it's useful to check if a minimum requirement is ok
        // at least one half slot.
        // if(sleep_duration <= RWIP_MINIMUM_SLEEP_TIME)
        // {
        //     break;
        // }
        if(sleep_duration <= min_duratin)
        {
            break;
        }
        DBG_SWDIAG(SLEEP, ALGO, 3);DBG_CTR(9);

        *duration = sleep_duration;
        /************************************************************************
         **************           CHECK SLEEP TIME                 **************
         ************************************************************************/
        sleep_duration = rwip_slot_2_lpcycles(sleep_duration);

        // check if sleep duration is sufficient according to wake-up delay
        // HW issue, if sleep duration = max(twosc,twext) + 1 the HW never wakes up, so we have to ensure that at least
        // sleep duration > max(twosc,twext) + 1 (all in lp clk cycle)
        if(sleep_duration < rwip_env.lp_cycle_wakeup_delay + 1)
        {
            break;
        }

        DBG_SWDIAG(SLEEP, ALGO, 4);DBG_CTR(10);

        #if (H4TL_SUPPORT)
        /************************************************************************
         **************                 CHECK TL                   **************
         ************************************************************************/
        // Try to switch off TL
        if (!h4tl_stop())
        {
            sleep_res = RWIP_ACTIVE;
            break;
        }
        #endif //H4TL_SUPPORT

        DBG_SWDIAG(SLEEP, FUNC, 0);DBG_CTR(11);
        sleep_res = RWIP_DEEP_SLEEP;

        TRC_REQ_SLEEP();

        /************************************************************************
         **************          PROGRAM CORE DEEP SLEEP           **************
         ************************************************************************/
        // Program wake-up time
        ip_deepslwkup_set(sleep_duration);

        DBG_SWDIAG(SLEEP, SLEEP, 1);DBG_CTR(12);

        // Prevent re-entering sleep, until it effectively sleeps and wakes up
        rwip_prevent_sleep_set(RW_DEEP_SLEEP);

        /************************************************************************
         **************               SWITCH OFF RF                **************
         ************************************************************************/
        rwip_rf.sleep();
        #endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

    } while(0);

    if(sleep_res != RWIP_DEEP_SLEEP)
    {
        DBG_SWDIAG(SLEEP, FUNC, 0);DBG_CTR(13);
    }
    return sleep_res;
}

void rwip_driver_init(uint8_t init_type)
{

    if(PATCH_FUN[RWIP_DRIVER_INIT_ID]){
        ((void (*)(uint8_t init_type))PATCH_FUN[RWIP_DRIVER_INIT_ID])( init_type);
        return;
    }
    #if (BLE_EMB_PRESENT || BT_EMB_PRESENT)

    switch (init_type)
    {
        case RWIP_INIT:
        {
            // Register AES event
            ke_event_callback_set(KE_EVENT_AES_END, &rwip_crypt_evt_handler);

            // ensure that we will never enter in deep sleep
            rwip_prevent_sleep_set(RW_PLF_DEEP_SLEEP_DISABLED);
        }
        break;

        case RWIP_RST:
        {
            // Do nothing
        }
        // No break

        case RWIP_1ST_RST:
        {
            uint8_t length;
            uint8_t sleep_enable = 0;
            uint8_t ext_wakeup_enable;
            #if (BT_DUAL_MODE)
            uint8_t diag_cfg[PARAM_LEN_DIAG_DM_HW];
            #endif // (BT_DUAL_MODE)

            // initialize environment
            rwip_env.prevent_sleep      = 0;
            // clear target timer
            rwip_env.timer_co_target    = RWIP_INVALID_TARGET_TIME;
            rwip_env.timer_alarm_target = RWIP_INVALID_TARGET_TIME;
            rwip_env.timer_arb_target   = RWIP_INVALID_TARGET_TIME;

            // Reset the IP core
            ip_rwdmcntl_master_soft_rst_setf(1);
            while(ip_rwdmcntl_master_soft_rst_getf());

            // Enable default common interrupts
            ip_intcntl1_set(IP_FIFOINTMSK_BIT | IP_CRYPTINTMSK_BIT | IP_SWINTMSK_BIT | IP_SLPINTMSK_BIT);
            // And acknowledge any possible pending ones
            ip_intack1_clear(0xFFFFFFFF);

            #if (BLE_EMB_PRESENT && BT_EMB_PRESENT)
            // Enable BTDM-specific interrupts
            ip_intcntl0_set(IP_ERRORINTMSK_BIT);
            // And acknowledge any possible pending ones
            ip_intack0_clear(0xFFFFFFFF);
            #endif //(BLE_EMB_PRESENT && BT_EMB_PRESENT)

            #if (BT_DUAL_MODE)
            // Read diagport configuration from NVDS
            length = PARAM_LEN_DIAG_DM_HW;
            if(rwip_param.get(PARAM_ID_DIAG_DM_HW, &length, diag_cfg) == PARAM_OK)
            {
                ip_diagcntl_pack(1, diag_cfg[3], 1, diag_cfg[2], 1, diag_cfg[1], 1, diag_cfg[0]);
            }
            else
            {
                ip_diagcntl_set(0);
            }
            #endif // (BT_DUAL_MODE)
            ip_diagcntl_pack(1, 0x3, 1, 0x3, 1, 0x3, 1, 0x3);
            // ip_diagcntl_pack(1, 0x5, 1, 0x5, 1, 0x5, 1, 0x5);
            // Activate deep sleep feature if enabled in NVDS and in reset mode
            length = PARAM_LEN_SLEEP_ENABLE;
            if(rwip_param.get(PARAM_ID_SLEEP_ENABLE, &length, &sleep_enable) != PARAM_OK)
            {
                sleep_enable = 0;
            }
			sleep_enable = 1;
            // check is sleep is enabled
            if(sleep_enable != 0)
            {
                uint16_t twext, twosc, twrm;

                // Set max sleep duration depending on wake-up mode
                if(rwip_param.get(PARAM_ID_EXT_WAKEUP_ENABLE, &length, &ext_wakeup_enable) != PARAM_OK)
                {
                    ext_wakeup_enable = 0;
                }
                rwip_env.ext_wakeup_enable = (ext_wakeup_enable != 0) ? true : false;

                // Set max sleep duration depending on wake-up mode
                length = sizeof(rwip_env.sleep_algo_dur);
                if(rwip_param.get(PARAM_ID_SLEEP_ALGO_DUR, &length, (uint8_t*) &rwip_env.sleep_algo_dur) != PARAM_OK)
                {
                    // set a default duration: 200 us ==> 400 half us
                    rwip_env.sleep_algo_dur = 400;
                }

                // Initialize sleep parameters
                rwip_env.sleep_acc_error   = 0;

                // Get TWrm from NVDS
                length = sizeof(uint16_t);
                if (rwip_param.get(PARAM_ID_RM_WAKEUP_TIME, &length, (uint8_t*)&twrm) != PARAM_OK)
                {
                    // Set default values : 625 us
                    twrm = SLEEP_RM_WAKEUP_DELAY;
                }

                // Get TWosc from NVDS
                length = sizeof(uint16_t);
                if (rwip_param.get(PARAM_ID_OSC_WAKEUP_TIME, &length, (uint8_t*)&twosc) != PARAM_OK)
                {
                    // Set default values : 5 ms
                    twosc = SLEEP_OSC_NORMAL_WAKEUP_DELAY;
                }

                // Get TWext from NVDS
                length = sizeof(uint16_t);
                if (rwip_param.get(PARAM_ID_EXT_WAKEUP_TIME, &length, (uint8_t*)&twext) != PARAM_OK)
                {
                    // Set default values : 5 ms
                    twext = SLEEP_OSC_EXT_WAKEUP_DELAY;
                }

                twrm  = rwip_us_2_lpcycles(twrm);
                twosc = rwip_us_2_lpcycles(twosc);
                twext = rwip_us_2_lpcycles(twext);

                // Program register
                ip_enbpreset_pack(twext, twosc, twrm);

                // Configure wake up delay to the highest parameter
                twext = co_max(twext,twrm);
                twext = co_max(twext,twosc);

                // Store wake-up delay in lp cycles
                rwip_env.lp_cycle_wakeup_delay = twext;

                // Set the external wakeup parameter
                ip_deepslcntl_extwkupdsb_setf(!rwip_env.ext_wakeup_enable);
            }
            else
            {
                // ensure that we will never enter in deep sleep
                rwip_prevent_sleep_set(RW_PLF_DEEP_SLEEP_DISABLED);
            }
			uint16_t prefetchaborttime,prefetchtime;
            // Set prefetch time and anticipated prefetch abort time
            ip_timgencntl_pack((IP_PREFETCHABORT_TIME_US << 0), (IP_PREFETCH_TIME_US << 0));
			
			ip_timgencntl_unpack(&prefetchaborttime, &prefetchtime);

            #if (BLE_EMB_PRESENT && BLE_ISO_PRESENT)
            // Initialize ISO timer
            rwip_env.iso_timer.curr_idx     = 0;
            rwip_env.iso_timer.next_idx     = 0;
            rwip_env.iso_timer.prog_nb      = 0;
            #endif // (BLE_EMB_PRESENT && BLE_ISO_PRESENT)

            // Get programming delay from parameters
            length = PARAM_LEN_PROG_DELAY;
            if(rwip_param.get(PARAM_ID_PROG_DELAY, &length, &rwip_prog_delay) != PARAM_OK)
            {
                rwip_prog_delay = IP_PROG_DELAY_DFT;
            }
        }
        break;

        default:
        {
            // Do nothing
        }
        break;
    }

    #elif (BLE_HOST_PRESENT)
    // initialize environment
    rwip_env.prevent_sleep     = 0;
    rwip_env.timer_co_target = RWIP_INVALID_TARGET_TIME;
    // enable timer
    timer_enable(true);
    #endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)
}

void rwip_prevent_sleep_set(uint16_t prv_slp_bit)
{

//    if(PATCH_FUN[RWIP_PREVENT_SLEEP_SET_ID]){
//        ((void (*)(uint16_t prv_slp_bit))PATCH_FUN[RWIP_PREVENT_SLEEP_SET_ID])( prv_slp_bit);
//        return;
//    }
    GLOBAL_INT_DISABLE();
    rwip_env.prevent_sleep |= prv_slp_bit;
    GLOBAL_INT_RESTORE();
}

void rwip_prevent_sleep_clear(uint16_t prv_slp_bit)
{

//    if(PATCH_FUN[RWIP_PREVENT_SLEEP_CLEAR_ID]){
//        ((void (*)(uint16_t prv_slp_bit))PATCH_FUN[RWIP_PREVENT_SLEEP_CLEAR_ID])( prv_slp_bit);
//        return;
//    }
    GLOBAL_INT_DISABLE();
    rwip_env.prevent_sleep &= ~prv_slp_bit;
    GLOBAL_INT_RESTORE();
}

#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
bool rwip_active_check(void)
{

//    if(PATCH_FUN[RWIP_ACTIVE_CHECK_ID]){
//        return ((bool (*)(void))PATCH_FUN[RWIP_ACTIVE_CHECK_ID])();
//    }
    bool result = true;

    do
    {
        #if BT_EMB_PRESENT
        if(rwip_env.prevent_sleep & (RW_CSB_NOT_LPO_ALLOWED | RW_BT_ACTIVE_MODE))
            break;
        #endif // BT_EMB_PRESENT

        #if BLE_EMB_PRESENT
        if(rwip_env.prevent_sleep & (RW_BLE_ACTIVE_MODE))
            break;
        #endif // BLE_EMB_PRESENT

        result = false;

    } while (0);

    return result;
}
#endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

void rwip_timer_co_set(uint32_t target_bts)
{

    if(PATCH_FUN[RWIP_TIMER_CO_SET_ID]){
        ((void (*)(uint32_t target_bts))PATCH_FUN[RWIP_TIMER_CO_SET_ID])( target_bts);
        return;
    }
    GLOBAL_INT_DISABLE();

    rwip_tgt_timer_t target;

    // convert target time to bluetooth time target
    rwip_bts_to_bt_time(target_bts, &(target.hs), &(target.hus));

    // save target time
    rwip_env.timer_co_target = target.hs;

    #if (BLE_EMB_PRESENT || BT_EMB_PRESENT)

    ASSERT_ERR(target.hs <= RWIP_MAX_CLOCK_TIME);
    ASSERT_ERR(target.hus <= HALF_SLOT_TIME_MAX);

    // set the abs timeout in HW
    ip_clkntgt3_set(target.hs);
    ip_hmicrosectgt3_set(HALF_SLOT_TIME_MAX - target.hus);

    // if timer is not enabled, it is possible that the irq is raised
    // due to a spurious value, so ack it before
    ip_intack1_timestamptgt3intack_clearf(1);
    ip_intcntl1_timestamptgt3intmsk_setf(1);

    #elif (BLE_HOST_PRESENT)
    timer_set_timeout(target_bts, rwip_timer_co_handler);
    #endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

    GLOBAL_INT_RESTORE();
}

#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
void rwip_timer_alarm_set(uint32_t target, uint32_t half_us_delay)
{

    if(PATCH_FUN[RWIP_TIMER_ALARM_SET_ID]){
        ((void (*)(uint32_t target, uint32_t half_us_delay))PATCH_FUN[RWIP_TIMER_ALARM_SET_ID])( target,  half_us_delay);
        return;
    }
    // save target time
    rwip_env.timer_alarm_target = target;

    if (target != RWIP_INVALID_TARGET_TIME)
    {
        ASSERT_INFO(half_us_delay < HALF_SLOT_SIZE, half_us_delay, 0);

        // set the abs timeout in HW
        ip_clkntgt2_setf(target);
        ip_hmicrosectgt2_setf(HALF_SLOT_TIME_MAX - half_us_delay);

        // if timer is not enabled, it is possible that the irq is raised
        // due to a spurious value, so ack it before
        ip_intack1_timestamptgt2intack_clearf(1);
        ip_intcntl1_timestamptgt2intmsk_setf(1);
    }
    else
    {
        // disable timer irq
        ip_intcntl1_timestamptgt2intmsk_setf(0);
    }
}

void rwip_timer_arb_set(uint32_t target, uint32_t half_us_delay)
{

    if(PATCH_FUN[RWIP_TIMER_ARB_SET_ID]){
        ((void (*)(uint32_t target, uint32_t half_us_delay))PATCH_FUN[RWIP_TIMER_ARB_SET_ID])( target,  half_us_delay);
        return;
    }
    // save target time
    rwip_env.timer_arb_target = target;

    if (target != RWIP_INVALID_TARGET_TIME)
    {
        ASSERT_INFO(half_us_delay < HALF_SLOT_SIZE, half_us_delay, 0);

        // set the abs timeout in HW
        ip_clkntgt1_setf(target);
        ip_hmicrosectgt1_setf(HALF_SLOT_TIME_MAX - half_us_delay);

        // if timer is not enabled, it is possible that the irq is raised
        // due to a spurious value, so ack it before
        ip_intack1_timestamptgt1intack_clearf(1);
        ip_intcntl1_timestamptgt1intmsk_setf(1);
    }
    else
    {
        // disable timer irq
        ip_intcntl1_timestamptgt1intmsk_setf(0);
    }
}

void rwip_aes_encrypt(const uint8_t *key, const uint8_t* val)
{

    if(PATCH_FUN[RWIP_AES_ENCRYPT_ID]){
        ((void (*)(const uint8_t *key, const uint8_t* val))PATCH_FUN[RWIP_AES_ENCRYPT_ID])(key, val);
        return;
    }
    // Prevent going to deep sleep during encryption
    rwip_prevent_sleep_set(RW_CRYPT_ONGOING);

    // Copy data to EM buffer
    em_wr(val, EM_ENC_IN_OFFSET, KEY_LEN);

    GLOBAL_INT_DISABLE();

    // copy the key in the register dedicated for the encryption
    ip_aeskey31_0_set(  co_read32p(&(key[0])));
    ip_aeskey63_32_set( co_read32p(&(key[4])));
    ip_aeskey95_64_set( co_read32p(&(key[8])));
    ip_aeskey127_96_set(co_read32p(&(key[12])));

    // Set the pointer on the data to encrypt.
    ip_aesptr_setf(EM_ENC_IN_OFFSET >> 2);

    // enable crypt interrupt (and clear a previous interrupt if needed)
    ip_intack1_cryptintack_clearf(1);
    ip_intcntl1_cryptintmsk_setf(1);

    // start the encryption
    ip_aescntl_aes_start_setf(1);

    GLOBAL_INT_RESTORE();
}

void rwip_sw_int_req(void)
{

//    if(PATCH_FUN[RWIP_SW_INT_REQ_ID]){
//        ((void (*)(void))PATCH_FUN[RWIP_SW_INT_REQ_ID])();
//        return;
//    }
    // enable SW interrupt (and clear a previous interrupt if needed)
    ip_intack1_swintack_clearf(1);
    ip_intcntl1_swintmsk_setf(1);
    // start the SW interrupt
    ip_rwdmcntl_swint_req_setf(1);
}

void rwip_isr(void)
{

    if(PATCH_FUN[RWIP_ISR_ID]){
        ((void (*)(void))PATCH_FUN[RWIP_ISR_ID])();
        return;
    }
    DBG_SWDIAG(ISR, RWIP, 1);DBG_CTR(14);

    // Check interrupt status and call the appropriate handlers
    uint32_t irq_stat      = ip_intstat1_get();
	

	//DEBUG("rwip_isr:%x\r\n",irq_stat);
    // General purpose timer interrupt - half us accuracy
    if (irq_stat & IP_TIMESTAMPTGT1INTSTAT_BIT)
    {
        DBG_SWDIAG(IP_ISR, ARB_TIMER, 1);DBG_CTR(15);
        // Clear the interrupt
        ip_intack1_timestamptgt1intack_clearf(1);

        // handles arbiter timer target
        rwip_timer_arb_handler();

        DBG_SWDIAG(IP_ISR, ARB_TIMER, 0);DBG_CTR(18);
    }

    // General purpose timer interrupt - half us accuracy
    if (irq_stat & IP_TIMESTAMPTGT2INTSTAT_BIT)
    {
        DBG_SWDIAG(IP_ISR, ALARM_TIMER, 1);DBG_CTR(19);

        // Clear the interrupt
        ip_intack1_timestamptgt2intack_clearf(1);
        // handles alarm timer target
        rwip_timer_alarm_handler();

        DBG_SWDIAG(IP_ISR, ALARM_TIMER, 0);DBG_CTR(20);
    }

    // Clock
    if (irq_stat & IP_CLKNINTSTAT_BIT) // clock interrupt
    {
        DBG_SWDIAG(IP_ISR, CLKNINT, 1);DBG_CTR(21);

        // Ack clock interrupt
        ip_intack1_clknintack_clearf(1);

        if(rwip_env.prevent_sleep & RW_WAKE_UP_ONGOING)
        {
            // Handle end of wake-up
            rwip_wakeup_end();
        }
        #if (BT_EMB_PRESENT)
        else // BT uses clock IRQ to program ACL frames
        {
            // Call Scheduling Programmer
            sch_prog_clk_isr();
        }
        #endif //BT_EMB_PRESENT

        DBG_SWDIAG(IP_ISR, CLKNINT, 0);DBG_CTR(22);
    }

    // General purpose timer interrupt - half us accuracy
    if (irq_stat & IP_TIMESTAMPTGT3INTSTAT_BIT)
    {
        DBG_SWDIAG(IP_ISR, CO_TIMER, 1);DBG_CTR(23);
        // Clear the interrupt
        ip_intack1_timestamptgt3intack_clearf(1);
		
        // handles common timer target
        rwip_timer_co_handler();

        DBG_SWDIAG(IP_ISR, CO_TIMER, 0);DBG_CTR(24);
    }

    // SW interrupt
    if (irq_stat & IP_SWINTSTAT_BIT)
    {
        DBG_SWDIAG(IP_ISR, SWINT, 1);DBG_CTR(25);
        // Clear the interrupt
        ip_intack1_swintack_clearf(1);
		
        // call SW interrupt handler
        rwip_sw_int_handler();

        DBG_SWDIAG(IP_ISR, SWINT, 0);DBG_CTR(26);
    }

    // FIFO
    if (irq_stat & IP_FIFOINTSTAT_BIT) // FIFO interrupt
    {
        DBG_SWDIAG(IP_ISR, FIFOINT, 1);DBG_CTR(27);

        // Call scheduling programmer
        sch_prog_fifo_isr();

        // Ack FIFO interrupt
        ip_intack1_fifointack_clearf(1);

        DBG_SWDIAG(IP_ISR, FIFOINT, 0);DBG_CTR(28);
    }

    if (irq_stat & IP_SLPINTSTAT_BIT)
    {
        DBG_SWDIAG(IP_ISR, SLPINT, 1);DBG_CTR(29);

        // ack Sleep wakeup interrupt
        ip_intack1_slpintack_clearf(1);
				
        // Handle wake-up
        rwip_wakeup();
        DBG_SWDIAG(IP_ISR, SLPINT, 0);DBG_CTR(30);
    }

    // Encryption interrupt
    if (irq_stat & IP_CRYPTINTSTAT_BIT)
    {
        DBG_SWDIAG(IP_ISR, CRYPTINT, 1);DBG_CTR(31);

        ip_intack1_cryptintack_clearf(1);

        // call the crypto ISR handler
        rwip_crypt_isr_handler();

        DBG_SWDIAG(IP_ISR, CRYPTINT, 0);DBG_CTR(32);
    }

    // General purpose timer interrupt - half slot accuracy
    if (irq_stat & IP_FINETGTINTSTAT_BIT)
    {
        // Clear the interrupt
        ip_intack1_finetgtintack_clearf(1);

        // Finetgt unused

    }

    DBG_SWDIAG(ISR, RWIP, 0);DBG_CTR(33);
}

#if (BLE_EMB_PRESENT && BLE_ISO_PRESENT)
void rwip_bts_isr(void)
{
    #if (RW_DEBUG)
    // Check interrupt status and call the appropriate handlers
    uint32_t iso_int_stat = ip_isointstat_get();
    ASSERT_INFO(iso_int_stat == 0x1, iso_int_stat, 0);
    #endif // (RW_DEBUG)

    ASSERT_ERR(rwip_env.iso_timer.prog_nb > 0);

    // Increment current timer index
    rwip_env.iso_timer.curr_idx = CO_MOD(rwip_env.iso_timer.curr_idx + 1, RWIP_ISO_TIMER_FIFO_DEPTH);
    rwip_env.iso_timer.prog_nb -= 1;

    // If another timer
    if(rwip_env.iso_timer.prog_nb > 0)
    {
        uint32_t tgt_bts = rwip_env.iso_timer.tgt_bts[rwip_env.iso_timer.curr_idx];
        uint32_t current_bts = rwip_time_get().bts;
        int32_t timer_duration = (int32_t) (tgt_bts - current_bts);

        // Ensure that timer can be properly programmed
        if(timer_duration < RWIP_BTS_TIMER_MARGIN)
        {
            tgt_bts = current_bts + RWIP_BTS_TIMER_MARGIN;
        }

        // Program target timestamp
        ip_isotimertgt_setf(0, tgt_bts);
        // Prevent spurious interrupt
        ip_isointack_clearf(0x1);
        // Enable ISR
        ip_isogpiocntl_isogpiomsk_setf(0x1);
        ip_isointcntl_isointmsk_setf(0x1);
    }
    else
    {
        // Update ISR mask and ensure that no spurious interrupt will be triggered
        ip_isointcntl_isointmsk_setf(0);
        ip_isogpiocntl_isogpiomsk_setf(0);
        ip_isointack_clearf(0x1);
    }
}

void rwip_iso_timer_set(uint32_t tgt_bts)
{
    // Check if maximum number of timers is not reached
    if(rwip_env.iso_timer.prog_nb < RWIP_ISO_TIMER_FIFO_DEPTH)
    {
        // If first timer
        if(rwip_env.iso_timer.prog_nb == 0)
        {
            // load current time
            uint32_t current_bts    = rwip_time_get().bts;
            int32_t timer_duration = (int32_t) (tgt_bts - current_bts);

            // Ensure that timer can be properly programmed
            if(timer_duration < RWIP_BTS_TIMER_MARGIN)
            {
                tgt_bts = current_bts + RWIP_BTS_TIMER_MARGIN;
            }

            // Program target timestamp
            ip_isotimertgt_setf(0, tgt_bts);
            // Prevent spurious interrupt
            ip_isointack_clearf(0x1);
            // Enable ISR
            ip_isogpiocntl_isogpiomsk_setf(0x1);
            ip_isointcntl_isointmsk_setf(0x1);
        }

        // Store target timestamp
        rwip_env.iso_timer.tgt_bts[rwip_env.iso_timer.next_idx] = tgt_bts;

        // Increment next timer index
        rwip_env.iso_timer.next_idx = CO_MOD(rwip_env.iso_timer.next_idx + 1, RWIP_ISO_TIMER_FIFO_DEPTH);
        rwip_env.iso_timer.prog_nb += 1;
    }
    else
    {
        ASSERT_INFO(0, rwip_env.iso_timer.prog_nb, RWIP_ISO_TIMER_FIFO_DEPTH);
    }
}

void rwip_iso_timer_clear()
{
    // Update ISR mask and ensure that no spurious interrupt will be triggered
    ip_isointcntl_isointmsk_setf(0);
    ip_isogpiocntl_isogpiomsk_setf(0);
    ip_isointack_clearf(0x1);

    // Check if timer programmed
    if(rwip_env.iso_timer.prog_nb > 0)
    {
        rwip_env.iso_timer.prog_nb = 0;
        rwip_env.iso_timer.curr_idx = 0;
        rwip_env.iso_timer.next_idx = 0;
    }
}
#endif // (BLE_EMB_PRESENT && BLE_ISO_PRESENT)

#endif // (BLE_EMB_PRESENT || BT_EMB_PRESENT)

#if (BLE_EMB_PRESENT && BT_EMB_PRESENT)
void rwip_btdm_isr(void)
{
    DBG_SWDIAG(ISR, RWIP, 1);DBG_CTR(34);

    // Check BTDN interrupt status and call the appropriate handlers
    uint32_t irq_stat      = ip_intstat0_get();

    // Error interrupt
    if (irq_stat & IP_ERRORINTSTAT_BIT)
    {
        // Clear the interrupt
        ip_intack0_errorintack_clearf(1);

        ASSERT_INFO(0, ip_errortypestat_get(), 0);
    }

    DBG_SWDIAG(ISR, RWIP, 0);DBG_CTR(35);
}
#endif //(BLE_EMB_PRESENT && BT_EMB_PRESENT)


uint32_t rwip_bt_time_to_bts(uint32_t hs, uint16_t hus)
{

//    if(PATCH_FUN[RWIP_BT_TIME_TO_BTS_ID]){
//        return ((uint32_t (*)(uint32_t hs, uint16_t hus))PATCH_FUN[RWIP_BT_TIME_TO_BTS_ID])( hs,  hus);
//    }
    // compute time in half microseconds between last sampled time and BT time provided in parameters
    int32_t clk_diff_hus = CLK_DIFF(rwip_env.last_samp_time.hs, hs) * HALF_SLOT_SIZE;
    clk_diff_hus        += (int32_t)hus - (int32_t)rwip_env.last_samp_time.hus;

    // compute BTS time in microseconds
    return (rwip_env.last_samp_time.bts + (clk_diff_hus >> 1));
}


void rwip_bts_to_bt_time(uint32_t bts, uint32_t* p_hs, uint16_t* p_hus)
{

//    if(PATCH_FUN[RWIP_BTS_TO_BT_TIME_ID]){
//        ((void (*)(uint32_t bts, uint32_t* p_hs, uint16_t* p_hus))PATCH_FUN[RWIP_BTS_TO_BT_TIME_ID])( bts, * p_hs, * p_hus);
//        return;
//    }
    uint32_t clk_diff_hus;
    int32_t clk_diff_us = (int32_t) (bts - rwip_env.last_samp_time.bts);

    *p_hus = rwip_env.last_samp_time.hus;
    *p_hs  = rwip_env.last_samp_time.hs;

    // check if clock difference is positive or negative
    if(clk_diff_us > 0)
    {
        clk_diff_hus = (clk_diff_us << 1);
        *p_hus += CO_MOD(clk_diff_hus, HALF_SLOT_SIZE);
        *p_hs  += (clk_diff_hus / HALF_SLOT_SIZE);

        if(*p_hus >= HALF_SLOT_SIZE)
        {
            *p_hus -= HALF_SLOT_SIZE;
            *p_hs  += 1;
        }
    }
    else
    {
        uint32_t diff_hus;
        clk_diff_hus = (rwip_env.last_samp_time.bts - bts) << 1;
        diff_hus = CO_MOD(clk_diff_hus, HALF_SLOT_SIZE);

        if(*p_hus < diff_hus)
        {
            *p_hus += HALF_SLOT_SIZE;
            *p_hs  -= 1;
        }

        *p_hus -= diff_hus;
        *p_hs  -= (clk_diff_hus / HALF_SLOT_SIZE);
    }

    // wrap clock
    *p_hs = (*p_hs & RWIP_MAX_CLOCK_TIME);
}

void BLE_Handler(void)
{

    if(PATCH_FUN[BLE_HANDLER_ID]){
        ((void (*)(void))PATCH_FUN[BLE_HANDLER_ID])();
        return;
    }
    rwble_isr();
    rwip_isr();
}

///@} RW
