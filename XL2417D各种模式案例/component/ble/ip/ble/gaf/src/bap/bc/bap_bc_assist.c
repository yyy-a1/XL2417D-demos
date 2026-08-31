/**
 ****************************************************************************************
 *
 * @file bap_bc_assist.c
 *
 * @brief Basic Audio Profile - Broadcast Assistant
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_ASSIST Basic Audio Profile - Broadcast Assistant
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_assist.h"          // BAP Broadcast Assistant Definitions

#if (GAF_BAP_BC_ASSIST)

#include "bap_bc_bass_int.h"        // Broadcast Audio Scan Service Definitions
#include "bap_bc_int.h"             // Broadcast Internal Definitions
#include "gaf_al.h"                 // GAF Adaptation Layer API
#include "gaf_int.h"                // Generic Audio Framework Internal Definitions
#include "gap.h"                    // GAP Definitions
#include "../codec/bap_codec.h"     // BAP Codec Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// TODO [LT]
#define BAP_BC_ASSIST_SCAN_PATTERN_SIZE             (3)
/// 1M PHY default Scan interval (10ms) in slots
#define BAP_BC_ASSIST_SCAN_INTERVAL_1M_DEFAULT      (16)
/// 1M PHY default Scan window (5ms) in slots
#define BAP_BC_ASSIST_SCAN_WINDOW_1M_DEFAULT        (8)

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// States for a connection
enum bap_bc_assist_con_state
{
    /// Discovering
    BAP_BC_ASSIST_CON_STATE_DISCOVERING = 0,
    /// Ready
    BAP_BC_ASSIST_CON_STATE_READY,
};

/// Discovery states
enum bap_bc_assist_disc_state
{
    /// Discovering service
    BAP_BC_ASSIST_DISC_STATE_SVC = 0,
    /// Read Broadcast Receive State characteristic value
    BAP_BC_ASSIST_DISC_STATE_READ,
    /// Enable sending of notifications for Broadcast Receive State characteristic
    BAP_BC_ASSIST_DISC_STATE_NTF,
};

/// General status bit field meaning
enum bap_bc_assist_status_bf
{
    /// Indicate if scan for Solicitation Requests is in progress
    BAP_BC_ASSIST_STATUS_SCANNING_POS = 7,
    BAP_BC_ASSIST_STATUS_SCANNING_BIT = CO_BIT(BAP_BC_ASSIST_STATUS_SCANNING_POS),
};

/// Connection status bit field meaning
enum bap_bc_assist_con_status_bf
{
    /// State
    BAP_BC_ASSIST_CON_STATUS_STATE_LSB = 0,
    BAP_BC_ASSIST_CON_STATUS_STATE_MASK = 0x03,

    /// Discovery state
    BAP_BC_ASSIST_CON_STATUS_DISC_STATE_LSB = 2,
    BAP_BC_ASSIST_CON_STATUS_DISC_STATE_MASK = 0x0C,

    /// Indicate if Broadcast Audio Scan Control Point characteristic is being written
    BAP_BC_ASSIST_CON_STATUS_CP_BUSY_POS = 6,
    BAP_BC_ASSIST_CON_STATUS_CP_BUSY_BIT = CO_BIT(BAP_BC_ASSIST_CON_STATUS_CP_BUSY_POS),

    /// Indicate if an error has been detected in a read value
    BAP_BC_ASSIST_CON_STATUS_ERROR_POS = 7,
    BAP_BC_ASSIST_CON_STATUS_ERROR_BIT = CO_BIT(BAP_BC_ASSIST_CON_STATUS_ERROR_POS),
};

/// Source status bit field meaning
enum bap_bc_assist_src_status_bf
{
    /// PAST procedure state
    BAP_BC_ASSIST_SRC_STATUS_PAST_STATE_LSB = 0,
    BAP_BC_ASSIST_SRC_STATUS_PAST_STATE_MASK = 0x0F,

    /// Indicate if Broadcast Code is expected from upper layer
    BAP_BC_ASSIST_SRC_STATUS_WAIT_BCAST_CODE_POS = 5,
    BAP_BC_ASSIST_SRC_STATUS_WAIT_BCAST_CODE_BIT = CO_BIT(BAP_BC_ASSIST_SRC_STATUS_WAIT_BCAST_CODE_POS),

    /// Indicate if Broadcast Receive State characteristic is being read
    BAP_BC_ASSIST_SRC_STATUS_BUSY_POS = 6,
    BAP_BC_ASSIST_SRC_STATUS_BUSY_BIT = CO_BIT(BAP_BC_ASSIST_SRC_STATUS_BUSY_POS),

    /// Indicate if Client Characteristic Configuration descriptor for Broadcast Receive State characteristic is being
    /// read or written
    BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY_POS = 7,
    BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY_BIT = CO_BIT(BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY_POS),
};

/// GATT dummy parameter bit field meaning
enum bap_bc_assist_gatt_dummy_bf
{
    /// Command type
    BAP_BC_ASSIST_DUMMY_CMD_TYPE_LSB = 0,
    BAP_BC_ASSIST_DUMMY_CMD_TYPE_MASK = 0x00FF,

    /// Source Local Index
    BAP_BC_ASSIST_DUMMY_SRC_LID_LSB = 8,
    BAP_BC_ASSIST_DUMMY_SRC_LID_MASK = 0xFF00,
};

/// States for PAST procedure
enum bap_bc_assist_state_past
{
    /// Idle
    BAP_BC_ASSIST_STATE_PAST_IDLE = 0,
    /// Wait for synchronization with PA
    BAP_BC_ASSIST_STATE_PAST_WAIT_SYNC,
    /// Transferring SyncInfo
    BAP_BC_ASSIST_STATE_PAST_TRANSFERRING,
    /// Wait for end of synchronization with PA
    BAP_BC_ASSIST_STATE_PAST_WAIT_DESYNC,
};

/// Events for PAST procedure
enum bap_bc_assist_evt_past
{
    /// SyncInfo request received
    BAP_BC_ASSIST_EVT_PAST_SYNCINFO_RX = 0,
    /// Synchronization with PA established
    BAP_BC_ASSIST_EVT_PAST_SYNC_ESTAB,
    /// End of SyncInfo transfer
    BAP_BC_ASSIST_EVT_PAST_TRANSFER_END,
    /// No PAST received
    BAP_BC_ASSIST_EVT_PAST_NO_PAST_RX,
    /// Synchronization with PA terminated
    BAP_BC_ASSIST_EVT_PAST_SYNC_TERMINATED,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Broadcast Source information structure
typedef struct bap_bc_assist_src
{
    /// Source ID
    uint8_t src_id;
    /// Status bit field
    uint8_t status_bf;
    /// PA local index
    uint8_t pa_lid;
    /// Advertiser information
    gap_per_adv_bdaddr_t src_addr;
} bap_bc_assist_src_t;

/// Per-connection Broadcast Audio Scan Client environment structure
typedef struct bap_bc_assist_con
{
    /// Pointer to Broadcast Audio Scan Service description structure
    bap_bc_assist_bass_t* p_bass_info;
    /// Pointer to Broadcast Source information structures
    bap_bc_assist_src_t* p_src_info;
    /// Status bit field (@see enum bap_bc_assist_con_status_bf)
    uint8_t status_bf;
    /// Connection local index
    uint8_t con_lid;
    /// Number of Broadcast Sources
    uint8_t nb_srcs;
    /// Source local index (used during discovery)
    uint8_t src_lid;
} bap_bc_assist_con_t;

/// Broadcast Audio Scan Service Client environment structure
typedef struct bap_bc_assist_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const bap_bc_assist_cb_t* p_cb;
    /// Pointer to per-Connection information structures
    bap_bc_assist_con_t* p_con_info[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Scan activity local index
    uint8_t scan_act_lid;
} bap_bc_assist_env_t;

/// Parameters for Add Source control point operation
typedef struct bap_bc_assist_cp_add_src
{
    /// Source Advertiser SID
    uint8_t src_adv_sid;
    /// Source Address Type
    uint8_t src_addr_type;
    /// Required PA synchronization state
    uint8_t pa_sync;
    /// Pointer to Metadata
    const gaf_ltv_t* p_metadata;
    /// Pointer to Source Address
    uint8_t* p_src_addr;
    /// Required BIG synchronization bit field
    uint32_t big_sync_bf;
} bap_bc_assist_cp_add_src_t;

/// Parameters for Modify Source control point operation
typedef struct bap_bc_assist_cp_modify_src
{
    /// Pointer to Broadcast Source information structure
    bap_bc_assist_src_t* p_src_info;
    /// Required PA synchronization state
    uint8_t pa_sync;
    /// Pointer to Metadata
    const gaf_ltv_t* p_metadata;
    /// Required BIG synchronization bit field
    uint32_t big_sync_bf;
} bap_bc_assist_cp_modify_src_t;

/// Parameters for Set Broadcast Code control point operation
typedef struct bap_bc_assist_cp_set_bcast_code
{
    /// Pointer to Broadcast Source information structure
    bap_bc_assist_src_t* p_src_info;
    /// Pointer to Broadcast Code value
    const uint8_t* p_bcast_code;
} bap_bc_assist_cp_set_bcast_code_t;

/// Parameters for Remove Source control point operation
typedef struct bap_bc_assist_cp_remove_src
{
    /// Pointer to Broadcast Source information structure
    bap_bc_assist_src_t* p_src_info;
} bap_bc_assist_cp_remove_src_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Broadcast Audio Scan Service Client environment
__STATIC bap_bc_assist_env_t* p_basc_env;

/// State machine used to retrieve Broadcast Audio Scan Service characteristics information
__STATIC const prf_char_def_t bap_bc_assist_bass_char[BAP_BC_CHAR_TYPE_MAX_MONO] =
{
    /// Broadcast Audio Scan Control Point characteristic
    [BAP_BC_CHAR_TYPE_CP] = {GATT_CHAR_BCAST_AUDIO_SCAN_CP, ATT_REQ(PRES, MAND), PROP(WR) | PROP(WC)},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Seek for a Source and Connection it belongs to knowing its PA local index
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[out] pp_con_info   Pointer at which pointer to found Connection information structure is returned
 *
 * @return Pointer to found Source information structure
 ****************************************************************************************
 */
__STATIC bap_bc_assist_src_t* bap_bc_assist_seek_src(uint8_t pa_lid, bap_bc_assist_con_t** pp_con_info)
{
    // Pointer to Source information structure
    bap_bc_assist_src_t* p_src_info = NULL;
    // Connection local index
    uint8_t con_lid;

    for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
    {
        // Pointer to Connection information structure
        bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];
        // Source local index
        uint8_t src_lid;

        if (p_con_info == NULL)
        {
            continue;
        }

        for (src_lid = 0; src_lid < p_con_info->nb_srcs; src_lid++)
        {
            // Pointer to Source information structure
            bap_bc_assist_src_t* p_src_info_loop = &p_con_info->p_src_info[src_lid];

            if (p_src_info_loop->pa_lid == pa_lid)
            {
                p_src_info = p_src_info_loop;
                break;
            }
        }

        if (p_src_info != NULL)
        {
            *pp_con_info = p_con_info;
            break;
        }
    }

    return (p_src_info);
}

/**
 ****************************************************************************************
 * @brief Write Broadcast Audio Scan Control Point characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] cmd_type           Command type
 * @param[in] opcode             Operation code
 * @param[in] p_param            Pointer to parameter structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_assist_write_cp(bap_bc_assist_con_t* p_con_info, uint8_t cmd_type, uint8_t opcode,
                                         void* p_param)
{
    // Status
    uint16_t status;
    // Buffer provided to GATT
    co_buf_t* p_buf;
    // Data length
    uint16_t data_len;

    switch (opcode)
    {
        case (BAP_BC_OPCODE_ADD_SRC):
        {
            // Pointer to parameters for Add Source operation
            bap_bc_assist_cp_add_src_t* p_add_src = (bap_bc_assist_cp_add_src_t*)p_param;
            // Pointer to Metadata
            const gaf_ltv_t* p_metadata = p_add_src->p_metadata;
            // Length of Metadata
            uint8_t metadata_len = (p_metadata != NULL) ? p_metadata->len : 0;

            data_len = BAP_BC_CP_ADD_SRC_MIN_LEN + metadata_len;
        } break;

        case (BAP_BC_OPCODE_MODIFY_SRC):
        {
            // Pointer to parameters for Modify Source operation
            bap_bc_assist_cp_modify_src_t* p_modify_src = (bap_bc_assist_cp_modify_src_t*)p_param;
            // Pointer to Metadata
            const gaf_ltv_t* p_metadata = p_modify_src->p_metadata;
            // Length of Metadata
            uint8_t metadata_len = (p_metadata != NULL) ? p_metadata->len : 0;

            data_len = BAP_BC_CP_MODIFY_SRC_MIN_LEN + metadata_len;
        } break;

        case (BAP_BC_OPCODE_SET_BCAST_CODE):
        {
            data_len = BAP_BC_CP_SET_BCAST_CODE_LEN;
        } break;

        case (BAP_BC_OPCODE_REMOVE_SRC):
        {
            data_len = BAP_BC_CP_REMOVE_SRC_LEN;
        } break;

        default:
        {
            data_len = BAP_BC_CP_LEN_MIN;
        } break;
    }

    // Allocate a buffer
    if (prf_buf_alloc(&p_buf, data_len) == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Pointer to Broadcast Scan Audio Service description structure
        bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;
        // Write type
        uint8_t wr_type;
        // Dummy parameter provided to GATT
        uint16_t dummy = 0;

        // Fill dummy parameter
        SETF(dummy, BAP_BC_ASSIST_DUMMY_CMD_TYPE, cmd_type);

        // Write the operation code
        *(p_data + BAP_BC_CP_OPCODE_POS) = opcode;

        switch (opcode)
        {
            case (BAP_BC_OPCODE_ADD_SRC):
            {
                // Pointer to parameters for Add Source operation
                bap_bc_assist_cp_add_src_t* p_add_src = (bap_bc_assist_cp_add_src_t*)p_param;
                // Pointer to Metadata
                const gaf_ltv_t* p_metadata = p_add_src->p_metadata;
                // Length of Metadata
                uint8_t metadata_len = (p_metadata != NULL) ? p_metadata->len : 0;

                *(p_data + BAP_BC_CP_ADD_SRC_ADV_ADDR_TYPE_POS) = p_add_src->src_addr_type;
                *(p_data + BAP_BC_CP_ADD_SRC_ADV_SID_POS) = p_add_src->src_adv_sid;
                *(p_data + BAP_BC_CP_ADD_SRC_PA_SYNC_POS) = p_add_src->pa_sync;
                co_write32p(p_data + BAP_BC_CP_ADD_SRC_BIS_SYNC_POS, co_htobl(p_add_src->big_sync_bf));
                memcpy(p_data + BAP_BC_CP_ADD_SRC_ADV_ADDR_POS, p_add_src->p_src_addr, GAP_BD_ADDR_LEN);
                *(p_data + BAP_BC_CP_ADD_SRC_METADATA_LEN_POS) = metadata_len;

                if (metadata_len != 0)
                {
                    memcpy(p_data + BAP_BC_CP_ADD_SRC_METADATA_POS, &p_metadata->data[0], metadata_len);
                }
            } break;

            case (BAP_BC_OPCODE_MODIFY_SRC):
            {
                // Pointer to parameters for Modify Source operation
                bap_bc_assist_cp_modify_src_t* p_modify_src = (bap_bc_assist_cp_modify_src_t*)p_param;
                // Pointer to Broadcast Source information structure
                bap_bc_assist_src_t* p_src_info = p_modify_src->p_src_info;
                // Pointer to Metadata
                const gaf_ltv_t* p_metadata = p_modify_src->p_metadata;
                // Length of Metadata
                uint8_t metadata_len = (p_metadata != NULL) ? p_metadata->len : 0;

                *(p_data + BAP_BC_CP_MODIFY_SRC_SRC_ID_POS) = p_src_info->src_id;
                *(p_data + BAP_BC_CP_MODIFY_SRC_PA_SYNC_POS) = p_modify_src->pa_sync;
                co_write32p(p_data + BAP_BC_CP_MODIFY_SRC_BIS_SYNC_POS, co_htobl(p_modify_src->big_sync_bf));
                *(p_data + BAP_BC_CP_MODIFY_SRC_METADATA_LEN_POS) = metadata_len;

                if (metadata_len != 0)
                {
                    memcpy(p_data + BAP_BC_CP_MODIFY_SRC_METADATA_POS, &p_metadata->data[0], metadata_len);
                }
            } break;

            case (BAP_BC_OPCODE_SET_BCAST_CODE):
            {
                // Cast provided pointer
                bap_bc_assist_cp_set_bcast_code_t* p_set_bcast_code = (bap_bc_assist_cp_set_bcast_code_t*)p_param;
                // Pointer to Broadcast Source information structure
                bap_bc_assist_src_t* p_src_info = p_set_bcast_code->p_src_info;

                *(p_data + BAP_BC_CP_SET_BCAST_CODE_SRC_ID_POS) = p_src_info->src_id;
                memcpy(p_data + BAP_BC_CP_SET_BCAST_CODE_CODE_POS, p_set_bcast_code->p_bcast_code, GAP_KEY_LEN);
            } break;

            case (BAP_BC_OPCODE_REMOVE_SRC):
            {
                // Cast provided pointer
                bap_bc_assist_cp_remove_src_t* p_remove_src = (bap_bc_assist_cp_remove_src_t*)p_param;
                // Pointer to Broadcast Source information structure
                bap_bc_assist_src_t* p_src_info = p_remove_src->p_src_info;

                *(p_data + BAP_BC_CP_SET_BCAST_CODE_SRC_ID_POS) = p_src_info->src_id;
            } break;

            default:
            {
            } break;
        }

        // Select write type
        if (data_len > gatt_bearer_mtu_min_get(p_con_info->con_lid))
        {
            wr_type = GATT_WRITE;
        }
        else
        {
            wr_type = GATT_WRITE_NO_RESP;
        }

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_basc_env->user_lid, dummy, wr_type, p_bass_info->cp_val_hdl,
                                0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep in mind that the Broadcast Audio Scan Control Point characteristic is being written
            SETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_CP_BUSY, 1);
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate, prepare a buffer and start a write procedure for Client Characteristic
 * Configuration descriptor
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] src_lid           Source local index
 * @param[in] enable            Indicate if sending of events must be enabled or not
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_assist_write_cli_cfg(bap_bc_assist_con_t* p_con_info, uint8_t src_lid, bool enable)
{
    // Status
    uint16_t status;
    // Buffer provided to GATT
    co_buf_t* p_buf;

    // Allocate a buffer
    if (prf_buf_alloc(&p_buf, PRF_CCC_DESC_LEN) == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Pointer to Broadcast Scan Audio Service description structure
        bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;
        // Dummy parameter provided to GATT
        uint16_t dummy = 0;

        // Fill dummy parameter
        SETF(dummy, BAP_BC_ASSIST_DUMMY_SRC_LID, src_lid);
        #if (GAF_DBG)
        SETF(dummy, BAP_BC_ASSIST_DUMMY_CMD_TYPE, BAP_BC_ASSIST_CMD_TYPE_SET_CFG);
        #endif //(GAF_DBG)

        // Fill the buffer
        co_write16p(p_data, co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND));

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_basc_env->user_lid, 0, GATT_WRITE,
                                p_bass_info->rx_state_char_info[src_lid].desc_hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to Source information structure
            bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

            // Keep in mind that characteristic is being read
            SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY, 1);
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Initiate a read procedure for Client Characteristic Configuration descriptor
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] src_lid            Source local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_assist_read_cli_cfg(bap_bc_assist_con_t* p_con_info, uint8_t src_lid)
{
    // Status
    uint16_t status;
    // Pointer to Broadcast Scan Audio Service description structure
    bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;
    // Dummy parameter provided to GATT
    uint16_t dummy = 0;

    // Fill dummy parameter
    SETF(dummy, BAP_BC_ASSIST_DUMMY_SRC_LID, src_lid);
    SETF(dummy, BAP_BC_ASSIST_DUMMY_CMD_TYPE, BAP_BC_ASSIST_CMD_TYPE_GET_CFG);

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_basc_env->user_lid, dummy,
                           p_bass_info->rx_state_char_info[src_lid].desc_hdl, 0, 0);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Source information structure
        bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

        // Keep in mind that characteristic is being read
        SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY, 1);
    }

    return (status);
}
#endif //(GAF_DBG)

/**
 ****************************************************************************************
 * @brief Initiate a read procedure for a characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] src_lid       Source local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_assist_read(bap_bc_assist_con_t* p_con_info, uint8_t src_lid)
{
    // Status
    uint16_t status;
    // Pointer to Broadcast Scan Audio Service description structure
    bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;
    // Dummy parameter provided to GATT
    uint16_t dummy = 0;

    // Fill dummy parameter
    SETF(dummy, BAP_BC_ASSIST_DUMMY_SRC_LID, src_lid);
    #if (GAF_DBG)
    SETF(dummy, BAP_BC_ASSIST_DUMMY_CMD_TYPE, BAP_BC_ASSIST_CMD_TYPE_GET_STATE);
    #endif //(GAF_DBG)

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_basc_env->user_lid, dummy,
                           p_bass_info->rx_state_char_info[src_lid].val_hdl, 0, 0);

    #if (GAF_DBG)
    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Source information structure
        bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

        // Keep in mind that characteristic is being read
        SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_BUSY, 1);
    }
    #endif //(GAF_DBG)

    return (status);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 *
 * @param[in] p_con_info        Pointer to Connection information structure
 * @param[in] p_src_info        Pointer to Source information structure
 * @param[in] status            Status
 * @param[in] event             Event
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_continue_past(bap_bc_assist_con_t* p_con_info, bap_bc_assist_src_t* p_src_info,
                                          uint16_t status, uint8_t event)
{
    // Indicate if procedure is finished
    uint8_t finished = false;

    if (status == GAF_ERR_NO_ERROR)
    {
        // Current procedure state
        uint8_t state = GETF(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_PAST_STATE);

        while (1)
        {
            if (state == BAP_BC_ASSIST_STATE_PAST_IDLE)
            {
                if (event != BAP_BC_ASSIST_EVT_PAST_SYNCINFO_RX)
                {
                    break;
                }
                else
                {
                    // Update procedure state
                    SETF(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_PAST_STATE,
                         BAP_BC_ASSIST_STATE_PAST_WAIT_SYNC);

                    #if (GAF_BAP_BC_SRC)
                    if (!bap_bc_src_is_local(&p_src_info->src_addr, &p_src_info->pa_lid))
                    #endif //(GAF_BAP_BC_SRC)
                    {
                        // Check if synchronization with the PA has already been established
                        if (!bap_bc_scan_pa_is_synced(&p_src_info->src_addr, &p_src_info->pa_lid))
                        {
                            // Synchronize with the PA
                            status = bap_bc_scan_pa_synchronize_from_assist(&p_src_info->src_addr, &p_src_info->pa_lid);
                            break;
                        }
                    }

                    event = BAP_BC_ASSIST_EVT_PAST_SYNC_ESTAB;
                }
            }
            else if (state == BAP_BC_ASSIST_STATE_PAST_WAIT_SYNC)
            {
                if (event == BAP_BC_ASSIST_EVT_PAST_SYNC_ESTAB)
                {
                    // Update procedure state
                    SETF(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_PAST_STATE,
                         BAP_BC_ASSIST_STATE_PAST_TRANSFERRING);

                    // Transfer the synchronization information
                    status = bap_bc_scan_pa_transfer(p_src_info->pa_lid, p_con_info->con_lid);
                }
                else if (event == BAP_BC_ASSIST_EVT_PAST_NO_PAST_RX)
                {
                    // TODO [LT] - Cancel sync establishment
                }
                else
                {
                }

                break;
            }
            else if (state == BAP_BC_ASSIST_STATE_PAST_TRANSFERRING)
            {
                if (event == BAP_BC_ASSIST_EVT_PAST_TRANSFER_END)
                {
                    // Update procedure state
                    SETF(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_PAST_STATE,
                            BAP_BC_ASSIST_STATE_PAST_WAIT_DESYNC);

                    // Stop synchronization with PA
                    status = bap_bc_scan_pa_terminate_from_assist(p_src_info->pa_lid);
                }
                else if (event == BAP_BC_ASSIST_EVT_PAST_NO_PAST_RX)
                {
                    // TODO [LT] - Cancel transfer
                }
                else
                {
                }

                break;
            }
            else // if (state == BAP_BC_ASSIST_STATE_PAST_WAIT_DESYNC)
            {
                if (event == BAP_BC_ASSIST_EVT_PAST_SYNC_TERMINATED)
                {
                    finished = true;
                }

                break;
            }
        }
    }

    if ((status != GAF_ERR_NO_ERROR)
            || finished)
    {
        // Update procedure state
        SETF(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_PAST_STATE, BAP_BC_ASSIST_STATE_PAST_IDLE);

        // Reset PA local index
        p_src_info->pa_lid = GAF_INVALID_LID;
    }
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Client Characteristic Configuration descriptor
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] p_buf              Pointer to the buffer
 * @param[in] src_lid            Source local index
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_extract_cli_cfg(bap_bc_assist_con_t* p_con_info, co_buf_t* p_buf, uint8_t src_lid)
{
    do
    {
        // Check length of received data
        if (p_buf->data_len == PRF_CCC_DESC_LEN)
        {
            // Pointer to buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Client configuration value
            uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));

            // Check extracted value
            if ((cli_cfg_val == PRF_CLI_STOP_NTFIND)
                    || (cli_cfg_val == PRF_CLI_START_NTF))
            {
                // Pointer to set of callback functions for communication with upper layer
                const bap_bc_assist_cb_t* p_cb = p_basc_env->p_cb;

                // Inform the upper layer about the received value
                p_cb->cb_cfg(p_con_info->con_lid, src_lid, (cli_cfg_val == PRF_CLI_START_NTF) ? true : false);
                break;
            }
        }

        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_ERROR, 1);
    } while (0);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Broadcast Receive State characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_buf          Pointer to the buffer
 * @param[in] src_lid        Source local index
 * @param[in] event          Indicate if value has been receive through an event or through the read procedure
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_extract_rx_state(bap_bc_assist_con_t* p_con_info, co_buf_t* p_buf, uint8_t src_lid,
                                             bool event)
{
    // Indicate if an error has been raised
    bool error = true;

    // Check length of received data
    if (p_buf->data_len >= BAP_BC_RX_STATE_MIN_LEN)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract parameters
        uint8_t src_id = *(p_data + BAP_BC_RX_STATE_SRC_ID_POS);
        uint8_t pa_sync = *(p_data + BAP_BC_RX_STATE_PA_SYNC_STATE_POS);
        uint8_t big_enc = *(p_data + BAP_BC_RX_STATE_BIG_ENCRYPTION_POS);
        uint32_t big_sync_bf = co_btohl(co_read32p(p_data + BAP_BC_RX_STATE_BIS_SYNC_STATE_POS));
        uint8_t src_addr_type = *(p_data + BAP_BC_RX_STATE_SRC_ADDR_TYPE_POS);
        uint8_t src_adv_sid = *(p_data + BAP_BC_RX_STATE_SRC_ADV_SID_POS);
        uint8_t* p_src_addr = p_data + BAP_BC_RX_STATE_SRC_ADDR_POS;
        gaf_ltv_t* p_metadata = (gaf_ltv_t*)(p_data + BAP_BC_RX_STATE_METADATA_LEN_POS);

        // Check extracted parameters
        if ((p_buf->data_len == (BAP_BC_RX_STATE_MIN_LEN + p_metadata->len))
                && (src_adv_sid <= SYNC_SID_MAX)
                && (src_addr_type < BAP_BC_SRC_ADDR_TYPE_MAX)
                && (pa_sync < BAP_BC_RX_STATE_PA_MAX)
                && (big_enc < BAP_BC_RX_STATE_ENC_MAX)
                && (bap_codec_check_ltv(p_metadata->len, &p_metadata->data[0]) == GAF_ERR_NO_ERROR))
        {
            // Pointer to set of callback functions for communication with upper layer
            const bap_bc_assist_cb_t* p_cb = p_basc_env->p_cb;
            // Pointer to Source information structure
            bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

            // Keep received source local index
            p_src_info->src_id = src_id;
            p_src_info->src_addr.adv_sid = src_adv_sid;
            p_src_info->src_addr.addr_type = src_addr_type;
            memcpy(&p_src_info->src_addr.addr[0], p_src_addr, GAP_BD_ADDR_LEN);

            // Inform upper layers about the received Broadcast Receive State
            p_cb->cb_source_state(p_con_info->con_lid, src_lid, src_id, src_adv_sid, src_addr_type, p_src_addr,
                                  pa_sync, big_enc, big_sync_bf, p_metadata);

            // Check if PAST is required
            if (pa_sync == BAP_BC_RX_STATE_PA_SYNCINFO_REQ)
            {
                bap_bc_assist_continue_past(p_con_info, p_src_info, GAF_ERR_NO_ERROR,
                                            BAP_BC_ASSIST_EVT_PAST_SYNCINFO_RX);
            }
            else if (pa_sync == BAP_BC_RX_STATE_PA_NO_PAST)
            {
                bap_bc_assist_continue_past(p_con_info, p_src_info, GAF_ERR_NO_ERROR,
                                            BAP_BC_ASSIST_EVT_PAST_NO_PAST_RX);
            }

            if (big_enc == BAP_BC_RX_STATE_ENC_CODE_REQUIRED)
            {
                // Request Broadcast Code from application
                SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_WAIT_BCAST_CODE, 1);
                p_cb->cb_bcast_code_req(p_con_info->con_lid, src_lid);
            }

            // No error detected
            error = false;
        }
    }

    if (error && !event)
    {
        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_ERROR, 1);
    }
}

/**
 ****************************************************************************************
 * @brief Free a Connection information structure
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_free_con(bap_bc_assist_con_t* p_con_info)
{
    if (p_con_info->p_bass_info != NULL)
    {
        // Free service information structure
        ke_free(p_con_info->p_bass_info);
    }

    if (p_con_info->p_src_info != NULL)
    {
        // Free service information structure
        ke_free(p_con_info->p_src_info);
    }

    // Free the environment
    ke_free(p_con_info);
}

/**
 ****************************************************************************************
 * @brief Check if a received command can be handled
 *
 * @param[in] con_lid       Connection local index
 * @param[out] pp_con_info   Pointer at which pointer to Connection information structure will be
 * returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_assist_check_command(uint8_t con_lid, bap_bc_assist_con_t** pp_con_info)
{
    // Status
    uint16_t status;

    // Check that module has been initialized
    if (p_basc_env != NULL)
    {
        // Check provided connection index
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Get pointer to environment for the indicated connection
            bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

            // Check if command can be performed for the indicated connection
            if (p_con_info != NULL)
            {
                if (GETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE) == BAP_BC_ASSIST_CON_STATE_READY)
                {
                    // Return the Connection information structure
                    *pp_con_info = p_con_info;

                    // Command can be handled now
                    status = GAF_ERR_NO_ERROR;
                }
                else
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = GAF_ERR_INVALID_CONNECTION;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check if Broadcast Audio Scan Service Client can be enabled for a connection
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_assist_check_enable(uint8_t con_lid)
{
    // Status
    uint16_t status;

    // Check that Broadcast Audio Scan Service Client module has been configured
    if (p_basc_env != NULL)
    {
        // Check that provided connection index is valid
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Get pointer to environment for the indicated connection
            bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

            // Check that module is not already enabled for this connection
            if (p_con_info == NULL)
            {
                status = GAF_ERR_NO_ERROR;
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check if provided service information for Broadcast Audio Scan service
 * are valid
 *
 * @param[in] p_bass_info       Pointer to structure describing content of discovered
 * Broadcast Audio Scan Service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_assist_check_bass(const bap_bc_assist_bass_t* p_bass_info)
{
    // Status
    uint16_t status = PRF_ERR_STOP_DISC_CHAR_MISSING;

    do
    {
        // Source local index
        uint8_t src_lid;

        // Check service information
        if ((p_bass_info->svc_info.shdl == GATT_INVALID_HDL)
                || (p_bass_info->svc_info.ehdl == GATT_INVALID_HDL)
                || (p_bass_info->svc_info.ehdl <= p_bass_info->svc_info.shdl)
                || (p_bass_info->nb_rx_state == 0))
        {
            break;
        }

        if (p_bass_info->cp_val_hdl == GATT_INVALID_HDL)
        {
            break;
        }

        // Check information about Broadcast Receive State characteristic instances
        for (src_lid = 0; src_lid < p_bass_info->nb_rx_state; src_lid++)
        {
            const bap_bc_assist_rx_state_char_t* p_char_info = &p_bass_info->rx_state_char_info[src_lid];

            if ((p_char_info->val_hdl == GATT_INVALID_HDL)
                    || (p_char_info->desc_hdl == GATT_INVALID_HDL))
            {
                break;
            }
        }

        if (src_lid == p_bass_info->nb_rx_state)
        {
            status = GAF_ERR_NO_ERROR;
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Continue discovery procedure
 *
 * @param[in] p_con_info    Pointer to Connection information structure
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_discovery_continue(bap_bc_assist_con_t* p_con_info, uint16_t status)
{
    // Indicate if procedure is finished or not
    bool finished = false;
    // Pointer to Broadcast Audio Scan Service description structure
    bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;
    // Pointer to set of callback functions for communication with upper layer
    const bap_bc_assist_cb_t* p_cb = p_basc_env->p_cb;

    if (GETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_ERROR))
    {
        status = GAF_ERR_DISC_ERROR;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        do
        {
            // Discovery state
            uint8_t disc_state = GETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_DISC_STATE);

            if (disc_state == BAP_BC_ASSIST_DISC_STATE_SVC)
            {
                // Required memory size
                uint16_t size = sizeof(bap_bc_assist_src_t) * p_bass_info->nb_rx_state;

                // Check content of service
                status = bap_bc_assist_check_bass(p_bass_info);

                if (status != GAF_ERR_NO_ERROR)
                {
                    break;
                }

                // Allocate Source information structures
                p_con_info->p_src_info = (bap_bc_assist_src_t*)ke_malloc(size, KE_MEM_ENV);

                if (p_con_info->p_src_info)
                {
                    // Initialize allocated memory
                    memset(p_con_info->p_src_info, 0, size);
                }
                else
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }

                // Inform upper layer about content of service (without Source ID)
                p_cb->cb_bond_data(p_con_info->con_lid, p_bass_info);

                // Keep number of found instances of the Broadcast Receive State characteristic
                p_con_info->nb_srcs = p_bass_info->nb_rx_state;

                // Jump to next state
                SETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_DISC_STATE, BAP_BC_ASSIST_DISC_STATE_READ);
                p_con_info->src_lid = 0;
            }
            else if (disc_state == BAP_BC_ASSIST_DISC_STATE_READ)
            {
                if (p_con_info->src_lid < p_bass_info->nb_rx_state)
                {
                    // Read Broadcast Receive State characteristic
                    status = bap_bc_assist_read(p_con_info, p_con_info->src_lid);
                    p_con_info->src_lid++;
                    break;
                }
                else
                {
                    SETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_DISC_STATE, BAP_BC_ASSIST_DISC_STATE_NTF);
                    p_con_info->src_lid = 0;
                }
            }
            else // if (disc_state == BAP_BC_ASSIST_DISC_STATE_NTF)
            {
                if (p_con_info->src_lid < p_bass_info->nb_rx_state)
                {
                    // Enable sending of notifications for Broadcast Receive State characteristic
                    status = bap_bc_assist_write_cli_cfg(p_con_info, p_con_info->src_lid, 1);
                    p_con_info->src_lid++;
                }
                else
                {
                    finished = true;
                }
                break;
            }
        } while (1);
    }

    if ((finished == true)
            || (status != GAF_ERR_NO_ERROR))
    {
        // Keep the connection local index
        uint8_t con_lid = p_con_info->con_lid;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to READY state for the connection
            SETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE, BAP_BC_ASSIST_CON_STATE_READY);

            // Register for reception of events
            status = gatt_cli_event_register(con_lid, p_basc_env->user_lid, p_bass_info->svc_info.shdl,
                                            p_bass_info->svc_info.ehdl);
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            #if (GAF_DBG)
            // Source local index
            uint8_t src_lid;

            for (src_lid = 0; src_lid < p_bass_info->nb_rx_state; src_lid++)
            {
                // Pointer to Source information structure
                bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

                // Attributes are no more busy
                SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_BUSY, 0);
                SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY, 0);
            }
            #endif //(GAF_DBG)

            // Inform upper layer about content of service (with Source ID)
            p_cb->cb_bond_data(con_lid, p_bass_info);
        }
        else
        {
            // Free the allocated Connection information structure
            bap_bc_assist_free_con(p_con_info);
            p_basc_env->p_con_info[con_lid] = NULL;
        }

        // Inform upper layer about command handling completion
        p_cb->cb_cmp_evt(BAP_BC_ASSIST_DISCOVER, status, con_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handle discovery of a new instance of the Broadcast Receive State characteristic
 *
 * @param[in] con_lid       Connection local index
 * @param[in] val_hdl       Characteristic value attribute handle
 * @param[in] desc_hdl      Client Characteristic Configuration descriptor handle
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_discovery_src_found(uint8_t con_lid, uint16_t val_hdl, uint16_t desc_hdl)
{
    do
    {
        // Check that environment still exists for this connection
        bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];
        // Pointer to Broadcast Audio Scan Service content description structure
        bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;
        // Pointer to characteristic information structure to fill
        bap_bc_assist_rx_state_char_t* p_char_info;

        // Check if an attribute has already been found for this direction
        if (p_bass_info->nb_rx_state)
        {
            // Current size of service description structure
            uint16_t old_size = sizeof(bap_bc_assist_bass_t)
                                    + (sizeof(bap_bc_assist_rx_state_char_t) * (p_bass_info->nb_rx_state));
            // New size of service description structure
            uint16_t new_size = old_size + sizeof(bap_bc_assist_rx_state_char_t);
            // Allocate a new service description structure
            bap_bc_assist_bass_t* p_bass_info_new = (bap_bc_assist_bass_t*)ke_malloc(new_size, KE_MEM_ENV);

            if (p_bass_info_new)
            {
                p_char_info = &p_bass_info_new->rx_state_char_info[p_bass_info->nb_rx_state];

                // Copy information from old service description structure
                memcpy(p_bass_info_new, p_bass_info, old_size);

                // Initialize information for the new Broadcast Receive State characteristic
                p_char_info->desc_hdl = 0;
                p_char_info->val_hdl = 0;

                // Free the old service description structure
                ke_free(p_bass_info);

                // Keep address of new service description structure
                p_con_info->p_bass_info = p_bass_info_new;
                p_bass_info = p_bass_info_new;
            }
            else
            {
                break;
            }
        }

        p_char_info = &p_bass_info->rx_state_char_info[p_bass_info->nb_rx_state];
        p_char_info->val_hdl = val_hdl;
        p_char_info->desc_hdl = desc_hdl;

        // Increase number of found Broadcast Receive State characteristic
        p_bass_info->nb_rx_state++;
    } while (0);
}

/**
 ****************************************************************************************
 * @brief Seek for instances of Broadcast Receive State characteristic in attributes exposed by a server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] hdl           First handle value of provided list of attributes
 * @param[in] nb_att        Number of attributes
 * @param[in] p_atts        Pointer to attribute information
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_discovery_seek_src(uint8_t con_lid, uint16_t hdl, uint8_t nb_att,
                                               const gatt_svc_att_t *p_atts)
{
    // Counter
    uint8_t att_idx;

    // Loop over all attributes and seek for instances of ASE characteristic
    for (att_idx = 0; att_idx < nb_att ; att_idx++)
    {
        if (p_atts[att_idx].att_type == GATT_ATT_CHAR)
        {
            // Keep attribute
            uint16_t val_hdl = p_atts[att_idx].info.charac.val_hdl;
            uint8_t  prop = p_atts[att_idx].info.charac.prop;
            uint16_t desc_hdl = GATT_INVALID_HDL;

            if (!gatt_uuid16_comp(p_atts[att_idx].uuid, p_atts[att_idx].uuid_type, GATT_CHAR_BCAST_RX_STATE))
            {
                continue;
            }

            // Check properties
            if ((prop & (PROP(N) & PROP(RD))) != (PROP(N) & PROP(RD)))
            {
                continue;
            }

            // Discover Client Characteristic Configuration descriptor
            do
            {
                // Move to the next attribute
                att_idx++;

                if (p_atts[att_idx].att_type == GATT_ATT_DESC)
                {
                    if (gatt_uuid16_comp(p_atts[att_idx].uuid,
                                         p_atts[att_idx].uuid_type, GATT_DESC_CLIENT_CHAR_CFG))
                    {
                        desc_hdl = hdl + att_idx;
                        break;
                    }
                }
            } while ((att_idx < (nb_att - 1))
                        && (p_atts[att_idx].att_type != GATT_ATT_CHAR)
                        && (p_atts[att_idx].att_type != GATT_ATT_INCL_SVC));

            if (desc_hdl != GATT_INVALID_HDL)
            {
                // Handle discovery of a new Broadcast Receive State characteristic
                bap_bc_assist_discovery_src_found(con_lid, val_hdl, desc_hdl);
            }
        }
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when a discovery procedure has been completed
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_gatt_cb_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                            uint16_t status)
{
    // Pointer to Connection information structure
    bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info
            && (GETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE) == BAP_BC_ASSIST_CON_STATE_DISCOVERING))
    {
        // Continue the discovery procedure
        bap_bc_assist_discovery_continue(p_con_info, status);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when a read procedure has been completed
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_gatt_cb_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info != NULL)
    {
        if (GETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE) == BAP_BC_ASSIST_CON_STATE_DISCOVERING)
        {
            // Continue the discovery procedure
            bap_bc_assist_discovery_continue(p_con_info, status);
        }
        #if (GAF_DBG)
        else
        {
            // Pointer to set of callback functions for communication with upper layer
            const bap_bc_assist_cb_t* p_cb = p_basc_env->p_cb;
            // Retrieve the command type
            uint8_t cmd_type = GETF(dummy, BAP_BC_ASSIST_DUMMY_CMD_TYPE);
            // Retrieve the Source local index
            uint8_t src_lid = GETF(dummy, BAP_BC_ASSIST_DUMMY_SRC_LID);
            // Pointer to Source information structure
            bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

            if ((status == CO_ERROR_NO_ERROR)
                    && GETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_ERROR))
            {
                status = GAF_ERR_READ_ERROR;
            }

            // Clear error bit
            SETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_ERROR, 0);

            if (cmd_type == BAP_BC_ASSIST_CMD_TYPE_GET_STATE)
            {
                // Value attribute is no more busy
                SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_BUSY, 0);
            }
            else
            {
                // Descriptor is no more busy
                SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY, 0);
            }

            // Inform upper layer about command handling completion
            p_cb->cb_cmp_evt(GAF_CODE(BAP, BC_ASSIST, cmd_type), status, con_lid, src_lid);
        }
        #endif //(GAF_DBG)
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when a write procedure has been completed
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_gatt_cb_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info != NULL)
    {
        if (GETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE) == BAP_BC_ASSIST_CON_STATE_DISCOVERING)
        {
            // Continue the discovery procedure
            bap_bc_assist_discovery_continue(p_con_info, status);
        }
        else
        {
            // Pointer to set of callback functions for communication with upper layer
            const bap_bc_assist_cb_t* p_cb = p_basc_env->p_cb;
            // Retrieve the command type
            uint8_t cmd_type = GETF(dummy, BAP_BC_ASSIST_DUMMY_CMD_TYPE);
            // Retrieve the Source local index
            uint8_t src_lid = GETF(dummy, BAP_BC_ASSIST_DUMMY_SRC_LID);

            #if (GAF_DBG)
            if (cmd_type == BAP_BC_ASSIST_CMD_TYPE_SET_CFG)
            {
                // Pointer to Source information structure
                bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

                // Descriptor is no more busy
                SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY, 0);
            }
            #endif //(GAF_DBG)
            else
            {
                // Broadcast Audio Scan Control Point characteristic can be written again
                SETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_CP_BUSY, 0);
            }

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(GAF_CODE(BAP, BC_ASSIST, cmd_type), status, con_lid, src_lid);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when content of a full service has been discovered in a peer
 * device database
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] hdl           First handle value of provided list of attributes
 * @param[in] disc_info     Discovery information
 * @param[in] nb_att        Number of attributes
 * @param[in] p_atts        Pointer to attribute information
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_gatt_cb_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                        uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Check that environment still exists for this connection
    bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

    // Also check that reception of service information was expected
    if ((p_con_info != NULL)
            && (GETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE) == BAP_BC_ASSIST_CON_STATE_DISCOVERING))
    {
        // Pointer to Broadcast Audio Scan Service content description structure
        bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;
        // Broadcast Audio Scan Control Point characteristic information structure
        prf_char_t char_info;

        if ((disc_info == GATT_SVC_CMPLT)
                        || (disc_info == GATT_SVC_START))
        {
            // Keep start handle
            p_bass_info->svc_info.shdl = hdl;
        }

        // Extract service content information
        prf_extract_svc_info(hdl, nb_att, p_atts, BAP_BC_CHAR_TYPE_MAX_MONO, &bap_bc_assist_bass_char[0],
                             &char_info, 0, NULL, NULL);

        // Reorganize found information
        if (char_info.val_hdl != GATT_INVALID_HDL)
        {
            // Keep characteristic value attribute handle
            p_bass_info->cp_val_hdl = char_info.val_hdl;
        }

        // Seek for instances of Broadcast Audio Scan characteristic
        bap_bc_assist_discovery_seek_src(con_lid, hdl, nb_att, p_atts);
        // Service content description structure might have changed
        p_bass_info = p_con_info->p_bass_info;

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_END))
        {
            // Keep end handle
            p_bass_info->svc_info.ehdl = hdl + nb_att - 1;
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called during a read procedure when attribute value has been received
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] hdl           Handle for which value has been received
 * @param[in] offset        Data offset value
 * @param[in] p_buf         Pointer to buffer containing the received PDU
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_gatt_cb_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                            uint16_t offset, co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

    // Also check that reception of attribute value is expected
    if (p_con_info != NULL)
    {
        // Source local index
        uint8_t src_lid = GETF(dummy, BAP_BC_ASSIST_DUMMY_SRC_LID);
        #if (GAF_DBG)
        // Command type
        uint8_t cmd_type = GETF(dummy, BAP_BC_ASSIST_DUMMY_CMD_TYPE);

        if (cmd_type == BAP_BC_ASSIST_GET_CFG)
        {
            // Client Characteristic Configuration descriptor
            bap_bc_assist_extract_cli_cfg(p_con_info, p_buf, src_lid);
        }
        else
        #endif //(GAF_DBG)
        {
            // Broadcast Receive State characteristic
            bap_bc_assist_extract_rx_state(p_con_info, p_buf, src_lid, false);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called upon reception of an event
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] token         Token
 * @param[in] event_type    Event type
 * @param[in] complete      Indicate if received value is complete
 * @param[in] hdl           Handle for which event has been received
 * @param[in] p_buf         Pointer to buffer containing the received PDU
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_gatt_cb_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                           uint8_t event_type, bool complete, uint16_t hdl,
                                           co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

    // Also check that connection state is correct and that an indication has well been received
    if ((p_con_info != NULL)
            && (GETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE) >= BAP_BC_ASSIST_CON_STATE_READY)
            && (event_type == GATT_NOTIFY))
    {
        // Pointer to Broadcast Scan Audio Service description structure
        bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;
        // Source local index
        uint8_t src_lid;

        for (src_lid = 0; src_lid < p_bass_info->nb_rx_state; src_lid++)
        {
            if (hdl == p_bass_info->rx_state_char_info[src_lid].val_hdl)
            {
                // Broadcast Receive State characteristic
                bap_bc_assist_extract_rx_state(p_con_info, p_buf, src_lid, true);
                break;
            }
        }
    }

    // Confirm received value to GATT
    gatt_cli_att_event_cfm(con_lid, user_lid, token);
}

/**
 ****************************************************************************************
 * @brief Callback function called by GATT when it is notified about a service changed for a range of attributes
 * handles or when an attribute transaction is ended due to an out of synchronization error
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] out_of_sync   Indicate if synchronization has been lost
 * @param[in] shdl          Start handle
 * @param[in] ehdl          End handle
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_gatt_cb_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                                uint16_t shdl, uint16_t ehdl)
{
    do
    {
        // Check that environment for the indicated connection exists
        bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

        if (p_con_info == NULL)
        {
            break;
        }

        if ((GETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE) == BAP_BC_ASSIST_CON_STATE_DISCOVERING))
        {
            // Discovery is in progress, cancel it
            gatt_cli_discover_cancel(con_lid, p_basc_env->user_lid, 0);
        }
        else
        {
            // Pointer to Broadcast Scan Audio Service description structure
            bap_bc_assist_bass_t* p_bass_info = p_con_info->p_bass_info;

            if ((p_bass_info->svc_info.shdl >= shdl)
                    && (p_bass_info->svc_info.shdl <= ehdl))
            {
                // Broadcast Audio Scan Service is in the indicating range, unregister from reception of events
                gatt_cli_event_unregister(con_lid, p_basc_env->user_lid,
                                          p_bass_info->svc_info.shdl, p_bass_info->svc_info.ehdl);
            }
            else
            {
                break;
            }
        }

        // Free the indicated Connection information structure
        bap_bc_assist_free_con(p_con_info);
        p_basc_env->p_con_info[con_lid] = NULL;
    } while (0);
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t bap_bc_assist_gatt_cb = {
    .cb_discover_cmp = bap_bc_assist_gatt_cb_discover_cmp,
    .cb_read_cmp = bap_bc_assist_gatt_cb_read_cmp,
    .cb_write_cmp = bap_bc_assist_gatt_cb_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = bap_bc_assist_gatt_cb_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = bap_bc_assist_gatt_cb_att_val,
    .cb_att_val_evt = bap_bc_assist_gatt_cb_att_val_evt,
    .cb_svc_changed = bap_bc_assist_gatt_cb_svc_changed,
};

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_scan_start function.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] status        Status (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_al_scan_cb_start_cmp(uint8_t act_lid, uint16_t dummy, uint16_t status)
{
    // Pointer to set of callback functions for communication with upper layer
    const bap_bc_assist_cb_t* p_cb = p_basc_env->p_cb;

    if (status != GAF_ERR_NO_ERROR)
    {
        // Scan has not been started
        SETB(p_basc_env->status_bf, BAP_BC_ASSIST_STATUS_SCANNING, 0);
    }

    // Inform upper layer about scan start status
    p_cb->cb_cmp_evt(BAP_BC_ASSIST_START_SCAN, status, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_scan_stop function or if
 *        the scan is stopped due to an external event.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_al_scan_cb_stopped(uint8_t act_lid, uint16_t dummy, uint16_t reason)
{
    // Pointer to set of callback functions for communication with upper layer
    const bap_bc_assist_cb_t* p_cb = p_basc_env->p_cb;

    // Scan has been stopped
    SETB(p_basc_env->status_bf, BAP_BC_ASSIST_STATUS_SCANNING, 0);

    // Call the appropriate callback function
    if (reason == GAP_ERR_TIMEOUT)
    {
        p_cb->cb_timeout();
    }
    else
    {
        p_cb->cb_cmp_evt(BAP_BC_ASSIST_STOP_SCAN, GAF_ERR_NO_ERROR, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when an advertising report that matches provided pattern has been received
 *
 * @note Advertising report can be received by several scanner, buffer that contains report is not supposed to be
 * altered or put in a list.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] p_adv_report  Pointer to advertising data report.
 *                          In metadata some information about advertising report can be found
 *                          (@see gaf_al_adv_report_metadata_t)
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_al_scan_cb_report(uint8_t act_lid, uint16_t dummy, co_buf_t* p_adv_report)
{
    // Pointer to set of callback function for communication with upper layer
    const bap_bc_assist_cb_t* p_cb = p_basc_env->p_cb;
    // Pointer to Buffer Metadata
    gaf_al_adv_report_metadata_t* p_metadata = (gaf_al_adv_report_metadata_t*)co_buf_metadata(p_adv_report);
    // Available Audio Context bit field
    uint32_t context_bf = 0;

    // TODO [LT] - Seek for Available Audio Context bit field value

    p_cb->cb_solicitation(p_metadata->trans_addr.addr_type, &p_metadata->trans_addr.addr[0], context_bf,
                          co_buf_data_len(p_adv_report), co_buf_data(p_adv_report));
}

/// Set of callback functions for communication with Scan Adaptation Layer
__STATIC const gaf_al_scan_cb_t bap_bc_assist_al_scan_cb =
{
    .cb_start_cmp = bap_bc_assist_al_scan_cb_start_cmp,
    .cb_stopped = bap_bc_assist_al_scan_cb_stopped,
    .cb_report = bap_bc_assist_al_scan_cb_report,
};

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_bc_scan_cb_cmp_evt(uint8_t pa_lid, uint8_t src_lid, uint16_t cmd_code, uint16_t status)
{
    // Pointer to Connection information structure
    bap_bc_assist_con_t* p_con_info;
    // Seek for Source information structure for the indicated PA local index
    bap_bc_assist_src_t* p_src_info = bap_bc_assist_seek_src(pa_lid, &p_con_info);

    if (p_src_info != NULL)
    {
        if (cmd_code == BAP_BC_SCAN_PA_SYNCHRONIZE)
        {
            if (status != GAF_ERR_NO_ERROR)
            {
                bap_bc_assist_continue_past(p_con_info, p_src_info, status, BAP_BC_ASSIST_EVT_PAST_SYNC_ESTAB);
            }
        }
        else if (cmd_code == BAP_BC_SCAN_PA_TRANSFER)
        {
            bap_bc_assist_continue_past(p_con_info, p_src_info, status, BAP_BC_ASSIST_EVT_PAST_TRANSFER_END);
        }
    }
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_bc_scan_pa_established(uint8_t pa_lid, uint8_t src_lid,
                                                   const gap_per_adv_bdaddr_t* p_adv_addr, uint16_t serv_data)
{
    // Pointer to Connection information structure
    bap_bc_assist_con_t* p_con_info;
    // Seek for Source information structure for the indicated PA local index
    bap_bc_assist_src_t* p_src_info = bap_bc_assist_seek_src(pa_lid, &p_con_info);

    if (p_src_info != NULL)
    {
        bap_bc_assist_continue_past(p_con_info, p_src_info, GAF_ERR_NO_ERROR, BAP_BC_ASSIST_EVT_PAST_SYNC_ESTAB);
    }
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_bc_scan_pa_terminated(uint8_t pa_lid, uint8_t src_lid, uint16_t reason)
{
    // Pointer to Connection information structure
    bap_bc_assist_con_t* p_con_info;
    // Seek for Source information structure for the indicated PA local index
    bap_bc_assist_src_t* p_src_info = bap_bc_assist_seek_src(pa_lid, &p_con_info);

    if (p_src_info != NULL)
    {
        bap_bc_assist_continue_past(p_con_info, p_src_info,
                                    (reason == 0) ? GAF_ERR_NO_ERROR : GAF_ERR_INTERNAL_ERROR,
                                    BAP_BC_ASSIST_EVT_PAST_SYNC_TERMINATED);
    }
}

/// Set of callback functions for internal communication with Broadcast Scan module
__STATIC const bap_bc_scan_int_cb_t bap_bc_assist_bc_scan_cb =
{
    .cb_cmp_evt = bap_bc_assist_bc_scan_cb_cmp_evt,
    .cb_pa_established = bap_bc_assist_bc_scan_pa_established,
    .cb_pa_terminated = bap_bc_assist_bc_scan_pa_terminated,
    .cb_big_info_report = NULL,
};

const bap_bc_scan_int_cb_t* bap_bc_assist_scan_itf_get(void)
{
    return (&bap_bc_assist_bc_scan_cb);
}

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void bap_bc_assist_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_basc_env)
        {
            // Connection local index
            uint8_t con_lid;

            for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
            {
                // Get pointer to environment for the connection
                bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

                if (p_con_info)
                {
                    // Free the indicated Connection information structure
                    bap_bc_assist_free_con(p_con_info);
                }
            }

            // Free the environment
            ke_free(p_basc_env);
        }
    }

    // Reset pointer to environment
    p_basc_env = NULL;
}

void bap_bc_assist_disconnect(uint8_t con_lid)
{
    if (p_basc_env)
    {
        // Get pointer to environment for the connection
        bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

        if (p_con_info)
        {
            // Free the indicated Connection information structure
            bap_bc_assist_free_con(p_con_info);
            p_basc_env->p_con_info[con_lid] = NULL;
        }
    }
}

uint16_t bap_bc_assist_configure(const bap_bc_assist_cb_t* p_cb, bap_bc_assist_cfg_t* p_cfg)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Broadcast Audio Scan Service Client block is not already configured
    if (p_basc_env == NULL)
    {
        // Check provided callback function
        if ((p_cb != NULL)
                && (p_cfg != NULL)
                && (p_cb->cb_cmp_evt != NULL)
                #if (GAF_DBG)
                && (p_cb->cb_cfg != NULL)
                #endif //(GAF_DBG)
                && (p_cb->cb_source_state != NULL)
                && (p_cb->cb_bond_data != NULL)
                && (p_cb->cb_solicitation != NULL)
                && (p_cb->cb_timeout != NULL)
                && (p_cb->cb_svc_changed != NULL))
        {
            p_basc_env = (bap_bc_assist_env_t*)ke_malloc(sizeof(bap_bc_assist_env_t), KE_MEM_ENV);

            if (p_basc_env != NULL)
            {
                // Scan pattern
                uint8_t pattern[BAP_BC_ASSIST_SCAN_PATTERN_SIZE];
                // Scan parameters
                gaf_al_scan_param_t param_1m = { BAP_BC_ASSIST_SCAN_INTERVAL_1M_DEFAULT,
                                                 BAP_BC_ASSIST_SCAN_WINDOW_1M_DEFAULT };

                // Initialize environment
                memset(p_basc_env, 0, sizeof(bap_bc_assist_env_t));

                // Pattern for detection of Solicitation Requests
                pattern[0] = GAP_AD_TYPE_SERVICE_16_BIT_DATA;
                co_write16p(&pattern[1], co_btohs(GATT_SVC_BCAST_AUDIO_SCAN));

                // Create Scan activity for reception of Solicitation Requests
                status = gaf_al_scan_create(GAF_INVALID_LID, GAPM_SCAN_TYPE_OBSERVER, BAP_BC_ASSIST_SCAN_PATTERN_SIZE,
                                            &pattern[0], &param_1m, NULL, &bap_bc_assist_al_scan_cb,
                                            &p_basc_env->scan_act_lid);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Keep pointer to set of callback functions
                    p_basc_env->p_cb = p_cb;

                    // Register as GATT User Client
                    status = gatt_user_cli_register(co_max(L2CAP_COC_MTU_MIN, p_cfg->pref_mtu), 0,
                                                    &bap_bc_assist_gatt_cb, &p_basc_env->user_lid);
                }

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_basc_env);
                    p_basc_env = NULL;
                }
            }
            else
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t bap_bc_assist_discover(uint8_t con_lid)
{
    // Check if module can be enabled for the indicated connection
    uint16_t status = bap_bc_assist_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Connection environment structure
        bap_bc_assist_con_t* p_con_info = NULL;
        // Pointer to Service description structure
        bap_bc_assist_bass_t* p_bass_info = NULL;

        // Allocate Connection environment structure
        p_con_info = (bap_bc_assist_con_t*)ke_malloc(sizeof(bap_bc_assist_con_t), KE_MEM_ENV);

        if (p_con_info != NULL)
        {
            // Size of Service description structure
            uint16_t size = sizeof(bap_bc_assist_bass_t) + sizeof(bap_bc_assist_rx_state_char_t);

            // Allocate a Service description structure
            p_bass_info = (bap_bc_assist_bass_t*)ke_malloc(size, KE_MEM_ENV);

            if (p_bass_info != NULL)
            {
                // Service UUID
                uint16_t uuid = GATT_SVC_BCAST_AUDIO_SCAN;

                // Initialize the Service description structure
                memset(p_bass_info, 0, size);

                // Start discovery of Broadcast Audio Scan Service in peer device database
                status = gatt_cli_discover_svc(con_lid, p_basc_env->user_lid, 0,
                                               GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true,
                                               0x0001, 0xFFFF, GATT_UUID_16, (const uint8_t*)&uuid);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Initialize and fill the Connection information structure
                    memset(p_con_info, 0, sizeof(bap_bc_assist_con_t));
                    p_con_info->p_bass_info = p_bass_info;
                    p_con_info->con_lid = con_lid;

                    // Keep pointer to allocated environment
                    p_basc_env->p_con_info[con_lid] = p_con_info;
                }
            }
        }

        if ((p_con_info == NULL)
                || (p_bass_info == NULL))
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }

        if (status != GAF_ERR_NO_ERROR)
        {
            if (p_con_info != NULL)
            {
                ke_free(p_con_info);
            }

            if (p_bass_info != NULL)
            {
                ke_free(p_bass_info);
            }
        }
    }

    return (status);
}

uint16_t bap_bc_assist_restore_bond_data(uint8_t con_lid, const bap_bc_assist_bass_t* p_bass_info)
{
    // Check if module can be enabled
    uint16_t status = bap_bc_assist_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (p_bass_info != NULL)
        {
            // Check provided service content
            status = bap_bc_assist_check_bass(p_bass_info);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Size of Service Description structure
                uint16_t size = sizeof(bap_bc_assist_bass_t)
                                        + (p_bass_info->nb_rx_state * sizeof(bap_bc_assist_rx_state_char_t));
                // Size Broadcast Source information structures
                uint8_t size_src = sizeof(bap_bc_assist_src_t) * p_bass_info->nb_rx_state;
                // Allocate Connection environment
                bap_bc_assist_con_t* p_con_info
                            = (bap_bc_assist_con_t*)ke_malloc(sizeof(bap_bc_assist_con_t), KE_MEM_ENV);
                // Allocate Service Description structure
                bap_bc_assist_bass_t* p_bass_info_loc = (bap_bc_assist_bass_t*)ke_malloc(size, KE_MEM_ENV);
                // Allocate Broadcast Source information structures
                bap_bc_assist_src_t* p_src_info = (bap_bc_assist_src_t*)ke_malloc(size_src, KE_MEM_ENV);

                if ((p_con_info != NULL)
                        && (p_bass_info_loc != NULL)
                        && (p_src_info != NULL))
                {
                    // Register for reception of events
                    status = gatt_cli_event_register(con_lid, p_basc_env->user_lid, p_bass_info->svc_info.shdl,
                                                     p_bass_info->svc_info.ehdl);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Initialize content of allocated structures
                        memset(p_con_info, 0, sizeof(bap_bc_assist_con_t));
                        memset(p_src_info, 0, size_src);
                        memcpy(p_bass_info_loc, p_bass_info, size);
                        p_con_info->con_lid = con_lid;
                        p_con_info->p_bass_info = p_bass_info_loc;
                        p_con_info->p_src_info = p_src_info;
                        p_con_info->nb_srcs = p_bass_info->nb_rx_state;
                        SETF(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_STATE, BAP_BC_ASSIST_CON_STATE_READY);

                        // Keep address of allocated structure
                        p_basc_env->p_con_info[con_lid] = p_con_info;
                    }
                }
                else
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                }

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free allocated structures
                    if (p_con_info != NULL)
                    {
                        ke_free(p_con_info);
                    }

                    if (p_bass_info_loc != NULL)
                    {
                        ke_free(p_bass_info_loc);
                    }

                    if (p_src_info != NULL)
                    {
                        ke_free(p_src_info);
                    }
                }
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t bap_bc_assist_start_scan(uint16_t timeout_s)
{
    // Status
    uint16_t status;

    // Check that Broadcast Assistant role has been configured and that scan is not already in progress
    if ((p_basc_env != NULL)
            && !GETB(p_basc_env->status_bf, BAP_BC_ASSIST_STATUS_SCANNING))
    {
        // Start to scan for Solicitation Requests
        status = gaf_al_scan_start(p_basc_env->scan_act_lid, timeout_s);

        if (status == GAF_ERR_NO_ERROR)
        {
            SETB(p_basc_env->status_bf, BAP_BC_ASSIST_STATUS_SCANNING, 1);
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_bc_assist_stop_scan(void)
{
    // Status
    uint16_t status;

    // Check that Broadcast Assistant role has been configured and that scan is in progress
    if ((p_basc_env != NULL)
            && GETB(p_basc_env->status_bf, BAP_BC_ASSIST_STATUS_SCANNING))
    {
        // Stop to scan for Solicitation Requests
        status = gaf_al_scan_stop(p_basc_env->scan_act_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            SETB(p_basc_env->status_bf, BAP_BC_ASSIST_STATUS_SCANNING, 0);
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

#if (GAF_DBG)
uint16_t bap_bc_assist_get_state(uint8_t con_lid, uint8_t src_lid)
{
    // Pointer to environment for the indicated connection
    bap_bc_assist_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_bc_assist_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (src_lid < p_con_info->nb_srcs)
        {
            // Pointer to Source information structure
            bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

            if (!GETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_BUSY))
            {
                // Read value of the indicated characteristic
                status = bap_bc_assist_read(p_con_info, src_lid);
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t bap_bc_assist_get_cfg(uint8_t con_lid, uint8_t src_lid)
{
    // Pointer to environment for the indicated connection
    bap_bc_assist_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_bc_assist_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (src_lid < p_con_info->nb_srcs)
        {
            // Pointer to Source information structure
            bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

            if (!GETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY))
            {
                // Read the indicated Client Characteristic Configuration descriptor
                status = bap_bc_assist_read_cli_cfg(p_con_info, src_lid);
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t bap_bc_assist_set_cfg(uint8_t con_lid, uint8_t src_lid, uint8_t enable)
{
    // Pointer to environment for the indicated connection
    bap_bc_assist_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_bc_assist_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (src_lid < p_con_info->nb_srcs)
        {
            // Pointer to Source information structure
            bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

            if (!GETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_DESC_BUSY))
            {
                // Write the indicated Client Characteristic Configuration descriptor
                status = bap_bc_assist_write_cli_cfg(p_con_info, src_lid, enable);
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}
#endif //(GAF_DBG)

uint16_t bap_bc_assist_update_scan(uint8_t con_lid, uint8_t started)
{
    // Pointer to environment for the indicated connection
    bap_bc_assist_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_bc_assist_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (!GETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_CP_BUSY))
        {
            // Operation code
            uint8_t opcode = (started) ? BAP_BC_OPCODE_REMOTE_SCAN_START : BAP_BC_OPCODE_REMOTE_SCAN_STOP;

            // Write the Broadcast Audio Scan Control Point characteristic
            status = bap_bc_assist_write_cp(p_con_info, BAP_BC_ASSIST_CMD_TYPE_UPDATE_SCAN, opcode, NULL);
        }
        else
        {
            status = GAF_ERR_BUSY;
        }
    }

    return (status);
}

uint16_t bap_bc_assist_source_add(uint8_t con_lid, uint8_t src_adv_sid, uint8_t src_addr_type,
                                  const uint8_t* p_src_addr, uint8_t pa_sync, uint32_t big_sync_bf,
                                  const gaf_ltv_t* p_metadata)
{
    // Pointer to environment for the indicated connection
    bap_bc_assist_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_bc_assist_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (!GETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_CP_BUSY))
        {
            // Null BD address
            uint8_t null_addr[GAP_BD_ADDR_LEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

            // Check provided parameters
            if ((p_src_addr != NULL)
                    && (src_adv_sid <= SYNC_SID_MAX)
                    && (src_addr_type < BAP_BC_SRC_ADDR_TYPE_MAX)
                    && (pa_sync < BAP_BC_PA_SYNC_MAX)
                    && !((big_sync_bf != 0) && (pa_sync == BAP_BC_PA_SYNC_NO_SYNC))
                    && memcmp(p_src_addr, &null_addr[0], GAP_BD_ADDR_LEN))
            {
                // Structure containing control point parameters for Add Source operation
                bap_bc_assist_cp_add_src_t param = {
                    .pa_sync = pa_sync,
                    .big_sync_bf = big_sync_bf,
                    .src_adv_sid = src_adv_sid,
                    .src_addr_type = src_addr_type,
                    .p_src_addr = (uint8_t*)p_src_addr,
                    .p_metadata = p_metadata,
                };

                // Write the Broadcast Audio Scan Control Point characteristic
                status = bap_bc_assist_write_cp(p_con_info, BAP_BC_ASSIST_CMD_TYPE_SOURCE_ADD, BAP_BC_OPCODE_ADD_SRC,
                                                &param);
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

#if (GAF_BAP_BC_SRC)
uint16_t bap_bc_assist_source_add_local(uint8_t con_lid, uint8_t grp_lid, uint8_t pa_sync, uint32_t big_sync_bf,
                                        const gaf_ltv_t* p_metadata)
{
    // Pointer to environment for the indicated connection
    bap_bc_assist_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_bc_assist_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (!GETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_CP_BUSY))
        {
            // Check provided parameters
            if ((pa_sync < BAP_BC_PA_SYNC_MAX)
                    && !((big_sync_bf != 0) && (pa_sync == BAP_BC_PA_SYNC_NO_SYNC)))
            {
                // Structure containing control point parameters for Add Source operation
                bap_bc_assist_cp_add_src_t param = {
                    .pa_sync = pa_sync,
                    .big_sync_bf = big_sync_bf,
                    .p_metadata = p_metadata,
                };

                // Get Group information
                status = bap_bc_src_get_grp_addr(grp_lid, &param.p_src_addr, &param.src_addr_type, &param.src_adv_sid);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Write the Broadcast Audio Scan Control Point characteristic
                    status = bap_bc_assist_write_cp(p_con_info, BAP_BC_ASSIST_CMD_TYPE_SOURCE_ADD_LOCAL,
                                                    BAP_BC_OPCODE_ADD_SRC, &param);
                }
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}
#endif //(GAF_BAP_BC_SRC)

uint16_t bap_bc_assist_source_remove(uint8_t con_lid, uint8_t src_lid)
{
    // Pointer to environment for the indicated connection
    bap_bc_assist_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_bc_assist_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (!GETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_CP_BUSY))
        {
            // Check provided parameters
            if (src_lid < p_con_info->nb_srcs)
            {
                // Structure containing control point parameters for Remove Source operation
                bap_bc_assist_cp_remove_src_t param = {
                    .p_src_info = &p_con_info->p_src_info[src_lid],
                };

                // Write the Broadcast Audio Scan Control Point characteristic
                status = bap_bc_assist_write_cp(p_con_info, BAP_BC_ASSIST_CMD_TYPE_SOURCE_REMOVE,
                                                BAP_BC_OPCODE_REMOVE_SRC, &param);
            }
            else
            {
                status = GAF_ERR_INVALID_PARAM;
            }
        }
        else
        {
            status = GAF_ERR_BUSY;
        }
    }

    return (status);
}

uint16_t bap_bc_assist_source_update(uint8_t con_lid, uint8_t src_lid, uint8_t pa_sync, uint32_t big_sync_bf,
                                     const gaf_ltv_t* p_metadata)
{
    // Pointer to environment for the indicated connection
    bap_bc_assist_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_bc_assist_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (!GETB(p_con_info->status_bf, BAP_BC_ASSIST_CON_STATUS_CP_BUSY))
        {
            // Check provided parameters
            if ((pa_sync < BAP_BC_PA_SYNC_MAX)
                    && (src_lid < p_con_info->nb_srcs))
            {
                // Structure containing control point parameters for Modify Sync operation
                bap_bc_assist_cp_modify_src_t param = {
                    .p_src_info = &p_con_info->p_src_info[src_lid],
                    .pa_sync = pa_sync,
                    .big_sync_bf = big_sync_bf,
                    .p_metadata = p_metadata,
                };

                // Write the Broadcast Audio Scan Control Point characteristic
                status = bap_bc_assist_write_cp(p_con_info, BAP_BC_ASSIST_CMD_TYPE_SOURCE_UPDATE,
                                                BAP_BC_OPCODE_MODIFY_SRC, &param);
            }
            else
            {
                status = GAF_ERR_INVALID_PARAM;
            }
        }
        else
        {
            status = GAF_ERR_BUSY;
        }
    }

    return (status);
}

void bap_bc_assist_bcast_code_cfm(uint16_t status, uint8_t con_lid, uint8_t src_lid, const uint8_t* p_bcast_code)
{
    if (p_basc_env != NULL)
    {
        // Check provided parameters
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Pointer to Connection information structure
            bap_bc_assist_con_t* p_con_info = p_basc_env->p_con_info[con_lid];

            if (p_con_info != NULL)
            {
                if (src_lid < p_con_info->nb_srcs)
                {
                    // Pointer to Source information structure
                    bap_bc_assist_src_t* p_src_info = &p_con_info->p_src_info[src_lid];

                    // Check that Broadcast Code is expected
                    if (GETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_WAIT_BCAST_CODE))
                    {
                        // Broadcast Code is no more expected
                        SETB(p_src_info->status_bf, BAP_BC_ASSIST_SRC_STATUS_WAIT_BCAST_CODE, 0);

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            // Structure containing control point parameters for Set Broadcast Code operation
                            bap_bc_assist_cp_set_bcast_code_t param = {
                                .p_src_info = p_src_info,
                                .p_bcast_code = p_bcast_code,
                            };

                            // Write the Broadcast Audio Scan Control Point characteristic
                            bap_bc_assist_write_cp(p_con_info, BAP_BC_ASSIST_CMD_TYPE_MAX,
                                                   BAP_BC_OPCODE_SET_BCAST_CODE, &param);
                        }
                    }
                }
            }
        }
    }
}

#endif //(GAF_BAP_BC_ASSIST)

/// @} BAP_BC_ASSIST
