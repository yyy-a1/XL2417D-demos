/**
****************************************************************************************
*
* @file lld_con.c
*
* @brief LLD Connection source code
*
* Copyright (C) RivieraWaves 2009-2016
*
****************************************************************************************
*/

/**
 ****************************************************************************************
 * @addtogroup LLDCON
 * @ingroup LLD
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"               // stack configuration
#if(BLE_CENTRAL || BLE_PERIPHERAL)

#include <string.h>

#include "co_math.h"
#include "ble_util.h"                  // BLE utility functions

#include "ke_mem.h"
#include "ke_task.h"                   // kernel task management
#include "rwip.h"

#include "lld.h"                       // link driver API
#include "lld_int.h"                   // link layer driver internal

#include "dbg.h"

#include "sch_arb.h"                   // Scheduling Arbiter
#include "sch_prog.h"                  // Scheduling Programmer
#include "sch_slice.h"                 // Scheduling Slicer

#include "reg_blecore.h"               // BLE core registers
#include "reg_em_ble_cs.h"             // BLE EM Control Structure
#include "reg_em_ble_tx_desc.h"        // BLE EM TX descriptors
#include "reg_em_ble_rx_desc.h"        // BLE EM RX descriptors
#if BLE_CON_CTE_REQ
#include "reg_em_ble_rx_cte_desc.h"    // BLE EM RX CTE descriptors
#endif // BLE_CON_CTE_REQ

#if (BLE_ISO_MODE_0)
#include "arch.h"                      // platform definition
#include "data_path.h"                 // Isochronous data path
#include "ble_util_buf.h"          // BLE ISO Descriptor management
#include "reg_em_ble_tx_iso_desc.h"    // BLE EM TX ISO descriptors
#include "reg_em_ble_rx_iso_desc.h"    // BLE EM RX ISO descriptors
#include "reg_em_ble_rx_iso_buf.h"     // BLE EM RX ISO buffer
#endif //(BLE_ISO_MODE_0)

#if (BLE_CIS)
#include "lld_int_iso.h"               // CIS specific definitions
#endif // (BLE_CIS)
/*
 * DEFINES
 *****************************************************************************************
 */


/// RX Threshold for connection
#define LLD_CON_RX_THRESHOLD                    1
#define LLD_CON_TX_THRESHOLD                    1

/// LLD connection event duration min default (in us)
#define LLD_CON_EVT_DUR_MIN_DFT                 (2*SLOT_SIZE)

/// LLD connection wait state before counting connection events for power control
#define LLD_CON_PWR_CTRL_EVT_CNT_WAIT     0xFF

#if (BLE_ISO_MODE_0)
/// Define number of ISO TX descriptors and buffers per AM0 channel
#define BLE_NB_TX_ISO_DESC_BUF_PER_AM0_CHAN (1)
/// Define number of ISO RX descriptors and buffers per AM0 channel
#define BLE_NB_RX_ISO_DESC_BUF_PER_AM0_CHAN (1)
#endif //(BLE_ISO_MODE_0)

/*
 * ENUMERATION DEFINITION
 *****************************************************************************************
 */

/// Type of the instant-related procedure
enum INSTANT_PROC_TYPE
{
    INSTANT_PROC_NO_PROC,
    INSTANT_PROC_CON_PAR_UPD,
    INSTANT_PROC_CH_MAP_UPD,
    INSTANT_PROC_PHY_UPD,
};

/// Connection event states
enum CON_EVT_STATE
{
    CON_EVT_WAIT,
    CON_EVT_ACTIVE,
    CON_EVT_END,
};


/// Connection information bit field
///
///   15   14   13   12   11   10    9    8    7   6     5    4    3    2    1    0
/// +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
/// |    |    |S_TX|MICU|MICL|NESN|HSEL|SYNC|MIC |TX_E|RX_E|TX_F|TX_T|RX_T|ESTB|ROLE|
/// +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
///
enum lld_con_fields
{
    /// Connection role (Master: 0, Slave: 1)
    LLD_CON_ROLE_LSB             = 0,
    LLD_CON_ROLE_MASK            = 0x0001,

    /// Boolean indicating whether the connection is established (true) or not (false)
    LLD_CON_ESTABLISHED_POS      = 1,
    LLD_CON_ESTABLISHED_BIT      = 0x0002,

    /// Boolean indicating whether Rx traffic has been received
    LLD_CON_RX_TRAFFIC_POS       = 2,
    LLD_CON_RX_TRAFFIC_BIT       = 0x0004,

    /// Boolean indicating whether there is Tx traffic to be transmitted
    LLD_CON_TX_TRAFFIC_POS       = 3,
    LLD_CON_TX_TRAFFIC_BIT       = 0x0008,

    /// TX flow ON/OFF
    LLD_CON_TX_FLOW_POS          = 4,
    LLD_CON_TX_FLOW_BIT          = 0x0010,

    /// Boolean indicating whether Rx traffic is encrypted
    LLD_CON_RX_ENCRYPT_POS       = 5,
    LLD_CON_RX_ENCRYPT_BIT       = 0x0020,

    /// Boolean indicating whether Tx traffic is encrypted
    LLD_CON_TX_ENCRYPT_POS       = 6,
    LLD_CON_TX_ENCRYPT_BIT       = 0x0040,

    /// Boolean indicating that MIC Failure has been detected
    LLD_CON_MIC_FAILURE_POS      = 7,
    LLD_CON_MIC_FAILURE_BIT      = 0x0080,

    /// Boolean indicating that Sync detected on event
    LLD_CON_EVT_SYNC_POS         = 8,
    LLD_CON_EVT_SYNC_BIT         = 0x0100,

    /// Hopping Selection 1 (legacy hopping) enabled
    LLD_CON_HOP_SEL_1_POS         = 9,
    LLD_CON_HOP_SEL_1_BIT         = 0x0200,

    /// Boolean indicating whether a packet from the master has been received with the NESN set to one (used for slave latency)
    LLD_CON_RX_NESN_1_POS         = 10,
    LLD_CON_RX_NESN_1_BIT         = 0x0400,

    #if (BLE_ISO_MODE_0)
    /// Indicate that MIC Less encryption shall be used next time encryption is started
    LLD_CON_MIC_LESS_POS          = 11,
    LLD_CON_MIC_LESS_BIT          = 0x0800,

    /// MIC LESS Encryption used
    LLD_CON_MIC_LESS_USED_POS     = 12,
    LLD_CON_MIC_LESS_USED_BIT     = 0x1000,
    #endif //(BLE_ISO_MODE_0)

    /// Slave transmits a single packet per connection event (used for slave only)
    LLD_CON_SINGLE_TX_POS         = 13,
    LLD_CON_SINGLE_TX_BIT         = 0x2000,
};

#if (BLE_ISO_MODE_0)
/// Audio Toggling Information
enum audio_tog
{
    /// Event buffer toggling
    AUDIO_EVT_TOG_BIT = 0x01,
    AUDIO_EVT_TOG_POS = 0,
};
#endif //(BLE_ISO_MODE_0)

/*
 * STRUCTURE DEFINITION
 *****************************************************************************************
 */

/// New parameters for connection parameter update procedure
struct lld_instant_proc_new_par_con_par_upd
{
    /// Interval in half-slots
    uint32_t interval;
    /// Timeout in half-slots
    uint32_t timeout;
    /// Window offset in half-slots
    uint16_t win_off;
    /// Slave latency
    uint16_t latency;
    /// Window size in half-slots
    uint16_t win_size;
    /// Indicates whether the parameters have been updated or not
    bool params_updated;
    /// Indicates whether the procedure is complete or not
    bool complete;
};

/// New parameters for channel map update procedure
struct lld_instant_proc_new_par_ch_map_upd
{
    /// New channel map
    struct le_chnl_map map;
};

/// New parameters for physical layer update procedure
struct lld_instant_proc_new_par_phy_upd
{
    /// Transmit rate to be set (@see enum lld_rate)
    uint8_t tx_rate;
    /// Receive rate to be set (@see enum lld_rate)
    uint8_t rx_rate;
};

/// Union for storing the update information for any procedure
union lld_instant_proc_new_par
{
    struct lld_instant_proc_new_par_con_par_upd  con_par;
    struct lld_instant_proc_new_par_ch_map_upd   ch_map;
    struct lld_instant_proc_new_par_phy_upd      phy;
};

/// Parameters update information
struct lld_instant_proc_info
{
    /// Data associated with procedure
    union lld_instant_proc_new_par data;

    /// Instant when the new parameter apply (compared to connection event counter)
    uint16_t instant;

    /**
     * Type of update procedure:
     *    - 0: No update ongoing
     *    - 1: Connection parameter update
     *    - 2: Channel map update
     *    - 3: Physical layer update
     */
    uint8_t type;
};


#if (BLE_ISO_MODE_0)

/// Isochronous Mode 0 data management structure
struct lld_am0_data
{
    /// Index of next ISO descriptor or buffer in use - in descs_idx and bufs_idx arrays
    uint8_t                          curr_iso_idx;
    /// PDU size (Range 0x00-0xFB) (in bytes)
    uint8_t                          pdu_size;
    /// Number of Buffer
    uint8_t                          buf_nb;
    /// Array of used ISO descriptors
    uint8_t                          iso_descs_idx[BLE_NB_TX_ISO_DESC_BUF_PER_AM0_CHAN];
    /// Array of used ISO buffers
    uint8_t                          iso_bufs_idx[BLE_NB_RX_ISO_DESC_BUF_PER_AM0_CHAN];
};

/// Isochronous Mode 0 information structure
struct lld_con_am0_info
{
    // -- Data information
    /// Transmission Data information
    struct lld_am0_data              tx;
    /// Reception Data information
    struct lld_am0_data              rx;

    /// Isochronous channel
    uint8_t channel;

    /// Anchor timestamp - BTS (in us)
    uint32_t                    anchor_bts;

    /// Indicate TX isr triggered for transmitted payload
    bool tx_isr_done;
    /// Indicate RX isr triggered for payload reception
    bool rx_isr_done;

    /**
     * Event counter parity, used for selecting primary or reTx
     *    * 0: even values -> primary | odd values -> reTx
     *    * 1: even values -> reTx    | odd values -> primary
     */
    uint8_t evt_parity;

    /// Indicate the prestart of the audio slave link
    bool prestart;
    /// Indicate the audio link is enabled
    bool enable;
    /// Indicate the audio event is successful
    bool success;
    /// Indicate that buffer must be reloaded (first instant they will be used)
    bool reload_buffer;
};
#endif //(BLE_ISO_MODE_0)

/// LLD Connection environment structure
struct lld_con_env_tag
{
    /// Connection Scheduling Arbiter data
    struct sch_arb_elt_tag       evt;

    /// LLCP TX element
    struct ble_em_llcp_buf_elt*  llcp_tx;
    /// ACL TX queue
    struct co_list               queue_acl_tx;
    /// Current buffer element processing in queue
    struct ble_em_acl_buf_elt*   curr_buf_elt;

    /// Connection update procedure information
    struct lld_instant_proc_info instant_proc;

    #if (BLE_ISO_MODE_0)
    /// Isochronous Mode 0 information structure
    struct lld_con_am0_info      am0;
    #endif //(BLE_ISO_MODE_0)

    /// Next event timestamp (corresponding to the middle of the sync window when slave)
    uint32_t                     next_ts;
    /// Scheduled RX window size (in half-us)
    uint32_t                     sync_win_size;

    /// Value of CLKN when the last sync was detected
    uint32_t                     last_sync_ts;

    /// Timestamp (in half-slots) of the last connection anchor point where sync was detected
    uint32_t                     anchor_ts;

    #if (BLE_CIS)
    /// Accumulation of delta value between expected sync time and the real sync time (in half us)
    int32_t                      sync_drift_acc;
    #endif // (BLE_CIS)

    /// Value of CLKN when the last correct CRC packet is received
    uint32_t                     last_crc_ok_ts;

    /// Default event duration, for a single packet exchange, considering maximum data payloads (in half-us)
    uint32_t                     duration_min;

    /// Window offset in half-slots
    uint32_t                     winoffset;
    /// Interval in half-slots
    uint32_t                     interval;
    /// Timeout in half-slots
    uint32_t                     timeout;

    /// Next event bit offset (in half-us)
    int16_t                      next_bit_off;

    /// Value of bit offset when the last sync was detected
    int16_t                      last_sync_bit_off;
    /// Window size in half-slots
    uint16_t                     winsize;
    /// Latency
    uint16_t                     latency;
    /// Event duration, used only for slave, when Host has indicated the preferred duration (N * 0.625 ms)
    uint16_t                     evt_duration;

    /// Master Sleep clock accuracy (in ppm, only for slave)
    uint16_t                     master_sca;

    /// Connection event counter
    uint16_t                     evt_cnt;

    /// Amount by which the connection event counter should be incremented
    uint16_t                     evt_inc;

    /// Value of the connection event counter when the last sync was detected
    uint16_t                     last_sync_evt_cnt;

    /// Last channel index set in the control structure
    uint16_t                     last_cs_ch_idx;

    /// Length of data remaining to transmit from the current buffer
    uint16_t                     rem_data_len;
    /// Link information bit field (@see enum lld_con_fields)
    uint16_t                     link_info;

    ///  Maximum effective transmit size (in bytes)
    uint16_t                     eff_tx_octets;
    ///  Maximum effective transmit time (in us)
    uint16_t                     eff_tx_time;

    ///  Maximum effective receive size (in bytes)
    uint16_t                     eff_rx_octets;
    ///  Maximum effective receive time (in us)
    uint16_t                     eff_rx_time;

    #if BLE_PWR_CTRL
    /// Path loss minimum event count (in connection intervals)
    uint16_t                    path_loss_evt_min;
    /// Path loss event count (in connection intervals)
    uint16_t                    path_loss_evt_cnt;
    #endif // BLE_PWR_CTRL

    /// Maximum number of bytes that can be transmitted in data payload
    uint8_t                      max_tx_len;

    /// Hopping increment (random value in the range of 5 to 16)
    uint8_t                      hop_inc;
    /// Link identifier
    uint8_t                      link_id;
    /// Connection event state
    uint8_t                      state;
    /// Index of TX descriptor currently used by HW [0:N-1]
    uint8_t                      txdesc_index_hw;
    /// Index of TX descriptor currently used by SW [0:N-1]
    uint8_t                      txdesc_index_sw;
    /// Number of prepared TX descriptors [0:N]
    uint8_t                      txdesc_cnt;

    /// Rate used for reception (@see enum lld_rate)
    uint8_t                      rx_rate;
    /// Rate used for transmission (@see enum lld_rate)
    uint8_t                      tx_rate;

    /// Last RSSI value received in dBm
    int8_t                       last_rssi;

    #if BLE_PWR_CTRL
    /// Current transmit power level for each PHY (power table index)
    uint8_t                      tx_pwr_lvl[CO_RATE_MAX];
    /// Current remote transmit power for each PHY (dBm, or otherwise BLE_PWR_UNKNOWN)
    uint8_t                      remote_tx_pwr[CO_RATE_MAX];
    /// Current remote transmit power flags for each PHY (see @enum pwr_ctrl_flags)
    uint8_t                      remote_tx_pwr_flags[CO_RATE_MAX];
    /// Averaged RSSI value received in dBm for each PHY
    int8_t                       av_rssi[CO_RATE_MAX];
    /// Power control event count (in connection intervals)
    uint8_t                      tx_pwr_evt_cnt;
    /// Path loss monitoring enable
    bool                         path_loss_monitoring;
    /// Path loss high threshold (dBm)
    uint8_t                      path_loss_hi_thr;
    /// Path loss high hysteresis  (dBm)
    uint8_t                      path_loss_hi_hyst;
    /// Path loss low threshold (dBm)
    uint8_t                      path_loss_lo_thr;
    /// Path loss low hysteresis (dBm)
    uint8_t                      path_loss_lo_hyst;
    /// Path loss zone - active zone (@see enum le_path_loss_zone)
    uint8_t                      path_loss_zone;
    /// Path loss zone - new zone (@see enum le_path_loss_zone)
    uint8_t                      new_path_loss_zone;
    #endif // BLE_PWR_CTRL

    /// Boolean indicating whether slave latency has been applied
    bool                         latency_applied;

    #if BLE_CON_CTE_RSP
    /**
     * CTE length
     * 0x00 No Constant Tone Extension
     * 0x02 - 0x14 Length of the Constant Tone Extension in 8 us units
     * All other values Reserved for future use
     */
    uint8_t cte_len;

    /**
     * CTE type
     * 0x00 AoA Constant Tone Extension
     * 0x01 AoD Constant Tone Extension with 1 us slots
     * 0x02 AoD Constant Tone Extension with 2 us slots
     * All other values Reserved for future use
     */
    uint8_t cte_type;
    #endif // BLE_CON_CTE_RSP
};


/*
 * CONSTANTS DEFINITION
 *****************************************************************************************
 */

/// Table indicating the duration of the CONNECT_REQ packet (in us) depending on the PHY used
const uint16_t connect_req_dur_tab[] =
{
    [CO_RATE_1MBPS  ]  = 352  , // (1+4+(2+34)+3)*8 = 44*8 = 352
    [CO_RATE_2MBPS  ]  = 180  , // (2+4+(2+34)+3)*4 = 45*4 = 180
    [CO_RATE_125KBPS]  = 2896 , // 80+256+16+24+(2+34)*8*8+24*8+3*8 = 2896
    [CO_RATE_500KBPS]  = 1006 , // 80+256+16+24+(2+34)*8*2+24*2+3*2 = 1006
};

/// Table indicating the duration (in us) of 1 byte
const uint16_t byte_tx_time[] =
{
    [CO_RATE_1MBPS  ]  = 8  ,
    [CO_RATE_2MBPS  ]  = 4  ,
    [CO_RATE_125KBPS]  = 64 ,
    [CO_RATE_500KBPS]  = 16 ,
};

/// Table indicating the duration (in us) of transmitting the fixed part of a LE data packet without MIC (preamble, access code, header, CRC)
const uint16_t fixed_tx_time[] =
{
    // 1Mbps => Pr:8 + AA:32 + Hdr:16 + CRC:24
    [CO_RATE_1MBPS  ]  = 80  ,
    // 2Mbps => Pr:8 + AA:16 + Hdr:8 + CRC:12
    [CO_RATE_2MBPS  ]  = 44  ,
    // 125kbps => Pr:80 + AA:256 + CI:16 + TERM1:24 + Hdr:128 + CRC:192 + TERM2:24
    [CO_RATE_125KBPS]  = 720 ,
    // 500kbps => Pr:80 + AA:256 + CI:16 + TERM1:24 + Hdr:32 + CRC:48 + TERM2:6
    [CO_RATE_500KBPS]  = 462 ,
};

/*
 * VARIABLE DEFINITION
 *****************************************************************************************
 */

/// LLD Connection environment variable
extern struct lld_con_env_tag* lld_con_env[BLE_ACTIVITY_MAX];

/*
 * LOCAL FUNCTIONS DECLARATION
 *****************************************************************************************
 */

 void lld_con_frm_cbk(uint32_t timestamp, uint32_t dummy, uint8_t irq_type);
 void lld_con_tx_prog(uint8_t link_id);

/*
 * LOCAL FUNCTIONS DEFINITION
 *****************************************************************************************
 */
uint16_t latency_temp_value=0;
uint16_t latency_is_disable = 0; // latency status.
#if (CONFIG_XMBOX_RC)
uint16_t xm_box_latency = 0;
#endif

uint16_t latency_record = 0;
#if (NOT_DISCONN_WITH_LATENCY)
uint16_t count_per_evt = 0;
uint16_t retry_times = 0;
uint16_t monitor_start_cnt = 0;
uint16_t monitor_end_cnt = 0;
uint16_t old_recv_cnt = 0;
uint16_t cur_recv_cnt = 0;
#endif // (NOT_DISCONN_WITH_LATENCY)

#define MAX_LOST_CNT (3)
void rom_lld_disable_latency(uint8_t conidx)
{
	extern uint16_t gapc_get_conhdl(uint8_t conidx);

	struct lld_con_env_tag* con_par = lld_con_env[gapc_get_conhdl(conidx)];

	// rom_env.stack_printf("disable,latency=%d\n",con_par->latency);

	if(con_par->latency>0)
	{
		latency_is_disable = 1;
		latency_temp_value = con_par->latency;
		con_par->latency = 0;
	}
}
// After disconnecting the connection latency needs to be cleared.
void rom_lld_clear_latency_after_disc(uint8_t conidx)
{
    extern uint16_t gapc_get_conhdl(uint8_t conidx);
    struct lld_con_env_tag* con_par = lld_con_env[gapc_get_conhdl(conidx)];

    latency_is_disable = 0;
    latency_temp_value = 0;
    con_par->latency = 0;

    #if (CONFIG_XMBOX_RC)
    xm_box_latency = 0;
    #endif
#if (NOT_DISCONN_WITH_LATENCY)
    latency_record = 0;
#endif // (NOT_DISCONN_WITH_LATENCY)
}

void rom_lld_enable_latency(uint8_t conidx)
{
	extern uint16_t gapc_get_conhdl(uint8_t conidx);

	struct lld_con_env_tag* con_par = lld_con_env[gapc_get_conhdl(conidx)];

	#if (CONFIG_XMBOX_RC)
	if (latency_temp_value != xm_box_latency) {
		if (con_par->latency_applied) {
			latency_temp_value = 74;
		}
	}
	#endif
	if(latency_temp_value != 0)
	{
		con_par->latency = latency_temp_value;
		latency_temp_value = 0;
		latency_is_disable = 0;
	}
#if (NOT_DISCONN_WITH_LATENCY)
    monitor_start_cnt = con_par->evt_cnt;
    monitor_end_cnt = monitor_start_cnt;
    old_recv_cnt =    monitor_start_cnt;
    cur_recv_cnt =    monitor_start_cnt;
#endif // (NOT_DISCONN_WITH_LATENCY)
}


volatile uint8_t evt_start = 0;
volatile uint8_t sv_lock = 0;
volatile uint8_t sv_txlen = 0;
__RAM_CODE void rom_lld_con_rx(uint8_t link_id, uint32_t timestamp)
{
   // Point to parameters
    struct lld_con_env_tag* con_par = lld_con_env[link_id];
#if (CONN_EVENT_NOT_RUN_XIP == 0)
    uint8_t txdesc_idx = EM_BLE_TXDESC_INDEX(con_par->link_id, con_par->txdesc_index_hw);
    if(em_ble_txcntl_txdone_getf(txdesc_idx) == 0){
        sv_txlen = em_ble_txphce_txlen_getf(txdesc_idx);
    }else{
        sv_txlen = 0;
    }
#endif // (CONN_EVENT_NOT_RUN_XIP == 0)

   // Indicate no Rx traffic by default
   SETB(con_par->link_info, LLD_CON_RX_TRAFFIC, false);

   // Check if a packet has been received
   while (lld_rxdesc_check(EM_BLE_CS_ACT_ID_TO_INDEX(link_id)))
   {
       uint8_t rxdesc_idx = lld_env.curr_rxdesc_index;

       // Retrieve RX status
       uint16_t rxstat = em_ble_rxstatce_get(rxdesc_idx);

       uint16_t rxphce = em_ble_rxphce_get(rxdesc_idx);
       uint8_t rxllid = (rxphce & EM_BLE_RXLLID_MASK) >> EM_BLE_RXLLID_LSB;
       uint16_t rxchass = em_ble_rxchass_get(rxdesc_idx);
       uint8_t rxrssi = (rxchass & EM_BLE_RSSI_MASK) >> EM_BLE_RSSI_LSB;
       uint8_t usedchidx = (rxchass & EM_BLE_USED_CH_IDX_MASK) >> EM_BLE_USED_CH_IDX_LSB;
       #if BLE_PWR_CTRL
       uint8_t rx_rate = (rxchass & EM_BLE_RATE_MASK) >> EM_BLE_RATE_LSB;
       #endif // BLE_PWR_CTRL

       // Trace the current RX descriptor
       TRC_REQ_RX_DESC(LLD_CON, link_id, REG_EM_BLE_RX_DESC_ADDR_GET(rxdesc_idx));

       bool rx_ok = false;
		#if BLE_CON_CTE_REQ
       bool cte_rx_ind_sent = false;
		#endif //(BLE_CON_CTE_REQ)
       do
       {
           uint16_t rxlength;
           uint16_t rxdataptr;
           uint32_t base_cnt = 0;

            // errbit = 3 ????crc ????????
            // errbit = 7 ?????crc ????????? ????????
            // rom_env.stack_printf("tr11: %x %x %x\n", rxstat,  GETF(rxphce, EM_BLE_RXLEN), readl(0x53020368));
            if((readl(0x53020368) & (0x7<<8))   == (0x7 << 8)){
                // rom_env.stack_printf("tr55: %x %x\n", readl(0x53020368) & (0x7<<8), \
                //                                                         (readl(0x53020368) & (0x7<<8))   == (0x7 << 8));

                // If crc is wrong and the packet does not end properly, the receive window will error.
                if( ( rxstat & EM_BLE_CRC_ERR_BIT || rxstat & EM_BLE_LEN_ERR_BIT)){
                    // rom_env.stack_printf("tr33: f %x %x\n", rxstat, readl(0x53020368));
                    SETB(con_par->link_info, LLD_CON_EVT_SYNC, true);
                    break;
                }

            }
            /*
                rom_env.stack_printf("tr11: %x %x %x\n", rxstat,  GETF(rxphce, EM_BLE_RXLEN), readl(0x53020368));
                >> tr11: 28 c2 80000300
                ?????????rx???????
            */ 
            if(( readl(0x53020368) & (0x3<<8) )   == (0x3 << 8)){
                //?????????. 
                if(rxstat == 0){
                    // status good,do nothing
                }
                else
                {
                    if( rxstat == EM_BLE_CRC_ERR_BIT )
                    {  
                        // ignore crc error,do nothing
                    }
                    else if(rxstat & EM_BLE_SN_ERR_BIT)
                    {
                        // ignore SN error,do nothing
                    }
                    else if(rxstat & EM_BLE_NESN_ERR_BIT)
                    {
                        // ignore NESN error,do nothing
                    }
                    else if(rxstat & EM_BLE_SYNC_ERR_BIT)
                    {
                        // ignore SYNC error,do nothing
                    }
                    else
                    {      
                        // rom_env.stack_printf("tr77: %x %x\n", rxstat, readl(0x53020368));
                        SETB(con_par->link_info, LLD_CON_EVT_SYNC, true);
                        break;
                    }
                }
            }

           // Check synchronization status
           if(rxstat & EM_BLE_SYNC_ERR_BIT)
               break;

           // Save sync time of last received packet
           if (GETF(con_par->link_info, LLD_CON_ROLE) == SLAVE_ROLE)
           {
               // Read clock value where sync has been found
               base_cnt = (em_ble_rxclknsync1_clknrxsync1_getf(rxdesc_idx) << 16)
                        | (em_ble_rxclknsync0_clknrxsync0_getf(rxdesc_idx) <<  0);

               // Save the values corresponding to the last detected sync
               con_par->last_sync_ts = base_cnt;
           }
           #if BLE_PWR_CTRL
           // Save rx rate - required to distinguish S2/S8
           con_par->rx_rate = rx_rate;
           #endif // BLE_PWR_CTRL

           // Update last sync timestamp
           // The sync info is saved for the first packet only
           if(!GETB(con_par->link_info, LLD_CON_EVT_SYNC))
           {
               // Indicate that sync has been found
               SETB(con_par->link_info, LLD_CON_EVT_SYNC, true);

               // Save the connection event counter
               con_par->last_sync_evt_cnt = con_par->evt_cnt;

               #if (BLE_CENTRAL)
               if (GETF(con_par->link_info, LLD_CON_ROLE) == MASTER_ROLE)
               {
                   // Save the timestamp of the last anchor point
                   con_par->last_sync_ts = con_par->next_ts;
                   con_par->anchor_ts = con_par->next_ts;
               }
               else
               #endif // (BLE_CENTRAL)
               {
                   #if (BLE_PERIPHERAL)
                   uint32_t new_offset;
                   uint32_t prev_offset = CO_MOD(con_par->anchor_ts, con_par->interval);

                   // *** Synchronize slave after correct reception
                   // Note: this algorithm supports large sync windows but not multi-attempts

                   // Read bit position where sync has been found
                   uint16_t fine_cnt = LLD_FINECNT_MAX - em_ble_rxfcntsync_fcntrxsync_getf(rxdesc_idx);

                   // Compute new sync timestamp - note base time already loaded.
                   uint32_t new_sync_ts = base_cnt;

                   // Compute new bit offset
                   int16_t new_bit_off = fine_cnt - 2*lld_exp_sync_pos_tab[con_par->rx_rate];
                   ASSERT_ERR((new_bit_off > (-2*HALF_SLOT_SIZE)) && (new_bit_off < HALF_SLOT_SIZE));

                   // Adjust bit offset and sync timestamp if needed
                   while (new_bit_off < 0)
                   {
                       new_bit_off += HALF_SLOT_SIZE;
                       new_sync_ts = CLK_SUB(new_sync_ts, 1);
                   }

                   // Connection parameter update finished - Sync found on new connection interval
                   if ((con_par->instant_proc.type == INSTANT_PROC_CON_PAR_UPD) && (con_par->instant_proc.data.con_par.params_updated))
                   {
                       // Indicate that the update procedure is complete
                       con_par->instant_proc.data.con_par.complete = true;
                       lld_instant_proc_end(link_id);
                   }
                   #if (BLE_CIS)
                   else // Do not update delta time for a connection parameter update
                   {
                       // compute the delta time between expected packet start and real synchronization time
                       int32_t delta_time       = (CLK_DIFF(con_par->next_ts, new_sync_ts) * HALF_SLOT_SIZE)
                                                + (new_bit_off - con_par->last_sync_bit_off);
                       con_par->sync_drift_acc += delta_time;

                       // Update CIG if present
                       lld_ci_sync_time_update(link_id, con_par->last_sync_ts, con_par->sync_drift_acc);
                   }
                   #endif // (BLE_CIS)

                   // Save the values corresponding to the last detected sync
                   con_par->last_sync_bit_off = new_bit_off;
                   // After a successful sync set next_ts to new_sync_ts
                   con_par->next_ts = new_sync_ts;

                   // Save the timestamp of the last anchor point
                   con_par->anchor_ts = new_sync_ts;

                   // Compute new connection offset
                   new_offset = CO_MOD(con_par->anchor_ts, con_par->interval);

                   // If connection not yet established or connection offset has changed
                   if (!GETB(con_par->link_info, LLD_CON_ESTABLISHED) || (new_offset != prev_offset))
                   {
                       // Indicate new offset to LLC
                       struct lld_con_offset_upd_ind* msg = KE_MSG_ALLOC(LLD_CON_OFFSET_UPD_IND, KE_BUILD_ID(TASK_LLC, link_id), TASK_NONE, lld_con_offset_upd_ind);
                       msg->con_offset = new_offset;
                       ke_msg_send(msg);
                   }
                   #endif // (BLE_PERIPHERAL)
               }

               // If connection not yet established
               if (!GETB(con_par->link_info, LLD_CON_ESTABLISHED))
               {
                   // The connection is considered established at this point
                   SETB(con_par->link_info, LLD_CON_ESTABLISHED, true);
               }

               if (!GETB(con_par->link_info, LLD_CON_RX_NESN_1)
                   && GETB(con_par->link_info, LLD_CON_ESTABLISHED)
                   && GETB(rxphce, EM_BLE_RXNESN))
               {
                   // A packet has been received with the NESN set to one, slave latency can be applied now
                   SETB(con_par->link_info, LLD_CON_RX_NESN_1, true);
               }
           }

           #if (BLE_ISO_MODE_0)
           if(con_par->am0.enable)
           {
               // If slave link and first LE audio primary event, initialize the toggling information
               if(GETF(con_par->link_info, LLD_CON_ROLE) == SLAVE_ROLE)
               {
                   // Check if we have received an audio packet (LLID = 0)
                   if(!rxllid)
                   {
                       uint32_t bts = rwip_bt_time_to_bts(con_par->last_sync_ts, con_par->last_sync_bit_off);

                       if  (!GETB(rxphce, EM_BLE_RXSN) && con_par->am0.prestart)
                       {
                           // This event is the first primary audio event, use its counter value to derive the toggling info
                           con_par->am0.evt_parity = con_par->evt_cnt & AUDIO_EVT_TOG_BIT;
                           con_par->am0.prestart = false;
                       }

                       // Anchor timestamp
                       con_par->am0.anchor_bts = (!GETB(con_par->evt_cnt - con_par->am0.evt_parity, AUDIO_EVT_TOG)) ?
                            (bts) : (bts - ((con_par->interval * HALF_SLOT_SIZE)>>1));
                   }
               }
           }
           #endif //(BLE_ISO_MODE_0)

           // Check CRC
           if(rxstat & EM_BLE_CRC_ERR_BIT)
               break;

           // Reload supervision timeout
           con_par->last_crc_ok_ts = con_par->last_sync_ts;

           // Consider channel as good
           rx_ok = true;

           #if (NOT_DISCONN_WITH_LATENCY)
           // rom_env.stack_printf("tr: rx  %d err_bit=%x\r\n",  count_per_evt, readl(0x53020368));
           if (latency_is_disable == 0 && count_per_evt == 0) {
                // rom_env.stack_printf("tr: a %x evt:%d  %d\r\n", rxstat, con_par->evt_cnt, count_per_evt);
                // if (!(rxstat & (EM_BLE_LEN_ERR_BIT))){
                if (!(rxstat & (EM_BLE_NESN_ERR_BIT | EM_BLE_SN_ERR_BIT | EM_BLE_LEN_ERR_BIT))) {
                    old_recv_cnt = cur_recv_cnt;       // ??????
                    cur_recv_cnt = con_par->evt_cnt;   // ??????
                    monitor_start_cnt = old_recv_cnt;  // ??????????.
                    monitor_end_cnt = monitor_start_cnt+ MAX_LOST_CNT * (latency_record + 1); // monitor_start_cnt + 350
                    // rom_env.stack_printf("tr: a+ %x evt:%d len:%d sn:%d nesn:%d\r\n", rxstat, old_recv_cnt,cur_recv_cnt ,monitor_start_cnt,monitor_end_cnt);
                }
            }
            count_per_evt++;
            #endif // (NOT_DISCONN_WITH_LATENCY)

           // Check packet status
           if (rxstat & (EM_BLE_RXTIME_ERR_BIT | EM_BLE_LEN_ERR_BIT | EM_BLE_LLID_ERR_BIT |  EM_BLE_SN_ERR_BIT))
               break;

           if (rxstat & EM_BLE_MIC_ERR_BIT)
           {
               // Disconnect due to a MIC error
               SETB(con_par->link_info, LLD_CON_MIC_FAILURE, true);
               con_par->state = CON_EVT_END;
               break;
           }

           // extract length
           rxlength = GETF(rxphce, EM_BLE_RXLEN);

           // empty packet, nothing more to do.
           if(rxlength == 0) break;

           // Audio is not processed here
           if(rxllid == LLID_RFU)
               break;

           // Check if MIC is present
           if(   (rxlength > MIC_LEN) && GETB(con_par->link_info, LLD_CON_RX_ENCRYPT)
           #if (BLE_ISO_MODE_0)
              && (!GETB(con_par->link_info, LLD_CON_MIC_LESS_USED))
           #endif // (BLE_ISO_MODE_0)
             )
           {
               rxlength -= MIC_LEN;
           }

           rxdataptr = em_ble_rxdataptr_getf(rxdesc_idx);

           // Check LLCP reception
           if (rxllid == LLID_CNTL)
           {
               DBG_SWDIAG(LEDATA, LLCP_RX, 1);DBG_CTR(98);

               struct lld_llcp_rx_ind* msg = KE_MSG_ALLOC_DYN(LLD_LLCP_RX_IND, KE_BUILD_ID(TASK_LLC, link_id), TASK_NONE, lld_llcp_rx_ind, rxlength);
               msg->length = rxlength;
               msg->em_buf = rxdataptr;
               msg->event_cnt = con_par->evt_cnt;
               ke_msg_send(msg);

               // Indicate Rx traffic
               SETB(con_par->link_info, LLD_CON_RX_TRAFFIC, true);

               DBG_SWDIAG(LEDATA, LLCP_RX, 0);DBG_CTR(99);
           }

           // Check ACL reception
           else if ((rxllid == LLID_CONTINUE) || (rxllid == LLID_START))
           {
               DBG_SWDIAG(LEDATA, ACL_RX, 1);DBG_CTR(100);

               struct lld_acl_rx_ind* msg = KE_MSG_ALLOC(LLD_ACL_RX_IND, KE_BUILD_ID(TASK_LLC, link_id), TASK_NONE, lld_acl_rx_ind);
               msg->em_buf   = rxdataptr;
               msg->data_len = rxlength;
               msg->llid     = rxllid;

               ke_msg_send(msg);

               TRC_REQ_ACL_RX_PDU(msg)

               // Indicate Rx traffic
               SETB(con_par->link_info, LLD_CON_RX_TRAFFIC, true);

               DBG_SWDIAG(LEDATA, ACL_RX, 0);DBG_CTR(101);
           }

           else
           {
               ASSERT_INFO(0, rxllid, link_id);
               break;
           }

           #if BLE_CON_CTE_REQ
           uint16_t rxcteptr = em_ble_rxcteptr_getf(rxdesc_idx);
           if(rxcteptr != 0)
           {
               ASSERT_INFO(rxcteptr >= EM_BLE_RX_CTE_DESC_OFFSET, rxcteptr, EM_BLE_RX_CTE_DESC_OFFSET);
               ASSERT_INFO(rxcteptr <  EM_BLE_RX_CTE_DESC_END,    rxcteptr, EM_BLE_RX_CTE_DESC_OFFSET);

               // CP bit and no error
               if (GETB(rxphce, EM_BLE_RXCP) && (rxstat == 0) && GETF(rxphce, EM_BLE_RXLEN))
               {
                   // Report CTE reception
                   struct lld_con_cte_rx_ind* msg = KE_MSG_ALLOC(LLD_CON_CTE_RX_IND, KE_BUILD_ID(TASK_LLC, link_id), TASK_NONE, lld_con_cte_rx_ind);
                   uint16_t rxphcte = em_ble_rxphcte_get(rxdesc_idx);
                   msg->cte_time = GETF(rxphcte, EM_BLE_RXCTETIME);
                   msg->cte_type = GETF(rxphcte, EM_BLE_RXCTETYPE);
                   msg->phy = co_rate_to_phy[con_par->rx_rate];
                   msg->channel_idx = usedchidx;
                   msg->rssi = 10 * rwip_rf.rssi_convert(rxrssi); // Convert to 0.1 dBm
                   msg->rssi_antenna_id = 0;
                   msg->con_evt_cnt = con_par->evt_cnt;
                   msg->nb_iq_samp = GETF(rxphcte, EM_BLE_NBRXIQSAMP);
                   msg->em_rx_cte_desc_idx = (rxcteptr - EM_BLE_RX_CTE_DESC_OFFSET) / REG_EM_BLE_RX_CTE_DESC_SIZE;
                   ke_msg_send(msg);

                   cte_rx_ind_sent = true;
               }
           }
           // Notify LLC if this is a CTE response without CTE
           else if ((rxllid == LLID_CNTL) && (em_rd8p(rxdataptr) == LL_CTE_RSP_OPCODE) && !GETB(rxphce, EM_BLE_RXCP))
           {
               // Indicate no CTE has been received (LL_CTE_RSP should normally have one)
               struct lld_con_cte_rx_ind* msg = KE_MSG_ALLOC(LLD_CON_CTE_RX_IND, KE_BUILD_ID(TASK_LLC, link_id), TASK_NONE, lld_con_cte_rx_ind);
               msg->cte_time = 0;
               msg->nb_iq_samp = 0;
               ke_msg_send(msg);

               cte_rx_ind_sent = true;
           }
           #endif // BLE_CON_CTE_REQ

           // Clear RX data pointer
           em_ble_rxdataptr_setf(rxdesc_idx, 0);
       } while(0);

       {   // Channel assessment
           uint32_t clock = lld_read_clock();
           con_par->last_rssi = rwip_rf.rssi_convert(rxrssi);

           // Determine if reception has been corrupted or was correct
           if(rx_ok)
           {
               lld_channel_assess(usedchidx, true, clock);
           }
           else if(con_par->last_rssi > rwip_rf.rssi_interf_thr)
           {
               lld_channel_assess(usedchidx, false, clock);
           }
       }

       #if BLE_PWR_CTRL
       if (rx_ok)
       {
           lld_con_rssi_update(link_id, rx_rate, con_par->last_rssi);
       }
       #endif // BLE_PWR_CTRL

       // Free RX CTE descriptor if no CTE Rx indication has been sent
       #if BLE_CON_CTE_REQ
       if (!cte_rx_ind_sent)
       {
           uint16_t rxcteptr = em_ble_rxcteptr_getf(rxdesc_idx);
           if(rxcteptr != 0)
           {
               ASSERT_INFO(rxcteptr >= EM_BLE_RX_CTE_DESC_OFFSET, rxcteptr, EM_BLE_RX_CTE_DESC_OFFSET);
               ASSERT_INFO(rxcteptr <  EM_BLE_RX_CTE_DESC_END,    rxcteptr, EM_BLE_RX_CTE_DESC_OFFSET);

               // Clear RX done bit
               uint16_t em_rx_cte_desc_idx = (rxcteptr - EM_BLE_RX_CTE_DESC_OFFSET) / REG_EM_BLE_RX_CTE_DESC_SIZE;
               em_ble_rxctecntl_rxdone_setf(em_rx_cte_desc_idx, 0);
           }
       }
       #endif // BLE_CON_CTE_REQ

       // Free RX descriptor
       lld_rxdesc_free();
   }
#if (CONN_EVENT_NOT_RUN_XIP == 0)
    sv_lock = 0;
    SCB->ICSR |= 0x10000000;
#endif // (CONN_EVENT_NOT_RUN_XIP == 0)
}

#if (CONFIG_XMBOX_RC || NOT_DISCONN_WITH_LATENCY)
extern struct lld_con_env_tag* lld_con_env[BLE_ACTIVITY_MAX];
__RAM_CODE uint8_t rom_lld_con_param_update(uint8_t link_id, uint8_t win_size, uint16_t win_off, uint16_t interval, uint16_t latency, uint16_t timeout, uint16_t instant)
{
    uint8_t status = CO_ERROR_COMMAND_DISALLOWED;

    GLOBAL_INT_DISABLE();

    if(lld_con_env[link_id] != NULL)
    {
        // Point to parameters
        struct lld_con_env_tag* con_par = lld_con_env[link_id];

        // Verify that no update procedure is ongoing
        if(con_par->instant_proc.type == INSTANT_PROC_NO_PROC)
        {
            // Store new parameters
            con_par->instant_proc.type = INSTANT_PROC_CON_PAR_UPD;
            con_par->instant_proc.instant = instant;

            con_par->instant_proc.data.con_par.win_size = 4*win_size;

            con_par->instant_proc.data.con_par.win_off = 4*win_off;
            con_par->instant_proc.data.con_par.interval = 4*interval;
            con_par->instant_proc.data.con_par.latency = latency;
            con_par->instant_proc.data.con_par.timeout = 32*timeout;

            #if (NOT_DISCONN_WITH_LATENCY)
            if (con_par->instant_proc.data.con_par.latency > 0 ) {
                monitor_start_cnt = con_par->evt_cnt;
                monitor_end_cnt = monitor_start_cnt;
                old_recv_cnt =    monitor_start_cnt;
                cur_recv_cnt =    monitor_start_cnt;
                latency_record = con_par->instant_proc.data.con_par.latency;
            }
            #endif // (NOT_DISCONN_WITH_LATENCY)

            // If new interval is smaller, and PHY is coded
            if( (con_par->interval > 4*interval) && (con_par->tx_rate >= CO_RATE_125KBPS) )
            {
                // Update max TX length
                lld_con_tx_len_update(link_id, con_par->tx_rate, 4*interval);
            }

            status = CO_ERROR_NO_ERROR;
        }
        else
        {
            ASSERT_INFO(0, con_par->instant_proc.type, 0);
        }

        // Indicate that the parameters have not been updated yet and the procedure is not complete
        con_par->instant_proc.data.con_par.params_updated = false;
        con_par->instant_proc.data.con_par.complete = false;

        status = CO_ERROR_NO_ERROR;
    }

    GLOBAL_INT_RESTORE();

    return (status);
}
#endif // (CONFIG_XMBOX_RC || NOT_DISCONN_WITH_LATENCY)

#if (CONN_EVENT_NOT_RUN_XIP == 2)
__RAM_CODE void xc_fmc_status_wait_idle(void)
{
    uint32_t reg = 0;
    do {
        __READ_REG32(BLE_COMN_AGC_REG_OUT0, reg);
    } while (!(reg & FMC_IDLE_STATUS));
}

__RAM_CODE void xc_fmc_spi_set_clk(uint8_t clk_div)
{
    xc_fmc_status_wait_idle();
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_DISABLE);
    fmc_baud__sckdv__setf(clk_div);
    fmc_en__ssic_en__setf(FMC_SSI_EN_SEN_ENABLE);
}
#endif // (CONN_EVENT_NOT_RUN_XIP == 2)

__RAM_CODE void rom_lld_con_evt_start_cbk(struct sch_arb_elt_tag* evt)
{
    struct lld_con_env_tag* con_par = (struct lld_con_env_tag*)evt;

    evt_start = 1;
    PATCH_FUN[LLD_CON_EVT_START_CBK_ID] = NULL;
    lld_con_evt_start_cbk(evt);
    PATCH_FUN[LLD_CON_EVT_START_CBK_ID] = rom_lld_con_evt_start_cbk;
    #if (CONN_OPTIMIZE_0x3E)
    if(con_par->sync_win_size > 1000 || (con_par->evt_cnt - con_par->last_sync_evt_cnt >1)){ //1ms
    //If lager window should set to 7, else the noraml/small window set to 5.
      uint32_t value = readl(0x53020368) & ~(0x7<< 8);writel(0x53020368, value | (0x3 << 8));
    } else {
      uint32_t value = readl(0x53020368) & ~(0x7<< 8);writel(0x53020368, value | (0x7 << 8));
    }
    #endif // (CONN_OPTIMIZE_0x3E)
    #if (CONFIG_XMBOX_RC)
    //Check if disable lantency or not.
    if (latency_is_disable == 0) {
        if (con_par->evt_cnt - con_par->last_sync_evt_cnt > con_par->latency + 1) {
            if (con_par->latency > 0) {
                latency_record = con_par->latency;
                con_par->latency = 0;
            }
        } else if (con_par->evt_cnt - con_par->last_sync_evt_cnt == con_par->latency + 1) {
            if (latency_record > 0 && con_par->latency != latency_record)
                con_par->latency = latency_record;
        }
    }
    #endif //(CONFIG_XMBOX_RC)

#if (CONN_EVENT_NOT_RUN_XIP == 1)
    sv_lock = 0;
    SCB->ICSR |= 0x10000000;
#endif (CONN_EVENT_NOT_RUN_XIP == 1)

#if (CONN_EVENT_NOT_RUN_XIP == 2)
     xc_fmc_spi_set_clk(0x20);
#endif // (CONN_EVENT_NOT_RUN_XIP == 2)
#if (NOT_DISCONN_WITH_LATENCY)
    count_per_evt = 0;
#endif // (NOT_DISCONN_WITH_LATENCY)
}

__RAM_CODE void rom_lld_con_frm_isr(uint8_t link_id, uint32_t timestamp, bool abort)
{
#if (NOT_DISCONN_WITH_LATENCY)
    struct lld_con_env_tag* con_par = lld_con_env[link_id];
    monitor_end_cnt = con_par->evt_cnt;
    uint16_t evt_diff = (uint16_t)(monitor_end_cnt - monitor_start_cnt);   // ??????????
    if (evt_diff < MAX_LOST_CNT * (latency_record + 1)) {
        // rom_env.stack_printf("tr: d %d %d %d %d %d \n", monitor_start_cnt, monitor_end_cnt, latency_record, con_par->latency, con_par->evt_cnt);
        //恢复可能没有恢复对
        if(latency_record != 99){
            // rom_env.stack_printf("tr: d %d %d %d %d %d \n", monitor_start_cnt, monitor_end_cnt, latency_record, con_par->latency, con_par->evt_cnt);
        }
        if (latency_record > 0){
            // rom_env.stack_printf("tr: k latency=%d  latency_record=%d\n", con_par->latency, latency_record);
            con_par->latency = latency_record;
        }

        if(evt_diff > 250){
            // writel(0x53021054,0x6225);
            con_par->latency = 0;
            // rom_env.stack_printf("tr: j latency=%d \n", con_par->latency);
        }
        retry_times = 0;
    } else {
        retry_times++;
        if(retry_times<60)
        {
            con_par->latency = 0;
            // writel(0x53021054,0x6225);
        }else{
            retry_times = 0;
            if (latency_record > 0){
                con_par->latency = latency_record;
                // rom_env.stack_printf("tr: q latency=%d \n", con_par->latency);
            }
            // rom_env.stack_printf("rtout");
        }
        // monitor_end_cnt = con_par->evt_cnt;
        // rom_env.stack_printf("try:%d\n", retry_times);
        // rom_env.stack_printf("tr: cnt11:%d start:%d end:%d %d errbit:%X\r\n", con_par->evt_cnt, monitor_start_cnt, monitor_end_cnt, con_par->latency, readl(0x53020368));
    }
#endif // (NOT_DISCONN_WITH_LATENCY)
    evt_start = 0;
    PATCH_FUN[LLD_CON_FRM_ISR_ID] = NULL;
    lld_con_frm_isr(link_id,timestamp,abort);
    PATCH_FUN[LLD_CON_FRM_ISR_ID] = rom_lld_con_frm_isr;
    sv_lock = 1;
#if (CONN_EVENT_NOT_RUN_XIP == 2)
    xc_fmc_spi_set_clk(0x2);
#endif // (CONN_EVENT_NOT_RUN_XIP == 2)
}

#endif //(BLE_CENTRAL || BLE_PERIPHERAL)

