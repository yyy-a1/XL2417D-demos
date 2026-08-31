/**
****************************************************************************************
*
* @file lld_scan.c
*
* @brief LLD Scan source code
*
* Copyright (C) RivieraWaves 2009-2016
*
****************************************************************************************
*/

/**
 ****************************************************************************************
 * @addtogroup LLDSCAN
 * @ingroup LLD
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"         // stack configuration
#if (BLE_OBSERVER)

#include <string.h>

#include "co_utils.h"
#include "co_math.h"

#include "ke_mem.h"
#include "ke_task.h"             // kernel task management
#include "rwip.h"

#include "lld.h"                 // link driver API
#include "lld_int.h"             // link layer driver internal

#include "dbg.h"

#include "sch_arb.h"             // Scheduling Arbiter
#include "sch_prog.h"            // Scheduling Programmer
#include "sch_slice.h"           // Scheduling Slicer

#include "em_map.h"

#include "reg_blecore.h"         // BLE core registers
#include "reg_em_ble_cs.h"       // BLE EM Control Structure
#include "reg_em_ble_tx_desc.h"  // BLE EM TX descriptors
#include "reg_em_ble_rx_desc.h"  // BLE EM RX descriptors
#include "reg_em_ble_ral.h"      // BLE RAL structures
#include "reg_em_ble_wpal.h"     // BLE WL structures
#include "reg_em_et.h"           // EM Exchange Table

/*
 * DEFINES
 *****************************************************************************************
 */

/// Minimum scheduling delay threshold where SW tries to advance the schedule (in BT slots)
#define LLD_SCAN_EVT_DELAY_RESCHED_MIN        30

/// RX Threshold for scanning
#define LLD_SCAN_RX_THRESHOLD                 1

/// Scan Duration Units in usecs from standard N * 10 ms units
#define SCAN_DURATION_USECS(duration)        ((duration) * 10000)

/// Scan Period Units in usecs from standard N * 1.28 sec units
#define SCAN_PERIOD_USECS(period)         ((period) * 1280000)

/// Data status of extended advertising event - Incomplete, data discarded, report not generated
#define ADV_EVT_DATA_STATUS_DISCARDED           0xFF

/// Explicit flush
#define LLD_SCAN_RX_DATA_FLUSH      (HOST_ADV_DATA_LEN_MAX+1)

/// Bit field definition scanning PHYs
#define LLD_PHY_1M_POS            0
#define LLD_PHY_1M_BIT            0x01
#define LLD_PHY_CODED_POS         1
#define LLD_PHY_CODED_BIT         0x02

/*
 * Mapping of scan_id to phy_idx & evt_idx for lld_scan_evt_rx_params:
 *  SCAN_ID      PHY_IDX         EVT_IDX
 * -------------------------------------------------------
 *  0            PHY_1M          EVT_DFT
 *  1            PHY_CODED       EVT_DFT
 *  2            PHY_1M          EVT_AUX
 *  3            PHY_CODED       EVT_AUX
 *-------------------------------------------------------
 */
#define LLD_SCAN_ID_PHY_POS     0
#define LLD_SCAN_ID_PHY_BIT     0x01
#define LLD_SCAN_ID_EVT_POS     1
#define LLD_SCAN_ID_EVT_BIT     0x02

/// Number of SCAN events per PHY
#if (BLE_SCAN_EXT)
#define NUM_SCAN_EVTS                   (1)
#else //(BLE_SCAN_EXT)
#define NUM_SCAN_EVTS                   (2)
#endif // (BLE_SCAN_EXT)

/*
 * ENUMERATION DEFINITION
 *****************************************************************************************
 */

/// Scan event states
enum SCAN_EVT_STATE
{
    SCAN_EVT_WAIT,
    SCAN_EVT_ACTIVE,
    SCAN_EVT_TERM,
    SCAN_EVT_END,
};

/// Scan AUX PDU states
enum SCAN_AUX_STATE
{
    RX_ADV_EXT_IND = 0,
    RX_AUX_ADV_IND,
    RX_AUX_SCAN_RSP,
    RX_AUX_CHAIN_IND,
    RX_AUX_SYNC_IND,
};

/// Scan AUX offload modes
enum SCAN_OFFLOAD_MODE
{
    NO_AUX_OFFLOAD = 0,
    SW_CNTL_AUX_OFFLOAD,
    HW_CNTL_AUX_OFFLOAD,
};

/// Scan event types
enum SCAN_EVT_TYPE
{
    SCAN_EVT_DFT = 0,
    SCAN_EVT_AUX,
};

/*
 * CONSTANT DEFINITION
 ****************************************************************************************
 */

// /// Table indicating the max duration of an AUX_ADV_IND->AUX_SCAN_REQ->AUX_SCAN_RSP event (in us) depending on the PHY used
// const uint16_t lld_scan_max_aux_dur_tab[CO_RATE_MAX] =
// {
//     [CO_RATE_1MBPS  ]  = (PDU_1MBPS_LEN_US(0)   + BLE_IFS_DUR + PDU_1MBPS_LEN_US(PDU_SCAN_REQ_LEN)   + BLE_IFS_DUR + PDU_1MBPS_LEN_US(PDU_ADV_PAYLOAD_LEN_MAX)),
//     [CO_RATE_2MBPS  ]  = (PDU_2MBPS_LEN_US(0)   + BLE_IFS_DUR + PDU_2MBPS_LEN_US(PDU_SCAN_REQ_LEN)   + BLE_IFS_DUR + PDU_2MBPS_LEN_US(PDU_ADV_PAYLOAD_LEN_MAX)),
//     [CO_RATE_500KBPS]  = (PDU_500KBPS_LEN_US(0) + BLE_IFS_DUR + PDU_500KBPS_LEN_US(PDU_SCAN_REQ_LEN) + BLE_IFS_DUR + PDU_500KBPS_LEN_US(PDU_ADV_PAYLOAD_LEN_MAX)),
//     [CO_RATE_125KBPS]  = (PDU_125KBPS_LEN_US(0) + BLE_IFS_DUR + PDU_125KBPS_LEN_US(PDU_SCAN_REQ_LEN) + BLE_IFS_DUR + PDU_125KBPS_LEN_US(PDU_ADV_PAYLOAD_LEN_MAX)),
// };

// /// Table for mapping legacy PDU to event type
// const uint8_t lld_scan_map_legacy_pdu_to_evt_type[]={
//     [BLE_ADV_IND] = ADV_IND,
//     [BLE_ADV_DIRECT_IND] = ADV_DIRECT_IND,
//     [BLE_ADV_NONCONN_IND] = ADV_NONCONN_IND,
//     [BLE_SCAN_RSP] = SCAN_RSP_TO_ADV_IND,
//     [BLE_ADV_SCAN_IND] = ADV_SCAN_IND,
// };

/*
 * STRUCTURE DEFINITION
 *****************************************************************************************
 */

/// LLD SCAN RX event parameters structure
struct lld_scan_evt_params
{
    /// Pointer to aux scan event
    struct sch_arb_elt_tag evt;

    /// ADI of current receive chain
    uint16_t adi_data;

    /// Aggregate length of reception (bytes)
    uint16_t rx_chain_cnt_bytes;

    /// Chain packet count
    uint8_t rx_chain_cnt_pkt;

    /// Indicates offload software/hardware control (@see SCAN_OFFLOAD_MODE)
    uint8_t aux_offload;

    /// Next AUX packet (@see enum SCAN_AUX_STATE)
    uint8_t aux_state;

    /// Control Structure index
    uint8_t cs_idx;

    /// Scan activity state (@see enum  SCAN_EVT_STATE)
    uint8_t state;

    /// Index of the scan parameters
    uint8_t index;

    /// Packet count in this event
    uint8_t pkt_cnt;

    /// Periodic advertising filters CS enabled
    bool peradv_filt_en;

    /// Active extended advertising report information
    /*
     * Active extended advertising report information container:
     * - Accumulates advertising report info between adv_ext_ind & aux_adv_ind.
     * - Retains advertising report information for subsequent aux_scan_rsp and aux_chain_ind.
     */
    struct lld_adv_rep_ind ext_adv_rep_info;
};

/// LLD SCAN event parameters structure
struct lld_scan_env_params
{
    /// Scanning events
    struct lld_scan_evt_params evt[NUM_SCAN_EVTS];

    /// Scheduling information for next AUX channel
    struct lld_calc_aux_rx_out aux_rx_out;

    /// Remaining slots in current scan window (in 625us BT slots)
    uint32_t win_rem_slots;

    /// Event timestamp of the last time the event priority was updated in half-slots (312.5 us)
    uint32_t last_prio_upd_ts;

    /// Scan interval in slots (625 us)
    uint16_t intv;

    /// Scan window in slots (625 us)
    uint16_t win;

    /// Scanning type (0 = PHY_1M, 1 = PHY_CODED)
    uint8_t type;

    /// Rate information of primary scan (@see enum lld_rate)
    uint8_t rate;
};

/// LLD SCAN environment structure
struct lld_scan_env_tag
{
    /// Scanning event parameters
    struct lld_scan_env_params* params[MAX_SCAN_PHYS];

    /// End of scan (half slots)
    uint32_t scan_end_ts;

    /// Bit field of active scanning PHYs (bit 0: 1M | bit 1: coded)
    uint8_t scan_phys;

    ///Activity Identifier
    uint8_t act_id;

    /// BD Address of the local device
    struct bd_addr own_addr;

    /// Local address type
    uint8_t own_addr_type;

    /// Scan filter policy
    uint8_t filter_policy;

    /// RAL resolution enable
    uint8_t ral_resol_en;

    /// Extended scanning
    bool ext_scan;
};

/// LLD SYNC environment structure
struct lld_sync_env_tag
{
    ///  Activitiy Identifier
    uint8_t act_id;

    /// Filter Policy  (0x00 - Use parameters; 0x01 - Use periodic advertiser list)
    uint8_t filter_policy;

    /// Advertising SID indicated when starting sync without PAL
    uint8_t adv_sid;

    /// Advertising address type
    uint8_t adv_addr_type;

    /// Advertiser address
    struct bd_addr adv_addr;
};

/*
 * VARIABLE DEFINITION
 *****************************************************************************************
 */
#if (SCAN_PERFORMANCE)
/// LLD SCAN environment variable
extern struct lld_scan_env_tag* lld_scan_env;
  __RAM_CODE void rom_lld_scan_evt_start_cbk(struct sch_arb_elt_tag* evt)
{
    PATCH_FUN[LLD_SCAN_EVT_START_CBK_ID] = NULL;
    struct lld_scan_evt_params* scan_evt = (struct lld_scan_evt_params*) evt;
    static bool channel_37_flag = true;
    if(channel_37_flag){
        em_ble_hopcntl_pack(scan_evt->cs_idx, /*fhen*/ 0, /*hopsel*/ 0, /*hopint*/ 0, /*chidx*/ 37);
        channel_37_flag= false;
    }else{
        em_ble_hopcntl_pack(scan_evt->cs_idx, /*fhen*/ 0, /*hopsel*/ 0, /*hopint*/ 0, /*chidx*/ 38);
        channel_37_flag= true;
    }
    // // Set Rx/Tx threshold + rate
    // em_ble_thrcntl_ratecntl_pack(scan_evt->cs_idx, /*rxthr*/2, /*txthr*/0, /*auxrate*/0,
    //         /*rxrate*/0, /*txrate*/0);
    lld_scan_evt_start_cbk(evt);
    PATCH_FUN[LLD_SCAN_EVT_START_CBK_ID] = rom_lld_scan_evt_start_cbk;
    uint32_t value = readl(0x53020368) & ~(0x7<< 8);writel(0x53020368, value | (0x5 << 8));
}
#endif (SCAN_PERFORMANCE)

#endif // (BLE_OBSERVER)

///@} LLDSCAN
