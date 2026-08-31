/**
 ****************************************************************************************
 *
 * @file otc.c
 *
 * @brief OTC Object Transfer Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup OTC Object Transfer Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

#if (BLE_OT_CLIENT)

#include "otc.h"                // OTC Definitions
#include "gatt.h"               // GATT Definitions
#include "prf_utils.h"          // Profile Utilities Definitions
#include "ke_mem.h"             // Kernel Memory Definitions
#include "co_list.h"            // Common List Definitions
#include "co_time.h"            // Common Timer Definitions
#include "co_endian.h"          // Common Endiannes Definitions
#include <string.h>             // String Library

#include "otc_msg.h"            // Kernel Message API Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Mask for all metadata characteristics of the Current Object
#define OTC_METADATA_CHAR_BF_MASK   (CO_BIT(OTP_CHAR_TYPE_NAME)                \
                                        | CO_BIT(OTP_CHAR_TYPE_TYPE)           \
                                        | CO_BIT(OTP_CHAR_TYPE_SIZE)           \
                                        | CO_BIT(OTP_CHAR_TYPE_PROPERTIES)     \
                                        | CO_BIT(OTP_CHAR_TYPE_FIRST_CREATED)  \
                                        | CO_BIT(OTP_CHAR_TYPE_LAST_MODIFIED)  \
                                        | CO_BIT(OTP_CHAR_TYPE_ID)             \
                                        | CO_BIT(OTP_CHAR_TYPE_SIZE))

/// Mask for three instances of Object List Filter characteristic
#define OTC_FILTER_CHAR_BF_MASK     (CO_BIT(OTP_CHAR_TYPE_LIST_FILTER0)        \
                                        | CO_BIT(OTP_CHAR_TYPE_LIST_FILTER1)   \
                                        | CO_BIT(OTP_CHAR_TYPE_LIST_FILTER2))

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// State values for a connection
enum otc_con_state
{
    /// Discovering
    OTC_CON_STATE_DISCOVERING = 0,
    /// Idle
    OTC_CON_STATE_IDLE,
};

/// Dummy value provided to GATT for a procedure
enum otc_gatt_dummy
{
    /// Command code
    OTC_GATT_DUMMY_CMD_CODE_LSB = 0,
    OTC_GATT_DUMMY_CMD_CODE_MASK = 0x00FF,

    /// Characteristic type or indication-capable characteristic type
    OTC_GATT_DUMMY_CHAR_TYPE_LSB = 8,
    OTC_GATT_DUMMY_CHAR_TYPE_MASK = 0x0F00,

    /// Transfer local index
    OTC_GATT_DUMMY_TRANSFER_LID_LSB = 12,
    OTC_GATT_DUMMY_TRANSFER_LID_MASK = 0xF000,
};

/// Dummy value provided to GATT for service discovery procedure
enum otc_gatt_dummy_disc
{
    /// Maximum number of instances
    OTC_GATT_DUMMY_DISC_NB_TRANSFER_MAX_LSB = 0,
    OTC_GATT_DUMMY_DISC_NB_TRANSFER_MAX_MASK = 0x00FF,
};

/// Object Transfer status bit field meaning
enum otc_transfter_status_bf
{
    /// Indicate if indication for Object Action Control Point characteristic is expected
    OTC_TRANSFER_STATUS_WAIT_OACP_IND_POS = 0,
    OTC_TRANSFER_STATUS_WAIT_OACP_IND_BIT = CO_BIT(OTC_TRANSFER_STATUS_WAIT_OACP_IND_POS),

    /// Indicate if indication for Object Action Control Point characteristic has been received
    OTC_TRANSFER_STATUS_OACP_IND_RX_POS = 1,
    OTC_TRANSFER_STATUS_OACP_IND_RX_BIT = CO_BIT(OTC_TRANSFER_STATUS_OACP_IND_RX_POS),

    /// Indicate if complete event for write operation on Object Action Control Point characteristic
    /// has been received
    OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX_POS = 2,
    OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX_BIT = CO_BIT(OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX_POS),

    /// Indicate if indication for Object List Control Point characteristic is expected
    OTC_TRANSFER_STATUS_WAIT_OLCP_IND_POS = 3,
    OTC_TRANSFER_STATUS_WAIT_OLCP_IND_BIT = CO_BIT(OTC_TRANSFER_STATUS_WAIT_OLCP_IND_POS),

    /// Indicate if indication for Object List Control Point characteristic has been received
    OTC_TRANSFER_STATUS_OLCP_IND_RX_POS = 4,
    OTC_TRANSFER_STATUS_OLCP_IND_RX_BIT = CO_BIT(OTC_TRANSFER_STATUS_OLCP_IND_RX_POS),

    /// Indicate if complete event for write operation on Object List Control Point characteristic
    /// has been received
    OTC_TRANSFER_STATUS_OLCP_CMP_EVT_RX_POS = 5,
    OTC_TRANSFER_STATUS_OLCP_CMP_EVT_RX_BIT = CO_BIT(OTC_TRANSFER_STATUS_OLCP_CMP_EVT_RX_POS),
};

/// Connection status bit field meaning
enum otc_con_status_bf
{
    /// State
    OTC_CON_STATUS_STATE_LSB = 0,
    OTC_CON_STATUS_STATE_MASK = 0x03,

    /// Indicate if a discovery error has been detected
    OTC_CON_STATUS_DISC_ERR_POS = 2,
    OTC_CON_STATUS_DISC_ERR_BIT = CO_BIT(OTC_CON_STATUS_DISC_ERR_POS),
};

/// Dummy value provided to L2CAP for a procedure
enum otc_l2cap_dummy
{
    /// Transfer local index
    OTC_L2CAP_DUMMY_TRANSFER_LID_LSB = 0,
    OTC_L2CAP_DUMMY_TRANSFER_LID_MASK = 0x00FF,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure
typedef struct otc_buf_metadata
{
    /// Connection local index
    uint8_t con_lid;
} otc_buf_metadata_t;

/// Object Action Control Point response information
typedef struct otc_object_rsp_info
{
    /// Operation code (@see enum otp_oacp_opcode)
    uint8_t opcode;
    /// Result code (@see enum otp_oacp_result_code)
    uint8_t result_code;
    /// Checksum
    uint32_t checksum;
} otc_object_rsp_info_t;

/// Object List Control Point response information
typedef struct otc_list_rsp_info
{
    /// Operation code (@see enum otp_olcp_opcode)
    uint8_t opcode;
    /// Result code (@see enum otp_olcp_result_code)
    uint8_t result_code;
    /// Number of object
    uint32_t nb_object;
} otc_list_rsp_info_t;

/// Object Transfer information structure
typedef struct otc_transfer
{
    /// Object Transfer local index
    uint8_t transfer_lid;
    /// Filter local index
    uint8_t filter_lid;
    /// Descriptor busy bit field
    uint8_t desc_busy_bf;
    /// Get type (@see enum otc_get_type)
    uint8_t get_type;
    /// Status bit field (@see enum otc_transfter_status_bf)
    uint8_t status_bf;
    /// Object Action Control Point operation code (@see enum otp_oacp_opcode)
    uint8_t oacp_opcode;
    /// Object List Control Point operation code (@see enum otp_olcp_opcode)
    uint8_t olcp_opcode;
    /// Characteristic busy bit field
    uint16_t char_busy_bf;
    /// Object List Control Point response information
    otc_list_rsp_info_t list_rsp;
    /// Object Action Control Point response information
    otc_object_rsp_info_t object_rsp;
    /// Content description structures
    otc_ots_info_t ots_info;
} otc_transfer_t;

/// Object Transfer Service Object Action/List Control Points related information
typedef struct otc_cp_info
{
    /// Object Action Control Point timer
    co_time_timer_t oacp_timer;
    /// Object List Control Point timer
    co_time_timer_t olcp_timer;
} otc_cp_info_t;

/// Connection environment structure
typedef struct otc_con
{
    /// Connection local index
    uint8_t con_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Number of instances of Object Transfer Service
    uint8_t nb_transfers;
    /// Pointer to Object Transfer information structures
    otc_transfer_t* p_transfer_info;
    /// COC Channel identifier
    uint8_t chan_lid;
    /// List of received Object content buffer
    co_list_t rx_buf_queue;
    /// Control Points information
    otc_cp_info_t cp_info;
} otc_con_t;

/// Object Transfer Client environment structure
typedef struct otc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const otc_cb_t* p_cb;
    /// Pointer to Connection environment structures
    otc_con_t* p_con_env[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
    /// Status bit field
    uint8_t status_bf;
} otc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// State machine used to retrieve Object Transfer Service characteristics information
__STATIC const prf_char_def_t otc_ots_char[OTP_CHAR_TYPE_MAX] =
{
    /// OTS Feature characteristic
    [OTP_CHAR_TYPE_FEATURE] = {GATT_CHAR_OTS_FEATURE, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Object Name characteristic
    [OTP_CHAR_TYPE_NAME] = {GATT_CHAR_OTS_OBJECT_NAME, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Object Type  characteristic
    [OTP_CHAR_TYPE_TYPE] = {GATT_CHAR_OTS_OBJECT_TYPE, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Object Size characteristic
    [OTP_CHAR_TYPE_SIZE] = {GATT_CHAR_OTS_OBJECT_SIZE, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Object First-Created characteristic
    [OTP_CHAR_TYPE_FIRST_CREATED] = {GATT_CHAR_OTS_OBJECT_FIRST_CRAETED, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Object Last-Modified characteristic
    [OTP_CHAR_TYPE_LAST_MODIFIED] = {GATT_CHAR_OTS_OBJECT_LAST_MODIFIED, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Object ID characteristic
    [OTP_CHAR_TYPE_ID] = {GATT_CHAR_OTS_OBJECT_ID, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Object Properties characteristic
    [OTP_CHAR_TYPE_PROPERTIES] = {GATT_CHAR_OTS_OBJECT_PROPERTIES, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Object Action Control Point characteristic
    [OTP_CHAR_TYPE_OACP] = {GATT_CHAR_OTS_OACP, ATT_REQ(PRES, MAND), PROP(WR) | PROP(I)},
    /// Object List Control Point characteristic
    [OTP_CHAR_TYPE_OLCP] = {GATT_CHAR_OTS_OLCP, ATT_REQ(PRES, OPT), PROP(WR) | PROP(I)},
    /// Object List Filter characteristic - First instance
    [OTP_CHAR_TYPE_LIST_FILTER0] = {GATT_CHAR_OTS_OBJECT_LIST_FILTER, ATT_REQ(PRES, OPT), PROP(WR) | PROP(RD)},
    /// Object List Filter characteristic - Second instance
    [OTP_CHAR_TYPE_LIST_FILTER1] = {GATT_CHAR_OTS_OBJECT_LIST_FILTER, ATT_REQ(PRES, OPT), PROP(WR) | PROP(RD)},
    /// Object List Filter characteristic - Third instance
    [OTP_CHAR_TYPE_LIST_FILTER2] = {GATT_CHAR_OTS_OBJECT_LIST_FILTER, ATT_REQ(PRES, OPT), PROP(WR) | PROP(RD)},
    /// Object Changed characteristic
    [OTP_CHAR_TYPE_CHANGED] = {GATT_CHAR_OTS_OBJECT_CHANGED, ATT_REQ(PRES, OPT), PROP(I)},
};

/// State machine used to retrieve Object Transfer Service descriptors information
__STATIC const prf_desc_def_t otc_ots_desc[OTP_DESC_TYPE_MAX] =
{
    /// Client Characteristic Configuration descriptor for Object Action Control Point haracteristic
    [OTP_DESC_TYPE_CCC_OACP] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), OTP_CHAR_TYPE_OACP},
    /// Client Characteristic Configuration descriptor for Object List Control Point characteristic
    [OTP_DESC_TYPE_CCC_OLCP] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), OTP_CHAR_TYPE_OLCP},
    /// Client Characteristic Configuration descriptor for Object Changed characteristic
    [OTP_DESC_TYPE_CCC_CHANGED] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), OTP_CHAR_TYPE_CHANGED},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Release the SDU reception queue for an Object Transfer Channel
 *
 * @param[in] con_lid          Connection local index
 * @param[in] p_con_env        Pointer to Object Transfer information
 ****************************************************************************************
 */
__STATIC void otc_coc_release_rx_queue(uint8_t con_lid, otc_con_t* p_con_env)
{
    // Get the first buffer in the reception queue
    co_buf_t* p_buf = (co_buf_t*)co_list_pick(&(p_con_env->rx_buf_queue));

    while (p_buf != NULL)
    {
        // Pointer to Buffer Metadata structure
        otc_buf_metadata_t* p_metadata = (otc_buf_metadata_t*)co_buf_metadata(p_buf);

        if (p_metadata->con_lid == con_lid)
        {
            // Remove SDU from the reception queue
            co_list_extract(&(p_con_env->rx_buf_queue), &(p_buf->hdr));
            // Release SDU buffer
            co_buf_release(p_buf);
        }

        // Check the next SDU
        p_buf = (co_buf_t*)p_buf->hdr.next;
    }
}

/**
 ****************************************************************************************
 * @brief Free environment allocated for a Connection
 *
 * @param[in] p_otc_env     Pointer to Environment structure
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
__STATIC void otc_con_env_free(otc_env_t* p_otc_env, uint8_t con_lid)
{
    // Pointer to Connection environement structure
    otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

    if (p_con_env != NULL)
    {
        // Channel local index
        uint8_t chan_lid = p_con_env->chan_lid;

        // Free SDU reception list
        otc_coc_release_rx_queue(con_lid, p_con_env);

        // Force termination of established COC channels
        if (chan_lid != L2CAP_INVALID_CHAN_LID)
        {
            l2cap_coc_terminate(con_lid, 0, chan_lid);
        }

        // Clean-up of OACP timer
        co_time_timer_stop(&(p_con_env->cp_info.oacp_timer));
        // Clean-up of OLCP timer
        co_time_timer_stop(&(p_con_env->cp_info.olcp_timer));
        // Free the Object Transfer information structures
        ke_free(p_con_env->p_transfer_info);
        // Free the Connection environment
        ke_free(p_con_env);

        p_otc_env->p_con_env[con_lid] = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief Get pointer to Connection environment structure for a given connection and optionally
 * pointer to Object Transfer information structure for a Object Tranasfer Service exposed
 * by a Server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer local index. Meaningful only if pp_set_info is
 * not NULL
 * @param[out] pp_con_env       Pointer at which pointer to found Connection environment
 * structure will be returned
 * @param[out] pp_set_info      Pointer at which pointer to found Object Transfer information
 * structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t otc_get_con_env(uint8_t con_lid, uint8_t transfer_lid,
                                  otc_con_t** pp_con_env, otc_transfer_t** pp_transfer_info)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Environment structure
        otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
        // Pointer to connection environment
        otc_con_t* p_con_env = NULL;

        // Check if environment variable exists
        if (p_otc_env == NULL)
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check validity of connection local index
        if (con_lid >= BLE_CONNECTION_MAX)
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // Get connection environment
        p_con_env = p_otc_env->p_con_env[con_lid];

        if (p_con_env == NULL)
        {
            status = PRF_ERR_DISCONNECTED;
            break;
        }

        // Check state for the connection
        if (!(GETF(p_con_env->status_bf, OTC_CON_STATUS_STATE) == OTC_CON_STATE_IDLE))
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Return the found Connection environment structure
        *pp_con_env = p_con_env;

        if (pp_transfer_info != NULL)
        {
            if (transfer_lid < p_con_env->nb_transfers)
            {
                // Return the found Object Transfer information structure
                *pp_transfer_info = &p_con_env->p_transfer_info[transfer_lid];
                status = GAP_ERR_NO_ERROR;
            }
            else
            {
                status = GAP_ERR_INVALID_PARAM;
            }
        }
        else
        {
            status = GAP_ERR_NO_ERROR;
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Function to called once Object Action/List Control Point timer expires
 *
 * @param[in] con_lid Connection local index
 ****************************************************************************************
 */
__STATIC void otc_cp_timer_handler(uint32_t con_lid)
{
    // Pointer to Connection environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Free the Connection environment
        otc_con_env_free(p_otc_env, con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Check content of Object Transfer Service
 *
 * @param[in] p_ots_info   Pointer to Content description structures
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t otc_check_svc(const otc_ots_info_t* p_ots_info)
{
    // Check validity of found characteristics
    uint16_t status = prf_check_svc_validity(OTP_CHAR_TYPE_MAX, &p_ots_info->char_info[0], &otc_ots_char[0],
                                             OTP_DESC_TYPE_MAX, &p_ots_info->desc_info[0], &otc_ots_desc[0]);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Continue write Object Action Control Point procedure
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_transfer_info   Pointer to Object Transfer information structure
 * @param[in] status            Status
 ****************************************************************************************
 */
__STATIC void otc_continue_wr_oacp(uint8_t con_lid, otc_transfer_t* p_transfer_info, uint16_t status)
{
    // Indicate if procedure is finished
    bool finished = false;

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check if complete event has been received for write
        if (GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX))
        {
            // Check if reception of indication is expected
            if (GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OACP_IND))
            {
                if (GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_IND_RX))
                {
                    finished = true;
                }
            }
            else
            {
                finished = false;
            }
        }
    }

    if ((finished == true)
            || (status != GAP_ERR_NO_ERROR))
    {
        // Pointer to Environment structure
        otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
        // Pointer to set of callback for communication with upper layer
        const otc_cb_t* p_cb = p_otc_env->p_cb;
        // Object Action Control Point opcode
        uint8_t opcode = p_transfer_info->oacp_opcode;
        // Retrieve the command code from the operation code
        uint16_t cmd_code;
        // Indicate if response is received without error
        bool rsp_received = (opcode == p_transfer_info->object_rsp.opcode);

        if (opcode == OTP_OACP_OPCODE_CREATE)
        {
            cmd_code = OTC_OBJECT_CREATE;
        }
        else if ((opcode == OTP_OACP_OPCODE_DELETE)
                || (opcode == OTP_OACP_OPCODE_ABORT))
        {
            cmd_code = OTC_OBJECT_CONTROL;
        }
        else if ((opcode == OTP_OACP_OPCODE_CALCULATE_CHECKSUM)
                || (opcode == OTP_OACP_OPCODE_READ)
                || (opcode == OTP_OACP_OPCODE_WRITE))
        {
            cmd_code = OTC_OBJECT_MANIPULATE;
        }
        else
        {
            cmd_code = OTC_OBJECT_EXECUTE;
        }

        // Use of characteristic attribute is no more busy
        p_transfer_info->char_busy_bf &= ~CO_BIT(OTP_CHAR_TYPE_OACP);
        p_transfer_info->desc_busy_bf &= ~CO_BIT(OTP_DESC_TYPE_CCC_OACP);

        // Indication can not be received anymore
        SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OACP_IND, 0);

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(cmd_code, status, con_lid, p_transfer_info->transfer_lid,
                         rsp_received ? p_transfer_info->object_rsp.opcode : opcode,
                         p_transfer_info->object_rsp.result_code,
                         p_transfer_info->object_rsp.checksum);
        // Reset OACP response information
        memset(&(p_transfer_info->object_rsp), 0, sizeof(otc_object_rsp_info_t));
    }
}

/**
 ****************************************************************************************
 * @brief Continue write Object List Control Point procedure
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_transfer_info   Pointer to Object Transfer information structure
 * @param[in] status            Status
 ****************************************************************************************
 */
__STATIC void otc_continue_wr_olcp(uint8_t con_lid, otc_transfer_t* p_transfer_info, uint16_t status)
{
    // Indicate if procedure is finished
    bool finished = false;

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check if complete event has been received for write
        if (GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_CMP_EVT_RX))
        {
            // Check if reception of indication is expected
            if (GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OLCP_IND))
            {
                if (GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_IND_RX))
                {
                    finished = true;
                }
            }
            else
            {
                finished = false;
            }
        }
    }

    if ((finished == true)
            || (status != GAP_ERR_NO_ERROR))
    {
        // Pointer to Environment structure
        otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
        // Pointer to set of callback for communication with upper layer
        const otc_cb_t* p_cb = p_otc_env->p_cb;
        // Object List Control Point opcode
        uint8_t opcode = p_transfer_info->olcp_opcode;
        // Retrieve the command code from the operation code
        uint16_t cmd_code;
        // Indicate if response is received without error
        bool rsp_received = (opcode == p_transfer_info->list_rsp.opcode);

        if ((opcode == OTP_OLCP_OPCODE_ORDER)
                || (opcode == OTP_OLCP_OPCODE_REQ_NUM_OBJECTS)
                || (opcode == OTP_OLCP_OPCODE_CLEAR_MARKING))
        {
            cmd_code = OTC_LIST_CONTROL;
        }
        else
        {
            cmd_code = OTC_LIST_GOTO;
        }

        // Use of characteristic attribute is no more busy
        p_transfer_info->char_busy_bf &= ~CO_BIT(OTP_CHAR_TYPE_OLCP);
        p_transfer_info->desc_busy_bf &= ~CO_BIT(OTP_DESC_TYPE_CCC_OLCP);

        // Indication can not be received anymore
        SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OLCP_IND, 0);

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(cmd_code, status, con_lid, p_transfer_info->transfer_lid,
                         rsp_received ? p_transfer_info->list_rsp.opcode : opcode,
                         p_transfer_info->list_rsp.result_code,
                         p_transfer_info->list_rsp.nb_object);
        // Reset OLCP response information
        memset(&(p_transfer_info->list_rsp.opcode), 0, sizeof(otc_list_rsp_info_t));
    }
}

/**
 ****************************************************************************************
 * @brief Extract received characteristic value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_transfer_info   Pointer to Object Transfer information structure
 * @param[in] p_buf             Pointer to buffer containing the received value
 * @param[in] char_type         Characteristic type
 ****************************************************************************************
 */
__STATIC void otc_extract_val(uint8_t con_lid, otc_transfer_t* p_transfer_info,
                              co_buf_t* p_buf, uint8_t char_type)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
    // Pointer to set of callback for communication with upper layer
    const otc_cb_t* p_cb = p_otc_env->p_cb;
    // Data length
    uint16_t length = co_buf_data_len(p_buf);

    if (char_type == OTP_CHAR_TYPE_FEATURE)
    {
        if (length == OTP_FEATURE_LEN)
        {
            // Object Action Control Point feature
            uint32_t oacp_feature;
            // Object List Control Point feature
            uint32_t olcp_feature;

            // Get Object Action Control Point feature value
            oacp_feature = co_btohl(co_read32p(co_buf_data(p_buf) + OTP_FEATURE_POS_OACP));
            // Get Object List Control Point feature value
            olcp_feature = co_btohl(co_read32p(co_buf_data(p_buf) + OTP_FEATURE_POS_OLCP));

            // Inform upper layers about the received value
            p_cb->cb_value(con_lid, p_transfer_info->transfer_lid, char_type, oacp_feature, olcp_feature);
        }
    }
    else if (char_type == OTP_CHAR_TYPE_NAME)
    {
        // Inform upper layers about the received value
        p_cb->cb_name(con_lid, p_transfer_info->transfer_lid, length, (length ? co_buf_data(p_buf) : NULL));
    }
    else if (char_type == OTP_CHAR_TYPE_TYPE)
    {
        if (length == GATT_UUID_16_LEN)
        {
            // 16-bit UUID
            uint16_t uuid = co_btohs(co_read16p(co_buf_data(p_buf)));

            // Inform upper layers about the received value
            p_cb->cb_type(con_lid, p_transfer_info->transfer_lid, OTP_UUID_TYPE_16_BIT, &uuid);
        }
        else if (length == GATT_UUID_128_LEN)
        {
            // 128-bit UUID
            uint8_t uuid[GATT_UUID_128_LEN];

            memcpy(uuid, co_buf_data(p_buf), GATT_UUID_128_LEN);

            // Inform upper layers about the received value
            p_cb->cb_type(con_lid, p_transfer_info->transfer_lid, OTP_UUID_TYPE_128_BIT, uuid);
        }
    }
    else if (char_type == OTP_CHAR_TYPE_SIZE)
    {
        if (length == OTP_SIZE_LEN)
        {
            // Current size
            uint32_t current_size;
            // Allocated size
            uint32_t allocated_size;

            // Get current size
            current_size = co_btohl(co_read32p(co_buf_data(p_buf) + OTP_SIZE_POS_CURRENT));
            // Get allocated size
            allocated_size = co_btohl(co_read32p(co_buf_data(p_buf) + OTP_SIZE_POS_ALLOCATED));

            // Inform upper layers about the received value
            p_cb->cb_value(con_lid, p_transfer_info->transfer_lid, char_type, current_size, allocated_size);
        }
    }
    else if (char_type == OTP_CHAR_TYPE_PROPERTIES)
    {
        if (length == OTP_PROPERTIES_LEN)
        {
            // Properties
            uint32_t properties = co_btohl(co_read32p(co_buf_data(p_buf)));

            // Inform upper layers about the received value
            p_cb->cb_value(con_lid, p_transfer_info->transfer_lid, char_type, properties, 0);
        }
    }
    else if ((char_type == OTP_CHAR_TYPE_FIRST_CREATED)
            || (char_type == OTP_CHAR_TYPE_LAST_MODIFIED))
    {
        if (length == OTP_TIME_LEN)
        {
            // First-Created time or Last-Modified time
            prf_date_time_t time;

            // Get time
            prf_unpack_date_time(p_buf, &time);

            // Inform upper layers about the received value
            p_cb->cb_time(con_lid, p_transfer_info->transfer_lid, char_type, &time);
        }
    }
    else if (char_type == OTP_CHAR_TYPE_ID)
    {
        if (length == OTP_ID_LEN)
        {
            // Object ID
            ot_object_id_t object_id;

            // Get Object ID
            memcpy(object_id.object_id, co_buf_data(p_buf), OTP_ID_LEN);

            // Inform upper layers about the received value
            p_cb->cb_object_id(con_lid, p_transfer_info->transfer_lid, &object_id);
        }
    }
    else if ((char_type == OTP_CHAR_TYPE_LIST_FILTER0)
            || (char_type == OTP_CHAR_TYPE_LIST_FILTER1)
            || (char_type == OTP_CHAR_TYPE_LIST_FILTER2))
    {
        // Filter value
        uint8_t filter_val = co_buf_data(p_buf)[OTP_FILTER_POS_VALUE];
        // Filter local index
        uint8_t filter_lid = char_type - OTP_CHAR_TYPE_LIST_FILTER0;

        co_buf_head_release(p_buf, OTP_FILTER_LEN_VALUE);

        // Parameter length of Object List Filter characteristic
        length = co_buf_data_len(p_buf);

        switch (filter_val)
        {
            case (OTP_FILTER_TYPE_NO_FILTER):
            case (OTP_FILTER_TYPE_MARKED_OBJECTS):
            default:
            {
                if (length == 0)
                {
                    // Inform upper layers about the received value
                    p_cb->cb_filter(con_lid, p_transfer_info->transfer_lid, filter_lid,
                                    filter_val, NULL, NULL);
                }
            } break;

            case (OTP_FILTER_TYPE_CREATED_BETW):
            case (OTP_FILTER_TYPE_MODIFIED_BETW):
            {
                if (length == 2 * OTP_TIME_LEN)
                {
                    // Left boudary of timestamp interval
                    prf_date_time_t time_start;
                    // Right boudary of timestamp interval
                    prf_date_time_t time_end;

                    // Get start time
                    prf_unpack_date_time(p_buf, &time_start);
                    // Get end time
                    prf_unpack_date_time(p_buf, &time_end);

                    // Inform upper layers about the received value
                    p_cb->cb_filter(con_lid, p_transfer_info->transfer_lid, filter_lid,
                                    filter_val, &time_start, &time_end);
                }
            } break;

            case (OTP_FILTER_TYPE_CURRENT_SIZE_BETW):
            case (OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW):
            {
                if (length == OTP_SIZE_LEN)
                {
                    // Left boudary of size interval
                    uint32_t size_min;
                    // Right boudary of size interval
                    uint32_t size_max;

                    // Get minimum size
                    size_min = co_btohl(co_read32p(co_buf_data(p_buf)));
                    size_max = co_btohl(co_read32p(co_buf_data(p_buf) +
                                        OTP_FILTER_POS_SIZE_MAX - OTP_FILTER_POS_PARAM));

                    // Inform upper layers about the received value
                    p_cb->cb_filter(con_lid, p_transfer_info->transfer_lid, filter_lid,
                                    filter_val, &size_min, &size_max);
                }
            } break;

            case (OTP_FILTER_TYPE_NAME_STARTS_WITH):
            case (OTP_FILTER_TYPE_NAME_ENDS_WITH):
            case (OTP_FILTER_TYPE_NAME_CONTAINS):
            case (OTP_FILTER_TYPE_NAME_IS_EXACTLY):
            {
                if (length > 0)
                {
                    // Inform upper layers about the received value
                    p_cb->cb_filter(con_lid, p_transfer_info->transfer_lid, filter_lid,
                                    filter_val, &length, co_buf_data(p_buf));
                }
                else
                {
                    // Inform upper layers about the received value
                    p_cb->cb_filter(con_lid, p_transfer_info->transfer_lid, filter_lid,
                                    filter_val, &length, NULL);
                }
            } break;

            case (OTP_FILTER_TYPE_OBJECT_TYPE):
            {
                if (length == GATT_UUID_16_LEN)
                {
                    // 16-bit UUID
                    uint16_t uuid = co_btohs(co_read16p(co_buf_data(p_buf)));
                    uint8_t uuid_type = OTP_UUID_TYPE_16_BIT;

                    // Inform upper layers about the received value
                    p_cb->cb_filter(con_lid, p_transfer_info->transfer_lid, filter_lid,
                                    filter_val, &uuid_type, &uuid);
                }
                else if (length == GATT_UUID_128_LEN)
                {
                    // 128-bit UUID
                    uint8_t uuid[GATT_UUID_128_LEN];
                    uint8_t uuid_type = OTP_UUID_TYPE_128_BIT;

                    memcpy(uuid, co_buf_data(p_buf), GATT_UUID_128_LEN);

                    // Inform upper layers about the received value
                    p_cb->cb_filter(con_lid, p_transfer_info->transfer_lid, filter_lid,
                                    filter_val, &uuid_type, uuid);
                }
            } break;
        }
    }
    else if (char_type == OTP_CHAR_TYPE_OLCP)
    {
        // Check if this notification is expected and has not been already received
        if (GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OLCP_IND)
                && !GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_IND_RX))
        {
            uint16_t status = GAP_ERR_INVALID_PARAM;

            // Indication has been received
            SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_IND_RX, 1);

            if ((length == OTP_OLCP_RSP_LEN_MIN)
                    || (length == OTP_OLCP_RSP_LEN_MIN + OTP_OLCP_RSP_LEN_NUM_OBJECTS))
            {
                // Response code
                uint8_t rsp_code;

                // Get response code
                rsp_code = co_buf_data(p_buf)[OTP_OLCP_RSP_POS_RESPONSE];

                // Check if it's a OACP response
                if (rsp_code == OTP_OLCP_OPCODE_RESPONSE)
                {
                    // Pointer to Environment structure
                    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
                    // Pointer to Connection environment structure
                    otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];
                    // Opcode
                    uint8_t opcode;
                    // Result code
                    uint8_t result_code;
                    // Number of objects
                    uint32_t nb_object = 0;

                    // Get opcode
                    opcode = co_buf_data(p_buf)[OTP_OLCP_RSP_POS_OPCODE];

                    // Get result code
                    result_code = co_buf_data(p_buf)[OTP_OLCP_RSP_POS_RESULT];

                    if ((length == OTP_OLCP_RSP_LEN_MIN + OTP_OLCP_RSP_LEN_NUM_OBJECTS)
                        && (result_code == OTP_OLCP_RESULT_SUCCESS)
                        && (opcode == OTP_OLCP_OPCODE_REQ_NUM_OBJECTS))
                    {
                        // Get number of objects
                        nb_object = co_btohl(co_read32p(co_buf_data(p_buf) + OTP_OLCP_RSP_POS_PARAM));
                    }

                    // Store response information
                    p_transfer_info->list_rsp.opcode = opcode;
                    p_transfer_info->list_rsp.result_code = result_code;
                    p_transfer_info->list_rsp.nb_object = nb_object;

                    status = GAP_ERR_NO_ERROR;

                    // Clean-up of timer
                    co_time_timer_stop(&(p_con_env->cp_info.olcp_timer));
                }
            }

            // Continue write control point procedure
            otc_continue_wr_olcp(con_lid, p_transfer_info, status);
        }
    }
    else if (char_type == OTP_CHAR_TYPE_OACP)
    {
        // Check if this notification is expected and has not been already received
        if (GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OACP_IND)
                && !GETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_IND_RX))
        {
            uint16_t status = GAP_ERR_INVALID_PARAM;

            // Indication has been received
            SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_IND_RX, 1);

            if (length >= OTP_OACP_RSP_LEN_MIN)
            {
                // Response code
                uint8_t rsp_code;

                // Get response code
                rsp_code = co_buf_data(p_buf)[OTP_OACP_RSP_POS_RESPONSE];

                // Check if it's a OACP response
                if (rsp_code == OTP_OACP_OPCODE_RESPONSE)
                {
                    // Pointer to Environment structure
                    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
                    // Pointer to Connection environment structure
                    otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];
                    // Opcode
                    uint8_t opcode;
                    // Result code
                    uint8_t result_code;
                    // Checksum
                    uint32_t checksum = 0;

                    // Get opcode
                    opcode = co_buf_data(p_buf)[OTP_OACP_RSP_POS_OPCODE];

                    // Get result code
                    result_code = co_buf_data(p_buf)[OTP_OACP_RSP_POS_RESULT];

                    if ((length == OTP_OACP_RSP_LEN_MIN + OTP_OACP_RSP_LEN_CHECHSUM)
                            && (result_code == OTP_OACP_RESULT_SUCCESS)
                            && (opcode == OTP_OACP_OPCODE_CALCULATE_CHECKSUM))
                    {
                        // Get checksum
                        checksum = co_btohl(co_read32p(co_buf_data(p_buf) + OTP_OACP_RSP_POS_PARAM));
                    }
                    else if (opcode == OTP_OACP_OPCODE_EXECUTE)
                    {
                        uint8_t rsp_len = co_buf_data_len(p_buf) - OTP_OACP_RSP_LEN_MIN;

                        if (rsp_len > 0)
                        {
                            // Inform upper layers about the received value
                            p_cb->cb_execute_rsp(con_lid, p_transfer_info->transfer_lid, rsp_len,
                                                 co_buf_data(p_buf) + OTP_OACP_RSP_POS_PARAM);
                        }
                    }

                    // Store response information
                    p_transfer_info->object_rsp.opcode = opcode;
                    p_transfer_info->object_rsp.result_code = result_code;
                    p_transfer_info->object_rsp.checksum = checksum;

                    status = GAP_ERR_NO_ERROR;

                    // Clean-up of timer
                    co_time_timer_stop(&(p_con_env->cp_info.oacp_timer));
                }
            }

            // Continue write control point procedure
            otc_continue_wr_oacp(con_lid, p_transfer_info, status);
        }
    }
    else if (char_type == OTP_CHAR_TYPE_CHANGED)
    {
        if (length == OTP_CHANGED_LEN)
        {
            // Flags field
            uint8_t flags;
            // Object ID
            ot_object_id_t object_id;

            // Get flags
            flags = co_buf_data(p_buf)[OTP_CHANGED_POS_FLAGS];
            // Get object ID
            memcpy(object_id.object_id, co_buf_data(p_buf) + OTP_CHANGED_POS_ID, OTP_ID_LEN);

            // Inform upper layers about the received value
            p_cb->cb_changed(con_lid, p_transfer_info->transfer_lid, flags, &object_id);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Extract received Client Characteristic Configuration descriptor value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_transfer_info   Pointer to Object Transfer information structure
 * @param[in] p_buf             Pointer to buffer containing the received value
 * @param[in] ind_char_type     Indication-capable characteristic type
 ****************************************************************************************
 */
__STATIC void otc_extract_cli_cfg(uint8_t con_lid, otc_transfer_t* p_transfer_info,
                                  co_buf_t* p_buf, uint8_t ind_char_type)
{
    // Check length of written data
    if (co_buf_data_len(p_buf) == PRF_CCC_DESC_LEN)
    {
        // Pointer to Data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract the value
        uint16_t cli_cfg = co_btohs(co_read16p(p_data));

        if ((cli_cfg == PRF_CLI_STOP_NTFIND)
                || (cli_cfg == PRF_CLI_START_IND))
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Pointer to set of callback for communication with upper layer
            const otc_cb_t* p_cb = p_otc_env->p_cb;

            // Inform upper layers about the new client configuration
            p_cb->cb_cfg(con_lid, p_transfer_info->transfer_lid, ind_char_type,
                         (cli_cfg != PRF_CLI_STOP_NTFIND));
        }
    }
}

/**
 ****************************************************************************************
 * @brief Read the characteristic value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type (@see enum otp_char_type)
 * @param[in] p_transfer_info   Pointer to Object Transfer information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t otc_get_char(uint8_t con_lid, uint8_t char_type, otc_transfer_t* p_transfer_info)
{
    // Status
    uint16_t status;

    do
    {
        uint16_t hdl = p_transfer_info->ots_info.char_info[char_type].val_hdl;

        // Check if indicated characteristic is supported
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated characteristic can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, p_transfer_info->transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_GET);

            // Inform GATT that an attribute needs to be read
            status = gatt_cli_read(con_lid, p_otc_env->user_lid, dummy, hdl, 0, 0);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of characteristic value attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(char_type);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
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
__STATIC void otc_cb_gatt_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                       uint16_t status)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        if (p_con_env)
        {
            // Pointer to set of callback for communication with upper layer
            const otc_cb_t* p_cb = p_otc_env->p_cb;
            // Transfer local index
            uint8_t transfer_lid;

            if (status == GAP_ERR_NO_ERROR)
            {
                if (GETB(p_con_env->status_bf, OTC_CON_STATUS_DISC_ERR))
                {
                    // An error has been raised during discovery
                    status = GAP_ERR_UNEXPECTED;
                }
                else if (p_con_env->nb_transfers == 0)
                {
                    // No instance of the Object Transfer Service has been found
                    status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                }
            }

            if (status == GAP_ERR_NO_ERROR)
            {
                // Go to IDLE state for the connection
                SETF(p_con_env->status_bf, OTC_CON_STATUS_STATE, OTC_CON_STATE_IDLE);

                // Fill the Object Transfer information structures
                for (transfer_lid = 0; transfer_lid < p_con_env->nb_transfers; transfer_lid++)
                {
                    // Pointer to Object Transfer information structures
                    otc_transfer_t* p_transfer_info = &p_con_env->p_transfer_info[transfer_lid];

                    // Register for reception of events
                    status = gatt_cli_event_register(con_lid, p_otc_env->user_lid,
                                                     p_transfer_info->ots_info.svc_info.shdl,
                                                     p_transfer_info->ots_info.svc_info.ehdl);

                    if ((status != GAP_ERR_NO_ERROR)
                            && (transfer_lid != 0))
                    {
                        // Last local index
                        uint8_t last_lid = transfer_lid - 1;

                        for (transfer_lid = 0; transfer_lid < last_lid; transfer_lid++)
                        {
                            gatt_cli_event_unregister(con_lid, p_otc_env->user_lid,
                                                      p_transfer_info->ots_info.svc_info.shdl,
                                                      p_transfer_info->ots_info.svc_info.ehdl);
                        }

                        break;
                    }
                }
            }

            if (status != GAP_ERR_NO_ERROR)
            {
                // Free the Object Transfer information structures
                ke_free(p_con_env->p_transfer_info);
                // Free the Connection environment
                ke_free(p_con_env);
                p_otc_env->p_con_env[con_lid] = NULL;
            }

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(OTC_DISCOVER, status, con_lid, 0, 0, 0, 0);
        }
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
__STATIC void otc_cb_gatt_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Also check that connection state is correct and that a notification has well been received
        if (p_con_env)
        {
            // Pointer to set of callback for communication with upper layer
            const otc_cb_t* p_cb = p_otc_env->p_cb;
            // Transfer local index
            uint8_t transfer_lid = GETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID);
            // Command code
            uint8_t cmd_code = GETF(dummy, OTC_GATT_DUMMY_CMD_CODE);
            // Characteristic type
            uint8_t char_type = GETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE);
            // Pointer to Object Transfer information structure
            otc_transfer_t* p_transfer_info = &p_con_env->p_transfer_info[transfer_lid];

            if (cmd_code == OTC_GET_CFG)
            {
                // Use of descriptor attribute is no more busy
                p_transfer_info->desc_busy_bf &= ~CO_BIT(char_type);
                // Inform upper layer about command completion
                p_cb->cb_cmp_evt(cmd_code, status, con_lid, transfer_lid, char_type, 0, 0);
            }
            else if (cmd_code == OTC_GET)
            {
                // Use of characteristic value attribute is no more busy
                p_transfer_info->char_busy_bf &= ~CO_BIT(char_type);

                if (p_transfer_info->get_type == OTC_GET_TYPE_OBJECT)
                {
                    // Check if all concerned characteristics have been read
                    if (!(p_transfer_info->char_busy_bf && OTC_METADATA_CHAR_BF_MASK))
                    {
                        // Inform upper layer about command completion
                        p_cb->cb_cmp_evt(cmd_code, status, con_lid, transfer_lid, 0,
                                         p_transfer_info->get_type, 0);
                    }
                }
                else if (p_transfer_info->get_type == OTC_GET_TYPE_FILTER)
                {
                    // Check if all concerned characteristics have been read
                    if (!(p_transfer_info->char_busy_bf && OTC_FILTER_CHAR_BF_MASK))
                    {
                        // Inform upper layer about command completion
                        p_cb->cb_cmp_evt(cmd_code, status, con_lid, transfer_lid, 0,
                                         p_transfer_info->get_type, 0);
                    }
                }
                else // if (p_transfer_info->get_type == OTC_GET_TYPE_SINGLE)
                {
                    // Inform upper layer about command completion
                    p_cb->cb_cmp_evt(cmd_code, status, con_lid, transfer_lid, 0,
                                     p_transfer_info->get_type, char_type);
                }
            }
        }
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
__STATIC void otc_cb_gatt_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Also check that connection state is correct and that a notification has well been received
        if (p_con_env)
        {
            // Pointer to set of callback for communication with upper layer
            const otc_cb_t* p_cb = p_otc_env->p_cb;
            // Transfer local index
            uint8_t transfer_lid = GETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID);
            // Command code
            uint8_t cmd_code = GETF(dummy, OTC_GATT_DUMMY_CMD_CODE);
            // Characteristic type
            uint8_t char_type = GETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE);
            // Pointer to Object Transfer information structure
            otc_transfer_t* p_transfer_info = &p_con_env->p_transfer_info[transfer_lid];

            if (cmd_code == OTC_SET_CFG)
            {
                // Use of descriptor attribute is no more busy
                p_transfer_info->desc_busy_bf &= ~CO_BIT(char_type);
                // Inform upper layer about command completion
                p_cb->cb_cmp_evt(cmd_code, status, con_lid, transfer_lid, char_type, 0, 0);
            }
            else if ((cmd_code == OTC_SET_NAME)
                        || (cmd_code == OTC_SET_TIME)
                        || (cmd_code == OTC_SET_PROPERTIES))
            {
                // Use of descriptor attribute is no more busy
                p_transfer_info->char_busy_bf &= ~CO_BIT(char_type);
                // Inform upper layer about command completion
                p_cb->cb_cmp_evt(cmd_code, status, con_lid, transfer_lid, 0, 0, char_type);
            }
            else if ((cmd_code == OTC_OBJECT_CREATE)
                        || (cmd_code == OTC_OBJECT_CONTROL)
                        || (cmd_code == OTC_OBJECT_MANIPULATE)
                        || (cmd_code == OTC_OBJECT_EXECUTE))
            {
                // Set timeout timer for OACP procedures from the start of the operation
                if (status == GAP_ERR_NO_ERROR)
                {
                    co_time_timer_set(&p_con_env->cp_info.oacp_timer, OTP_OACP_TIMEOUT);
                }

                // Command complete event has been received
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX, 1);

                // Continue write control point procedure
                otc_continue_wr_oacp(con_lid, p_transfer_info, status);
            }
            else if ((cmd_code == OTC_LIST_CONTROL)
                        || (cmd_code == OTC_LIST_GOTO))
            {
                // Set timeout timer for OLCP procedures from the start of the operation
                if (status == GAP_ERR_NO_ERROR)
                {
                    co_time_timer_set(&p_con_env->cp_info.olcp_timer, OTP_OLCP_TIMEOUT);
                }

                // Command complete event has been received
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_CMP_EVT_RX, 1);

                // Continue write control point procedure
                otc_continue_wr_olcp(con_lid, p_transfer_info, status);
            }
            else if ((cmd_code == OTC_FILTER_SET)
                        || (cmd_code == OTC_FILTER_SET_TIME)
                        || (cmd_code == OTC_FILTER_SET_SIZE)
                        || (cmd_code == OTC_FILTER_SET_NAME)
                        || (cmd_code == OTC_FILTER_SET_TYPE))
            {
                // Use of characteristic attribute is no more busy
                p_transfer_info->char_busy_bf &= ~CO_BIT(char_type);
                // Inform upper layer about command completion
                p_cb->cb_cmp_evt(cmd_code, status, con_lid, transfer_lid, p_transfer_info->filter_lid, 0, 0);

                // Reset Filter local index
                p_transfer_info->filter_lid = OTP_INVALID_LID;
            }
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
__STATIC void otc_cb_gatt_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                              uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        if (p_con_env
                && !GETB(p_con_env->status_bf, OTC_CON_STATUS_DISC_ERR))
        {
            do
            {
                // Pointer to Object Transfer information structure
                otc_transfer_t* p_transfer_info = &p_con_env->p_transfer_info[p_con_env->nb_transfers];

                if ((disc_info == GATT_SVC_CMPLT)
                        || (disc_info == GATT_SVC_START))
                {
                    // A new service instance has been discovered
                    if (p_con_env->nb_transfers != 0)
                    {
                        // Maximum number of service instances
                        uint8_t nb_transfers_max = GETF(dummy, OTC_GATT_DUMMY_DISC_NB_TRANSFER_MAX);

                        if ((nb_transfers_max != 0)
                                && (p_con_env->nb_transfers == nb_transfers_max))
                        {
                            // Ignore the new service
                            break;
                        }

                        // Need to stored information for one more instance
                        p_transfer_info = ke_malloc((p_con_env->nb_transfers + 1) * sizeof(otc_transfer_t),
                                                    KE_MEM_ENV);

                        if (p_transfer_info != NULL)
                        {
                            // Copy information about the previously discovered services
                            memcpy(p_transfer_info,
                                   p_con_env->p_transfer_info, p_con_env->nb_transfers * sizeof(otc_transfer_t));

                            // Replace the Object Transfer information structures
                            ke_free(p_con_env->p_transfer_info);
                            p_con_env->p_transfer_info = p_transfer_info;

                            // Get structure for the newly discovered service
                            p_transfer_info = &p_con_env->p_transfer_info[p_con_env->nb_transfers];

                            // Initialize information structure
                            memset(p_transfer_info, 0, sizeof(otc_transfer_t));
                            p_transfer_info->transfer_lid = p_con_env->nb_transfers;
                        }
                        else
                        {
                            SETB(p_con_env->status_bf, OTC_CON_STATUS_DISC_ERR, 1);
                            break;
                        }
                    }

                    // Keep start handle of the service
                    p_transfer_info->ots_info.svc_info.shdl = hdl;
                }

                // Extract service content information
                prf_extract_svc_info(hdl, nb_att, p_atts,
                                     OTP_CHAR_TYPE_MAX, &otc_ots_char[0], &p_transfer_info->ots_info.char_info[0],
                                     OTP_DESC_TYPE_MAX, &otc_ots_desc[0], &p_transfer_info->ots_info.desc_info[0]);

                if ((disc_info == GATT_SVC_CMPLT)
                        || (disc_info == GATT_SVC_END))
                {
                    // Status
                    uint16_t status;
                    // Content description of Object Transfer service
                    otc_ots_info_t* p_ots_info = &p_transfer_info->ots_info;

                    // Update service end handle
                    p_ots_info->svc_info.ehdl = hdl + nb_att -1;

                    // Check service content
                    status = otc_check_svc(p_ots_info);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Pointer to set of callback for communication with upper layer
                        const otc_cb_t* p_cb = p_otc_env->p_cb;

                        // Update number of discovered instances
                        p_con_env->nb_transfers++;

                        // Inform upper layer about the found service instance
                        p_cb->cb_bond_data(con_lid, p_transfer_info->transfer_lid, p_ots_info);
                    }
                    else
                    {
                        SETB(p_con_env->status_bf, OTC_CON_STATUS_DISC_ERR, 1);
                    }
                }
            } while (0);
        }
    }
}

/**
****************************************************************************************
* @brief Callback function called during a read procedure when attribute value has been
* received
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] dummy         Dummy value
* @param[in] hdl           Handle for which value has been received
* @param[in] offset        Data offset value
* @param[in] p_buf         Pointer to buffer containing the received PDU
****************************************************************************************
*/
__STATIC void otc_cb_gatt_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                  uint16_t offset, co_buf_t* p_buf)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Also check that connection state is correct and that a notification has well been received
        if (p_con_env)
        {
            // Set local index
            uint8_t transfer_lid = GETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID);
            // Command code
            uint8_t cmd_code = GETF(dummy, OTC_GATT_DUMMY_CMD_CODE);
            // Pointer to Object Transfer information structure
            otc_transfer_t* p_transfer_info = &p_con_env->p_transfer_info[transfer_lid];

            if (cmd_code == OTC_GET)
            {
                // Characteristic type
                uint8_t char_type = GETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE);

                if (hdl == p_transfer_info->ots_info.char_info[char_type].val_hdl)
                {
                    // Extract the received value
                    otc_extract_val(p_con_env->con_lid, p_transfer_info, p_buf, char_type);
                }
            }
            else if (cmd_code == OTC_GET_CFG)
            {
                // Indication-capable characteristic type
                uint8_t ind_char_type = GETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE);

                if (hdl == p_transfer_info->ots_info.desc_info[ind_char_type].desc_hdl)
                {
                    // Extract received Client Characteristic Configuration descriptor value
                    otc_extract_cli_cfg(p_con_env->con_lid, p_transfer_info, p_buf, ind_char_type);
                }
            }
        }
    }
}

/**
****************************************************************************************
* @brief Callback function called upon reception of a notification or an indication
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
__STATIC void otc_cb_gatt_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                      uint8_t event_type, bool complete, uint16_t hdl,
                                      co_buf_t* p_buf)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Also check that connection state is correct and that a notification has well been received
        if (p_con_env
               && (event_type == GATT_INDICATE))
        {
            // Transfer local index
            uint8_t transfer_lid;

            for (transfer_lid = 0; transfer_lid < p_con_env->nb_transfers; transfer_lid++)
            {
                // Pointer to Object Transfer information structure
                otc_transfer_t* p_transfer_info = &p_con_env->p_transfer_info[transfer_lid];

                if ((hdl >= p_transfer_info->ots_info.svc_info.shdl)
                        && (hdl <= p_transfer_info->ots_info.svc_info.ehdl))
                {
                    // Characteristic type
                    uint8_t char_type = OTP_CHAR_TYPE_MAX;

                    if (hdl == p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_OACP].val_hdl)
                    {
                        // Object Action Control Point characteristic
                        char_type = OTP_CHAR_TYPE_OACP;
                    }
                    else if (hdl == p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_OLCP].val_hdl)
                    {
                        // Object List Control Point characteristic
                        char_type = OTP_CHAR_TYPE_OLCP;
                    }
                    else if (hdl == p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_CHANGED].val_hdl)
                    {
                        // Object Changed characteristic
                        char_type = OTP_CHAR_TYPE_CHANGED;
                    }

                    if (char_type != OTP_CHAR_TYPE_MAX)
                    {
                        // Extract the received value
                        otc_extract_val(p_con_env->con_lid, p_transfer_info, p_buf, char_type);
                    }

                    break;
                }
            }
        }
    }

    // Confirm received value to GATT
    gatt_cli_att_event_cfm(con_lid, user_lid, token);
}

/**
****************************************************************************************
* @brief Callback function called by GATT when it is notified about a service changed for
* a range of attributes handles or when an attribute transaction is ended due to an out of
* synchronization error
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] out_of_sync   Indicate if synchronization has been lost
* @param[in] shdl          Start handle
* @param[in] ehdl          End handle
****************************************************************************************
*/
__STATIC void otc_cb_gatt_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                      uint16_t shdl, uint16_t ehdl)
{
    // Nothing to do
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t otc_cb_gatt = {
    .cb_discover_cmp = otc_cb_gatt_discover_cmp,
    .cb_read_cmp = otc_cb_gatt_read_cmp,
    .cb_write_cmp = otc_cb_gatt_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = otc_cb_gatt_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = otc_cb_gatt_att_val,
    .cb_att_val_evt = otc_cb_gatt_att_val_evt,
    .cb_svc_changed = otc_cb_gatt_svc_changed,
};

/*
 * L2CAP COC HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief The received SDU buffer must be acquired by upper application module before
 *        function return.
 *        When SDU process is done, the corresponding SDU buffer must be release to
 *        allocate new reception credits onto a L2CAP dynamic channel.
 *
 * @param[in] con_lid   Connection local index
 * @param[in] chan_lid  Connected L2CAP channel local index
 * @param[in] status    Reception status
 * @param[in] p_buf     Buffer that contains SDU data
 ****************************************************************************************
 */
__STATIC void otc_cb_sdu_rx(uint8_t con_lid, uint8_t chan_lid, uint16_t status, co_buf_t* p_buf)
{
    do
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env;
        // Pointer to Environment structure
        otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

        // Check reception status and environment
        if ((status != GAP_ERR_NO_ERROR) || (p_otc_env == NULL))
        {
            break;
        }

        // Pointer to Connection environment structure
        p_con_env = p_otc_env->p_con_env[con_lid];

        // Check connection environment
        if (p_con_env != NULL)
        {
            // Pointer to set of callback for communication with upper layer
            const otc_cb_t* p_cb = p_otc_env->p_cb;
            // Pointer to Buffer Metadata structure
            otc_buf_metadata_t* p_metadata = (otc_buf_metadata_t*)co_buf_metadata(p_buf);

            p_metadata->con_lid = con_lid;

            // Put buffer in the reception queue
            co_list_push_back(&(p_con_env->rx_buf_queue), &(p_buf->hdr));
            co_buf_acquire(p_buf);

            // Inform upper layer about received SDU data
            p_cb->cb_coc_data(con_lid, co_buf_data_len(p_buf),
                              co_buf_data(p_buf));
        }
    } while (0);
}

/**
 ****************************************************************************************
 * @brief Function called when SDU has been transmitted or if an error occurs
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid  L2CAP channel local index
 * @param[in] status    Status of the operation (@see enum hl_err)
 * @param[in] p_sdu     Pointer to SDU transmitted
 ****************************************************************************************
 */
__STATIC void otc_cb_sdu_sent(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid,
                              uint16_t status, co_buf_t* p_sdu)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Check the connection environment
        if (p_con_env)
        {
            if (p_con_env->chan_lid == chan_lid)
            {
                // Pointer to set of callback for communication with upper layer
                const otc_cb_t* p_cb = p_otc_env->p_cb;

                // Inform upper layer about command completion
                p_cb->cb_cmp_evt(OTC_COC_SEND, status, con_lid, 0, 0, 0, 0);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when Connection Oriented Channel creation operation is finished
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] status    Status of the operation (@see enum hl_err)
 * @param[in] nb_chan   Number of L2CAP channel created.
 ****************************************************************************************
 */
__STATIC void otc_cb_coc_create_cmp(uint8_t con_lid, uint16_t dummy, uint16_t status, uint8_t nb_chan)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Check the connection environment
        if (p_con_env)
        {
            // Pointer to set of callback for communication with upper layer
            const otc_cb_t* p_cb = p_otc_env->p_cb;
            // Transfer local index
            uint8_t transfer_lid = GETF(dummy, OTC_L2CAP_DUMMY_TRANSFER_LID);

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(OTC_COC_CONNECT, status, con_lid, transfer_lid, 0, 0, 0);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when a new Connection Oriented Channel is created
 *
 * @param[in] con_lid      Connection local index
 * @param[in] dummy        Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid     Connected L2CAP channel local index
 * @param[in] local_rx_mtu Local device Maximum Transmit Unit reception size
 * @param[in] peer_rx_mtu  Peer device Maximum Transmit Unit reception size
 ****************************************************************************************
 */
__STATIC void otc_cb_coc_created(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid,
                                 uint16_t local_rx_mtu, uint16_t peer_rx_mtu)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Check the connection environment
        if (p_con_env)
        {
            if (p_con_env->chan_lid == L2CAP_INVALID_CHAN_LID)
            {
                // Pointer to set of callback for communication with upper layer
                const otc_cb_t* p_cb = p_otc_env->p_cb;

                // Store the channel local index
                p_con_env->chan_lid = chan_lid;

                // Inform application about the creation of channel
                p_cb->cb_coc_connected(con_lid, peer_rx_mtu, local_rx_mtu);
            }
            else
            {
                // An error occurs terminate channel
                l2cap_coc_terminate(con_lid, dummy, chan_lid);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when Reconfigure L2CAP channel MTU is terminated
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] status    Status of the operation (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void otc_cb_coc_reconfigure_cmp(uint8_t con_lid, uint16_t dummy, uint16_t status)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Function called when Local or Peer RX MTU size has been changed onto the L2CAP channel
 *
 * @param[in] con_lid      Connection local index
 * @param[in] dummy        Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid     L2CAP channel local index
 * @param[in] local_rx_mtu Local device Maximum Transmit Unit reception size
 * @param[in] peer_rx_mtu  Peer device Maximum Transmit Unit reception size
 ****************************************************************************************
 */
__STATIC void otc_cb_coc_mtu_changed(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid, uint16_t local_rx_mtu,
                                      uint16_t peer_rx_mtu)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Function called when a Connection Oriented Channel is terminated
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid  L2CAP channel local index
 * @param[in] reason    Termination Reason (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void otc_cb_coc_terminated(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid, uint16_t reason)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Check the connection environment
        if (p_con_env)
        {
            if (p_con_env->chan_lid == chan_lid)
            {
                // Pointer to set of callback for communication with upper layer
                const otc_cb_t* p_cb = p_otc_env->p_cb;

                // Inform application about the disconnection of channel
                p_cb->cb_coc_disconnected(con_lid, reason);
                // Release channel
                p_con_env->chan_lid = L2CAP_INVALID_CHAN_LID;
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when Connection Oriented Channel Termination operation is finished
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid  Connected L2CAP channel local index
 * @param[in] status    Status of the operation (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void otc_cb_coc_terminate_cmp(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid, uint16_t status)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Pointer to Connection environment structure
        otc_con_t* p_con_env = p_otc_env->p_con_env[con_lid];

        // Check the connection environment
        if (p_con_env)
        {
            // Transfer local index
            uint8_t transfer_lid = GETF(dummy, OTC_L2CAP_DUMMY_TRANSFER_LID);

            if (p_con_env->chan_lid == L2CAP_INVALID_CHAN_LID)
            {
                // Pointer to set of callback for communication with upper layer
                const otc_cb_t* p_cb = p_otc_env->p_cb;

                // Inform upper layer about command completion
                p_cb->cb_cmp_evt(OTC_COC_DISCONNECT, status, con_lid, transfer_lid, 0, 0, 0);
            }
        }
    }
}

/// Service callback hander
static const l2cap_chan_coc_cb_t otc_coc_cb =
{
    .cb_sdu_rx                  = otc_cb_sdu_rx,
    .cb_sdu_sent                = otc_cb_sdu_sent,
    .cb_coc_create_cmp          = otc_cb_coc_create_cmp,
    .cb_coc_created             = otc_cb_coc_created,
    .cb_coc_reconfigure_cmp     = otc_cb_coc_reconfigure_cmp,
    .cb_coc_mtu_changed         = otc_cb_coc_mtu_changed,
    .cb_coc_terminated          = otc_cb_coc_terminated,
    .cb_coc_terminate_cmp       = otc_cb_coc_terminate_cmp,
};

/*
 * NATIVE HANDLERS
 ****************************************************************************************
 */

uint16_t otc_discover(uint8_t con_lid, uint8_t nb_ots_max, uint8_t svc_type, uint16_t shdl, uint16_t ehdl)
{
    // Status
    uint16_t status;
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Check provided parameters
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Pointer to Connection environment structure
            otc_con_t* p_con_env = NULL;
            // Pointer to Object Transfer information structure
            otc_transfer_t* p_transfer_info = NULL;

            do
            {
                // Service UUID
                uint16_t svc_uuid = GATT_SVC_OBJECT_TRANSFER;
                // Dummy
                uint16_t dummy = 0;
                // Discovery type
                uint8_t disc_type = (svc_type == PRF_PRIMARY_SERVICE)
                                  ? GATT_DISCOVER_SVC_PRIMARY_BY_UUID
                                  : GATT_DISCOVER_SVC_SECONDARY_BY_UUID;
                // Start handle to search
                uint16_t start_hdl = (svc_type == PRF_PRIMARY_SERVICE) ? GATT_MIN_HDL : shdl;
                // End handle to search
                uint16_t end_hdl = (svc_type == PRF_PRIMARY_SERVICE) ? GATT_MAX_HDL : ehdl;

                if (p_otc_env->p_con_env[con_lid] != NULL)
                {
                    // Module is already used for the connection
                    status = GAP_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAP_ERR_DISCONNECTED;
                    break;
                }

                // Allocate Connection environment structure
                p_con_env = (otc_con_t*)ke_malloc(sizeof(otc_con_t), KE_MEM_ENV);
                // Allocate memory for one Object Transfer information structure
                p_transfer_info = (otc_transfer_t*)ke_malloc(sizeof(otc_transfer_t), KE_MEM_ENV);

                if ((p_con_env == NULL)
                        || (p_transfer_info == NULL))
                {
                    status = GAP_ERR_INSUFF_RESOURCES;
                    break;
                }

                // Set dummy value
                SETF(dummy, OTC_GATT_DUMMY_DISC_NB_TRANSFER_MAX, nb_ots_max);

                // Start the discovery
                status = gatt_cli_discover_svc(con_lid, p_otc_env->user_lid, dummy,
                                               disc_type, true, start_hdl, end_hdl,
                                               GATT_UUID_16, (uint8_t*)&svc_uuid);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Keep address of Connection environment
                    p_otc_env->p_con_env[con_lid] = p_con_env;

                    // Initialize Object Transfer information structure
                    memset(p_transfer_info, 0, sizeof(otc_transfer_t));

                    // Fill the Connection environment structure
                    p_con_env->con_lid = con_lid;
                    p_con_env->nb_transfers = 0;
                    p_con_env->status_bf = 0;
                    p_con_env->p_transfer_info = p_transfer_info;
                    p_con_env->chan_lid = L2CAP_INVALID_CHAN_LID;
                    co_time_timer_init(&(p_con_env->cp_info.oacp_timer), (co_time_timer_cb)otc_cp_timer_handler,
                                       (uint8_t*) ((uint32_t) con_lid));
                    co_time_timer_init(&(p_con_env->cp_info.olcp_timer), (co_time_timer_cb)otc_cp_timer_handler,
                                       (uint8_t*) ((uint32_t) con_lid));
                    co_list_init(&(p_con_env->rx_buf_queue));

                    // Go to DISCOVERING state
                    SETF(p_con_env->status_bf, OTC_CON_STATUS_STATE, OTC_CON_STATE_DISCOVERING);
                }
            } while (0);

            if (status != GAP_ERR_NO_ERROR)
            {
                // Free the allocated structures
                if (p_con_env != NULL)
                {
                    ke_free(p_con_env);
                }

                if (p_transfer_info != NULL)
                {
                    ke_free(p_transfer_info);
                }
            }
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAP_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t otc_get(uint8_t con_lid, uint8_t transfer_lid, uint8_t get_type, uint8_t char_type)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((char_type >= OTP_CHAR_TYPE_MAX)
                || (get_type > OTC_GET_TYPE_FILTER))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        // Store Get type
        p_transfer_info->get_type = get_type;

        if (get_type == OTC_GET_TYPE_SINGLE)
        {
            // Read a single characteristic value
            status = otc_get_char(con_lid, char_type, p_transfer_info);
        }
        else if (get_type == OTC_GET_TYPE_OBJECT)
        {
            uint8_t char_type;

            // Read all metadata characteristics
            for (char_type = OTP_CHAR_TYPE_NAME; char_type <= OTP_CHAR_TYPE_ID; char_type++)
            {
                // Skip OACP characteristic
                if (char_type == OTP_CHAR_TYPE_OACP)
                {
                    continue;
                }

                // Read metadata characteristic value
                // Status should be always No Error no matter which metadata is not supported
                otc_get_char(con_lid, char_type, p_transfer_info);
            }
        }
        else if (get_type == OTC_GET_TYPE_FILTER)
        {
            uint8_t char_type;

            // Read all 3 instances of Object List Filter characteristic
            for (char_type = OTP_CHAR_TYPE_LIST_FILTER0; char_type <= OTP_CHAR_TYPE_LIST_FILTER2; char_type++)
            {
                status = otc_get_char(con_lid, char_type, p_transfer_info);

                if (status != GAP_ERR_NO_ERROR)
                {
                    break;
                }
            }
        }
    } while (0);

    return (status);
}

uint16_t otc_get_cfg(uint8_t con_lid, uint8_t transfer_lid, uint8_t ind_char_type)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if (ind_char_type >= OTP_IND_CHAR_TYPE_MAX)
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.desc_info[ind_char_type].desc_hdl;

        // Check if sending of indications is well supported for the indicated characteristic
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->desc_busy_bf & CO_BIT(ind_char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, ind_char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_GET_CFG);

            // Inform GATT that an attribute needs to be read
            status = gatt_cli_read(con_lid, p_otc_env->user_lid, dummy, hdl, 0, 0);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->desc_busy_bf |= CO_BIT(ind_char_type);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_set_cfg(uint8_t con_lid, uint8_t transfer_lid, uint8_t ind_char_type, uint8_t enable)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if (ind_char_type >= OTP_IND_CHAR_TYPE_MAX)
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.desc_info[ind_char_type].desc_hdl;

        // Check if sending of indications is well supported for the indicated characteristic
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->desc_busy_bf & CO_BIT(ind_char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Client configuration
            uint16_t cli_cfg = (enable ? PRF_CLI_START_IND : PRF_CLI_STOP_NTFIND);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, ind_char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_SET_CFG);

            // Provide the buffer to GATT
            status = prf_gatt_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, sizeof(uint16_t), (uint8_t *)&cli_cfg);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->desc_busy_bf |= CO_BIT(ind_char_type);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_set_name(uint8_t con_lid, uint8_t transfer_lid, uint8_t name_len, const uint8_t* p_name)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((name_len > 0) && (p_name == NULL))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_NAME].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(OTP_CHAR_TYPE_NAME)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;

            // Allocate buffer for name parameter
            status = prf_buf_alloc(&p_buf, name_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, OTP_CHAR_TYPE_NAME);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_SET_NAME);

            // Pack name
            if (name_len > 0)
            {
                memcpy(p_data, p_name, name_len);
            }

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(OTP_CHAR_TYPE_NAME);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_set_time(uint8_t con_lid, uint8_t transfer_lid, uint8_t char_type, const prf_date_time_t* p_time)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if (((char_type != OTP_CHAR_TYPE_FIRST_CREATED) && (char_type != OTP_CHAR_TYPE_LAST_MODIFIED))
                || (p_time == NULL))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.char_info[char_type].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;

            // Allocate buffer for time parameter
            status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, OTP_TIME_LEN + GATT_BUFFER_TAIL_LEN);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_SET_TIME);

            // Pack time interval
            prf_pack_date_time(p_buf, p_time);

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(char_type);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_set_properties(uint8_t con_lid, uint8_t transfer_lid, uint32_t properties)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Mask RFU bits of properties
        SETF(properties, OTP_PROP_RFU, 0);

        hdl = p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_PROPERTIES].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(OTP_CHAR_TYPE_PROPERTIES)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;

            // Allocate buffer for time parameter
            status = prf_buf_alloc(&p_buf, OTP_PROPERTIES_LEN);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, OTP_CHAR_TYPE_PROPERTIES);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_SET_PROPERTIES);

            // Pack time interval
            co_write32p(p_data, co_htobl(properties));

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(OTP_CHAR_TYPE_PROPERTIES);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_object_create(uint8_t con_lid, uint8_t transfer_lid, uint32_t size, uint8_t uuid_type,
                           const void* p_uuid)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((uuid_type > OTP_UUID_TYPE_128_BIT) || (p_uuid == NULL))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_OACP].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(OTP_CHAR_TYPE_OACP)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;
            // Data length
            uint8_t data_len = (uuid_type
                                ? (OTP_OACP_LEN_OPCODE + OTP_SIZE_LEN_ALLOCATED + GATT_UUID_128_LEN)
                                : (OTP_OACP_LEN_OPCODE + OTP_SIZE_LEN_ALLOCATED + GATT_UUID_16_LEN));

            // Allocate buffer for OACP parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, OTP_CHAR_TYPE_OACP);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_OBJECT_CREATE);

            // Pack opcode
            *(p_data + OTP_OACP_POS_OPCODE) = OTP_OACP_OPCODE_CREATE;

            // Pack size
            co_write32p(p_data + OTP_OACP_POS_SIZE, co_htobl(size));

            // Pack UUID
            if (uuid_type == OTP_UUID_TYPE_128_BIT)
            {
                memcpy(p_data + OTP_OACP_POS_TYPE, (uint8_t*)p_uuid, GATT_UUID_128_LEN);
            }
            else
            {
                co_write16p(p_data + OTP_OACP_POS_TYPE, co_htobs(*((uint16_t*)p_uuid)));
            }

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Keep in mind if indication is expected
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OACP_IND, 1);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_IND_RX, 0);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX, 0);

                // Keep opcode
                p_transfer_info->oacp_opcode = OTP_OACP_OPCODE_CREATE;
                // Use of characteristic and descriptor attributes is busy
                p_transfer_info->char_busy_bf |= CO_BIT(OTP_CHAR_TYPE_OACP);
                p_transfer_info->desc_busy_bf |= CO_BIT(OTP_DESC_TYPE_CCC_OACP);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_object_control(uint8_t con_lid, uint8_t transfer_lid, uint8_t opcode)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((opcode != OTP_OACP_OPCODE_DELETE) && (opcode != OTP_OACP_OPCODE_ABORT))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_OACP].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(OTP_CHAR_TYPE_OACP)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;

            // Allocate buffer for OACP parameter
            status = prf_buf_alloc(&p_buf, OTP_OACP_LEN_OPCODE);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, OTP_CHAR_TYPE_OACP);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_OBJECT_CONTROL);

            // Pack opcode
            *(p_data + OTP_OACP_POS_OPCODE) = opcode;

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Keep in mind if indication is expected
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OACP_IND, 1);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_IND_RX, 0);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX, 0);

                // Keep opcode
                p_transfer_info->oacp_opcode = opcode;
                // Use of characteristic and descriptor attributes is busy
                p_transfer_info->char_busy_bf |= CO_BIT(OTP_CHAR_TYPE_OACP);
                p_transfer_info->desc_busy_bf |= CO_BIT(OTP_DESC_TYPE_CCC_OACP);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_object_manipulate(uint8_t con_lid, uint8_t transfer_lid, uint8_t opcode,
                               uint32_t offset, uint32_t length, uint8_t mode)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((opcode != OTP_OACP_OPCODE_CALCULATE_CHECKSUM)
                && (opcode != OTP_OACP_OPCODE_READ)
                && (opcode != OTP_OACP_OPCODE_WRITE))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_OACP].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(OTP_CHAR_TYPE_OACP)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Data length
            uint8_t data_len;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;

            if (opcode == OTP_OACP_OPCODE_WRITE)
            {
                data_len = OTP_OACP_LEN_OPCODE + OTP_OACP_LEN_OFFSET + OTP_OACP_LEN_LENGTH + OTP_OACP_LEN_MODE;
            }
            else
            {
                data_len = OTP_OACP_LEN_OPCODE + OTP_OACP_LEN_OFFSET + OTP_OACP_LEN_LENGTH;
            }

            // Allocate buffer for OACP parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, OTP_CHAR_TYPE_OACP);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_OBJECT_MANIPULATE);

            // Pack opcode
            *(p_data + OTP_OACP_POS_OPCODE) = opcode;

            // Pack offset
            co_write32p(p_data + OTP_OACP_POS_OFFSET, co_htobl(offset));

            // Pack length
            co_write32p(p_data + OTP_OACP_POS_LENGTH, co_htobl(length));

            if (opcode == OTP_OACP_OPCODE_WRITE)
            {
                // Pack mode
                mode &= OTP_OACP_MODE_TRUNCATE_BIT;
                *(p_data + OTP_OACP_POS_MODE) = mode;
            }

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Keep in mind if indication is expected
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OACP_IND, 1);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_IND_RX, 0);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX, 0);

                // Keep opcode
                p_transfer_info->oacp_opcode = opcode;
                // Use of characteristic and descriptor attributes is busy
                p_transfer_info->char_busy_bf |= CO_BIT(OTP_CHAR_TYPE_OACP);
                p_transfer_info->desc_busy_bf |= CO_BIT(OTP_DESC_TYPE_CCC_OACP);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_object_execute(uint8_t con_lid, uint8_t transfer_lid, uint16_t param_len, const uint8_t* p_param)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((param_len > 0) && (p_param == NULL))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_OACP].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(OTP_CHAR_TYPE_OACP)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;
            // data length
            uint16_t data_len = param_len + OTP_OACP_LEN_OPCODE;

            // Allocate buffer for OACP parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, OTP_CHAR_TYPE_OACP);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_OBJECT_EXECUTE);

            // Pack opcode
            *(p_data + OTP_OACP_POS_OPCODE) = OTP_OACP_OPCODE_EXECUTE;

            if (param_len > 0)
            {
                // Pack parameter
                memcpy(p_data + OTP_OACP_POS_PARAM, p_param, param_len);
            }

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Keep in mind if indication is expected
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OACP_IND, 1);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_IND_RX, 0);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OACP_CMP_EVT_RX, 0);

                // Keep opcode
                p_transfer_info->oacp_opcode = OTP_OACP_OPCODE_EXECUTE;
                // Use of characteristic and descriptor attributes is busy
                p_transfer_info->char_busy_bf |= CO_BIT(OTP_CHAR_TYPE_OACP);
                p_transfer_info->desc_busy_bf |= CO_BIT(OTP_DESC_TYPE_CCC_OACP);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_list_control(uint8_t con_lid, uint8_t transfer_lid, uint8_t opcode, uint8_t order)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((opcode != OTP_OLCP_OPCODE_ORDER)
                && (opcode != OTP_OLCP_OPCODE_REQ_NUM_OBJECTS)
                && (opcode != OTP_OLCP_OPCODE_CLEAR_MARKING))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        if (opcode == OTP_OLCP_OPCODE_ORDER)
        {
            // Check RFU values for order
            if ( (order < OTP_OLCP_ORDER_ASCEND_NAME)
                    || ((order > OTP_OLCP_ORDER_ASCEND_LAST_MODIFIED) && (order < OTP_OLCP_ORDER_DESCEND_NAME))
                    || (order > OTP_OLCP_ORDER_DESCEND_LAST_MODIFIED) )
            {
                status = PRF_ERR_INVALID_PARAM;
                break;
            }
        }

        hdl = p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_OLCP].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(OTP_CHAR_TYPE_OLCP)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;
            // data length
            uint16_t data_len = OTP_OLCP_LEN_OPCODE;

            if (opcode == OTP_OLCP_OPCODE_ORDER)
            {
                data_len += OTP_OLCP_LEN_ORDER;
            }

            // Allocate buffer for OLCP parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, OTP_CHAR_TYPE_OLCP);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_LIST_CONTROL);

            // Pack opcode
            *(p_data + OTP_OLCP_POS_OPCODE) = opcode;

            if (opcode == OTP_OLCP_OPCODE_ORDER)
            {
                // Pack order
                *(p_data + OTP_OLCP_POS_ORDER) = order;
            }

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Keep in mind if indication is expected
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OLCP_IND, 1);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_IND_RX, 0);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_CMP_EVT_RX, 0);

                // Keep opcode
                p_transfer_info->olcp_opcode = opcode;
                // Use of characteristic and descriptor attributes is busy
                p_transfer_info->char_busy_bf |= CO_BIT(OTP_CHAR_TYPE_OLCP);
                p_transfer_info->desc_busy_bf |= CO_BIT(OTP_DESC_TYPE_CCC_OLCP);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_list_goto(uint8_t con_lid, uint8_t transfer_lid, uint8_t opcode, const ot_object_id_t* p_object_id)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((opcode != OTP_OLCP_OPCODE_FIRST)
                && (opcode != OTP_OLCP_OPCODE_LAST)
                && (opcode != OTP_OLCP_OPCODE_PREVIOUS)
                && (opcode != OTP_OLCP_OPCODE_NEXT)
                && (opcode != OTP_OLCP_OPCODE_GOTO))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        hdl = p_transfer_info->ots_info.char_info[OTP_CHAR_TYPE_OLCP].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(OTP_CHAR_TYPE_OLCP)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;
            // data length
            uint16_t data_len = OTP_OLCP_LEN_OPCODE;

            if (opcode == OTP_OLCP_OPCODE_GOTO)
            {
                data_len += OTP_ID_LEN;
            }

            // Allocate buffer for OLCP parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, OTP_CHAR_TYPE_OLCP);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_LIST_GOTO);

            // Pack opcode
            *(p_data + OTP_OLCP_POS_OPCODE) = opcode;

            if (opcode == OTP_OLCP_OPCODE_GOTO)
            {
                // Pack Object ID
                memcpy(p_data + OTP_OLCP_POS_ID, p_object_id, OTP_ID_LEN);
            }

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Keep in mind if indication is expected
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_WAIT_OLCP_IND, 1);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_IND_RX, 0);
                SETB(p_transfer_info->status_bf, OTC_TRANSFER_STATUS_OLCP_CMP_EVT_RX, 0);

                // Keep opcode
                p_transfer_info->olcp_opcode = opcode;
                // Use of characteristic and descriptor attributes is busy
                p_transfer_info->char_busy_bf |= CO_BIT(OTP_CHAR_TYPE_OLCP);
                p_transfer_info->desc_busy_bf |= CO_BIT(OTP_DESC_TYPE_CCC_OLCP);
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_filter_set(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid, uint8_t filter_val)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;
        // Characteristic type
        uint8_t char_type;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if (((filter_val != OTP_FILTER_TYPE_NO_FILTER) && (filter_val != OTP_FILTER_TYPE_MARKED_OBJECTS))
                || (filter_lid >= OTP_FILTER_NUM))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        char_type = filter_lid + OTP_CHAR_TYPE_LIST_FILTER0;

        hdl = p_transfer_info->ots_info.char_info[char_type].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;
            // data length
            uint16_t data_len = OTP_FILTER_LEN_VALUE;

            // Allocate buffer for Filter parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_FILTER_SET);

            // Pack filter value
            *(p_data + OTP_FILTER_POS_VALUE) = filter_val;

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(char_type);
                // Store the filter local index
                p_transfer_info->filter_lid = filter_lid;
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_filter_set_time(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid, uint8_t filter_val,
                             const prf_date_time_t* p_time_start, const prf_date_time_t* p_time_end)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;
        // Characteristic type
        uint8_t char_type;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if (((filter_val != OTP_FILTER_TYPE_CREATED_BETW) && (filter_val != OTP_FILTER_TYPE_MODIFIED_BETW))
                || (filter_lid >= OTP_FILTER_NUM))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        char_type = filter_lid + OTP_CHAR_TYPE_LIST_FILTER0;

        hdl = p_transfer_info->ots_info.char_info[char_type].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // data length
            uint16_t data_len = OTP_FILTER_LEN_VALUE + 2 * OTP_TIME_LEN;

            // Allocate buffer for Filter parameter
            status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, data_len + GATT_BUFFER_TAIL_LEN);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_FILTER_SET_TIME);

            // Pack filter value
            co_buf_tail(p_buf)[0] = filter_val;
            co_buf_tail_reserve(p_buf, OTP_FILTER_LEN_VALUE);

            // Pack time interval
            prf_pack_date_time(p_buf, p_time_start);
            prf_pack_date_time(p_buf, p_time_end);

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(char_type);
                // Store the filter local index
                p_transfer_info->filter_lid = filter_lid;
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_filter_set_size(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid, uint8_t filter_val,
                             uint32_t size_min, uint32_t size_max)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;
        // Characteristic type
        uint8_t char_type;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if (((filter_val != OTP_FILTER_TYPE_CURRENT_SIZE_BETW)
                && (filter_val != OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW))
                || (filter_lid >= OTP_FILTER_NUM))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        char_type = filter_lid + OTP_CHAR_TYPE_LIST_FILTER0;

        hdl = p_transfer_info->ots_info.char_info[char_type].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;
            // data length
            uint16_t data_len = OTP_FILTER_LEN_VALUE + 2 * OTP_FILTER_LEN_SIZE;

            // Allocate buffer for Filter parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_FILTER_SET_SIZE);

            // Pack filter value
            *(p_data + OTP_FILTER_POS_VALUE) = filter_val;

            // Pack Sizes
            co_write32p(p_data + OTP_FILTER_POS_SIZE_MIN, co_htobl(size_min));
            co_write32p(p_data + OTP_FILTER_POS_SIZE_MAX, co_htobl(size_max));

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(char_type);
                // Store the filter local index
                p_transfer_info->filter_lid = filter_lid;
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_filter_set_name(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid, uint8_t filter_val,
                             uint8_t name_len, const uint8_t* p_name)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;
        // Characteristic type
        uint8_t char_type;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if (((filter_val != OTP_FILTER_TYPE_NAME_STARTS_WITH)
                && (filter_val != OTP_FILTER_TYPE_NAME_ENDS_WITH)
                && (filter_val != OTP_FILTER_TYPE_NAME_CONTAINS)
                && (filter_val != OTP_FILTER_TYPE_NAME_IS_EXACTLY))
                || (filter_lid >= OTP_FILTER_NUM)
                || ((name_len > 0) && (p_name == NULL)))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        char_type = filter_lid + OTP_CHAR_TYPE_LIST_FILTER0;

        hdl = p_transfer_info->ots_info.char_info[char_type].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;
            // data length
            uint16_t data_len = OTP_FILTER_LEN_VALUE + name_len;

            // Allocate buffer for Filter parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_FILTER_SET_NAME);

            // Pack filter value
            *(p_data + OTP_FILTER_POS_VALUE) = filter_val;

            if (name_len > 0)
            {
                // Pack name
                memcpy(p_data + OTP_FILTER_POS_PARAM, p_name, name_len);
            }

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(char_type);
                // Store the filter local index
                p_transfer_info->filter_lid = filter_lid;
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_filter_set_type(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid,
                             uint8_t uuid_type, const void* p_uuid)
{
    // Pointer to Object Transfer information structure
    otc_transfer_t* p_transfer_info;
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, transfer_lid, &p_con_env, &p_transfer_info);

    do
    {
        // Handle
        uint16_t hdl = GATT_INVALID_HDL;
        // Characteristic type
        uint8_t char_type;

        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameter
        if ((filter_lid >= OTP_FILTER_NUM)
                || (uuid_type > OTP_UUID_TYPE_128_BIT)
                || (p_uuid == NULL))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        char_type = filter_lid + OTP_CHAR_TYPE_LIST_FILTER0;

        hdl = p_transfer_info->ots_info.char_info[char_type].val_hdl;

        // Check if the characteristic is supported by the Server device
        if (hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            break;
        }

        // Check if indicated descriptor can be used
        if ((p_transfer_info->char_busy_bf & CO_BIT(char_type)) == 0)
        {
            // Pointer to Environment structure
            otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);
            // Dummy value
            uint16_t dummy = 0;
            // Pointer to buffer
            co_buf_t* p_buf = NULL;
            // Pointer to data part of buffer
            uint8_t* p_data = NULL;
            // data length
            uint16_t data_len = uuid_type ? OTP_FILTER_LEN_VALUE + GATT_UUID_128_LEN
                                          : OTP_FILTER_LEN_VALUE + GATT_UUID_16_LEN;

            // Allocate buffer for Filter parameter
            status = prf_buf_alloc(&p_buf, data_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Pointer to data part
            p_data = co_buf_data(p_buf);

            // Set dummy value
            SETF(dummy, OTC_GATT_DUMMY_TRANSFER_LID, transfer_lid);
            SETF(dummy, OTC_GATT_DUMMY_CHAR_TYPE, char_type);
            SETF(dummy, OTC_GATT_DUMMY_CMD_CODE, OTC_FILTER_SET_TYPE);

            // Pack filter value
            *(p_data + OTP_FILTER_POS_VALUE) = OTP_FILTER_TYPE_OBJECT_TYPE;

            // Pack UUID
            if (uuid_type == OTP_UUID_TYPE_128_BIT)
            {
                memcpy(p_data + OTP_FILTER_POS_PARAM, (uint8_t *)p_uuid, GATT_UUID_128_LEN);
            }
            else
            {
                co_write16p(p_data + OTP_FILTER_POS_PARAM, co_htobs(*((uint16_t*)p_uuid)));
            }

            // Provide the buffer to GATT
            status = gatt_cli_write(p_con_env->con_lid, p_otc_env->user_lid, dummy, GATT_WRITE,
                                    hdl, 0, p_buf);

            co_buf_release(p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Use of descriptor attribute is busy
                p_transfer_info->char_busy_bf |= CO_BIT(char_type);
                // Store the filter local index
                p_transfer_info->filter_lid = filter_lid;
            }
        }
        else
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

uint16_t otc_coc_connect(uint8_t con_lid, uint16_t local_max_sdu)
{
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, 0, &p_con_env, NULL);

    do
    {
        // Check if connection environment is obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check validity of maximum SDU size
        if (local_max_sdu < OTP_MTU_SIZE_MIN)
        {
            status = L2CAP_ERR_INVALID_MTU;
            break;
        }

        // Check if channel is already occupied
        if (p_con_env->chan_lid != L2CAP_INVALID_CHAN_LID)
        {
            status = L2CAP_ERR_CID_ALREADY_ALLOC;
            break;
        }

        // Create the Object Transfer Channel
        status = l2cap_coc_create(con_lid, 0, OTS_SPSM, 1, local_max_sdu, &otc_coc_cb);
    } while (0);

    return (status);
}

uint16_t otc_coc_disconnect(uint8_t con_lid)
{
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, 0, &p_con_env, NULL);

    do
    {
        // Channel local index
        uint8_t chan_lid;

        // Check if connection environment is obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        chan_lid = p_con_env->chan_lid;

        // Check validity of channel local index
        if (chan_lid == L2CAP_INVALID_CHAN_LID)
        {
            status = L2CAP_ERR_INVALID_CID;
            break;
        }

        // Disconnect the Object Transfer Channel
        status = l2cap_coc_terminate(con_lid, 0, chan_lid);
    } while (0);

    return (status);
}

uint16_t otc_coc_send(uint8_t con_lid, uint16_t length, const uint8_t* p_sdu)
{
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, 0, &p_con_env, NULL);

    do
    {
        // Buffer for SDU data
        co_buf_t* p_buf = NULL;
        // Channel local index
        uint8_t chan_lid;

        // Check if connection environment is obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        chan_lid = p_con_env->chan_lid;

        // Check validity of channel local index
        if (chan_lid == L2CAP_INVALID_CHAN_LID)
        {
            status = L2CAP_ERR_INVALID_CID;
            break;
        }

        // Allocate buffer for SDU
        status = co_buf_alloc(&p_buf, L2CAP_BUFFER_HEADER_LEN, length, L2CAP_BUFFER_TAIL_LEN);

        if (status != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Load SDU data
        co_buf_copy_data_from_mem(p_buf, p_sdu, length);
        // Send SDU
        status = l2cap_chan_sdu_send(con_lid, 0, chan_lid, 0, p_buf);
        // Release buffer
        co_buf_release(p_buf);
    } while (0);

    return (status);
}

uint16_t otc_coc_release(uint8_t con_lid)
{
    // Pointer to Connection environment structure
    otc_con_t* p_con_env;
    // Status
    uint16_t status = otc_get_con_env(con_lid, 0, &p_con_env, NULL);

    do
    {
        // Check if Connection Environment and object Transfer information are successfully obtained
        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check validity of channel local index
        if (p_con_env->chan_lid == L2CAP_INVALID_CHAN_LID)
        {
            status = L2CAP_ERR_INVALID_CID;
            break;
        }

        // Release the SDU reception queue
        otc_coc_release_rx_queue(con_lid, p_con_env);
    } while (0);

    return (status);
}

uint16_t otc_restore_bond_data(uint8_t con_lid, uint8_t nb_ots, const otc_ots_info_t* p_ots_info)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Check provided parameters
        if ((con_lid < BLE_CONNECTION_MAX)
                && (nb_ots != 0)
                && (p_ots_info != NULL))
        {
            // Pointer to Connection environment structure
            otc_con_t* p_con_env = NULL;
            // Pointer to Object Transfer information structure
            otc_transfer_t* p_transfer_info = NULL;

            do
            {
                // Object Transfer local index
                uint8_t transfer_lid;

                if (p_otc_env->p_con_env[con_lid] != NULL)
                {
                    // Module is not already used for the connection
                    status = GAP_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAP_ERR_DISCONNECTED;
                    break;
                }

                // Check content of provided services
                for (transfer_lid = 0; transfer_lid < nb_ots; transfer_lid++)
                {
                    // Check service content
                    status = otc_check_svc(&p_ots_info[transfer_lid]);

                    if (status != GAP_ERR_NO_ERROR)
                    {
                        break;
                    }
                }

                if (transfer_lid != nb_ots)
                {
                    break;
                }

                // Allocate Connection environment structure
                p_con_env = (otc_con_t*)ke_malloc(sizeof(otc_con_t), KE_MEM_ENV);
                // Allocate memory for one Object Transfer information structure
                p_transfer_info = (otc_transfer_t*)ke_malloc(nb_ots * sizeof(otc_transfer_t), KE_MEM_ENV);

                if ((p_con_env == NULL)
                        || (p_transfer_info == NULL))
                {
                    status = GAP_ERR_INSUFF_RESOURCES;
                    break;
                }

                // Fill the Connection environment structure
                p_con_env->con_lid = con_lid;
                p_con_env->nb_transfers = nb_ots;
                p_con_env->status_bf = 0;
                p_con_env->p_transfer_info = p_transfer_info;
                p_con_env->chan_lid = L2CAP_INVALID_CHAN_LID;
                co_time_timer_init(&(p_con_env->cp_info.oacp_timer), (co_time_timer_cb)otc_cp_timer_handler,
                                   (uint8_t*) ((uint32_t) con_lid));
                co_time_timer_init(&(p_con_env->cp_info.olcp_timer), (co_time_timer_cb)otc_cp_timer_handler,
                                   (uint8_t*) ((uint32_t) con_lid));
                co_list_init(&(p_con_env->rx_buf_queue));

                // Go to IDLE state for the connection
                SETF(p_con_env->status_bf, OTC_CON_STATUS_STATE, OTC_CON_STATE_IDLE);

                // Fill the Object Transfer information structures
                for (transfer_lid = 0; transfer_lid < p_con_env->nb_transfers; transfer_lid++)
                {
                    p_transfer_info = &p_con_env->p_transfer_info[transfer_lid];
                    // Initialize information structure
                    memset(p_transfer_info, 0, sizeof(otc_transfer_t));
                    p_transfer_info->transfer_lid = transfer_lid;
                    p_transfer_info->filter_lid = OTP_INVALID_LID;

                    // Keep provided service content
                    memcpy(&p_transfer_info->ots_info, &p_ots_info[transfer_lid], sizeof(otc_ots_info_t));

                    // Register for reception of events
                    status = gatt_cli_event_register(con_lid, p_otc_env->user_lid,
                                                     p_transfer_info->ots_info.svc_info.shdl,
                                                     p_transfer_info->ots_info.svc_info.ehdl);

                    if ((status != GAP_ERR_NO_ERROR)
                            && (transfer_lid != 0))
                    {
                        // Last local index
                        uint8_t last_lid = transfer_lid - 1;

                        for (transfer_lid = 0; transfer_lid < last_lid; transfer_lid++)
                        {
                            gatt_cli_event_unregister(con_lid, p_otc_env->user_lid,
                                                      p_transfer_info->ots_info.svc_info.shdl,
                                                      p_transfer_info->ots_info.svc_info.ehdl);
                        }

                        break;
                    }
                }
            } while (0);

            if (status != GAP_ERR_NO_ERROR)
            {
                // Free the allocated structure
                if (p_con_env != NULL)
                {
                    ke_free(p_con_env);
                }

                if (p_transfer_info != NULL)
                {
                    ke_free(p_transfer_info);
                }
            }
            else
            {
                p_otc_env->p_con_env[con_lid] = p_con_env;
            }
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAP_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

#if (BLE_HL_MSG_API)
/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_BOND_DATA) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] p_ots_info     Pointer to Content description structure for the service
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_bond_data(uint8_t con_lid, uint8_t transfer_lid, const otc_ots_info_t* p_ots_info)
{
    // Allocate the indication message
    otc_bond_data_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                              PRF_SRC_TASK(OTC), otc_bond_data_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        memcpy(&p_ind->ots_info, p_ots_info, sizeof(otc_ots_info_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_EXECUTE_RSP) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] rsp_len        Response parameter length
 * @param[in] p_rsp          Pointer to response parameter
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_execute_rsp(uint8_t con_lid, uint8_t transfer_lid, uint16_t rsp_len, const uint8_t* p_rsp)
{
    // Allocate the indication message
    otc_execute_rsp_ind_t *p_ind = KE_MSG_ALLOC_DYN(OTC_IND, PRF_DST_TASK(OTC),
                                                    PRF_SRC_TASK(OTC), otc_execute_rsp_ind, rsp_len);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_EXECUTE_RSP;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->rsp_len = rsp_len;
        memcpy(p_ind->rsp, p_rsp, rsp_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_VALUE) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] char_type      Characteristic type (@see enum otp_char_type)
 * @param[in] value1         Object Action Control Point features/Current Size/Object Properties
 * @param[in] value2         Object List Control Point features/Allocated Size
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_value(uint8_t con_lid, uint8_t transfer_lid, uint8_t char_type,
                               uint32_t value1, uint32_t value2)
{
    // Allocate the indication message
    otc_value_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                          PRF_SRC_TASK(OTC), otc_value_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_VALUE;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->char_type = char_type;
        p_ind->value_1.oacp_features = value1;
        p_ind->value_2.olcp_features = value2;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_TIME) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] char_type      Characteristic type (@see enum otp_char_type)
 * @param[in] p_time         Pointer to First-Created time or Last-Modified time
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_time(uint8_t con_lid, uint8_t transfer_lid, uint8_t char_type,
                              const prf_date_time_t* p_time)
{
    // Allocate the indication message
    otc_time_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                         PRF_SRC_TASK(OTC), otc_time_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_TIME;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->char_type = char_type;
        memcpy(&p_ind->time, p_time, OTP_TIME_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_OBJECT_ID) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] p_object_id    Pointer to Object ID
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_object_id(uint8_t con_lid, uint8_t transfer_lid, const ot_object_id_t* p_object_id)
{
    // Allocate the indication message
    otc_object_id_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                              PRF_SRC_TASK(OTC), otc_object_id_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_OBJECT_ID;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        memcpy(&p_ind->object_id, p_object_id, OTP_ID_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_TYPE) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] uuid_type      Indicate if UUID of the newly created object is 128-bit (!=0) or 16-bit
 * @param[in] p_uuid         Pointer to UUID
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_type(uint8_t con_lid, uint8_t transfer_lid, uint8_t uuid_type, const void* p_uuid)
{
    // Allocate the indication message
    otc_type_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                         PRF_SRC_TASK(OTC), otc_type_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_TYPE;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->uuid_type = uuid_type;
        if (uuid_type == OTP_UUID_TYPE_128_BIT)
        {
            memcpy(p_ind->uuid.long_uuid, (uint8_t*)p_uuid, GATT_UUID_128_LEN);
        }
        else
        {
            p_ind->uuid.uuid = *((uint16_t*)p_uuid);
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_NAME) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] name_len       Name length
 * @param[in] p_name         Pointer to name
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_name(uint8_t con_lid, uint8_t transfer_lid, uint8_t name_len, const uint8_t* p_name)
{
    // Allocate the indication message
    otc_name_ind_t *p_ind = KE_MSG_ALLOC_DYN(OTC_IND, PRF_DST_TASK(OTC),
                                             PRF_SRC_TASK(OTC), otc_name_ind, name_len);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_NAME;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->name_len = name_len;
        memcpy(p_ind->name, p_name, name_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_FILTER)/OTC_IND(OTC_FILTER_TIME)/OTC_IND(OTC_FILTER_SIZE)/
 * OTC_IND(OTC_FILTER_NAME)/OTC_IND(OTC_FILTER_TYPE) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] filter_lid     Filter local index
 * @param[in] filter_val     Filter value (@see enum otp_filter_type)
 * @param[in] p_value1       Pointer to start time/minimum size/name length/UUID type
 * @param[in] p_value2       Pointer to end time/maximum size/name/UUID
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_filter(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid,
                                uint8_t filter_val, const void* p_value1, const void* p_value2)
{
    if ((filter_val == OTP_FILTER_TYPE_CREATED_BETW) || (filter_val == OTP_FILTER_TYPE_MODIFIED_BETW))
    {
        // Allocate the indication message
        otc_filter_time_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                                    PRF_SRC_TASK(OTC), otc_filter_time_ind);

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = OTC_FILTER_TIME;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->filter_val = filter_val;
            memcpy(&p_ind->time_start, (prf_date_time_t*)p_value1, OTP_TIME_LEN);
            memcpy(&p_ind->time_end, (prf_date_time_t*)p_value2, OTP_TIME_LEN);

            // Send the message
            ke_msg_send(p_ind);
        }
    }
    else if ((filter_val == OTP_FILTER_TYPE_CURRENT_SIZE_BETW) || (filter_val == OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW))
    {
        // Allocate the indication message
        otc_filter_size_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                                    PRF_SRC_TASK(OTC), otc_filter_size_ind);

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = OTC_FILTER_SIZE;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->filter_val = filter_val;
            p_ind->size_min = *((uint32_t*)p_value1);
            p_ind->size_max = *((uint32_t*)p_value2);

            // Send the message
            ke_msg_send(p_ind);
        }
    }
    else if ((filter_val == OTP_FILTER_TYPE_NAME_STARTS_WITH) || (filter_val == OTP_FILTER_TYPE_NAME_ENDS_WITH)
             || (filter_val == OTP_FILTER_TYPE_NAME_CONTAINS) || (filter_val == OTP_FILTER_TYPE_NAME_IS_EXACTLY))
    {
        // Name length
        uint8_t name_len = *((uint8_t*)p_value1);
        // Allocate the indication message
        otc_filter_name_ind_t *p_ind = KE_MSG_ALLOC_DYN(OTC_IND, PRF_DST_TASK(OTC),
                                                        PRF_SRC_TASK(OTC), otc_filter_name_ind, name_len);

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = OTC_FILTER_NAME;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->filter_val = filter_val;
            p_ind->name_len = name_len;
            memcpy(p_ind->name, (uint8_t*)p_value2, p_ind->name_len);

            // Send the message
            ke_msg_send(p_ind);
        }
    }
    else if (filter_val == OTP_FILTER_TYPE_OBJECT_TYPE)
    {
        // Allocate the indication message
        otc_filter_type_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                                    PRF_SRC_TASK(OTC), otc_filter_type_ind);

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = OTC_FILTER_TYPE;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->uuid_type = *((uint8_t*)p_value1);
            if (p_ind->uuid_type == OTP_UUID_TYPE_128_BIT)
            {
                memcpy(p_ind->uuid.long_uuid, (uint8_t*)p_value2, GATT_UUID_128_LEN);
            }
            else
            {
                p_ind->uuid.uuid = *((uint16_t*)p_value2);
            }

            // Send the message
            ke_msg_send(p_ind);
        }
    }
    // For No Filter, Marked Objects and RFU filter values
    else
    {
        // Allocate the indication message
        otc_filter_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                               PRF_SRC_TASK(OTC), otc_filter_ind);

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = OTC_FILTER;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->filter_val = filter_val;

            // Send the message
            ke_msg_send(p_ind);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_CFG) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] ind_char_type  Indication-capable characteristic type (@see enum otp_ind_char_type)
 * @param[in] enabled        Indicate if sending of indications is enabled (!= 0) for
 *                           the indicated characteristic
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_cfg(uint8_t con_lid, uint8_t transfer_lid, uint8_t ind_char_type, uint8_t enabled)
{
    // Allocate the indication message
    otc_cfg_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                       PRF_SRC_TASK(OTC), otc_cfg_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_CFG;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->ind_char_type = ind_char_type;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_CHANGED) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] flags          Flags field (@see enum otp_changed_flags_bf)
 * @param[in] p_object_id    Pointer to Object ID
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_changed(uint8_t con_lid, uint8_t transfer_lid, uint8_t flags,
                                 const ot_object_id_t* p_object_id)
{
    // Allocate the indication message
    otc_changed_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                            PRF_SRC_TASK(OTC), otc_changed_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_CHANGED;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->flags = flags;
        memcpy(&p_ind->object_id, p_object_id, OTP_ID_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_COC_CONNECTED) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] peer_max_sdu   Maximum SDU size that the peer on the link can receive
 * @param[in] local_max_sdu  Maximum SDU size that the local device can receive
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_coc_connected(uint8_t con_lid, uint16_t peer_max_sdu, uint16_t local_max_sdu)
{
    // Allocate the indication message
    otc_coc_connected_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                                  PRF_SRC_TASK(OTC), otc_coc_connected_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_COC_CONNECTED;
        p_ind->con_lid = con_lid;
        p_ind->peer_max_sdu = peer_max_sdu;
        p_ind->local_max_sdu = local_max_sdu;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_COC_DISCONNECTED) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] reason         Disconnection reason
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_coc_disconnected(uint8_t con_lid, uint16_t reason)
{
    // Allocate the indication message
    otc_coc_disconnected_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                                     PRF_SRC_TASK(OTC), otc_coc_disconnected_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_COC_DISCONNECTED;
        p_ind->con_lid = con_lid;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_COC_DATA) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] length         SDU data length
 * @param[in] p_sdu          Pointer to SDU data
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_coc_data(uint8_t con_lid, uint16_t length, const uint8_t* p_sdu)
{
    // Allocate the indication message
    otc_coc_data_ind_t *p_ind = KE_MSG_ALLOC_DYN(OTC_IND, PRF_DST_TASK(OTC),
                                                 PRF_SRC_TASK(OTC), otc_coc_data_ind, length);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_COC_DATA;
        p_ind->con_lid = con_lid;
        p_ind->length = length;
        memcpy(p_ind->sdu, p_sdu, length);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_IND(OTC_SVC_CHANGED) message
 *
 * @param[in] con_lid        Connection local index
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    otc_svc_changed_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, PRF_DST_TASK(OTC),
                                                PRF_SRC_TASK(OTC), otc_svc_changed_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTC_CMP_EVT message to upper layer
 *
 * @param[in] cmd_code       Command code (@see enum otc_cmd_codes)
 * @param[in] status         Command complete status
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] value_1        Indication-capable characteristic type/Filter local index/
 *                           Operation code
 * @param[in] value_2        Get type/Result code
 * @param[in] value_3        Characteristic type/Number of objects/Calculated checksum
 ****************************************************************************************
 */
__STATIC void otc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t transfer_lid,
                                 uint8_t value_1, uint8_t value_2, uint32_t value_3)
{
    // Allocate the command complete event message
    otc_cmp_evt_t *p_cmp_evt = KE_MSG_ALLOC(OTC_CMP_EVT, PRF_DST_TASK(OTC),
                                            PRF_SRC_TASK(OTC), otc_cmp_evt);

    if (p_cmp_evt != NULL)
    {
        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->transfer_lid = transfer_lid;
        p_cmp_evt->value_1.ind_char_type = value_1;
        p_cmp_evt->value_2.get_type = value_2;
        p_cmp_evt->value_3.checksum = value_3;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

__STATIC const otc_cb_t otc_msg_cb =
{
    .cb_bond_data = otc_msg_cb_bond_data,
    .cb_execute_rsp = otc_msg_cb_execute_rsp,
    .cb_value = otc_msg_cb_value,
    .cb_time = otc_msg_cb_time,
    .cb_object_id = otc_msg_cb_object_id,
    .cb_type = otc_msg_cb_type,
    .cb_name = otc_msg_cb_name,
    .cb_filter = otc_msg_cb_filter,
    .cb_cfg = otc_msg_cb_cfg,
    .cb_changed = otc_msg_cb_changed,
    .cb_coc_connected = otc_msg_cb_coc_connected,
    .cb_coc_disconnected = otc_msg_cb_coc_disconnected,
    .cb_coc_data = otc_msg_cb_coc_data,
    .cb_cmp_evt = otc_msg_cb_cmp_evt,
    .cb_svc_changed = otc_msg_cb_svc_changed,
};

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a OTC_RSP message
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void otc_msg_send_rsp(uint16_t req_code, uint16_t status, uint8_t con_lid)
{
    // Allocate the response message
    otc_rsp_t *p_rsp = KE_MSG_ALLOC(OTC_RSP, PRF_DST_TASK(OTC),
                                    PRF_SRC_TASK(OTC), otc_rsp);

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_REQ(OTC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_restore_bond_data_req_handler(otc_restore_bond_data_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = otc_restore_bond_data(p_req->con_lid, p_req->nb_ots,
                                            (const otc_ots_info_t*)&p_req->ots_info[0]);

    // Send the response
    otc_msg_send_rsp(OTC_RESTORE_BOND_DATA, status, p_req->con_lid);
}

/**
 ****************************************************************************************
 * @brief Default request handler
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_dflt_req_handler(otc_req_t const* p_req)
{
    // Send the response
    otc_msg_send_rsp(p_req->req_code, PRF_ERR_REQ_DISALLOWED, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_discover_cmd_handler(otc_discover_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_discover(p_cmd->con_lid, p_cmd->nb_ots_max, p_cmd->svc_type,
                                   p_cmd->shdl, p_cmd->ehdl);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_DISCOVER, status, p_cmd->con_lid, 0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_get_cmd_handler(otc_get_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_get(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->get_type,
                              p_cmd->char_type);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_GET, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           0, p_cmd->get_type, (uint32_t)p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_get_cfg_cmd_handler(otc_get_cfg_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_get_cfg(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->ind_char_type);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_GET_CFG, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->ind_char_type, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_set_cfg_cmd_handler(otc_set_cfg_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_set_cfg(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->ind_char_type, p_cmd->enable);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_SET_CFG, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->ind_char_type, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_SET_NAME) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_set_name_cmd_handler(otc_set_name_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_set_name(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->name_len, (const uint8_t*)p_cmd->name);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_SET_NAME, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_SET_TIME) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_set_time_cmd_handler(otc_set_time_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_set_time(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->char_type,
                                   (const prf_date_time_t*)&p_cmd->time);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_SET_TIME, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_SET_PROPERTIES) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_set_properties_cmd_handler(otc_set_properties_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_set_properties(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->properties);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_SET_PROPERTIES, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_OBJECT_CREATE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_object_create_cmd_handler(otc_object_create_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_object_create(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->size,
                                        p_cmd->uuid_type, (const void*)&p_cmd->uuid);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_OBJECT_CREATE, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           OTP_OACP_OPCODE_CREATE, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_OBJECT_CONTROL) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_object_control_cmd_handler(otc_object_control_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_object_control(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->opcode);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_OBJECT_CONTROL, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->opcode, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_OBJECT_MANIPULATE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_object_manipulate_cmd_handler(otc_object_manipulate_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_object_manipulate(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->opcode,
                                            p_cmd->offset, p_cmd->length, p_cmd->mode);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_OBJECT_MANIPULATE, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->opcode, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_OBJECT_EXECUTE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_object_execute_cmd_handler(otc_object_execute_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_object_execute(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->param_len,
                                         (const uint8_t*)&p_cmd->param);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_OBJECT_EXECUTE, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           OTP_OACP_OPCODE_EXECUTE, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_LIST_CONTROL) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_list_control_cmd_handler(otc_list_control_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_list_control(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->opcode,
                                       p_cmd->order);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_LIST_CONTROL, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->opcode, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_LIST_GOTO) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_list_goto_cmd_handler(otc_list_goto_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_list_goto(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->opcode,
                                    (const ot_object_id_t*)&p_cmd->object_id);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_LIST_GOTO, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->opcode, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_FILTER_SET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_filter_set_cmd_handler(otc_filter_set_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_filter_set(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                     p_cmd->filter_val);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_FILTER_SET, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_FILTER_SET_TIME) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_filter_set_time_cmd_handler(otc_filter_set_time_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_filter_set_time(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                          p_cmd->filter_val, (const prf_date_time_t*)&p_cmd->time_start,
                                          (const prf_date_time_t*)&p_cmd->time_end);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_FILTER_SET_TIME, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_FILTER_SET_SIZE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_filter_set_size_cmd_handler(otc_filter_set_size_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_filter_set_size(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                          p_cmd->filter_val, p_cmd->size_min, p_cmd->size_max);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_FILTER_SET_SIZE, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_FILTER_SET_NAME) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_filter_set_name_cmd_handler(otc_filter_set_name_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_filter_set_name(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                          p_cmd->filter_val, p_cmd->name_len, (const uint8_t*)p_cmd->name);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_FILTER_SET_NAME, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_FILTER_SET_TYPE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_filter_set_type_cmd_handler(otc_filter_set_type_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_filter_set_type(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                          p_cmd->uuid_type, (const void*)&p_cmd->uuid);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_FILTER_SET_TYPE, status, p_cmd->con_lid, p_cmd->transfer_lid,
                           p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_COC_CONNECT) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_coc_connect_cmd_handler(otc_coc_connect_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_coc_connect(p_cmd->con_lid, p_cmd->local_max_sdu);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_COC_CONNECT, status, p_cmd->con_lid,
                           0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_COC_DISCONNECT) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_coc_disconnect_cmd_handler(otc_coc_disconnect_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_coc_disconnect(p_cmd->con_lid);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_COC_CONNECT, status, p_cmd->con_lid,
                           0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_COC_SEND) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_coc_send_cmd_handler(otc_coc_send_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_coc_send(p_cmd->con_lid, p_cmd->length, (const uint8_t*)p_cmd->sdu);

    if (status != GAP_ERR_NO_ERROR)
    {
        otc_msg_cb_cmp_evt(OTC_COC_SEND, status, p_cmd->con_lid,
                           0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD(OTC_COC_RELEASE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_coc_release_cmd_handler(otc_coc_release_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = otc_coc_release(p_cmd->con_lid);

    otc_msg_cb_cmp_evt(OTC_COC_RELEASE, status, p_cmd->con_lid,
                       0, 0, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Default command handler
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void otc_msg_dflt_cmd_handler(otc_cmd_t const* p_cmd)
{
    otc_msg_cb_cmp_evt(p_cmd->cmd_code, PRF_ERR_REQ_DISALLOWED, 0, 0, 0, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_CMD message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_cmd         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int otc_msg_cmd_handler(ke_msg_id_t const msg_id, otc_cmd_t const* p_cmd,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_cmd->cmd_code)
    {
        case (OTC_DISCOVER):
        {
            otc_msg_discover_cmd_handler((otc_discover_cmd_t const*)p_cmd);
        } break;

        case (OTC_GET):
        {
            otc_msg_get_cmd_handler((otc_get_cmd_t const*)p_cmd);
        } break;

        case (OTC_GET_CFG):
        {
            otc_msg_get_cfg_cmd_handler((otc_get_cfg_cmd_t const*)p_cmd);
        } break;

        case (OTC_SET_CFG):
        {
            otc_msg_set_cfg_cmd_handler((otc_set_cfg_cmd_t const*)p_cmd);
        } break;

        case (OTC_SET_NAME):
        {
            otc_msg_set_name_cmd_handler((otc_set_name_cmd_t const*)p_cmd);
        } break;

        case (OTC_SET_TIME):
        {
            otc_msg_set_time_cmd_handler((otc_set_time_cmd_t const*)p_cmd);
        } break;

        case (OTC_SET_PROPERTIES):
        {
            otc_msg_set_properties_cmd_handler((otc_set_properties_cmd_t const*)p_cmd);
        } break;

        case (OTC_OBJECT_CREATE):
        {
            otc_msg_object_create_cmd_handler((otc_object_create_cmd_t const*)p_cmd);
        } break;

        case (OTC_OBJECT_CONTROL):
        {
            otc_msg_object_control_cmd_handler((otc_object_control_cmd_t const*)p_cmd);
        } break;

        case (OTC_OBJECT_MANIPULATE):
        {
            otc_msg_object_manipulate_cmd_handler((otc_object_manipulate_cmd_t const*)p_cmd);
        } break;

        case (OTC_OBJECT_EXECUTE):
        {
            otc_msg_object_execute_cmd_handler((otc_object_execute_cmd_t const*)p_cmd);
        } break;

        case (OTC_LIST_CONTROL):
        {
            otc_msg_list_control_cmd_handler((otc_list_control_cmd_t const*)p_cmd);
        } break;

        case (OTC_LIST_GOTO):
        {
            otc_msg_list_goto_cmd_handler((otc_list_goto_cmd_t const*)p_cmd);
        } break;

        case (OTC_FILTER_SET):
        {
            otc_msg_filter_set_cmd_handler((otc_filter_set_cmd_t const*)p_cmd);
        } break;

        case (OTC_FILTER_SET_TIME):
        {
            otc_msg_filter_set_time_cmd_handler((otc_filter_set_time_cmd_t const*)p_cmd);
        } break;

        case (OTC_FILTER_SET_SIZE):
        {
            otc_msg_filter_set_size_cmd_handler((otc_filter_set_size_cmd_t const*)p_cmd);
        } break;

        case (OTC_FILTER_SET_NAME):
        {
            otc_msg_filter_set_name_cmd_handler((otc_filter_set_name_cmd_t const*)p_cmd);
        } break;

        case (OTC_FILTER_SET_TYPE):
        {
            otc_msg_filter_set_type_cmd_handler((otc_filter_set_type_cmd_t const*)p_cmd);
        } break;

        case (OTC_COC_CONNECT):
        {
            otc_msg_coc_connect_cmd_handler((otc_coc_connect_cmd_t const*)p_cmd);
        } break;

        case (OTC_COC_DISCONNECT):
        {
            otc_msg_coc_disconnect_cmd_handler((otc_coc_disconnect_cmd_t const*)p_cmd);
        } break;

        case (OTC_COC_SEND):
        {
            otc_msg_coc_send_cmd_handler((otc_coc_send_cmd_t const*)p_cmd);
        } break;

        case (OTC_COC_RELEASE):
        {
            otc_msg_coc_release_cmd_handler((otc_coc_release_cmd_t const*)p_cmd);
        } break;

        default:
        {
            otc_msg_dflt_cmd_handler(p_cmd);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handler for OTC_REQ message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_req         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int otc_msg_req_handler(ke_msg_id_t const msg_id, otc_req_t const* p_req,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_req->req_code)
    {
        case (OTC_RESTORE_BOND_DATA):
        {
            otc_msg_restore_bond_data_req_handler((otc_restore_bond_data_req_t const*)p_req);
        } break;

        default:
        {
            otc_msg_dflt_req_handler(p_req);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}
#endif // (BLE_HL_MSG_API)

/**
 ****************************************************************************************
 * @brief Default handler for unknown messages
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_msg         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int otc_msg_dflt_handler(ke_msg_id_t const msg_id, void const* p_msg,
                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    #if (BLE_HL_MSG_API)
    // Allocate the indication message
    otc_unknown_msg_ind_t *p_ind = KE_MSG_ALLOC(OTC_IND, src_id,
                                                PRF_SRC_TASK(OTC), otc_unknown_msg_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTC_UNKNOWN_MSG;
        p_ind->msg_id = msg_id;

        // Send the message
        ke_msg_send(p_ind);
    }
    #endif //(BLE_HL_MSG_API)

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/// Default State handlers definition
KE_MSG_HANDLER_TAB(otc)
{
    // Note: all messages must be sorted in ID ascending order
    #if (BLE_HL_MSG_API)
    {OTC_CMD, (ke_msg_func_t)otc_msg_cmd_handler},
    {OTC_REQ, (ke_msg_func_t)otc_msg_req_handler},
    #endif //(BLE_HL_MSG_API)
    {KE_MSG_DEFAULT_HANDLER, (ke_msg_func_t)otc_msg_dflt_handler},
};

/*
 * PROFILE MANAGER CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when profile is added
 *
 * @param[out] p_env            Collector or Service allocated environment data.
 * @param[in|out] p_start_hdl   Service start handle (0 - dynamically allocated), only applies for services.
 * @param[in] sec_lvl           Security level (@see enum gatt_svc_info_bf)
 * @param[in] user_prio         GATT User priority
 * @param[in] p_param           Configuration parameters of profile collector or service (32 bits aligned)
 * @param[in] p_cb              Callback structure that handles event from profile
 *
 * @return status code to know if profile initialization succeed or not.
 ****************************************************************************************
 */
__STATIC uint16_t otc_cb_prf_init(prf_data_t *p_env, uint16_t *p_start_hdl, uint8_t sec_lvl,
                                  uint8_t user_prio, void *p_params, const otc_cb_t* p_cb)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Environment structure
        otc_env_t* p_otc_env;
        // Size of environment to allocated
        uint16_t size;

        #if (BLE_HL_MSG_API)
        if (p_cb == NULL)
        {
            p_cb = &otc_msg_cb;
        }
        #endif //(BLE_HL_MSG_API)

        // Check provided parameters
        if ((p_cb == NULL)
                || (p_cb->cb_bond_data == NULL)
                || (p_cb->cb_execute_rsp == NULL)
                || (p_cb->cb_value == NULL)
                || (p_cb->cb_time == NULL)
                || (p_cb->cb_object_id == NULL)
                || (p_cb->cb_type == NULL)
                || (p_cb->cb_name == NULL)
                || (p_cb->cb_filter == NULL)
                || (p_cb->cb_cfg == NULL)
                || (p_cb->cb_changed == NULL)
                || (p_cb->cb_coc_connected == NULL)
                || (p_cb->cb_coc_disconnected == NULL)
                || (p_cb->cb_coc_data == NULL)
                || (p_cb->cb_cmp_evt == NULL)
                || (p_cb->cb_svc_changed == NULL))
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // Allocate environment
        size = sizeof(otc_env_t);
        p_otc_env = (otc_env_t*)ke_malloc(size, KE_MEM_ENV);

        if (p_otc_env == NULL)
        {
            status = GAP_ERR_INSUFF_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_otc_env, 0, size);

        // Register as GATT User
        status = gatt_user_cli_register(L2CAP_COC_MTU_MIN, 0, &otc_cb_gatt, &p_otc_env->user_lid);

        if (status == GAP_ERR_NO_ERROR)
        {
            // Keep provided information
            p_otc_env->p_cb = p_cb;

            #if (BLE_HL_MSG_API)
            p_env->desc.msg_handler_tab = otc_msg_handler_tab;
            p_env->desc.msg_cnt = ARRAY_LEN(otc_msg_handler_tab);
            #endif // (BLE_HL_MSG_API)

            // Keep allocated environment
            p_env->p_env = (prf_hdr_t *)p_otc_env;
        }
        else
        {
            // Free the environment
            ke_free(p_otc_env);
        }
    } while (0);

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback function called when profile is removed.
 *
 * @param[in|out] p_env     Pointer to Environment data structure
 * @param[in] reason        Destroy reason (@see enum prf_destroy_reason)
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t otc_cb_prf_destroy(prf_data_t *p_env, uint8_t reason)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        if (reason != PRF_DESTROY_RESET)
        {
            status = gatt_user_unregister(p_otc_env->user_lid);
        }

        if (status == GAP_ERR_NO_ERROR)
        {
            // Connection local index
            uint8_t con_lid;

            for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
            {
                // Free the Connection environment
                otc_con_env_free(p_otc_env, con_lid);
            }

            p_env->p_env = NULL;
            ke_free(p_otc_env);
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Callback function called when an ACL connection has been established
 *
 * @param[in|out]    p_env        Pointer to Environment data structure
 * @param[in]        con_lid      Connection local index
 * @param[in]        p_con_param  Pointer to connection parameters information
 ****************************************************************************************
 */
__STATIC void otc_cb_prf_con_create(prf_data_t *p_env, uint8_t con_lid, const gap_con_param_t* p_con_param)
{
    // Nothing to be done
}

/**
 ****************************************************************************************
 * @brief Callback function called when an ACL connection has been disconnected
 *
 * @param[in|out] p_env     Pointer to Environment data structure
 * @param[in] con_lid       Connection local index
 * @param[in] reason        Disconnection reason
 ****************************************************************************************
 */
__STATIC void otc_cb_prf_con_cleanup(prf_data_t *p_env, uint8_t con_lid, uint16_t reason)
{
    // Pointer to Environment structure
    otc_env_t* p_otc_env = PRF_ENV_GET(OTC, otc);

    if (p_otc_env != NULL)
    {
        // Free the Connection environment
        otc_con_env_free(p_otc_env, con_lid);
    }
}

/// Set of callback functions for the Profile Manager
const prf_task_cbs_t otc_cb_prf =
{
    .cb_init          = (prf_init_cb)otc_cb_prf_init,
    .cb_destroy       = otc_cb_prf_destroy,
    .cb_con_create    = otc_cb_prf_con_create,
    .cb_con_cleanup   = otc_cb_prf_con_cleanup,
    .cb_con_upd       = NULL,
};

/**
 ****************************************************************************************
 * @brief Get set of callback functions for the Profile Manager
 *
 * @return Pointer to set of callback functions for the Profile Manager
 ****************************************************************************************
 */
const prf_task_cbs_t *otc_prf_itf_get(void)
{
    return (&otc_cb_prf);
}

#endif //(BLE_OT_CLIENT)

/// @} OTC
