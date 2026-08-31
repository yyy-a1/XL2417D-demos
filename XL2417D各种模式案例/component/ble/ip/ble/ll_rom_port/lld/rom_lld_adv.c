/**
****************************************************************************************
*
* @file lld_adv.c
*
* @brief LLD Advertising source code
*
* Copyright (C) RivieraWaves 2009-2017
*
****************************************************************************************
*/

/**
 ****************************************************************************************
 * @addtogroup LLDADV
 * @ingroup LLD
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"         // stack configuration

#if (BLE_BROADCASTER)

#include <string.h>

#include "co_math.h"
#include "co_endian.h"
#include "ble_util.h"            // BLE utility functions

#include "ke_mem.h"
#include "ke_task.h"             // kernel task management
#include "rwip.h"

#include "lld.h"                 // link driver API
#include "lld_int.h"             // link layer driver internal

#include "llm.h"                 // link layer manager definitions

#include "em_map.h"
#include "dbg.h"

#include "sch_arb.h"             // Scheduling Arbiter
#include "sch_prog.h"            // Scheduling Programmer
#include "sch_slice.h"           // Scheduling Slicer

#include "reg_blecore.h"         // BLE core registers
#include "reg_em_ble_cs.h"       // BLE EM Control Structure
#include "reg_em_ble_tx_desc.h"  // BLE EM TX descriptors
#include "reg_em_ble_rx_desc.h"  // BLE EM RX descriptors
#include "reg_em_ble_ral.h"      // BLE EM Resolving list
#include "reg_em_et.h"           // EM Exchange Table
/*
 * DEFINES
 *****************************************************************************************
 */

/// MAX_RAND value used for advDelay (range of 0 ms to 10 ms so modulo 17 operation, value in slots)
#define LLD_ADV_MAX_RAND            17

/// MAX_RAND value used for advDelay when event is cancelled (range of 0 ms to 10 ms so modulo 17 operation, value in slots)
#define LLD_ADV_MAX_RAND_CANCEL     17

/// Maximum duration of high duty cycle advertising in slots (2048 slots, 1.28 s)
#define MAX_HDC_ADV_DUR             2048

/*
 * ENUMERATION DEFINITION
 *****************************************************************************************
 */

/// Advertising event states
enum ADV_EVT_STATE
{
    ADV_EVT_WAIT,
    ADV_EVT_ACTIVE,
    ADV_EVT_END,
};

/*
 * CONSTANT DEFINITION
 ****************************************************************************************
 */

/*
 * STRUCTURE DEFINITION
 *****************************************************************************************
 */

/// LLD ADV data structure
struct lld_adv_data_tag
{
    /// Advertising data buffer
    uint16_t adv_data_buf;

    /// Scan response data buffer
    uint16_t scan_rsp_data_buf;

    /// Advertising data length in bytes
    uint16_t adv_data_len;

    /// Scan response data length in bytes
    uint16_t scan_rsp_data_len;
};

/// LLD ADV environment structure
struct lld_adv_env_tag
{
    /// Advertising Scheduling Arbiter data
    struct sch_arb_elt_tag evt;

    /// Advertising data, used to update the advertising or scan response data in a safe manner
    struct lld_adv_data_tag data;

    /// BD Address of the peer device (only for directed advertising)
    struct bd_addr peer_addr;
#if (BLE_AUX_ADV_PRESENT)
    /// Advertising Scheduling Arbiter data for the aux event
    struct sch_arb_elt_tag aux_evt;
#endif // (BLE_AUX_ADV_PRESENT)
    /// Advertising timeout timestamp in half-slots (312.5 us) (indicates when the timeout occurs)
    uint32_t timeout_ts;

    /// Event timestamp of the last time the event priority was updated in half-slots (312.5 us)
    uint32_t last_prio_upd_ts;

    /// Aux event timestamp of the last time the aux event priority was updated in half-slots (312.5 us)
    uint32_t last_prio_upd_aux_ts;

    /// Advertising interval in slots (625 us) (only for low duty cycle advertising)
    uint32_t intv;
#if (BLE_PER_ADV_PRESENT)
    /// Periodic advertising interval in slots (625 us)
    uint32_t per_adv_intv;
#endif
    /// Total advertising duration in us
    uint32_t total_adv_dur_us;

    /// Duration of the AUX_ADV_IND PDU in us
    uint32_t aux_adv_ind_dur_us;

    /**
    * Advertising event properties
    * Bit number Parameter Description
    * 0          Connectable advertising
    * 1          Scannable advertising
    * 2          Directed advertising
    * 3          High Duty Cycle Directed Connectable advertising (<= 3.75 ms Advertising Interval)
    * 4          Use legacy advertising PDUs
    * 5          Omit advertiser's address from all PDUs ("anonymous advertising")
    * 6          Include TxPower in the extended header of the advertising PDU
    * All other bits Reserved for future use
    */
    uint16_t properties;

    /// AdvDataInfo (ADI) field
    uint16_t adi;

    /// Maximum number of extended advertising events
    uint16_t max_ext_adv_evt;

    /// AUX Offset value in AuxPtr field on primary advertising channels (units of 30 or 300 us)
    uint16_t prim_aux_offset;

    /// AUX Offset value in AuxPtr field on secondary advertising channels (units of 30 or 300 us)
    uint16_t sec_aux_offset;

    /// Current advertising data buffer
    uint16_t curr_adv_data_buf;

    /// Current scan response data buffer
    uint16_t curr_scan_rsp_data_buf;

    /// Current advertising data length (in octets)
    uint16_t curr_adv_data_len;

    /// Current scan response data length (in octets)
    uint16_t curr_scan_rsp_data_len;

    /// Extended advertising event count
    #if defined(CMD_TEST)
    uint16_t ext_adv_evt_cnt;
    #else 
    uint8_t ext_adv_evt_cnt;
    #endif 

    /// Activity identifier
    uint8_t act_id;

    /// Periodic advertising activity identifier
    uint8_t per_adv_id;

    /// state of the advertising mode (@see enum ADV_EVT_STATE)
    uint8_t state;

    /// Scan request notification enable
    uint8_t scan_req_notif_en;

    /**
     * Local address type
     * 0x00 Public Device Address (default)
     * 0x01 Random Device Address
     * 0x02 Controller generates Resolvable Private Address based on the local IRK from resolving list. If resolving
     *  list contains no matching entry, use public address.
     * 0x03 Controller generates Resolvable Private Address based on the local IRK from resolving list. If resolving
     *  list contains no matching entry, use random address from LE_Set_Random_Address.
     */
    uint8_t own_addr_type;

    /**
     * Peer address type (needed for directed advertising and by privacy for undirected advertising)
     * 0x00 Public Device Address (default) or Public Identity Address
     * 0x01 Random Device Address or Random (static) Identity Address
     * 0x02 - 0xFF Reserved for future use
     */
    uint8_t peer_addr_type;

    /// Advertising Tx power (in dBm)
    int8_t adv_tx_pwr;

    /// LLD primary advertising rate (@see enum lld_rate)
    uint8_t lld_prim_adv_rate;

    /// Secondary advertising max skip
    uint8_t sec_adv_max_skip;

    /// LLD secondary advertising rate (@see enum lld_rate)
    uint8_t lld_sec_adv_rate;

    /// Current auxiliary channel index
    uint8_t aux_ch_idx;

    /// Total number of Tx descriptors used
    uint8_t total_txdesc_count;

    /// Number of primary advertising channels used
    uint8_t prim_adv_ch_nb;

    /// Indicate whether sync info has to be updated
    bool sync_update;

    /// Indicate whether it is allowed to skip events
    bool skip_en;
};

/// Scan request structure
/*@TRACE*/
struct scan_req
{
    /// Scanner address
    struct bd_addr      scana;

    /// Advertiser address
    struct bd_addr      adva;
};

volatile uint8_t adv_evt_start = 0;
extern volatile uint8_t sv_lock;
#if (ADV_LOW_POWER)
#define  ADV_PREFETCH_TIME  (500)   //250us
extern  void lld_adv_frm_cbk(uint32_t timestamp, uint32_t dummy, uint8_t irq_type);

__RAM_CODE void rom_lld_adv_evt_start_cbk(struct sch_arb_elt_tag* evt)
{
    if(evt != NULL)
    {
        // Point to parameters
        struct lld_adv_env_tag* adv_par = (struct lld_adv_env_tag*) evt;
        uint8_t cs_idx = EM_BLE_CS_ACT_ID_TO_INDEX(adv_par->act_id);
        // Push the programming to SCH PROG
        struct sch_prog_params prog_par;
        prog_par.frm_cbk        = &lld_adv_frm_cbk;
        rwip_time_t cur  = rwip_time_get();
        // Add a margin to secure timer programming
        cur.hus += ADV_PREFETCH_TIME;
        if(cur.hus >= HALF_SLOT_SIZE)
        {
            cur.hus -= HALF_SLOT_SIZE;
            cur.hs = CLK_ADD_2(cur.hs, 1);
        }
        prog_par.time.hs        = cur.hs;;
        prog_par.time.hus       = cur.hus;
        prog_par.cs_idx         = cs_idx;
        prog_par.dummy          = cs_idx;
        prog_par.bandwidth      = evt->duration_min;
        prog_par.prio_1         = evt->current_prio;
        prog_par.prio_2         = 0;
        prog_par.prio_3         = rwip_priority[RWIP_PRIO_ADV_AUX_IDX].value;
        prog_par.pti_prio       = RW_BLE_PTI_PRIO_AUTO;
        prog_par.add.ble.ae_nps = 0;
        prog_par.add.ble.iso    = 0;
        prog_par.mode           = SCH_PROG_BLE;
        sch_prog_push(&prog_par);

        // Move state
        adv_par->state = ADV_EVT_ACTIVE;
        adv_evt_start = 1;
    }
    else
    {
        ASSERT_ERR(0);
    }
#if (ADV_EVENT_NOT_RUN_XIP ==1)
	sv_lock = 0;
    SCB->ICSR |= 0x10000000;
#endif // (ADV_EVENT_NOT_RUN_XIP ==1)
}
#else
__RAM_CODE void rom_lld_adv_evt_start_cbk(struct sch_arb_elt_tag* evt)
{
    adv_evt_start = 1;
    PATCH_FUN[LLD_ADV_EVT_START_CBK_ID] = NULL;
    lld_adv_evt_start_cbk(evt);
    PATCH_FUN[LLD_ADV_EVT_START_CBK_ID] = rom_lld_adv_evt_start_cbk;
#if (ADV_EVENT_NOT_RUN_XIP ==1)
	sv_lock = 0;
    SCB->ICSR |= 0x10000000;
#endif // (ADV_EVENT_NOT_RUN_XIP ==1)
}
#endif // (ADV_LOW_POWER)

__RAM_CODE void rom_lld_adv_frm_isr(uint8_t act_id, uint32_t timestamp, bool abort)
{
    adv_evt_start = 0;
    PATCH_FUN[LLD_ADV_FRM_ISR_ID] = NULL;
	timestamp+=4;
    lld_adv_frm_isr(act_id,timestamp,abort);
    PATCH_FUN[LLD_ADV_FRM_ISR_ID] = rom_lld_adv_frm_isr;
    #if (CONN_OPTIMIZE_0x3E)
    uint32_t value = readl(0x53020368) & ~(0x7<< 8);writel(0x53020368, value | (0x7 << 8));
    writel(0x5302204C, 75<<8|64); //rf_delay_ctrl
    writel(0x53022048, ((32 << 8) | 68));
    #endif // (CONN_OPTIMIZE_0x3E)
#if (ADV_EVENT_NOT_RUN_XIP ==1)
	sv_lock = 1;
#endif // (ADV_EVENT_NOT_RUN_XIP ==1)
}

#endif // (BLE_BROADCASTER)
///@} LLDADV
