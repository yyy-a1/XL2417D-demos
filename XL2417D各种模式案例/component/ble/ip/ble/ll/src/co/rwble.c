/**
****************************************************************************************
*
* @file rwble.c
*
* @brief RWBLE core interrupt handler
*
* Copyright (C) RivieraWaves 2009-2016
*
****************************************************************************************
*/

/**
 ****************************************************************************************
 * @addtogroup ROOT
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"      // stack configuration

#include <string.h>           // for mem* functions
#include "co_version.h"
#include "co_math.h"
#include "rwble.h"            // BLE API definition
#include "rwip.h"             // stack main module

#include "ble_util_buf.h"     // BLE EM buffer management
#include "lld.h"              // link layer driver definition
#include "llc.h"              // link layer controller definition
#include "llm.h"              // link layer manager definition

#if (BLE_ISO_PRESENT)
#include "lli.h"              // Link Layer ISO definition
#endif // (BLE_ISO_PRESENT)

#include "ke_event.h"         // kernel event definition

#include "sch_arb.h"          // Scheduling Arbiter
#include "sch_prog.h"         // Scheduling Programmer

#include "dbg.h"              // debug definitions

#include "reg_blecore.h"      // BLE Core registers


/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * STRUCTURE DEFINITIONS
 ****************************************************************************************
 */

/*
 * LOCAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */


/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

/*
 * EXPORTED FUNCTION DEFINITIONS
 ****************************************************************************************
 */

void rwble_init(uint8_t init_type)
{
    if(PATCH_FUN[RWBLE_INIT_ID]){
        ((void (*)(uint8_t init_type))PATCH_FUN[RWBLE_INIT_ID])( init_type);
        return;
    }
    if(!init_type)
    {
        uint32_t seed;
        #if (HCI_TEST_NO_IP)
        rwip_time_t current_time ;//= rwip_time_get();
        #else
        rwip_time_t current_time = rwip_time_get();
        #endif
        seed =  current_time.hs;
        seed += current_time.hus;

        //Init the random seed
        co_random_init(seed);
    }
    // Initialize buffer management system
    ble_util_buf_init(init_type);

    // LLD block does nothing at IP INIT state
    if (init_type)
    {
        // Initialize the Link Layer Driver
        #if (!HCI_TEST_NO_IP)
        lld_init(init_type);
        #endif
    }
    #if(BLE_CENTRAL || BLE_PERIPHERAL)
    // Initialize the Link Layer Controller
    llc_init(init_type);
    #endif // (BLE_CENTRAL || BLE_PERIPHERAL)
    // Initialize the Link Layer Manager
    #if (ROM_ENV_ENABLE)
    rom_env.llm_init(init_type);
    #else // (ROM_ENV_ENABLE)
    llm_init(init_type);
    #endif // (ROM_ENV_ENABLE)

    #if (BLE_ISO_PRESENT)
    // Initialize the Link Layer ISO
    lli_init(init_type);
    #endif // (BLE_ISO_PRESENT)
}

#if BT_DUAL_MODE
bool rwble_activity_ongoing_check(void)
{
    // check that a BLE activity is ongoing (advertising, scan, initiating, connection)
    return llm_activity_ongoing_check();
}
#endif //BT_DUAL_MODE

__BLEIRQ void rwble_isr(void)
{
    if(PATCH_FUN[RWBLE_ISR_ID]){
        ((void (*)(void))PATCH_FUN[RWBLE_ISR_ID])();
        return;
    }
    DBG_SWDIAG(ISR, BLE, 1);DBG_CTR(76);

    // Loop until no more interrupts have to be handled
    while (1)
    {
        // Check BLE interrupt status and call the appropriate handlers
        uint32_t irq_stat      = ble_intstat0_get();
		
        if (irq_stat == 0)
            break;

        #if (BLE_BIS | BLE_CIS)
        // Hopping scheme computation
        if (irq_stat & BLE_HOPINTACK_BIT)
        {
            // Clear the interrupt
            ble_intack0_hopintack_clearf(1);

            // Handle end of hopping HW accelerator
            lld_iso_hop_accel_isr();
        }
        #endif // (BLE_BIS | BLE_CIS)

        // Error interrupt
        if (irq_stat & BLE_ERRORINTSTAT_BIT)
        {
            // Clear the interrupt
            ble_intack0_errorintack_clearf(1);
            rom_env.ip_err_handler(ble_errortypestat_get());
            ASSERT_INFO(0, ble_errortypestat_get(), (ble_errortypestat_get()>>16));
        }
    }

    DBG_SWDIAG(ISR, BLE, 0);DBG_CTR(77);
}

///@} RWBTINT
