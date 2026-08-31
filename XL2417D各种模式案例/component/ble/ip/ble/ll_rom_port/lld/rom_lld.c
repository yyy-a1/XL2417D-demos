/**
****************************************************************************************
*
* @file lld.c
*
* @brief LLD source code
*
* Copyright (C) RivieraWaves 2009-2016
*
****************************************************************************************
*/

/**
 ****************************************************************************************
 * @addtogroup LLD
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"          // stack configuration

#include <string.h>
#include "co_math.h"

#include "arch.h"
#include "rwip.h"

#include "lld.h"                  // link layer driver
#include "lld_int.h"              // link layer driver internal
#if (BLE_CIS || BLE_BIS)
#include "lld_int_iso.h"          // LLD Internal API for ISO
#endif // (BLE_CIS || BLE_BIS)
#include "ble_util_buf.h"         // BLE EM buffer management

#include "sch_alarm.h"            // Scheduling Alarm
#include "sch_arb.h"              // Scheduling Arbiter
#include "sch_prog.h"             // Scheduling Programmer
#include "sch_slice.h"            // Scheduling Slicer

#include "ke_mem.h"               // memory allocation
#include "ke_task.h"              // kernel task management

#include "em_map.h"

#include "reg_blecore.h"          // BLE core registers
#include "reg_em_ble_cs.h"        // BLE EM Control Structure
#include "reg_em_ble_tx_desc.h"   // BLE EM TX descriptors
#include "reg_em_ble_rx_desc.h"   // BLE EM RX descriptors
#include "reg_em_ble_rx_cte_desc.h" //  BLE EM RX CTE descriptors
#include "reg_em_ble_wpal.h"      // BLE EM White list private
#include "reg_em_ble_ral.h"       // BLE EM Resolving list
#include "reg_em_et.h"            // EM Exchange Table

/*
 * DEFINES
 *****************************************************************************************
 */

/*
 * STRUCTURE DEFINITION
 *****************************************************************************************
 */

/// LLD resolvable private addresses renewal event parameters structure
struct lld_rpa_renew_env_tag
{
    /// Event for scheduling
    struct sch_arb_elt_tag   evt;
    /// Alarm for the addresses renewal operation
    struct sch_alarm_tag     alarm;
};

///Access address generation structure
struct access_addr_gen
{
    /// random
    uint8_t intrand;
    /// index 1
    uint8_t ct1_idx;
    /// index 2
    uint8_t ct2_idx;
};

/*
 * CONSTANTS DEFINITION
 *****************************************************************************************
 */


/// Table for converting AUX PHY to rate (Warning: the coded PHY is converted to 125K by default)
 const uint8_t lld_aux_phy_to_rate[] =
{
    [AUX_PHY_1MBPS]  = CO_RATE_1MBPS   ,
    [AUX_PHY_2MBPS]  = CO_RATE_2MBPS   ,
    [AUX_PHY_CODED]  = CO_RATE_125KBPS ,
};

/*
 * VARIABLE DEFINITION
 *****************************************************************************************
 */



/*
 * LOCAL FUNCTIONS DECLARATION
 *****************************************************************************************
 */

/// Event for scheduling the resolvable private addresses renewal
 extern struct lld_rpa_renew_env_tag * lld_rpa_renew_env;

/// LLD environment variable
extern struct lld_env_tag lld_env;

/// Access address generation structure
extern struct access_addr_gen aa_gen;
/*
 * LOCAL FUNCTIONS DEFINITION
 *****************************************************************************************
 */


/*
 * EXPORTED FUNCTIONS DEFINITION
 *****************************************************************************************
 */

// void rom_lld_init(uint8_t init_type)
//{

//    // if(PATCH_FUN[LLD_INIT_ID]){
//    //     ((void (*)(uint8_t init_type))PATCH_FUN[LLD_INIT_ID])( init_type);
//    //     return;
//    // }
//    switch (init_type)
//    {
//        case RWIP_INIT:
//        {
//            // Do nothing
//        }
//        break;

//        case RWIP_RST:
//        {
//            // Reset/initialize RPA renew environment
//            if(init_type && (lld_rpa_renew_env != NULL))
//            {
//                ke_free(lld_rpa_renew_env);
//            }
//        }
//        // No break

//        case RWIP_1ST_RST:
//        {
//            uint8_t length;

//            // Initialize environment
//            memset(&lld_env, 0, sizeof(lld_env));

//            // Initialize channel map table and number of used channels
//            for (uint8_t i = 0; i < DATA_CHANNEL_NB; i++)
//            {
//                // All channels are enabled by default
//                lld_env.ch_map_tab[i] = i;
//            }
//            lld_env.nb_used_ch = DATA_CHANNEL_NB;

//            lld_rpa_renew_env = NULL;

//            // Initialize the maximum value of the local clock drift
//            length = PARAM_LEN_LPCLK_DRIFT;
//            if (rwip_param.get(PARAM_ID_LPCLK_DRIFT, &length, (uint8_t *) &lld_env.local_drift) != PARAM_OK)
//            {
//                // If no value is set in persistent storage, set the drift to 500 ppm (max value from BT spec)
//                lld_env.local_drift = BLE_MAX_DRIFT_SLEEP;
//            }

//            // Deduce & save the SCA from the drift
//            if (lld_env.local_drift < 21)
//                lld_env.local_sca = SCA_20PPM;
//            else if (lld_env.local_drift < 31)
//                lld_env.local_sca = SCA_30PPM;
//            else if (lld_env.local_drift < 51)
//                lld_env.local_sca = SCA_50PPM;
//            else if (lld_env.local_drift < 76)
//                lld_env.local_sca = SCA_75PPM;
//            else if (lld_env.local_drift < 101)
//                lld_env.local_sca = SCA_100PPM;
//            else if (lld_env.local_drift < 151)
//                lld_env.local_sca = SCA_150PPM;
//            else if (lld_env.local_drift < 251)
//                lld_env.local_sca = SCA_250PPM;
//            else
//                lld_env.local_sca = SCA_500PPM;
////            printf("lld_env.local_sca = %d \n", lld_env.local_sca);
//            // Initialize the maximum value of the local active clock drift
//            length = PARAM_LEN_ACTCLK_DRIFT;
//            if (rwip_param.get(PARAM_ID_ACTCLK_DRIFT, &length, (uint8_t *) &lld_env.local_drift_active) != PARAM_OK)
//            {
//                // If no value is set in persistent storage, set the drift to 50 ppm (max value from BT spec)
//                lld_env.local_drift_active = BLE_MAX_DRIFT_ACTIVE;
//            }

//            // Initialize the LE Coded PHY 500 Kbps selection (false: 125 Kbps, true: 500 Kbps), 125 Kbps by default
//            length = PARAM_LEN_LE_CODED_PHY_500;
//            rwip_param.get(PARAM_ID_LE_CODED_PHY_500, &length, (uint8_t *) &lld_env.le_coded_phy_500);

//            //the random byte used for incrementing is generated only once
//            aa_gen.intrand = co_rand_byte();
//            aa_gen.ct1_idx = 0;
//            aa_gen.ct2_idx = 0;

//            // Initialize default slave MD bit
//            length = PARAM_LEN_DFT_SLAVE_MD;
//            if (rwip_param.get(PARAM_ID_DFT_SLAVE_MD, &length, &lld_env.dft_slave_md) != PARAM_OK)
//            {
//                // Default MD set to 1 in order to receive master's ACK in the same event
//                lld_env.dft_slave_md = 1;
//            }
//        }
//        break;

//        default:
//        {
//            // Do nothing
//        }
//        break;
//    }

//    // Initialize BLE CORE + EM
//    lld_core_init(init_type);

//    #if(BLE_BROADCASTER)
//    // Initialize LE advertising driver
//    lld_adv_init(init_type);
//    // Initialize LE periodic advertising driver
//	#if (BLE_PER_ADV_PRESENT)
//    lld_per_adv_init(init_type);
//	#endif //BLE_PER_ADV_PRESENT
//	
//    #endif // (BLE_BROADCASTER)

//    #if(BLE_OBSERVER)
//    // Initialize LE scanning driver
//    lld_scan_init(init_type);
//    #if (BLE_PER_ADV_SYNC_PRESENT)
//    // Initialize LE periodic advertising Rx driver
//    lld_sync_init(init_type);
//    #endif // (BLE_PER_ADV_SYNC_PRESENT)
//    #endif // (BLE_OBSERVER)

//    #if(BLE_CENTRAL)
//    // Initialize LE initiating driver
//    lld_init_init(init_type);
//    #endif // (BLE_CENTRAL)
//#if (BLE_TEST_MODE_SUPPORT)
//    // Initialize LE Test mode driver
//    lld_test_init(init_type);
//#endif
//    #if (BLE_CENTRAL|| BLE_PERIPHERAL)
//    // Initialize LE Connection driver
//    lld_con_init(init_type);
//    #endif //(BLE_CENTRAL|| BLE_PERIPHERAL)

//    #if (BLE_CIS || BLE_BIS)
//    // Initialize ISO driver
//    lld_iso_init(init_type);
//    #endif //(BLE_CIS || BLE_BIS)

//    #if (BLE_ISO_PRESENT)
//    lld_isoal_init(init_type);
//    #endif // (BLE_ISO_PRESENT)
//}
