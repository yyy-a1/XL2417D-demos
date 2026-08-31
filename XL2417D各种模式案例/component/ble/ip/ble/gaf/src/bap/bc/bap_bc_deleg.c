/**
 ****************************************************************************************
 *
 * @file bap_bc_deleg.c
 *
 * @brief Basic Audio Profile - Broadcast Delegator
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_DELEG Basic Audio Profile - Broadcast Delegator
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_deleg.h"    // BAP Broadcast Delegator Definitions

#if (GAF_BAP_BC_DELEG)

#include "gaf_int.h"         // Internal Definitions
#include "co_djob.h"         // DJob to defer execution in background
#include "bap_bc_bass_int.h" // Broadcast Audio Scan Service Definitions
#include "bap_bc_int.h"      // Broadcast internals
#include "bap_bc_sink.h"     // Usage of Broadcast Sink API
#include "gaf_al.h"          // For solicitations
#include "co_buf.h"          // Buffer used for solicitation advertising data

#include <string.h>          // for memcpy

/*
 * DEFINES
 ****************************************************************************************
 */

/// Maximum number of Broadcast Sources
/// (must not be higher than 8 due to uint8_t size, else change size of cli_cfg_bf in bap_bc_deleg_env_t)
#define BAP_BC_DELEG_SRC_NB_MAX             (8)
/// Number of attributes for Broadcast Receive State Characteristic
#define BAP_BC_DELEG_RX_STATE_ATT_NB        (3)
/// Notify all connected clients
#define BAP_BC_DELEG_NTF_ALL_CLI            (0xFFFFFFFF)

/*
 * MACROS
 ****************************************************************************************
 */

/// Return Source ID value from Source local index
#define BAP_BC_DELEG_SRC_LID_TO_ID(src_lid)     (src_lid + 1)
/// Return Source local index from Source ID value
#define BAP_BC_DELEG_SRC_ID_TO_LID(src_id)      (src_id - 1)

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Procedure type on-going
enum bap_bc_deleg_proc_type
{
    /// No procedure on-going
    BAP_BC_DELEG_PROC_NONE,
    /// Add new source
    BAP_BC_DELEG_PROC_SOURCE_ADD,
    /// Update source
    BAP_BC_DELEG_PROC_SOURCE_UPDATE,
    /// Remove source
    BAP_BC_DELEG_PROC_SOURCE_REMOVE,
    /// Establish a periodic adv
    BAP_BC_DELEG_PROC_PA_SYNC_ESTAB,
    /// Terminate a periodic adv
    BAP_BC_DELEG_PROC_PA_SYNC_DISABLE,
    /// Establish a broadcast Sink
    BAP_BC_DELEG_PROC_BIG_SINK_ESTAB,
    /// Terminate a broadcast sink
    BAP_BC_DELEG_PROC_BIG_SINK_DISABLE,
};

/// Index of attributes for Broadcast Audio Scan Service
enum bap_bc_deleg_att
{
    /// Broadcast Audio Scan Service Declaration
    BAP_BC_DELEG_ATT_SVC,

    /// Broadcast Audio Scan Control Point Characteristic Declaration
    BAP_BC_DELEG_ATT_CP_CHAR,
    /// Broadcast Audio Scan Control Point Characteristic Value
    BAP_BC_DELEG_ATT_CP_VAL,

    /// Broadcast Receive State Characteristic Declaration
    BAP_BC_DELEG_ATT_RX_STATE_CHAR,
    /// Broadcast Receive State Characteristic Value
    BAP_BC_DELEG_ATT_RX_STATE_VAL,
    /// Broadcast Receive State Client Characteristic Configuration Descriptor
    BAP_BC_DELEG_ATT_RX_STATE_CFG,

    BAP_BC_DELEG_ATT_MAX_NB,
};

/// PA Sync or BIG Sink request type
enum bap_bc_deleg_req_type
{
    /// No Request
    BAP_BC_DELEG_REQ_NONE   = 0,
    /// Establish PA Sync or BIG Sink
    BAP_BC_DELEG_REQ_ESTAB,
    /// Terminate PA Sync or BIG Sink
    BAP_BC_DELEG_REQ_TERM,
};

/// Source information bit field meaning
enum bap_bc_deleg_src_info_bf
{
    /// PA Sync requested operation (@see enum bap_bc_deleg_req_type)
    BAP_BC_DELEG_SRC_PA_SYNC_REQ_LSB        = 0,
    BAP_BC_DELEG_SRC_PA_SYNC_REQ_MASK       = 0x03,
    /// BIG Sink requested operation (@see enum bap_bc_deleg_req_type)
    BAP_BC_DELEG_SRC_BIG_SINK_REQ_LSB       = 2,
    BAP_BC_DELEG_SRC_BIG_SINK_REQ_MASK      = 0x0C,
    /// Wait for PA Sync establishment using PAST
    BAP_BC_DELEG_SRC_WAIT_PAST_POS          = 4,
    BAP_BC_DELEG_SRC_WAIT_PAST_BIT          = CO_BIT(BAP_BC_DELEG_SRC_WAIT_PAST_POS),
    /// BIG Info received
    BAP_BC_DELEG_SRC_BIG_INFO_RECV_POS      = 5,
    BAP_BC_DELEG_SRC_BIG_INFO_RECV_BIT      = CO_BIT(BAP_BC_DELEG_SRC_BIG_INFO_RECV_POS),
    /// BIG is encrypted
    BAP_BC_DELEG_SRC_BIG_ENC_POS            = 6,
    BAP_BC_DELEG_SRC_BIG_ENC_BIT            = CO_BIT(BAP_BC_DELEG_SRC_BIG_ENC_POS),
    /// Broadcast code has been received
    BAP_BC_DELEG_SRC_BCST_CODE_RECV_POS     = 7,
    BAP_BC_DELEG_SRC_BCST_CODE_RECV_BIT     = CO_BIT(BAP_BC_DELEG_SRC_BCST_CODE_RECV_POS),
    /// Procedure initiated by upper layer software or application
    BAP_BC_DELEG_SRC_APP_USER_POS           = 8,
    BAP_BC_DELEG_SRC_APP_USER_BIT           = CO_BIT(BAP_BC_DELEG_SRC_APP_USER_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */


/// Buffer Metadata structure for procedure execution
typedef struct bap_bc_deleg_buf_metadata_proc
{
    /// Expected BIG Synchronization bit field
    uint32_t             big_sync_bf_req;
    /// Source Address information
    gap_per_adv_bdaddr_t src;
    /// PA Synchronization state expected (@see enum bap_bc_pa_sync)
    uint8_t              pa_sync_req;
} bap_bc_deleg_buf_metadata_proc_t;


/// Broadcast Source information structure
typedef struct bap_bc_deleg_src
{
    /// Connection local index bit field of connection that configures CCC (1 bit per connection)
    uint32_t             cli_cfg_bf;
    /// Connection local index bit field of connection that are supposed to receive notification (1 bit per connection)
    uint32_t             cli_ntf_bf;
    /// Pointer to procedure buffer: Add source, Update source or remove
    co_buf_t*            p_proc_buf;
    /// Pointer to broadcast source Metadata
    gaf_ltv_t*           p_metadata;
    /// BIG Synchronization state bit field
    uint32_t             big_sync_state_bf;
    /// Expected BIG Synchronization bit field
    uint32_t             big_sync_bf_exp;
    /// Information bit field (see enum bap_bc_deleg_src_info_bf)
    uint16_t             info_bf;
    /// Source Address information
    gap_per_adv_bdaddr_t src;
    /// Broadcast code (if encrypted)
    gaf_bcast_code_t     bcast_code;
    /// PA Synchronization state (@see enum bap_bc_rx_state_pa)
    uint8_t              pa_sync_state;
    /// BIG Encryption state (@see enum bap_bc_rx_state_enc)
    uint8_t              big_enc_state;
    /// Procedure requested (@see enum bap_bc_deleg_proc_type)
    uint8_t              proc_type;
    /// Procedure Connection local index
    uint8_t              proc_con_lid;
    /// Periodic Adv Sync local identifier
    uint8_t              pa_lid;
    /// Broadcast sink group local identifier
    uint8_t              grp_lid;
    /// Number of BIS received
    uint8_t              nb_bis;
} bap_bc_deleg_src_t;

/// Broadcast Audio Scan Service Server environment structure
typedef struct bap_bc_deleg_env
{
    /// Structure use to defer procedure execution in background
    co_djob_t                defer;
    /// Pointer to set of callback functions for communication with upper layers
    const bap_bc_deleg_cb_t* p_cb;
    /// Notification queue
    co_list_t                queue_ntf;
    /// Start handle
    uint16_t                 shdl;
    /// GATT User local index
    uint8_t                  user_lid;
    /// Number of sources
    uint8_t                  nb_srcs;
    /// Available source local index bit field (bit set to 1 when source available)
    uint8_t                  ava_src_lid_bf;
    /// Source local index bit field that must be notified (bit set to 1 when source must be notified)
    uint8_t                  ntf_src_lid_bf;
    /// Source local index bit field of procedure waiting to be deferred
    uint8_t                  defer_proc_src_lid_bf;
    /// In order to have a round robin onto procedure and notification, keep latest source id used
    uint8_t                  last_src_lid;
    /// Solicitation activity identifier
    uint8_t                  solicite_act_lid;
    /// True if waiting to notification completion
    bool                     wait_ntf_cmp;
    /// Broadcast Source information structure
    bap_bc_deleg_src_t       sources[__ARRAY_EMPTY];
} bap_bc_deleg_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Broadcast Audio Scan Service Server environment
__STATIC bap_bc_deleg_env_t* p_bap_bc_deleg_env;

/// Broadcast Audio Scan Service description
__STATIC const gatt_att16_desc_t bap_bc_deleg_att[BAP_BC_DELEG_ATT_MAX_NB] =
{
    /// Broadcast Audio Scan Service Declaration
    [BAP_BC_DELEG_ATT_SVC]           = {GATT_DECL_PRIMARY_SERVICE,     PROP(RD),            0                                  },

    /// Broadcast Audio Scan Control Point Characteristic Declaration
    [BAP_BC_DELEG_ATT_CP_CHAR]       = {GATT_DECL_CHARACTERISTIC,      PROP(RD),            0                                  },
    /// Broadcast Audio Scan Control PointCharacteristic Value
    [BAP_BC_DELEG_ATT_CP_VAL]        = {GATT_CHAR_BCAST_AUDIO_SCAN_CP, PROP(WC) | PROP(WR), OPT(NO_OFFSET) | BAP_BC_CP_LEN_MAX },

    /// Broadcast Receive State Characteristic Declaration
    [BAP_BC_DELEG_ATT_RX_STATE_CHAR] = {GATT_DECL_CHARACTERISTIC,      PROP(RD),            0                                  },
    /// Broadcast Receive State Characteristic Value
    [BAP_BC_DELEG_ATT_RX_STATE_VAL]  = {GATT_CHAR_BCAST_RX_STATE,      PROP(RD) | PROP(N),  0                                  },
    /// Broadcast Receive State Characteristic Client Characteristic Configuration Descriptor
    [BAP_BC_DELEG_ATT_RX_STATE_CFG]  = {GATT_DESC_CLIENT_CHAR_CFG,     PROP(RD) | PROP(WR), OPT(NO_OFFSET)                     },
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_proc_state_update(uint8_t src_lid, uint8_t con_lid, uint8_t pa_sync_req, uint32_t big_sync_bf_req);
__STATIC void bap_bc_deleg_proc_continue(uint8_t src_lid);

/**
 ****************************************************************************************
 * @brief Retrieve Attribute handle
 *
 * @param[in] att_idx     Attribute index
 * @param[in] src_lid     Source Local Identifier
 *
 * @return Attribute handle
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_hdl_get(uint8_t att_idx, uint8_t src_lid)
{
    uint16_t hdl = p_bap_bc_deleg_env->shdl;

    if(att_idx < BAP_BC_DELEG_ATT_RX_STATE_CHAR)
    {
        hdl += att_idx;
    }
    else if (att_idx < BAP_BC_DELEG_ATT_MAX_NB)
    {
        hdl += att_idx + (src_lid * BAP_BC_DELEG_RX_STATE_ATT_NB);
    }
    else
    {
        hdl = GATT_INVALID_HDL;
    }

    return (hdl);
}

/**
 ****************************************************************************************
 * @brief Retrieve attribute index and Source local identifier (if needed)
 *
 * @param[in]  hdl        Attribute Handle
 * @param[out] p_src_lid  Pointer to Source local identifier to return
 *
 * @return Attribute index and Source Local identifier
 ****************************************************************************************
 */
__STATIC uint8_t bap_bc_deleg_att_idx_get(uint16_t hdl, uint8_t* p_src_lid)
{
    uint16_t att_idx = GATT_INVALID_IDX;

    if(hdl >= p_bap_bc_deleg_env->shdl)
    {
        hdl -= p_bap_bc_deleg_env->shdl;

        if(hdl < BAP_BC_DELEG_ATT_RX_STATE_CHAR)
        {
            att_idx = hdl;
        }
        else
        {
            hdl        -= BAP_BC_DELEG_ATT_RX_STATE_CHAR;
            *p_src_lid  = hdl / BAP_BC_DELEG_RX_STATE_ATT_NB;

            // check that number of source not exceeded
            if(*p_src_lid > p_bap_bc_deleg_env->nb_srcs)
            {
                *p_src_lid = GAF_INVALID_LID;
                    att_idx = GATT_INVALID_IDX;
            }
            else
            {
                att_idx = BAP_BC_DELEG_ATT_RX_STATE_CHAR + (hdl % BAP_BC_DELEG_RX_STATE_ATT_NB);
            }
        }
    }

    return (att_idx);
}

/**
 ****************************************************************************************
 * @brief Defer Source info notification transmission in background
 *
 * @param[in]  src_lid    Source Local identifier
 * @param[in]  con_lid_bf Bit field of connections to notify
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_defer_source_ntf(uint8_t src_lid, uint32_t con_lid_bf)
{
    bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
    p_src_info->cli_ntf_bf              |= con_lid_bf;
    p_bap_bc_deleg_env->ntf_src_lid_bf  |= CO_BIT(src_lid);

    if(!p_bap_bc_deleg_env->wait_ntf_cmp)
    {
        co_djob_reg(&(p_bap_bc_deleg_env->defer));
    }
}

/**
 ****************************************************************************************
 * @brief Clean-up (remove) source and make it available for another assistant
 *
 * @param[in]  src_lid    Source Local identifier
 * @param[in]  notify     True to notify about available source, False otherwise
 ****************************************************************************************
 */

__STATIC void bap_bc_deleg_source_cleanup(uint8_t src_lid, bool notify)
{
    bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

    // initialize structure
    if(p_src_info->p_proc_buf != NULL)
    {
        co_buf_release(p_src_info->p_proc_buf);
        p_src_info->p_proc_buf = NULL;
    }

    if(p_src_info->p_metadata != NULL)
    {
        ke_free((void*)p_src_info->p_metadata);
        p_src_info->p_metadata = NULL;
    }

    p_src_info->info_bf           = 0;
    p_src_info->big_enc_state     = 0;
    p_src_info->big_sync_state_bf = 0;
    memset(&(p_src_info->src), 0, sizeof(gap_per_adv_bdaddr_t));
    p_src_info->proc_type         = BAP_BC_DELEG_PROC_NONE;
    p_src_info->info_bf           = 0;

    p_bap_bc_deleg_env->ava_src_lid_bf   |= CO_BIT(src_lid);

    // inform that source has been removed
    if(notify)
    {
        bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
    }
}

/**
 ****************************************************************************************
 * @brief Find Periodic advertising address information available in broadcast sources
 *
 * @param[in] p_src      Periodic advertising address information
 * @param[out] p_src_lid Pointer at which Source local index is returned if provided
 *                       source has already been added (can be NULL)
 *
 * @return Function execution status (@see gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_find_source(const gap_per_adv_bdaddr_t* p_src, uint8_t *p_src_lid)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_SRC;
    // bit field of available sources
    uint8_t  src_lids_bf = (~p_bap_bc_deleg_env->ava_src_lid_bf) & (CO_BIT(p_bap_bc_deleg_env->nb_srcs)-1);

    // search in list of available sources
    while(src_lids_bf != 0)
    {
        uint8_t src_lid  = co_ctz(src_lids_bf);
        // Pointer to Source information structure
        bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
        src_lids_bf     &= ~CO_BIT(src_lid);

        if (memcmp(p_src, &(p_src_info->src), sizeof(gap_per_adv_bdaddr_t)) == 0)
        {
            status = GAF_ERR_NO_ERROR;

            if (p_src_lid)
            {
                *p_src_lid = src_lid;
            }

            break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for a Client Characteristic Configuration descriptor
 *
 * @param[in] con_lid      Connection Local index
 * @param[in] src_lid      Source local index
 * @param[out] pp_buf      Pointer to address at which pointer to allocated buffer must be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_prepare_buf_cfg(uint8_t con_lid, uint8_t src_lid, co_buf_t** pp_buf)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, PRF_CCC_DESC_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Value
        uint16_t value = ((p_bap_bc_deleg_env->sources[src_lid].cli_cfg_bf & CO_BIT(con_lid)) != 0)
                       ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;

        // Fill the buffer
        co_write16p(p_data, co_htobs(value));
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of an instance of the Broadcast
 * Receive State characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 * @param[in] p_src_info    Pointer to Source information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_prepare_buf_rx_state(uint8_t src_lid, uint16_t offset, uint16_t max_length, co_buf_t** pp_buf)
{
    uint16_t status;
    bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
    uint16_t data_len     = BAP_BC_RX_STATE_MIN_LEN;
    uint16_t metadata_len = 0;

    // check if data length must be present
    if(p_src_info->p_metadata != NULL)
    {
        metadata_len  = p_src_info->p_metadata->len;
        data_len     += metadata_len;
    }

    if(offset > data_len)
    {
        status = ATT_ERR_INVALID_OFFSET;
    }
    else
    {
        status = prf_buf_alloc(pp_buf, data_len);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to buffer data part
            uint8_t* p_data = co_buf_data(*pp_buf);

            // Fill the buffer
            *(p_data + BAP_BC_RX_STATE_SRC_ID_POS)         = BAP_BC_DELEG_SRC_LID_TO_ID(src_lid);
            *(p_data + BAP_BC_RX_STATE_PA_SYNC_STATE_POS)  = p_src_info->pa_sync_state;
            co_write32p(p_data + BAP_BC_RX_STATE_BIS_SYNC_STATE_POS, co_htobl(p_src_info->big_sync_state_bf));
            *(p_data + BAP_BC_RX_STATE_BIG_ENCRYPTION_POS) = p_src_info->big_enc_state;
            *(p_data + BAP_BC_RX_STATE_SRC_ADDR_TYPE_POS)  = p_src_info->src.addr_type;
            *(p_data + BAP_BC_RX_STATE_SRC_ADV_SID_POS)    = p_src_info->src.adv_sid;
            memcpy(p_data + BAP_BC_RX_STATE_SRC_ADDR_POS,   &p_src_info->src.addr[0], GAP_BD_ADDR_LEN);
            *(p_data + BAP_BC_RX_STATE_METADATA_LEN_POS)    = metadata_len;
            if(metadata_len > 0)
            {
                memcpy(p_data + BAP_BC_RX_STATE_METADATA_POS, p_src_info->p_metadata->data, metadata_len);
            }

            // update buffer to fit in required range
            co_buf_head_release(*pp_buf, offset);
            data_len = co_buf_data_len(*pp_buf);
            if(data_len > max_length)
            {
                co_buf_tail_release(*pp_buf, data_len - max_length);
            }
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Send a notification for an instance of the Broadcast Receive State characteristic
 *
 * @param[in] src_lid        Source Local identifier
 *
 * @return function execution status (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_send_ntf(uint8_t src_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
    uint32_t con_lid_bf = p_src_info->cli_ntf_bf & p_src_info->cli_cfg_bf;

    if(con_lid_bf != 0)
    {
        // Buffer
        co_buf_t* p_buf = NULL;
        status = bap_bc_deleg_prepare_buf_rx_state(src_lid, 0, GATT_MAX_VALUE, &p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            uint16_t hdl = bap_bc_deleg_hdl_get(BAP_BC_DELEG_ATT_RX_STATE_VAL, src_lid);
            // Send Notification
            status = gatt_srv_event_mtp_send(con_lid_bf, p_bap_bc_deleg_env->user_lid, src_lid, GATT_NOTIFY, hdl,
                                             p_buf, true);
            co_buf_release(p_buf);
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle Remote Scan Start and Remote Scan Stop operations
 *
 * @param[in] con_lid       Connection local index
 * @param[in] opcode        Operation code
 * @param[in] p_buf         Pointer to received buffer
 *
 * @return Function execution status (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_handler_remote_scan(uint8_t con_lid, uint8_t opcode, co_buf_t* p_buf)
{
    uint16_t status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    if (co_buf_data_len(p_buf) == BAP_BC_CP_LEN_MIN)
    {
        uint8_t scan_state = (opcode == BAP_BC_OPCODE_REMOTE_SCAN_START)
                           ? BAP_BC_DELEG_SCAN_STARTED : BAP_BC_DELEG_SCAN_STOPPED;
        // Inform upper layers about the received Remote Scan state
        p_bap_bc_deleg_env->p_cb->cb_remote_scan(con_lid, scan_state);

        status = GAP_ERR_NO_ERROR;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle Add Source operation
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_buf         Pointer to received data buffer
 *
 * @return Function execution status (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_handler_add_src(uint8_t con_lid, co_buf_t* p_buf)
{
    uint16_t status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    uint16_t data_len = co_buf_data_len(p_buf);
    const uint8_t* p_data = co_buf_data(p_buf);

    if (data_len >= BAP_BC_CP_ADD_SRC_MIN_LEN)
    {
        // Null BD address
        uint8_t null_addr[GAP_BD_ADDR_LEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        bap_bc_deleg_buf_metadata_proc_t* p_meta = (bap_bc_deleg_buf_metadata_proc_t*) co_buf_metadata(p_buf);

        // Extract received values
        uint8_t metadata_len     = *(p_data + BAP_BC_CP_ADD_SRC_METADATA_LEN_POS);
        p_meta->pa_sync_req      = *(p_data + BAP_BC_CP_ADD_SRC_PA_SYNC_POS);
        p_meta->big_sync_bf_req  = co_btohl(co_read32p(p_data + BAP_BC_CP_ADD_SRC_BIS_SYNC_POS));
        p_meta->src.addr_type    = *(p_data + BAP_BC_CP_ADD_SRC_ADV_ADDR_TYPE_POS);
        p_meta->src.adv_sid      = *(p_data + BAP_BC_CP_ADD_SRC_ADV_SID_POS);
        memcpy(p_meta->src.addr, p_data + BAP_BC_CP_ADD_SRC_ADV_ADDR_POS, GAP_BD_ADDR_LEN);

        status = GAP_ERR_NO_ERROR;

        // Check received parameters
        if (   (p_meta->pa_sync_req < BAP_BC_PA_SYNC_MAX)
            && (p_meta->src.addr_type < BAP_BC_SRC_ADDR_TYPE_MAX)
            && (p_meta->src.adv_sid <= SYNC_SID_MAX)
            && !((p_meta->big_sync_bf_req != 0) && (p_meta->pa_sync_req == BAP_BC_PA_SYNC_NO_SYNC))
            && (memcmp(p_meta->src.addr, &null_addr[0], GAP_BD_ADDR_LEN) != 0)
            && (metadata_len == (data_len - BAP_BC_CP_ADD_SRC_MIN_LEN)))
        {
            // Check that source can be added and broadcaster not already present
            if ((p_bap_bc_deleg_env->ava_src_lid_bf != 0) && (bap_bc_deleg_find_source(&(p_meta->src), NULL) == GAF_ERR_INVALID_SRC))
            {
                // Source LID added and info
                uint8_t src_lid = co_ctz(p_bap_bc_deleg_env->ava_src_lid_bf);
                bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
                // mark source added
                p_bap_bc_deleg_env->ava_src_lid_bf &= ~(CO_BIT(src_lid));

                // Fill the Source information structure
                p_src_info->p_proc_buf   = p_buf;
                p_src_info->proc_type    = BAP_BC_DELEG_PROC_SOURCE_ADD;
                p_src_info->proc_con_lid = con_lid;

                // point to metadata information
                co_buf_head_release(p_buf, BAP_BC_CP_ADD_SRC_MIN_LEN-1);
                co_buf_acquire(p_buf);

                // Inform upper layers about the received add source request
                p_bap_bc_deleg_env->p_cb->cb_source_add_req(src_lid, con_lid, &(p_meta->src), (const gaf_ltv_t*) co_buf_data(p_buf));
            }
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle Modify Source operations
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_buf         Pointer to received data buffer
 *
 * @return Function execution status (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_handler_modify_src(uint8_t con_lid, co_buf_t* p_buf)
{
    uint16_t status = ATT_ERR_APP_ERROR;
    uint16_t data_len = co_buf_data_len(p_buf);
    const uint8_t* p_data = co_buf_data(p_buf);

    do
    {
        bap_bc_deleg_src_t* p_src_info;
        bap_bc_deleg_buf_metadata_proc_t* p_meta = (bap_bc_deleg_buf_metadata_proc_t*) co_buf_metadata(p_buf);
        uint8_t metadata_len;
        uint8_t src_lid;

        // data length check
        if (data_len < BAP_BC_CP_MODIFY_SRC_MIN_LEN)
        {
            status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
            break;
        }

        // Extract received values
        src_lid = BAP_BC_DELEG_SRC_ID_TO_LID(*(p_data + BAP_BC_CP_MODIFY_SRC_SRC_ID_POS));

        // check if source is valid
        if ((src_lid >= p_bap_bc_deleg_env->nb_srcs) || ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) != 0)) break;

        p_src_info = &p_bap_bc_deleg_env->sources[src_lid];

        p_meta->pa_sync_req      = *(p_data + BAP_BC_CP_MODIFY_SRC_PA_SYNC_POS);
        p_meta->big_sync_bf_req  = co_btohl(co_read32p(p_data + BAP_BC_CP_MODIFY_SRC_BIS_SYNC_POS));
        metadata_len             = *(p_data + BAP_BC_CP_MODIFY_SRC_METADATA_LEN_POS);

        // Check received parameters
        if (   (p_meta->pa_sync_req >= BAP_BC_PA_SYNC_MAX)
            || (p_meta->big_sync_bf_req == BAP_BC_BIG_SYNC_FAILED)
            || (metadata_len != (data_len - BAP_BC_CP_MODIFY_SRC_MIN_LEN))) break;

        // check that no procedure on-going
        if(p_src_info->proc_type != BAP_BC_DELEG_PROC_NONE) break;

        status = GAF_ERR_NO_ERROR;

        // Sync to be performed
        if(p_meta->big_sync_bf_req != 0)
        {
            // reject big establishment if no PA Sync
            if(p_meta->pa_sync_req == BAP_BC_PA_SYNC_NO_SYNC) break;

            // not supported to change list of already synchronized BIG
            if(    (p_src_info->big_sync_state_bf != 0) && (p_src_info->big_sync_state_bf != BAP_BC_BIG_SYNC_FAILED)
                && (p_src_info->big_sync_state_bf != p_meta->big_sync_bf_req)) break;
        }

        // Check if metadata identical
        if(((p_src_info->p_metadata == NULL)
                    && (metadata_len == 0))
                || ((metadata_len == p_src_info->p_metadata->len)
                        && !memcmp(p_src_info->p_metadata->data, p_data + BAP_BC_CP_MODIFY_SRC_METADATA_POS,
                                    metadata_len)))
        {
            // retrieve next procedure to perform
            bap_bc_deleg_proc_state_update(src_lid, con_lid, p_meta->pa_sync_req, p_meta->big_sync_bf_req);

            // execute next step of procedure
            bap_bc_deleg_proc_continue(src_lid);
        }
        else
        {
            // point to metadata information
            co_buf_head_release(p_buf, BAP_BC_CP_MODIFY_SRC_MIN_LEN - 1);
            co_buf_acquire(p_buf);

            // Inform upper layers about updated metadata
            p_src_info->proc_type = BAP_BC_DELEG_PROC_SOURCE_UPDATE;
            p_src_info->p_proc_buf   = p_buf;
            p_src_info->proc_con_lid = con_lid;
            p_bap_bc_deleg_env->p_cb->cb_source_update_req(src_lid, con_lid, (const gaf_ltv_t*) co_buf_data(p_buf));

            co_buf_head_release(p_buf, 1);
        }
    } while(0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle Remove Source operations
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_buf         Pointer to received data buffer
 *
 * @return Function execution status (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_handler_remove_source(uint8_t con_lid, co_buf_t* p_buf)
{
    uint16_t status = ATT_ERR_APP_ERROR;
    uint16_t data_len = co_buf_data_len(p_buf);
    const uint8_t* p_data = co_buf_data(p_buf);

    if (data_len == BAP_BC_CP_REMOVE_SRC_LEN)
    {
        // Extract received values
        uint8_t src_lid = BAP_BC_DELEG_SRC_ID_TO_LID(*(p_data + BAP_BC_CP_REMOVE_SRC_SRC_ID_POS));

        // check if source is added
        if ((src_lid < p_bap_bc_deleg_env->nb_srcs) && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) == 0))
        {
            bap_bc_deleg_src_t* p_src_info = &p_bap_bc_deleg_env->sources[src_lid];

            // remove can be performed only if no PA sync and no BIG sync are established
            if (   (p_src_info->proc_type == BAP_BC_DELEG_PROC_NONE)
                && (p_src_info->pa_sync_state != BAP_BC_RX_STATE_PA_SYNCED)
                && (   (p_src_info->big_sync_state_bf == BAP_BC_BIG_SYNC_FAILED)
                    || (p_src_info->big_sync_state_bf == 0)))
            {
                p_src_info->proc_type = BAP_BC_DELEG_PROC_SOURCE_REMOVE;
                // Inform upper layers about source remove request
                p_bap_bc_deleg_env->p_cb->cb_source_remove_req(src_lid, con_lid);
                status = GAF_ERR_NO_ERROR;
            }
        }
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle Set Broadcast Code operation
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_buf         Pointer to received data buffer
 *
 * @return Function execution status (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_handler_set_bcast_code(uint8_t con_lid, co_buf_t* p_buf)
{
    uint16_t status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    uint16_t data_len = co_buf_data_len(p_buf);
    const uint8_t* p_data = co_buf_data(p_buf);

    if (data_len == BAP_BC_CP_SET_BCAST_CODE_LEN)
    {
        // Extract received values
        uint8_t src_lid = BAP_BC_DELEG_SRC_ID_TO_LID(*(p_data + BAP_BC_CP_SET_BCAST_CODE_SRC_ID_POS));

        // check if source is added
        if ((src_lid < p_bap_bc_deleg_env->nb_srcs) && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) == 0))
        {
            bap_bc_deleg_src_t* p_src_info = &p_bap_bc_deleg_env->sources[src_lid];
            memcpy(&(p_src_info->bcast_code), p_data + BAP_BC_CP_SET_BCAST_CODE_CODE_POS, GAP_KEY_LEN);
            SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BCST_CODE_RECV, true);

            // check if BIG SINK can be established
            if(   (GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ) == BAP_BC_DELEG_REQ_ESTAB)
               && (p_src_info->proc_type == BAP_BC_DELEG_PROC_NONE))
            {
                bap_bc_deleg_proc_continue(src_lid);
            }

            status = GAP_ERR_NO_ERROR;
        }
        else
        {
            status = ATT_ERR_APP_ERROR;
        }
    }

    return (status);
}


/**
 ****************************************************************************************
 * @brief Handle write of Client Characteristic Descriptor for an instance of the Broadcast
 * Receive State characteristic
 *
 * @param[in] con_lid       Connection local index
 * @param[in] src_lid       Source local identifier
 * @param[in] p_buf         Pointer to buffer containing the received PDU
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_cli_cfg_written(uint8_t con_lid, uint8_t src_lid, co_buf_t* p_buf)
{
    // Keep current client configuration
    uint16_t status = GAF_ERR_NO_ERROR;
    uint32_t cur_cli_cfg_bf = p_bap_bc_deleg_env->sources[src_lid].cli_cfg_bf;

    // Check written length
    if (co_buf_data_len(p_buf) == PRF_CCC_DESC_LEN)
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract the written configuration
        uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));

        switch(cli_cfg_val)
        {
                // Disable sending of events for this connection
            case PRF_CLI_STOP_NTFIND: { cur_cli_cfg_bf &= ~CO_BIT(con_lid); } break;
                // Enable sending of event for this connection
            case PRF_CLI_START_NTF:   { cur_cli_cfg_bf |=  CO_BIT(con_lid); } break;
            default:                  { status = ATT_ERR_VALUE_NOT_ALLOWED; } break;
        }

    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if client configuration has been updated
        if (cur_cli_cfg_bf != p_bap_bc_deleg_env->sources[src_lid].cli_cfg_bf)
        {
            uint8_t cli_cfg = 0;
            p_bap_bc_deleg_env->sources[src_lid].cli_cfg_bf = cur_cli_cfg_bf;

            // Inform upper layers about the new client configuration so that it can be kept as  bond data
            for(src_lid = 0 ; src_lid <p_bap_bc_deleg_env->nb_srcs ;  src_lid++)
            {
                if((p_bap_bc_deleg_env->sources[src_lid].cli_cfg_bf & CO_BIT(con_lid)) != 0)
                {
                    cli_cfg |= CO_BIT(src_lid);
                }
            }

            p_bap_bc_deleg_env->p_cb->cb_bond_data(con_lid, cli_cfg);
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of an instance of the Broadcast Control point characteristic
 *
 * @param[in] con_lid   Connection local index
 * @param[in] p_buf     Pointer to buffer containing the received PDU
 *
 * @return Status of function execution
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_cp_written(uint8_t con_lid, co_buf_t* p_buf)
{
    uint16_t status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    uint16_t data_len = co_buf_data_len(p_buf);

    // Check length of written value
    if ((data_len >= BAP_BC_CP_LEN_MIN) && (data_len <= BAP_BC_CP_LEN_MAX))
    {
        // Read operation code
        uint8_t opcode = *(co_buf_data(p_buf) + BAP_BC_CP_OPCODE_POS);

        switch (opcode)
        {
            case (BAP_BC_OPCODE_REMOTE_SCAN_STOP):
            case (BAP_BC_OPCODE_REMOTE_SCAN_START):
            {
                status = bap_bc_deleg_handler_remote_scan(con_lid, opcode, p_buf);
            } break;

            case (BAP_BC_OPCODE_ADD_SRC):
            {
                status = bap_bc_deleg_handler_add_src(con_lid, p_buf);
            } break;

            case (BAP_BC_OPCODE_MODIFY_SRC):
            {
                status = bap_bc_deleg_handler_modify_src(con_lid, p_buf);
            } break;

            case (BAP_BC_OPCODE_SET_BCAST_CODE):
            {
                status = bap_bc_deleg_handler_set_bcast_code(con_lid, p_buf);
            } break;

            case (BAP_BC_OPCODE_REMOVE_SRC):
            {
                status = bap_bc_deleg_handler_remove_source(con_lid, p_buf);
            } break;

            // Invalid operation code --> not expected
            default:  { status = ATT_ERR_APP_ERROR; } break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Defer function to called into a background context
 *
 * @param[in] p_env   Pointer to environment that will be used as callback parameter. - unused
 ****************************************************************************************
 */
void bap_bc_deleg_cb_defer(void* p_env)
{
    uint8_t src_lid;

    if(p_bap_bc_deleg_env->defer_proc_src_lid_bf != 0)
    {
        uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
        bap_bc_deleg_src_t* p_src_info;
        // check sources after last source local index
        uint8_t defer_proc_src_lid_bf = (p_bap_bc_deleg_env->defer_proc_src_lid_bf & ~(CO_BIT(p_bap_bc_deleg_env->last_src_lid) - 1));
        if(defer_proc_src_lid_bf == 0)
        {
            defer_proc_src_lid_bf = p_bap_bc_deleg_env->defer_proc_src_lid_bf;
        }

        // retrieve source lid and update bit fields
        src_lid = co_ctz(defer_proc_src_lid_bf);
        p_bap_bc_deleg_env->defer_proc_src_lid_bf &= ~CO_BIT(src_lid);
        p_bap_bc_deleg_env->last_src_lid = src_lid;

        // Retrieve Source information structure
        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        switch(p_src_info->proc_type)
        {
            case BAP_BC_DELEG_PROC_PA_SYNC_ESTAB:
            {
                // check if PAST is supported by peer device
                bool past = gapc_is_le_feat_supported(p_src_info->proc_con_lid, GAP_LE_FEAT_PER_ADV_SYNC_TRANSF_TX);
                SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_WAIT_PAST, past);

                // ask for periodic sync establishment
                status = bap_bc_scan_pa_synchronize_req_from_deleg(src_lid, p_src_info->proc_con_lid, &(p_src_info->src),
                                                            past, &(p_src_info->pa_lid));

                if(status != GAF_ERR_NO_ERROR)
                {
                    // not able to establish a periodic sync - mark procedure done
                    SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_NONE);
                }
            } break;
            case BAP_BC_DELEG_PROC_PA_SYNC_DISABLE:
            {
                // ask for periodic sync termination
                status = bap_bc_scan_pa_terminate_req_from_deleg(p_src_info->pa_lid, src_lid, p_src_info->proc_con_lid);

                if(status != GAF_ERR_NO_ERROR)
                {
                    // not able to establish a periodic sync - mark procedure done
                    SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_NONE);
                }
            } break;
            case BAP_BC_DELEG_PROC_BIG_SINK_ESTAB:
            {
                uint32_t stream_pos_bf = (p_src_info->big_sync_bf_exp & (CO_BIT(p_src_info->nb_bis) - 1));

                if(stream_pos_bf != 0)
                {
                    // ask for BIG Sink establishment
                    status = bap_bc_sink_enable_req_from_deleg(src_lid, p_src_info->proc_con_lid, stream_pos_bf,
                                                               &(p_src_info->grp_lid));
                }

                if(status != GAF_ERR_NO_ERROR)
                {
                    // not able to establish a periodic sync - mark procedure done
                    SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_NONE);
                }
            } break;
            case BAP_BC_DELEG_PROC_BIG_SINK_DISABLE:
            {
                // ask for periodic sync termination
                status = bap_bc_sink_disable_req_from_deleg(p_src_info->grp_lid, src_lid, p_src_info->proc_con_lid);

                if(status != GAF_ERR_NO_ERROR)
                {
                    // ask for BIG Sink termination
                    SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_NONE);
                }
            } break;

            default: { ASSERT_ERR(0); } break;
        }

        // if an error occurs continue procedure to check what to do then
        if(status != GAF_ERR_NO_ERROR)
        {
            bap_bc_deleg_proc_continue(src_lid);
        }
    }

    // if there is a notification to transmit - send them one after one
    if((p_bap_bc_deleg_env->ntf_src_lid_bf != 0) && !p_bap_bc_deleg_env->wait_ntf_cmp)
    {
        // check sources after last source local index
        uint8_t ntf_src_lid_bf = (p_bap_bc_deleg_env->ntf_src_lid_bf & ~(CO_BIT(p_bap_bc_deleg_env->last_src_lid) - 1));
        if(ntf_src_lid_bf == 0)
        {
            ntf_src_lid_bf = p_bap_bc_deleg_env->ntf_src_lid_bf;
        }

        // retrieve source lid and update bit fields
        src_lid = co_ctz(ntf_src_lid_bf);
        p_bap_bc_deleg_env->ntf_src_lid_bf &= ~CO_BIT(src_lid);
        p_bap_bc_deleg_env->last_src_lid = src_lid;

        // send notification
        if(bap_bc_deleg_send_ntf(src_lid) == GAF_ERR_NO_ERROR)
        {
            p_bap_bc_deleg_env->wait_ntf_cmp = true;
        }
    }

    // if there is another procedure waiting to be executed or notification to transmit, defer it again
    if(   (p_bap_bc_deleg_env->defer_proc_src_lid_bf != 0)
       || ((p_bap_bc_deleg_env->ntf_src_lid_bf != 0) && !p_bap_bc_deleg_env->wait_ntf_cmp))
    {
        co_djob_reg(&(p_bap_bc_deleg_env->defer));
    }
}


/**
 ****************************************************************************************
 * @brief Update next procedure to execute according to an external request
 *
 * @param[in] src_lid          Source local identifier
 * @param[in] con_lid          Connection Local identifier
 * @param[in] pa_sync_req      Periodic Sync state requested (@see enum bap_bc_pa_sync)
 * @param[in] big_sync_bf_req  Bit field of BIG stream to establish (0 means terminate Sink)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_proc_state_update(uint8_t src_lid, uint8_t con_lid, uint8_t pa_sync_req,
                                             uint32_t big_sync_bf_req)
{
    bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

    p_src_info->proc_con_lid = con_lid;

    if(pa_sync_req == BAP_BC_PA_SYNC_SYNC)
    {
        if(p_src_info->pa_sync_state != BAP_BC_RX_STATE_PA_SYNCED)
        {
            // mark that PA sync must be established
            SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_ESTAB);
        }
    }
    else if(p_src_info->pa_sync_state == BAP_BC_RX_STATE_PA_SYNCED)
    {
        // mark that PA sync must be terminated
        SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_TERM);
    }

    // BIG Establish request
    if(big_sync_bf_req != 0)
    {
        // PA sync and not in terminate procedure or PA sync waiting to be established
        bool pa_sync_ok = (   (   (GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ) != BAP_BC_DELEG_REQ_TERM)
                               && (p_src_info->pa_sync_state == BAP_BC_RX_STATE_PA_SYNCED))
                           || (GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ) == BAP_BC_DELEG_REQ_ESTAB));

        // check if not already established and PA sync is onto an expected state
        if(   pa_sync_ok
           && ((p_src_info->big_sync_state_bf == 0) || (p_src_info->big_sync_state_bf == BAP_BC_BIG_SYNC_FAILED)))
        {
            p_src_info->big_sync_bf_exp = big_sync_bf_req;
            SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ, BAP_BC_DELEG_REQ_ESTAB);
        }
    }
    // BIG terminate request
    else if((p_src_info->big_sync_state_bf != 0) && (p_src_info->big_sync_state_bf != BAP_BC_BIG_SYNC_FAILED))
    {
        SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ, BAP_BC_DELEG_REQ_TERM);
    }
}


/**
 ****************************************************************************************
 * @brief Continue Procedure execution
 *
 * @param[in] src_lid          Source local identifier
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_proc_continue(uint8_t src_lid)
{
    bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
    uint8_t next_proc = BAP_BC_DELEG_PROC_NONE;

    SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_APP_USER, false);

    do
    {
        // PA Sync establish
        if(GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ) == BAP_BC_DELEG_REQ_ESTAB)
        {
           if(p_src_info->pa_sync_state != BAP_BC_RX_STATE_PA_SYNCED)
           {
               next_proc = BAP_BC_DELEG_PROC_PA_SYNC_ESTAB;
               break;
           }
           else
           {
               SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_NONE);
           }
        }
        // PA Sync terminate
        else if(GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ) == BAP_BC_DELEG_REQ_TERM)
        {
           if(p_src_info->pa_sync_state == BAP_BC_RX_STATE_PA_SYNCED)
           {
               next_proc = BAP_BC_DELEG_PROC_PA_SYNC_DISABLE;
               break;
           }
           else
           {
               SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_NONE);
           }
        }

        // BIG Sink establish
        if(GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ) == BAP_BC_DELEG_REQ_ESTAB)
        {
           if(   (p_src_info->pa_sync_state == BAP_BC_RX_STATE_PA_SYNCED)
              && ((p_src_info->big_sync_state_bf == 0) || (p_src_info->big_sync_state_bf == BAP_BC_BIG_SYNC_FAILED)))
           {
               // BIG Info Report must be received
               if(GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_INFO_RECV))
               {
                   // If encrypted, Broadcast code shall be known
                   if(  !GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_ENC)
                      || GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BCST_CODE_RECV))
                   {
                       next_proc = BAP_BC_DELEG_PROC_BIG_SINK_ESTAB;
                   }
                   else
                   {
                       // Ask for broacast code reception
                       p_src_info->big_enc_state = BAP_BC_RX_STATE_ENC_CODE_REQUIRED;
                       bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
                   }
               }
               break;
           }
           else
           {
               SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ, BAP_BC_DELEG_REQ_NONE);
           }
        }

        // BIG Sink terminate
        if(GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ) == BAP_BC_DELEG_REQ_TERM)
        {
           if((p_src_info->big_sync_state_bf != 0) && (p_src_info->big_sync_state_bf != BAP_BC_BIG_SYNC_FAILED))
           {
               next_proc = BAP_BC_DELEG_PROC_BIG_SINK_DISABLE;
               break;
           }
           else
           {
               SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ, BAP_BC_DELEG_REQ_NONE);
           }
        }
    } while(0);

    p_src_info->proc_type = next_proc;

    // defer handling of procedure execution
    if(next_proc != BAP_BC_DELEG_PROC_NONE)
    {
        p_bap_bc_deleg_env->defer_proc_src_lid_bf |= CO_BIT(src_lid);
        co_djob_reg(&(p_bap_bc_deleg_env->defer));
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */


/*
 ****************************************************************************************
 * GATT CALLBACK
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when an event has been sent
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // mark that notification transmission is done
    p_bap_bc_deleg_env->wait_ntf_cmp = false;

    // if some other notification to send, do it in background
    if(p_bap_bc_deleg_env->ntf_src_lid_bf != 0)
    {
        co_djob_reg(&(p_bap_bc_deleg_env->defer));
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when peer client wants to read value of an attribute
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] token         Procedure token that must be returned in confirmation function
 * @param[in] hdl           Attribute handle
 * @param[in] offset        Data offset
 * @param[in] max_length    Maximum data length to return
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                                uint16_t hdl, uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Buffer
    co_buf_t* p_buf = NULL;
    uint8_t att_idx;
    uint8_t src_lid;
    // retrieve attribute index and source local identifier
    att_idx = bap_bc_deleg_att_idx_get(hdl, &src_lid);

    switch(att_idx)
    {
        case BAP_BC_DELEG_ATT_RX_STATE_VAL:
        {
            status = bap_bc_deleg_prepare_buf_rx_state(src_lid, offset, max_length, &p_buf);
        } break;
        case BAP_BC_DELEG_ATT_RX_STATE_CFG:
        {
            status = bap_bc_deleg_prepare_buf_cfg(con_lid, src_lid, &p_buf);
        } break;
        default: { /* Nothing to do */ } break;
    }

    // Provide the prepared buffer to GATT
    gatt_srv_att_read_get_cfm(con_lid, user_lid, token, status, (p_buf) ? p_buf->data_len : 0, p_buf);

    // Release the buffer
    co_buf_release(p_buf);
}

/**
 ****************************************************************************************
 * @brief Callback function called when an attribute has been written by a peer client device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] token         Procedure token that must be returned in confirmation function
 * @param[in] hdl           Attribute handle
 * @param[in] offset        Data offset
 * @param[in] p_data        Pointer to buffer that contains data to write starting from offset
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                               uint16_t offset, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    uint8_t att_idx;
    uint8_t src_lid;
    // retrieve attribute index and source local identifier
    att_idx = bap_bc_deleg_att_idx_get(hdl, &src_lid);

    switch(att_idx)
    {
        case BAP_BC_DELEG_ATT_CP_VAL:
        {
            // Broadcast Audio Scan Control Point characteristic has been written
            status = bap_bc_deleg_cp_written(con_lid, p_buf);
        } break;
        case BAP_BC_DELEG_ATT_RX_STATE_CFG:
        {
            // Client Characteristic Configuration descriptor for Broadcast RX State characteristic has been written
            status = bap_bc_deleg_cli_cfg_written(con_lid, src_lid, p_buf);
        } break;
        default: { /* Nothing to do */ } break;
    }

    // Inform GATT about handling
    gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
}

/// Set of callbacks functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t bap_bc_deleg_gatt_cb = {
    .cb_event_sent    = bap_bc_deleg_gatt_cb_event_sent,
    .cb_att_read_get  = bap_bc_deleg_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get  = NULL,
    .cb_att_val_set   = bap_bc_deleg_gatt_cb_att_val_set,
};

/*
 ****************************************************************************************
 * BAP BROADCAST SCAN CALLBACK
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Internal callback function called each time a Broadcast scan command has been completed
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] cmd_code      Command code (@see enum bap_bc_scan_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_cb_pa_cmp_evt(uint8_t pa_lid, uint8_t src_lid, uint16_t cmd_code, uint16_t status)
{
    if((cmd_code == BAP_BC_SCAN_PA_SYNCHRONIZE) || (cmd_code == BAP_BC_SCAN_PA_SYNCHRONIZE_CON))
    {
        bap_bc_deleg_src_t* p_src_info;
        ASSERT_ERR((p_bap_bc_deleg_env != NULL) && (src_lid < p_bap_bc_deleg_env->nb_srcs));
        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
        ASSERT_ERR(GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ) == BAP_BC_DELEG_REQ_ESTAB);
        ASSERT_ERR(p_src_info->pa_lid == pa_lid);

        // an error occurs, stop procedure
        if(status != GAF_ERR_NO_ERROR)
        {
            // not able to establish a periodic sync - mark procedure done
            SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_NONE);
            p_src_info->pa_sync_state = BAP_BC_RX_STATE_PA_FAILED;
            // defer state update notification
            bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);

            bap_bc_deleg_proc_continue(src_lid);
        }
        // If PAST expected, inform that it waits for Periodic sync info on connection
        else if(cmd_code == BAP_BC_SCAN_PA_SYNCHRONIZE_CON)
        {
            p_src_info->pa_sync_state = BAP_BC_RX_STATE_PA_SYNCINFO_REQ;
            // defer state update notification
            bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
        }

        // Send command complete event if initiated by application
        if(GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_APP_USER))
        {
            p_bap_bc_deleg_env->p_cb->cb_cmp_evt(BAP_BC_DELEG_PA_SYNCHRONIZE, status, src_lid);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Internal callback function called when periodic sync has been established
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] p_adv_addr    Pointer to periodic advertising address information
 * @param[in] serv_data     Only valid for a Periodic Advertising Sync Transfer, else ignore
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_cb_pa_established(uint8_t pa_lid, uint8_t src_lid, const gap_per_adv_bdaddr_t* p_adv_addr,
                                             uint16_t serv_data)
{
    bap_bc_deleg_src_t* p_src_info;
    ASSERT_ERR((p_bap_bc_deleg_env != NULL) && (src_lid < p_bap_bc_deleg_env->nb_srcs));
    p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
    ASSERT_ERR(GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ) == BAP_BC_DELEG_REQ_ESTAB);
    ASSERT_ERR(p_src_info->pa_lid == pa_lid);

    // check if periodic adv address is correct
    if(memcmp(p_adv_addr, &(p_src_info->src), sizeof(gap_per_adv_bdaddr_t)) != 0)
    {
        // terminate synchronization
        bap_bc_scan_pa_terminate(pa_lid);
    }
    else
    {
        SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_INFO_RECV, false);

        // Wait for BIG Info data before starting BIG establishment procedure
        SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_NONE);
        p_src_info->proc_type = BAP_BC_DELEG_PROC_NONE;

        // defer state update notification
        p_src_info->pa_sync_state = BAP_BC_RX_STATE_PA_SYNCED;
        bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
    }
}

/**
 ****************************************************************************************
 * @brief Internal callback function called as result of @see bap_bc_scan_pa_terminate function or if
 *        the periodic sync establishment is canceled or periodic sync is lost
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_cb_pa_terminated(uint8_t pa_lid, uint8_t src_lid, uint16_t reason)
{
    bap_bc_deleg_src_t* p_src_info;
    ASSERT_ERR((p_bap_bc_deleg_env != NULL) && (src_lid < p_bap_bc_deleg_env->nb_srcs));
    p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
    ASSERT_ERR(p_src_info->pa_lid == pa_lid);

    if(GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ) == BAP_BC_DELEG_REQ_ESTAB)
    {
        // change PA Sync state
        p_src_info->pa_sync_state = GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_WAIT_PAST)
                                  ? BAP_BC_RX_STATE_PA_FAILED : BAP_BC_RX_STATE_PA_NO_PAST;

        // Mark procedure finished
        p_src_info->proc_type     = BAP_BC_DELEG_PROC_NONE;
    }
    else
    {
        // change PA Sync state
        p_src_info->pa_sync_state = BAP_BC_RX_STATE_PA_NOT_SYNCED;
    }

    SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ,  BAP_BC_DELEG_REQ_NONE);
    // continue procedure execution
    bap_bc_deleg_proc_continue(src_lid);

    // defer state update notification
    bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);

}

/**
 ****************************************************************************************
 * @brief Internal callback function called when a BIG Info report is received
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] p_report      Pointer to structure that contains Big Info data
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_cb_big_info_report(uint8_t pa_lid, uint8_t src_lid, const gap_big_info_t* p_report)
{
    bap_bc_deleg_src_t* p_src_info;
    ASSERT_ERR((p_bap_bc_deleg_env != NULL) && (src_lid < p_bap_bc_deleg_env->nb_srcs));
    p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
    ASSERT_ERR(p_src_info->pa_lid == pa_lid);

    // BigInfo report expected
    if(!GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_INFO_RECV))
    {
        SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_INFO_RECV, true);
        SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_ENC,       p_report->encrypted);
        p_src_info->nb_bis = p_report->num_bis;

        if(p_report->encrypted)
        {
            SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BCST_CODE_RECV, false);
            p_src_info->big_enc_state = BAP_BC_RX_STATE_ENC_CODE_REQUIRED;
            // defer state update notification
            bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
        }
        // check if BIG SINK can be established
        else if(   (GETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ) == BAP_BC_DELEG_REQ_ESTAB)
                && (p_src_info->proc_type == BAP_BC_DELEG_PROC_NONE))
        {
            bap_bc_deleg_proc_continue(src_lid);
        }
    }
}

/// Broadcast delegator scan interface
__STATIC const bap_bc_scan_int_cb_t bap_bc_deleg_scan_cb =
{
        .cb_cmp_evt         = bap_bc_deleg_cb_pa_cmp_evt,
        .cb_pa_established  = bap_bc_deleg_cb_pa_established,
        .cb_pa_terminated   = bap_bc_deleg_cb_pa_terminated,
        .cb_big_info_report = bap_bc_deleg_cb_big_info_report,
};

/*
 ****************************************************************************************
 * BAP BROADCAST SINK CALLBACK
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a Broadcast sink command has been completed
 *
 * @param[in] grp_lid       Broadcast group local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] cmd_code      Command code (@see enum bap_bc_sink_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_cb_sink_cmp_evt(uint8_t grp_lid, uint8_t src_lid, uint16_t cmd_code, uint16_t status)
{
    do
    {
        bap_bc_deleg_src_t* p_src_info;

        // check source is available
        if(   (src_lid < p_bap_bc_deleg_env->nb_srcs)
           && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) != 0)) break;

        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        if(status != GAF_ERR_NO_ERROR)
        {
            SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ, BAP_BC_DELEG_REQ_NONE);
            bap_bc_deleg_proc_continue(src_lid);

            // termination procedure
            if((p_src_info->proc_type == BAP_BC_DELEG_PROC_BIG_SINK_ESTAB) && (cmd_code == BAP_BC_SINK_ENABLE))
            {
                SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ, BAP_BC_DELEG_REQ_NONE);
                bap_bc_deleg_proc_continue(src_lid);

                if(   !GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_APP_USER)
                   && (p_src_info->big_sync_state_bf != BAP_BC_BIG_SYNC_FAILED))
                {
                    p_src_info->big_sync_state_bf = BAP_BC_BIG_SYNC_FAILED;
                    bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
                }
            }
        } // else wait for cb_status

        if(GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_APP_USER))
        {
            p_bap_bc_deleg_env->p_cb->cb_cmp_evt(BAP_BC_DELEG_BIG_SYNCHRONIZE, status, src_lid);
        }
    } while(0);
}

/**
 ****************************************************************************************
 * @brief Inform upper layer about status of synchronization with a Broadcast Group
 *
 * @param[in] grp_lid           Broadcast group local index
 * @param[in] src_lid           Source Local identifier
 * @param[in] state             Broadcast Sink state (@see enum bap_bc_sink_state)
 * @param[in] stream_pos_bf     Stream position bit field in broadcast group to receive
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_cb_sink_status(uint8_t grp_lid, uint8_t src_lid, uint8_t state, uint32_t stream_pos_bf)
{
    do
    {
        bool notify = false;
        bap_bc_deleg_src_t* p_src_info;

        // check source is available
        if((src_lid < p_bap_bc_deleg_env->nb_srcs) && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) != 0)) break;

        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        switch(state)
        {
            case BAP_BC_SINK_ESTABLISHED:
            {
                p_src_info->big_sync_state_bf = stream_pos_bf;
                p_src_info->big_enc_state     = GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_ENC)
                                              ? BAP_BC_RX_STATE_ENC_DECRYPTING : BAP_BC_RX_STATE_ENC_NOT_ENCRYPTED;

                notify = true;
            } break;
            case BAP_BC_SINK_FAILED:
            case BAP_BC_SINK_CANCELLED:
            {
                p_src_info->big_sync_state_bf = BAP_BC_BIG_SYNC_FAILED;
                notify = true;
            } break;
            case BAP_BC_SINK_MIC_FAILURE:
            {
                // mark that broadcast code shall be refreshed
                p_src_info->big_enc_state = BAP_BC_RX_STATE_ENC_CODE_REQUIRED;
                SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BCST_CODE_RECV, false);
            }
            // no break;
            case BAP_BC_SINK_LOST:
            case BAP_BC_SINK_PEER_TERMINATE:
            case BAP_BC_SINK_UPPER_TERMINATE:
            {
                p_src_info->big_sync_state_bf = 0;
                p_src_info->big_enc_state     = BAP_BC_RX_STATE_ENC_NOT_ENCRYPTED;
                notify = true;
            } break;
            default: { /* Nothing to do */ } break;
        }

        if(   (p_src_info->proc_type == BAP_BC_DELEG_PROC_BIG_SINK_ESTAB)
           || (p_src_info->proc_type == BAP_BC_DELEG_PROC_BIG_SINK_DISABLE))
        {
            SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ, BAP_BC_DELEG_REQ_NONE);
            bap_bc_deleg_proc_continue(src_lid);
        }

        if(notify)
        {
            bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
        }
    } while(0);
}

/**
 ****************************************************************************************
 * @brief Get information about how to establish BIG Sink:
 *           - Periodic ADV sync local identifier
 *           - If encrypted, value of broadcast code
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  src_lid           Source Local identifier
 * @param[out] p_pa_lid          Pointer to periodic adv sync local identifier
 * @param[out] pp_bcast_code     Pointer to broadcast code information, returns NULL if not encrypted
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_deleg_cb_sink_info_get(uint8_t grp_lid, uint8_t src_lid, uint8_t* p_pa_lid,
                                                 const gaf_bcast_code_t** pp_bcast_code)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_deleg_src_t* p_src_info;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL) break;

        // check source is available
        if(   (src_lid < p_bap_bc_deleg_env->nb_srcs)
           && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) != 0)) break;

        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        // BIG Sink establishment can be performed only if BIG Sink under establishment
        if (p_src_info->proc_type != BAP_BC_DELEG_PROC_BIG_SINK_ESTAB) break;

        // provide information about the stream
        *p_pa_lid = p_src_info->pa_lid;

        if(GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_ENC))
        {
            *pp_bcast_code = &(p_src_info->bcast_code);
        }
        else
        {
            *pp_bcast_code = NULL;
        }

        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

/// Broadcast delegator sink interface
__STATIC const bap_bc_sink_int_cb_t bap_bc_deleg_sink_cb =
{
    .cb_cmp_evt  = bap_bc_deleg_cb_sink_cmp_evt,
    .cb_status  = bap_bc_deleg_cb_sink_status,
    .cb_info_get = bap_bc_deleg_cb_sink_info_get,
};


/*
 ****************************************************************************************
 * GAF ADAPTATION LAYER ADVERTISING CALLBACK
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_adv_start function.
 *
 * if succeed the advertising is started.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] status        Start status code (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_solicite_cb_start_cmp(uint8_t act_lid, uint16_t dummy, uint16_t status)
{
    ASSERT_ERR(p_bap_bc_deleg_env != NULL);

    // if an error occur
    if(status != GAF_ERR_NO_ERROR)
    {
        p_bap_bc_deleg_env->solicite_act_lid = GAF_INVALID_LID;
        gaf_al_adv_remove(act_lid);
    }

    p_bap_bc_deleg_env->p_cb->cb_cmp_evt(BAP_BC_DELEG_START_SOLICITE , status, GAF_INVALID_LID);
}

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_adv_stop function or if
 *        the advertising is stopped due to an external event.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_solicite_cb_stopped(uint8_t act_lid, uint16_t dummy, uint16_t reason)
{
    ASSERT_ERR(p_bap_bc_deleg_env != NULL);

    // inform that solicitation is stopped
    p_bap_bc_deleg_env->p_cb->cb_solicite_stopped(reason);

    // this means that stop has been initiated by local applcation
    if(p_bap_bc_deleg_env->solicite_act_lid == GAF_INVALID_LID)
    {
        p_bap_bc_deleg_env->p_cb->cb_cmp_evt(BAP_BC_DELEG_STOP_SOLICITE , GAF_ERR_NO_ERROR, GAF_INVALID_LID);
    }

    // remove activity
    p_bap_bc_deleg_env->solicite_act_lid = GAF_INVALID_LID;
    gaf_al_adv_remove(act_lid);
}

/**
 ****************************************************************************************
 * @brief  Callback function called as result of @see gaf_al_adv_data_upd function
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] status        Data update satus code (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_solicite_cb_data_upd_cmp(uint8_t act_lid, uint16_t dummy, uint16_t status)
{
    // Nothing to do
}

/// Advertising activity callback
__STATIC const gaf_al_adv_cb_t bap_bc_deleg_solicite_cb =
{
    .cb_start_cmp    = bap_bc_deleg_solicite_cb_start_cmp,
    .cb_stopped      = bap_bc_deleg_solicite_cb_stopped,
    .cb_data_upd_cmp = bap_bc_deleg_solicite_cb_data_upd_cmp,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void bap_bc_deleg_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_bap_bc_deleg_env)
        {
            uint8_t src_lid;
            for(src_lid = 0 ; src_lid < p_bap_bc_deleg_env->nb_srcs ; src_lid++)
            {
                 bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
                 // remove allocated metadata
                 if(p_src_info->p_metadata != NULL)
                 {
                    ke_free((void*)p_src_info->p_metadata);
                 }
            }

            // Free the environment
            ke_free(p_bap_bc_deleg_env);
        }
    }

    // Reset pointer to environment
    p_bap_bc_deleg_env = NULL;
}

void bap_bc_deleg_disconnect(uint8_t con_lid)
{
    if (p_bap_bc_deleg_env)
    {
        uint8_t src_lid;
        for(src_lid = 0 ; src_lid < p_bap_bc_deleg_env->nb_srcs ; src_lid++)
        {
            p_bap_bc_deleg_env->sources[src_lid].cli_cfg_bf &= ~CO_BIT(con_lid);
        }
    }
}

uint16_t bap_bc_deleg_configure(const bap_bc_deleg_cb_t* p_cb, const bap_bc_deleg_cfg_t* p_cfg)
{
    // Status
    uint16_t status;
    uint8_t  user_lid = GATT_INVALID_USER_LID;
    bap_bc_deleg_env_t* p_env = NULL;

    do
    {
        uint16_t start_hdl;
        // Check provided parameters
        if ((p_cb == NULL)
                || (p_cfg == NULL)
                || (p_cb->cb_cmp_evt == NULL)
                || (p_cb->cb_solicite_stopped == NULL)
                || (p_cb->cb_bond_data == NULL)
                || (p_cb->cb_remote_scan == NULL)
                || (p_cb->cb_source_add_req == NULL)
                || (p_cb->cb_source_update_req == NULL)
                || (p_cb->cb_source_remove_req == NULL)
                || (p_cfg->nb_srcs == 0)
                || (p_cfg->nb_srcs > BAP_BC_DELEG_SRC_NB_MAX))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        if (p_bap_bc_deleg_env != NULL)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Register as GATT User
        status = gatt_user_srv_register(co_max(L2CAP_COC_MTU_MIN, p_cfg->pref_mtu),
                                        0, &bap_bc_deleg_gatt_cb, &user_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // Register Broadcast Audio Scan Service
        {
            // Number of attributes in the service
            uint8_t nb_atts = BAP_BC_DELEG_ATT_RX_STATE_CHAR + (p_cfg->nb_srcs * BAP_BC_DELEG_RX_STATE_ATT_NB);
            // Allocate a structure in which attribute information will be set
            gatt_att16_desc_t* p_bass_att = (gatt_att16_desc_t*)ke_malloc(nb_atts * sizeof(gatt_att16_desc_t), KE_MEM_KE_MSG);

            if (p_bass_att != NULL)
            {
                // Attribute counter
                uint8_t att_cnt = BAP_BC_DELEG_ATT_RX_STATE_CHAR;
                // Source local index
                uint8_t src_lid;

                start_hdl = p_cfg->shdl;

                // Copy information about first attributes
                memcpy(&p_bass_att[0], &bap_bc_deleg_att[0], (BAP_BC_DELEG_ATT_RX_STATE_CHAR * sizeof(gatt_att16_desc_t)));

                for (src_lid = 0; src_lid < p_cfg->nb_srcs; src_lid++, att_cnt += BAP_BC_DELEG_RX_STATE_ATT_NB)
                {
                    // Copy information for adding of Broadcast Receive State characteristic
                    memcpy(&p_bass_att[att_cnt], &bap_bc_deleg_att[BAP_BC_DELEG_ATT_RX_STATE_CHAR],
                           (BAP_BC_DELEG_RX_STATE_ATT_NB * sizeof(gatt_att16_desc_t)));
                }

                // Add the service in the database
                status = gatt_db_svc16_add(user_lid, SVC_SEC_LVL(NO_AUTH), GATT_SVC_BCAST_AUDIO_SCAN,
                                           nb_atts, NULL, p_bass_att, nb_atts, &start_hdl);


                ke_free(p_bass_att);
                if(status != GAF_ERR_NO_ERROR) break;
            }
            else
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
                break;
            }
        }

        // Allocate environment
        {
            uint16_t env_size = sizeof(bap_bc_deleg_env_t) + (p_cfg->nb_srcs * sizeof(bap_bc_deleg_src_t));
            p_env = (bap_bc_deleg_env_t*)ke_malloc(env_size, KE_MEM_ENV);

            if (!p_env)
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
                break;
            }

            // Initialize environment content
            memset(p_env, 0, env_size);
            p_env->nb_srcs          = p_cfg->nb_srcs;
            p_env->p_cb             = p_cb;
            p_env->user_lid         = user_lid;
            p_env->shdl             = start_hdl;
            p_env->solicite_act_lid = GAF_INVALID_LID;
            // mark list of available sources
            p_env->ava_src_lid_bf = (CO_BIT(p_cfg->nb_srcs) - 1);

            co_djob_prepare(&(p_env->defer), bap_bc_deleg_cb_defer, NULL);
        }

        p_bap_bc_deleg_env = p_env;
    } while (0);

    if (status != GAF_ERR_NO_ERROR)
    {
        // remove GATT user
        if(user_lid != GATT_INVALID_USER_LID)
        {
            gatt_user_unregister(user_lid);
        }

        // Free the environment
        if(p_env != NULL)
        {
            ke_free(p_env);
        }
    }

    return (status);
}

const bap_bc_scan_int_cb_t* bap_bc_deleg_scan_itf_get(void)
{
    return &(bap_bc_deleg_scan_cb);
}

const bap_bc_sink_int_cb_t* bap_bc_deleg_sink_itf_get(void)
{
    return &(bap_bc_deleg_sink_cb);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t bap_bc_deleg_restore_bond_data(uint8_t con_lid, uint8_t cfg_bf, uint8_t evt_bf)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        uint8_t src_lid_bf_mask;
        uint32_t con_lid_bit = CO_BIT(con_lid);

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // Check if connection active
        if(gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL) break;

        // ensure that cfg_bf and evt_bf are valid
        src_lid_bf_mask  = (CO_BIT(p_bap_bc_deleg_env->nb_srcs) - 1);
        cfg_bf          &= src_lid_bf_mask;
        evt_bf          &= cfg_bf;

        // loop on sources to configure CCC and trigger notifications
        while(cfg_bf != 0)
        {
            uint8_t src_lid      = co_ctz(cfg_bf);
            uint8_t src_lid_bit  = CO_BIT(src_lid);
            bap_bc_deleg_src_t* p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
            cfg_bf              &= ~src_lid_bit;

            p_src_info->cli_cfg_bf |= con_lid_bit;
            if((evt_bf & src_lid_bit) != 0)
            {
                bap_bc_deleg_defer_source_ntf(src_lid, con_lid_bit);
            }
        }
        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

uint16_t bap_bc_deleg_source_add(const gap_per_adv_bdaddr_t* p_addr, const gaf_ltv_t* p_metadata, uint8_t* p_src_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        uint8_t src_lid;
        bap_bc_deleg_src_t* p_src_info;
        gaf_ltv_t* p_metadata_copy = NULL;

        // Null BD address
        const uint8_t null_addr[GAP_BD_ADDR_LEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // Check Address info
        if(   (p_addr == NULL)
           || (p_addr->addr_type >= BAP_BC_SRC_ADDR_TYPE_MAX)
           || (p_addr->adv_sid > SYNC_SID_MAX)
           || (memcmp(p_addr->addr, &null_addr[0], GAP_BD_ADDR_LEN) == 0))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // check if address not already present
        if(bap_bc_deleg_find_source(p_addr, NULL) != GAF_ERR_INVALID_SRC) break;

        // check  new source can be allocated
        if(p_bap_bc_deleg_env->ava_src_lid_bf == 0)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // copy metadata
        if(p_metadata != NULL)
        {
            p_metadata_copy = (gaf_ltv_t*) ke_malloc(sizeof(gaf_ltv_t) + p_metadata->len, KE_MEM_ATT_DB);
            if(p_metadata_copy == NULL)
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
                break;
            }
            p_metadata_copy->len = p_metadata->len;
            memcpy(p_metadata_copy->data, p_metadata->data, p_metadata->len);
        }

        // Retrieve available source
        src_lid = co_ctz(p_bap_bc_deleg_env->ava_src_lid_bf);
        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);
        // mark source added
        p_bap_bc_deleg_env->ava_src_lid_bf &= ~(CO_BIT(src_lid));

        // Fill address and metadata info
        p_src_info->src        = *p_addr;
        p_src_info->p_metadata = p_metadata_copy;

        // return allocated source LID
        *p_src_lid = src_lid;

        // inform peer devices about added source
        bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

uint16_t bap_bc_deleg_source_update(uint8_t src_lid, const gaf_ltv_t* p_metadata)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_deleg_src_t* p_src_info;
        gaf_ltv_t* p_metadata_new = NULL;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // check source is available
        if(   (src_lid < p_bap_bc_deleg_env->nb_srcs)
           && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) != 0)) break;

        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        // check if old metadata block should be removed
        if((p_metadata == NULL) || (p_metadata->len > p_src_info->p_metadata->len))
        {
            if(p_metadata != NULL)
            {
                p_metadata_new = (gaf_ltv_t*) ke_malloc(sizeof(gaf_ltv_t) + p_metadata->len, KE_MEM_ATT_DB);
                if(p_metadata_new == NULL)
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }
            }

            ke_free((void*)p_src_info->p_metadata);
        }
        else
        {
            // reuse buffer to reduce memory fragmentation
            p_metadata_new = (gaf_ltv_t*) p_src_info->p_metadata;
        }

        // copy new metadata
        if(p_metadata != NULL)
        {
            p_metadata_new->len = p_metadata->len;
            memcpy(p_metadata_new->data, p_metadata->data, p_metadata->len);
        }
        p_src_info->p_metadata = p_metadata_new;

        // inform peer devices about modified source
        bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

uint16_t bap_bc_deleg_source_remove(uint8_t src_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_deleg_src_t* p_src_info;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // check source is available
        if(   (src_lid < p_bap_bc_deleg_env->nb_srcs)
           && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) != 0)) break;

        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        // remove can be performed only if no PA sync and no BIG sync are established
        if (   (p_src_info->proc_type != BAP_BC_DELEG_PROC_NONE)
            || (p_src_info->pa_sync_state == BAP_BC_RX_STATE_PA_SYNCED)
            || (   (p_src_info->big_sync_state_bf != BAP_BC_BIG_SYNC_FAILED)
                && (p_src_info->big_sync_state_bf != 0))) break;

        // remove source
        bap_bc_deleg_source_cleanup(src_lid, true);

        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

uint16_t bap_bc_deleg_start_solicite(uint16_t timeout_s, uint32_t context_bf, const bap_bc_adv_param_t* p_adv_param,
                                     const gaf_ltv_t* p_adv_data)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    uint8_t adv_act_lid = GAF_INVALID_LID;
    co_buf_t* p_buf = NULL;

    do
    {
        gaf_al_adv_param_t param;
        uint8_t* p_data;
        uint8_t adv_data_len = (p_adv_data != NULL) ? p_adv_data->len : 0;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // check if no solicitation on-going
        if(p_bap_bc_deleg_env->solicite_act_lid != GAF_INVALID_LID) break;

        // Allocate buffer
        if(co_buf_alloc(&p_buf, 0, adv_data_len + GAP_AD_TOTAL_LEN(GAF_ADV_AUDIO_SCAN_SVC_DATA_LENGTH),
                        0) != CO_BUF_ERR_NO_ERROR)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // prepare advertising parameters
        param.adv_intv_min_slot      = p_adv_param->adv_intv_min_slot;
        param.adv_intv_max_slot      = p_adv_param->adv_intv_max_slot;
        param.disc_mode              = GAPM_ADV_MODE_GEN_DISC;
        param.own_addr_type          = GAPM_STATIC_ADDR;
        param.chnl_map               = p_adv_param->chnl_map;
        param.phy_prim               = p_adv_param->phy_prim;
        param.phy_second             = p_adv_param->phy_second;
        param.max_skip               = 0;
        param.adv_sid                = p_adv_param->adv_sid;
        param.max_tx_pwr             = GAF_AL_ADV_TX_POWER_DEFAULT;

        // create advertising activity
        status = gaf_al_adv_create(0, &param, &bap_bc_deleg_solicite_cb, &adv_act_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // prepare buffer
        p_data = co_buf_data(p_buf);

        // Broadcast audio scam service
        *p_data = GAF_ADV_AUDIO_SCAN_SVC_DATA_LENGTH;
        p_data += 1;
        *p_data = GAP_AD_TYPE_SERVICE_16_BIT_DATA;
        p_data += 1;
        co_write16p(p_data, co_btohs(GATT_SVC_BCAST_AUDIO_SCAN));
        p_data += 2;
        co_write32p(p_data, co_btohl(context_bf));
        p_data += 4;

        // copy advertising data
        if(p_adv_data != NULL)
        {
            memcpy(p_data, p_adv_data->data, adv_data_len);
        }

        // start advertising
        status = gaf_al_adv_start(adv_act_lid, p_buf, timeout_s);
        if(status != GAF_ERR_NO_ERROR) break;

        // store advertising activity identifier
        p_bap_bc_deleg_env->solicite_act_lid = adv_act_lid;
    } while(0);

    // buffer no more neeed
    if(p_buf != NULL)
    {
        co_buf_release(p_buf);
    }

    // If an error occurs, remove advertising activity
    if((status != GAF_ERR_NO_ERROR) && (adv_act_lid != GAF_INVALID_LID))
    {
         gaf_al_adv_remove(adv_act_lid);
    }

    return (status);
}

uint16_t bap_bc_deleg_stop_solicite(void)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // check if solicitation on-going
        if(p_bap_bc_deleg_env->solicite_act_lid == GAF_INVALID_LID) break;

        // start advertising
        status = gaf_al_adv_stop(p_bap_bc_deleg_env->solicite_act_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // mark solicitation disabled
        p_bap_bc_deleg_env->solicite_act_lid = GAF_INVALID_LID;
    } while(0);

    return (status);
}

uint16_t bap_bc_deleg_pa_synchronize(uint8_t src_lid, uint16_t skip, uint8_t report_filter_bf, uint16_t sync_to,
                                    uint16_t timeout_s)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_deleg_src_t* p_src_info;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // check source is available
        if(   (src_lid < p_bap_bc_deleg_env->nb_srcs)
           && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) != 0)) break;

        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        // PA sync can be performed only not established and no procedure on-going
        if (   (p_src_info->proc_type != BAP_BC_DELEG_PROC_NONE)
            || (p_src_info->pa_sync_state == BAP_BC_RX_STATE_PA_SYNCED)) break;

        // ask for periodic sync establishment
        status = bap_bc_scan_pa_synchronize_from_deleg(src_lid, &(p_src_info->src), skip, report_filter_bf, sync_to, timeout_s,
                                                &(p_src_info->pa_lid));

        if(status == GAF_ERR_NO_ERROR)
        {
            // mark procedure on-going
            SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_APP_USER,    true);
            SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_WAIT_PAST,   false);
            SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_PA_SYNC_REQ, BAP_BC_DELEG_REQ_ESTAB);
            p_src_info->proc_type = BAP_BC_DELEG_PROC_PA_SYNC_ESTAB;
        }
    } while(0);

    return (status);
}

uint16_t bap_bc_deleg_big_synchronize(uint8_t src_lid, uint32_t stream_pos_bf, const gaf_bcast_code_t* p_bcast_code,
                                     uint8_t mse, uint16_t timeout)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        uint32_t ava_stream_lid_bf;
        bap_bc_deleg_src_t* p_src_info;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // check source is available
        if(   (src_lid < p_bap_bc_deleg_env->nb_srcs)
           && ((p_bap_bc_deleg_env->ava_src_lid_bf & CO_BIT(src_lid)) != 0)) break;

        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        // BIG Sink establishment can be performed only if PA Sync established no BIG and no procedure on-going
        if (   (p_src_info->proc_type != BAP_BC_DELEG_PROC_NONE)
            || (p_src_info->pa_sync_state != BAP_BC_RX_STATE_PA_SYNCED)
            || (   (p_src_info->pa_sync_state != BAP_BC_BIG_SYNC_FAILED)
                && (p_src_info->big_sync_state_bf != 0))) break;

        // ensure that BIG Info received
        if(!GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_INFO_RECV)) break;

        // check that streams requested to sync are available in BIG
        ava_stream_lid_bf = CO_BIT(p_src_info->nb_bis) - 1;
        if((stream_pos_bf & ~ava_stream_lid_bf) != 0)
        {
            status = GAF_ERR_INVALID_PARAM;
        }

        // if BIG not encrypted
        if(!GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_ENC))
        {
            // ensure that broadcast code isn't used
            p_bcast_code = NULL;
        }
        // If BIG encrypted and broadcast code not provided
        else if(p_bcast_code == NULL)
        {
            // use received on
            if(GETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_BCST_CODE_RECV))
            {
                p_bcast_code = &(p_src_info->bcast_code);
            }
            // or reject request
            else
            {
                // ask for broadcast code reception
                p_src_info->big_enc_state = BAP_BC_RX_STATE_ENC_CODE_REQUIRED;
                bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);

                status = GAF_ERR_INVALID_PARAM; // TODO in fact not ready
                break;
            }
        }

        // ask for periodic sync establishment
        status = bap_bc_sink_enable_from_deleg(p_src_info->pa_lid, src_lid, stream_pos_bf, p_bcast_code, mse, timeout,
                                               &(p_src_info->grp_lid));

        if(status == GAF_ERR_NO_ERROR)
        {
            // mark procedure on-going
            SETB(p_src_info->info_bf, BAP_BC_DELEG_SRC_APP_USER, true);
            p_src_info->proc_type = BAP_BC_DELEG_PROC_BIG_SINK_ESTAB;
            SETF(p_src_info->info_bf, BAP_BC_DELEG_SRC_BIG_SINK_REQ, BAP_BC_DELEG_REQ_ESTAB);
        }
    } while(0);

    return (status);
}

uint16_t bap_bc_deleg_source_add_cfm(uint8_t src_lid, uint8_t con_lid, bool accept)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_deleg_src_t* p_src_info;
        co_buf_t* p_buf;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // module state
        if(src_lid >= p_bap_bc_deleg_env->nb_srcs) break;
        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        // check that add procedure is on-going
        if(p_src_info->proc_type != BAP_BC_DELEG_PROC_SOURCE_ADD) break;

        // check if connection lid is valid
        if(p_src_info->proc_con_lid != con_lid)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        status = GAF_ERR_NO_ERROR;
        p_buf = p_src_info->p_proc_buf;
        p_src_info->p_proc_buf = NULL;

        // if accepted
        if(accept)
        {
            bap_bc_deleg_buf_metadata_proc_t* p_meta = (bap_bc_deleg_buf_metadata_proc_t*) co_buf_metadata(p_buf);
            uint8_t data_len = co_buf_data_len(p_buf);

            // copy metadata in LTV format
            gaf_ltv_t* p_metadata = (gaf_ltv_t*) ke_malloc(data_len, KE_MEM_ATT_DB);
            memcpy(p_metadata, co_buf_data(p_buf), data_len);
            // save it in source.
            p_src_info->p_metadata = p_metadata;

            // update information about source
            p_src_info->src = p_meta->src;

            // retrieve next procedure to perform
            bap_bc_deleg_proc_state_update(src_lid, con_lid, p_meta->pa_sync_req, p_meta->big_sync_bf_req);

            // execute next step of procedure
            bap_bc_deleg_proc_continue(src_lid);

            // defer state update notification
            bap_bc_deleg_defer_source_ntf(src_lid, BAP_BC_DELEG_NTF_ALL_CLI);
        }
        else
        {
            // remove source
            bap_bc_deleg_source_cleanup(src_lid, false);
        }

        // mark buffer released - no more needed
        co_buf_release(p_buf);
    } while(0);

    return (status);
}

uint16_t bap_bc_deleg_source_update_cfm(uint8_t src_lid, uint8_t con_lid, bool accept)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_deleg_src_t* p_src_info;
        co_buf_t* p_buf;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // module state
        if(src_lid >= p_bap_bc_deleg_env->nb_srcs) break;
        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        // check that add procedure is on-going
        if(p_src_info->proc_type != BAP_BC_DELEG_PROC_SOURCE_UPDATE) break;

        // check if connection lid is valid
        if(p_src_info->proc_con_lid != con_lid)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        status = GAF_ERR_NO_ERROR;
        p_buf = p_src_info->p_proc_buf;
        p_src_info->p_proc_buf = NULL;

        // if accepted
        if(accept)
        {
            bap_bc_deleg_buf_metadata_proc_t* p_meta = (bap_bc_deleg_buf_metadata_proc_t*) co_buf_metadata(p_buf);
            uint8_t data_len = co_buf_data_len(p_buf);
            // copy metadata in LTV format
            gaf_ltv_t* p_metadata = p_src_info->p_metadata;

            if (data_len == 0)
            {
                if (p_metadata != NULL)
                {
                    ke_free(p_metadata);
                    p_metadata = NULL;
                }
            }
            else
            {
                if ((p_metadata != NULL)
                        && (p_metadata->len > data_len))
                {
                    ke_free(p_metadata);
                    p_metadata = NULL;
                }

                if (p_metadata == NULL)
                {
                    p_metadata = (gaf_ltv_t*) ke_malloc(data_len, KE_MEM_ATT_DB);
                }

                memcpy(p_metadata, co_buf_data(p_buf), data_len);
                p_metadata->len = data_len;
            }

            // save it in source.
            p_src_info->p_metadata = p_metadata;

            // retrieve next procedure to perform
            bap_bc_deleg_proc_state_update(src_lid, con_lid, p_meta->pa_sync_req, p_meta->big_sync_bf_req);

            // execute next step of procedure
            bap_bc_deleg_proc_continue(src_lid);
        }

        // mark buffer released - no more needed
        co_buf_release(p_buf);
    } while(0);

    return (status);
}


uint16_t bap_bc_deleg_source_remove_cfm(uint8_t src_lid, uint8_t con_lid, bool accept)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_deleg_src_t* p_src_info;

        // delegator not supported
        if(p_bap_bc_deleg_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // module state
        if(src_lid >= p_bap_bc_deleg_env->nb_srcs) break;
        p_src_info = &(p_bap_bc_deleg_env->sources[src_lid]);

        // check that add procedure is on-going
        if(p_src_info->proc_type != BAP_BC_DELEG_PROC_SOURCE_REMOVE) break;

        // check if connection lid is valid
        if(p_src_info->proc_con_lid != con_lid)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        status = GAF_ERR_NO_ERROR;

        co_buf_release(p_src_info->p_proc_buf);
        p_src_info->p_proc_buf = NULL;

        // if accepted - remove source
        if(accept)
        {
            bap_bc_deleg_source_cleanup(src_lid, true);
        }
    } while(0);

    return (status);
}

#endif //(GAF_BAP_BC_DELEG)

/// @} BAP_BC_DELEG
