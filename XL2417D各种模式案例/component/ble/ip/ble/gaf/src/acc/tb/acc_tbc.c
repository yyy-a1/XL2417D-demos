/**
 ****************************************************************************************
 *
 * @file acc_tbc.c
 *
 * @brief Audio Content Control - Telephone Bearer Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_TBC Audio Content Control - Telephone Bearer Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "acc_tbc.h"         // Telephone Bearer Client Definitions

#if (GAF_ACC_TBC)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions
#include "co_endian.h"       // Common Endianess Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// State values for a connection
enum acc_tbc_con_state
{
    /// Discovering
    ACC_TBC_CON_STATE_DISCOVERING = 0,
    /// Idle
    ACC_TBC_CON_STATE_IDLE,
};

/// Discovery state values
enum acc_tbc_disc_state
{
    /// Discovering Generic Telephone Bearer Service
    ACC_TBC_DISC_STATE_SEEK_GTBS = 0,
    /// Discovering Telephone Bearer Service instances
    ACC_TBC_DISC_STATE_SEEK_TBS,
    /// Get Call Control Point Optional Opcodes characteristic values
    ACC_TBC_DISC_STATE_READ_OPT_OPCODES,
    /// Enable sending of notifications for Termination Reason characteristic
    ACC_TBC_DISC_STATE_NTF_TERM_REASON,
};

/// Bearer status bit field meaning
enum acc_tbc_bearer_status_bf
{
    /// Indicate if sending of notifications for Call Control Point characteristic is enabled
    ACC_TBC_BEARER_STATUS_CP_NTF_POS = 0,
    ACC_TBC_BEARER_STATUS_CP_NTF_BIT = CO_BIT(ACC_TBC_BEARER_STATUS_CP_NTF_POS),

    /// Indicate if sending of notifications for Call Control Point characteristic is being
    /// enabled or disabled
    ACC_TBC_BEARER_STATUS_CP_NTF_ENABLING_POS = 1,
    ACC_TBC_BEARER_STATUS_CP_NTF_ENABLING_BIT = CO_BIT(ACC_TBC_BEARER_STATUS_CP_NTF_ENABLING_POS),

    /// Indicate if notification for Call Control Point characteristic is expected
    ACC_TBC_BEARER_STATUS_WAIT_CP_NTF_POS = 2,
    ACC_TBC_BEARER_STATUS_WAIT_CP_NTF_BIT = CO_BIT(ACC_TBC_BEARER_STATUS_WAIT_CP_NTF_POS),

    /// Indicate if notification for Call Control Point characteristic has been received
    ACC_TBC_BEARER_STATUS_CP_NTF_RX_POS = 3,
    ACC_TBC_BEARER_STATUS_CP_NTF_RX_BIT = CO_BIT(ACC_TBC_BEARER_STATUS_CP_NTF_RX_POS),

    /// Indicate if complete event for write operation on Call Control Point characteristic
    /// has been received
    ACC_TBC_BEARER_STATUS_CP_CMP_EVT_RX_POS = 4,
    ACC_TBC_BEARER_STATUS_CP_CMP_EVT_RX_BIT = CO_BIT(ACC_TBC_BEARER_STATUS_CP_CMP_EVT_RX_POS),

    /// Indicate if an error has been detected in a received read value
    ACC_TBC_BEARER_STATUS_READ_ERROR_POS = 5,
    ACC_TBC_BEARER_STATUS_READ_ERROR_BIT = CO_BIT(ACC_TBC_BEARER_STATUS_READ_ERROR_POS),
};

/// Connection status bit field meaning
enum acc_tbc_con_status_bf
{
    /// State
    ACC_TBC_CON_STATUS_STATE_LSB = 0,
    ACC_TBC_CON_STATUS_STATE_MASK = 0x03,

    /// Indicate if a discovery error has been detected
    ACC_TBC_CON_STATUS_DISC_ERR_POS = 2,
    ACC_TBC_CON_STATUS_DISC_ERR_BIT = CO_BIT(ACC_TBC_CON_STATUS_DISC_ERR_POS),

    /// Discovery state
    ACC_TBC_CON_STATUS_DISC_STATE_LSB = 4,
    ACC_TBC_CON_STATUS_DISC_STATE_MASK = 0xF0,
};

/// Dummy value provided to GATT for a procedure
enum acc_tbc_gatt_dummy
{
    /// Bearer local index
    ACC_TBC_GATT_DUMMY_BEARER_LID_LSB = 0,
    ACC_TBC_GATT_DUMMY_BEARER_LID_MASK = 0x007F,

    /// Local read
    ACC_TBC_GATT_DUMMY_LOCAL_READ_POS = 7,
    ACC_TBC_GATT_DUMMY_LOCAL_READ_BIT = 0x0080,

    /// Characteristic type or notification-capable characteristic type
    ACC_TBC_GATT_DUMMY_TYPE_LSB = 8,
    ACC_TBC_GATT_DUMMY_TYPE_MASK = 0x1F00,

    /// Command code
    ACC_TBC_GATT_DUMMY_CODE_LSB = 13,
    ACC_TBC_GATT_DUMMY_CODE_MASK = 0xE000,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Bearer information structure
typedef struct acc_tbc_bearer
{
    /// Bearer local index
    uint8_t lid;
    /// Status bit field
    uint8_t status_bf;
    /// Call index for which Call Control Point characteristic has been written
    uint8_t call_id;
    /// Operation call for which Call Control Point characteristic has been written
    uint8_t opcode;
    /// Result received in Call Control Point characteristic notification
    uint8_t cp_result;
    /// Descriptor busy bit field
    uint16_t desc_busy_bf;
    /// Characteristic busy bit field
    uint32_t char_busy_bf;
    /// Content description structures
    acc_tbc_tbs_info_t tbs_info;
} acc_tbc_bearer_t;

/// Connection information structure
typedef struct acc_tbc_con
{
    /// Connection local index
    uint8_t con_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Number of instances of the (Generic) Telephone Bearer Service
    uint8_t nb_bearers;
    /// Maximum number of Telephone Bearer Service instance to discover
    uint8_t nb_tbs_max;
    /// Pointer to Bearer information structures
    acc_tbc_bearer_t* p_bearer_info;
} acc_tbc_con_t;

/// Telephone Bearer Client environment structure
typedef struct acc_tbc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const acc_tbc_cb_t* p_cb;
    /// Pointer to Connection information structures
    acc_tbc_con_t* p_con_info[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
} acc_tbc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Telephone Bearer Client environment
__STATIC acc_tbc_env_t* p_tbc_env;

/// State machine used to retrieve Telephone Bearer Service characteristics information
__STATIC const prf_char_def_t acc_tbc_tbs_char[ACC_TB_CHAR_TYPE_MAX] =
{
    /// Bearer Provider Name characteristic
    [ACC_TB_CHAR_TYPE_PROV_NAME]
                     = {GATT_CHAR_TBS_PROV_NAME, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Bearer Technology characteristic
    [ACC_TB_CHAR_TYPE_TECHNO]
                     = {GATT_CHAR_TBS_TECHNO, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Bearer Signal Strength characteristic
    [ACC_TB_CHAR_TYPE_SIGN_STRENGTH]
                     = {GATT_CHAR_TBS_SIGN_STRENGTH, ATT_REQ(PRES, OPT), PROP(RD) | PROP(N)},
    /// Bearer List Current Calls characteristic
    [ACC_TB_CHAR_TYPE_CURR_CALLS_LIST]
                     = {GATT_CHAR_TBS_CURR_CALLS_LIST, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Status Flags characteristic
    [ACC_TB_CHAR_TYPE_STATUS_FLAGS]
                     = {GATT_CHAR_TBS_STATUS_FLAGS, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Incoming Call Target Bearer URI characteristic
    [ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID]
                     = {GATT_CHAR_TBS_IN_TGT_CALLER_ID, ATT_REQ(PRES, OPT), PROP(RD) | PROP(N)},
    /// Call State characteristic
    [ACC_TB_CHAR_TYPE_CALL_STATE]
                     = {GATT_CHAR_TBS_CALL_STATE, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Call Control Point characteristic
    [ACC_TB_CHAR_TYPE_CALL_CTL_PT]
                     = {GATT_CHAR_TBS_CALL_CP, ATT_REQ(PRES, MAND), PROP(N) | PROP(WC) | PROP(WR)},
    /// Termination Reason characteristic
    [ACC_TB_CHAR_TYPE_TERM_REASON]
                     = {GATT_CHAR_TBS_TERM_REASON, ATT_REQ(PRES, MAND), PROP(N)},
    /// Incoming Call characteristic
    [ACC_TB_CHAR_TYPE_INCOMING_CALL]
                     = {GATT_CHAR_TBS_INCOMING_CALL, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Call Friendly Name characteristic
    [ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME]
                     = {GATT_CHAR_TBS_CALL_FRIENDLY_NAME, ATT_REQ(PRES, OPT), PROP(RD) | PROP(N)},
    /// Bearer UCI characteristic
    [ACC_TB_CHAR_TYPE_UCI]
                     = {GATT_CHAR_TBS_UCI, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Bearer URI Schemes Supported List characteristic
    [ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST]
                     = {GATT_CHAR_TBS_URI_SCHEMES_LIST, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Bearer Signal Strength Reporting Interval characteristic
    [ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV]
                     = {GATT_CHAR_TBS_SIGN_STRENGTH_INTV, ATT_REQ(PRES, OPT), PROP(RD) | PROP(WC) | PROP(WR)},
    /// Content Control ID characteristic
    [ACC_TB_CHAR_TYPE_CCID]
                     = {GATT_CHAR_CCID, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Call Control Point Optional Opcodes characteristic
    [ACC_TB_CHAR_TYPE_CALL_CTL_PT_OPT_OPCODES]
                     = {GATT_CHAR_TBS_CALL_CP_OPT_OPCODES, ATT_REQ(PRES, MAND), PROP(RD)},
};

/// State machine used to retrieve Telephone Bearer Service descriptors information
__STATIC const prf_desc_def_t acc_tbc_tbs_desc[ACC_TB_DESC_TYPE_MAX] =
{
    /// Client Characteristic Configuration descriptor for Bearer Provider Name characteristic
    [ACC_TB_DESC_TYPE_CCC_PROV_NAME]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_PROV_NAME},
    /// Client Characteristic Configuration descriptor for Bearer Technology characteristic
    [ACC_TB_DESC_TYPE_CCC_TECHNO]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_TECHNO},
    /// Client Characteristic Configuration descriptor for Bearer Signal Strength characteristic
    [ACC_TB_DESC_TYPE_CCC_SIGN_STRENGTH]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_SIGN_STRENGTH},
    /// Client Characteristic Configuration descriptor for Bearer List Current Calls characteristic
    [ACC_TB_DESC_TYPE_CCC_CURR_CALLS_LIST]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_CURR_CALLS_LIST},
    /// Client Characteristic Configuration descriptor for Status Flags characteristic
    [ACC_TB_DESC_TYPE_CCC_STATUS_FLAGS]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_STATUS_FLAGS},
    /// Client Characteristic Configuration descriptor for Incoming Call Target Bearer URI characteristic
    [ACC_TB_DESC_TYPE_CCC_IN_TGT_CALLER_ID]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID},
    /// Client Characteristic Configuration descriptor for Call State characteristic
    [ACC_TB_DESC_TYPE_CCC_CALL_STATE]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_CALL_STATE},
    /// Client Characteristic Configuration descriptor for Call Control Point characteristic
    [ACC_TB_DESC_TYPE_CCC_CALL_CTL_PT]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_CALL_CTL_PT},
    /// Client Characteristic Configuration descriptor for Termination Reason characteristic
    [ACC_TB_DESC_TYPE_CCC_TERM_REASON]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_TERM_REASON},
    /// Client Characteristic Configuration descriptor for Incoming Call characteristic
    [ACC_TB_DESC_TYPE_CCC_INCOMING_CALL]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_INCOMING_CALL},
    /// Client Characteristic Configuration descriptor for Call Friendly Name characteristic
    [ACC_TB_DESC_TYPE_CCC_CALL_FRIENDLY_NAME]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME},
    /// Client Characteristic Configuration descriptor for Bearer URI Schemes Supported List
    /// characteristic
    [ACC_TB_DESC_TYPE_CCC_URI_SCHEMES_LIST]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST},

};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Free environment allocated for a Connection
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
__STATIC void acc_tbc_con_env_free(uint8_t con_lid)
{
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];

    if (p_con_info != NULL)
    {
        if (p_con_info->p_bearer_info != NULL)
        {
            // Free the Bearer information structures
            ke_free(p_con_info->p_bearer_info);
        }

        // Free the Connection information
        ke_free(p_con_info);
        p_tbc_env->p_con_info[con_lid] = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief Get pointer to Connection information structure for a given connection and
 * pointer to a Bearer information structure.
 *
 * @param[in] con_lid           Connection local index
 * @param[in] bearer_lid        Bearer local index
 * @param[out] pp_con_info       Pointer at which pointer to found Connection information
 * structure will be returned
 * @param[out] pp_bearer_info   Pointer at which pointer to found Bearer information
 * structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbc_get_con_env(uint8_t con_lid, uint8_t bearer_lid,
                                      acc_tbc_con_t** pp_con_info, acc_tbc_bearer_t** pp_bearer_info)
{
    // Status
    uint16_t status;

    if (p_tbc_env != NULL)
    {
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Pointer to Connection information structure
            acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];

            if (p_con_info != NULL)
            {
                // Check state for the connection
                if (GETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_STATE) == ACC_TBC_CON_STATE_IDLE)
                {
                    // Return the found Connection information structure
                    *pp_con_info = p_con_info;

                    if (bearer_lid < p_con_info->nb_bearers)
                    {
                        // Return the found Bearer information structure
                        *pp_bearer_info = &p_con_info->p_bearer_info[bearer_lid];
                        status = GAP_ERR_NO_ERROR;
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
 * @brief Check content of (Generic) Telephone Bearer Service
 *
 * @param[in] p_tbs_info   Pointer to Content description structures
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbc_check_svc(acc_tbc_tbs_info_t* p_tbs_info)
{
    // Check validity of found characteristics
    uint16_t status;

    do
    {
        // Check characteristics
        status = prf_check_svc_validity(ACC_TB_CHAR_TYPE_MAX, &p_tbs_info->char_info[0], &acc_tbc_tbs_char[0],
                                        ACC_TB_DESC_TYPE_MAX, &p_tbs_info->desc_info[0], &acc_tbc_tbs_desc[0]);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Bearer Signal Strength Reporting Interval characteristic is mandatory if
        // Bearer Signal Strength characteristic is supported
        if (p_tbs_info->char_info[ACC_TB_CHAR_TYPE_SIGN_STRENGTH].val_hdl != GATT_INVALID_HDL)
        {
            if (p_tbs_info->char_info[ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV].val_hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                break;
            }
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Write Call Control Point characteristic
 *
 * @param[in] p_buf             Pointer to Buffer
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] con_lid           Connection local index
 * @param[in] opcode            Operation code
 * @param[in] call_id           Call index
 * @param[in] reliable          Indicate if reliable write must be used
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbc_write_cp(co_buf_t* p_buf, acc_tbc_bearer_t* p_bearer_info,
                                   uint8_t con_lid, uint8_t opcode, uint8_t call_id,
                                   uint8_t reliable)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_bearer_info->tbs_info.char_info[ACC_TB_CHAR_TYPE_CALL_CTL_PT].val_hdl;
    // Dummy value
    uint16_t dummy = 0;

    // Set dummy value
    SETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID, p_bearer_info->lid);
    SETF(dummy, ACC_TBC_GATT_DUMMY_TYPE, ACC_TB_CHAR_TYPE_CALL_CTL_PT);
    SETF(dummy, ACC_TBC_GATT_DUMMY_CODE, GAF_CODE_IDX(ACC_TBC_CALL_JOIN));

    if (reliable == false)
    {
        // Check that length of value fits in a Write Without Response
        if ((co_buf_data_len(p_buf) + GATT_WRITE_NO_RESP_HEADER_LEN)
                                    < gatt_bearer_mtu_min_get(con_lid))
        {
            reliable = true;
        }
    }

    // Inform GATT that an attribute needs to be written
    status = gatt_cli_write(con_lid, p_tbc_env->user_lid, dummy,
                            (reliable) ? GATT_WRITE : GATT_WRITE_NO_RESP,
                            hdl, 0, p_buf);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Is sending of notifications for Call Control Point characteristic enabled ?
        bool is_ntf_en = GETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_NTF);

        // Use of characteristic and descriptor attributes is busy
        p_bearer_info->char_busy_bf |= CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT);
        p_bearer_info->desc_busy_bf |= CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT);

        // Keep the first call index and the operation code
        p_bearer_info->call_id = call_id;
        p_bearer_info->opcode = opcode;
        p_bearer_info->cp_result = ACC_TB_CP_NTF_RESULT_SUCCESS;

        // Keep in mind if notification is expected
        SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_WAIT_CP_NTF, is_ntf_en);
        SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_NTF_RX, 0);
        SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_CMP_EVT_RX, 0);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Continue write control point procedure
 *
 * @param[in] p_con_info        Pointer to Connection information structure
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] status            Status
 ****************************************************************************************
 */
__STATIC void acc_tbc_continue_wr_cp(acc_tbc_con_t* p_con_info, acc_tbc_bearer_t* p_bearer_info,
                                     uint16_t status)
{
    // Indicate if procedure is finished
    bool finished = false;

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if complete event has been received for write
        if (GETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_CMP_EVT_RX))
        {
            // Check if reception of notification is expected
            if (GETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_WAIT_CP_NTF))
            {
                if (GETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_NTF_RX))
                {
                    finished = true;
                }
            }
            else
            {
                finished = true;
            }
        }
    }

    if ((finished == true)
            || (status != GAF_ERR_NO_ERROR))
    {
        // Pointer to set of callback functions for communication with upper layer
        const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;
        // Retrieve the command code from the operation code
        uint16_t cmd_code;

        if (p_bearer_info->cp_result == ACC_TB_CP_NTF_RESULT_MAX)
        {
            status = GAF_ERR_FAILED;
        }

        if (p_bearer_info->opcode == ACC_TB_OPCODE_ORIGINATE)
        {
            cmd_code = ACC_TBC_CALL_OUTGOING;
        }
        else if (p_bearer_info->opcode == ACC_TB_OPCODE_JOIN)
        {
            cmd_code = ACC_TBC_CALL_JOIN;
        }
        else
        {
            cmd_code = ACC_TBC_CALL_ACTION;
        }

        // Use of characteristic and descriptor attributes is no more busy
        p_bearer_info->char_busy_bf &= ~CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT);
        p_bearer_info->desc_busy_bf &= ~CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT);

        // Notification cannot be received anymore
        SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_WAIT_CP_NTF, 0);

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(cmd_code, status, p_con_info->con_lid, p_bearer_info->lid,
                         p_bearer_info->opcode, p_bearer_info->call_id,
                         p_bearer_info->cp_result);
    }
}

/**
 ****************************************************************************************
 * @brief Continue discovery procedure
 *
 * @param[in] p_con_info        Pointer to Connection information structure
 * @param[in] status            Status
 * @param[in] bearer_lid        Bearer local index for which an operation has been performed
 ****************************************************************************************
 */
__STATIC void acc_tbc_continue_discovery(acc_tbc_con_t* p_con_info, uint16_t status, uint8_t bearer_lid)
{
    // Connection local index
    uint8_t con_lid = p_con_info->con_lid;
    // Indicate if procedure is finished
    bool finished = false;

    if (status == GAF_ERR_NO_ERROR)
    {
        while (true)
        {
            // Get current discovery state
            uint8_t state = GETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_STATE);

            if (state == ACC_TBC_DISC_STATE_SEEK_GTBS)
            {
                if (p_con_info->nb_tbs_max != 0)
                {
                    // UUID
                    uint16_t uuid = GATT_SVC_TELEPHONE_BEARER;

                    // Seek for instances of the Telephone Bearer Service
                    status = gatt_cli_discover_svc(con_lid, p_tbc_env->user_lid, 0,
                                                   GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true, GATT_MIN_HDL,
                                                   GATT_MAX_HDL, GATT_UUID_16, (uint8_t*)&uuid);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Update state
                        SETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_STATE,
                             ACC_TBC_DISC_STATE_SEEK_TBS);
                    }
                    break;
                }
                else
                {
                    // Initiate next procedure step
                    SETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_STATE,
                         ACC_TBC_DISC_STATE_SEEK_TBS);
                }
            }
            else if (state == ACC_TBC_DISC_STATE_SEEK_TBS)
            {
                // Initialize Bearer local index (will be increased in the next step)
                bearer_lid = 255;

                // Initiate next procedure step
                SETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_STATE,
                     ACC_TBC_DISC_STATE_READ_OPT_OPCODES);
            }
            else if (state == ACC_TBC_DISC_STATE_READ_OPT_OPCODES)
            {
                // Increase Bearer local index
                bearer_lid++;

                if (bearer_lid < p_con_info->nb_bearers)
                {
                    // Pointer to Bearer information structure
                    acc_tbc_bearer_t* p_bearer_info = &p_con_info->p_bearer_info[bearer_lid];
                    // Handle
                    uint16_t hdl
                        = p_bearer_info->tbs_info.char_info[ACC_TB_CHAR_TYPE_CALL_CTL_PT_OPT_OPCODES].val_hdl;
                    // Dummy
                    uint16_t dummy = 0;

                    // Get Call Control Point Optional Opcodes characteristic value
                    SETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID, bearer_lid);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_TYPE, ACC_TB_CHAR_TYPE_CALL_CTL_PT_OPT_OPCODES);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_CODE, GAF_CODE_IDX(ACC_TBC_DISCOVER));

                    // Inform GATT that an attribute needs to be read
                    status = gatt_cli_read(con_lid, p_tbc_env->user_lid, dummy, hdl, 0, 0);
                    break;
                }
                else
                {
                    // Initialize Bearer local index (will be increased in the next step)
                    bearer_lid = 255;

                    // Initiate next procedure step
                    SETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_STATE,
                         ACC_TBC_DISC_STATE_NTF_TERM_REASON);
                }
            }
            else // if (state == ACC_TBC_DISC_STATE_NTF_TERM_REASON)
            {
                // Increase Bearer local index
                bearer_lid++;

                if (bearer_lid < p_con_info->nb_bearers)
                {
                    // Pointer to Bearer information structure
                    acc_tbc_bearer_t* p_bearer_info = &p_con_info->p_bearer_info[bearer_lid];
                    // Handle
                    uint16_t hdl
                        = p_bearer_info->tbs_info.desc_info[ACC_TB_CHAR_TYPE_TERM_REASON].desc_hdl;
                    // Client configuration
                    uint16_t cli_cfg = co_htobs(PRF_CLI_START_NTF);
                    // Dummy
                    uint16_t dummy = 0;

                    // Enable sending of notifications for Termination Reason characteristic
                    SETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID, bearer_lid);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_TYPE, ACC_TB_CHAR_TYPE_TERM_REASON);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_CODE, GAF_CODE_IDX(ACC_TBC_DISCOVER));

                    // Inform GATT that an attribute needs to be written
                    status = prf_gatt_write(con_lid, p_tbc_env->user_lid, dummy, GATT_WRITE,
                                            hdl, sizeof(uint16_t), (uint8_t *)&cli_cfg);
                    break;
                }
                else
                {
                    finished = true;
                    break;
                }
            }
        }
    }

    if ((finished == true)
            || (status != GAF_ERR_NO_ERROR))
    {
        // Pointer to set of callback functions for communication with upper layer
        const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to IDLE state for the connection
            SETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_STATE, ACC_TBC_CON_STATE_IDLE);

            // Register for reception of events for each Bearer
            for (bearer_lid = 0; bearer_lid < p_con_info->nb_bearers; bearer_lid++)
            {
                // Pointer to Bearer information structures
                acc_tbc_bearer_t* p_bearer_info = &p_con_info->p_bearer_info[bearer_lid];

                // Register for reception of events
                status = gatt_cli_event_register(con_lid, p_tbc_env->user_lid,
                                                 p_bearer_info->tbs_info.svc_info.shdl,
                                                 p_bearer_info->tbs_info.svc_info.ehdl);

                if ((status != GAP_ERR_NO_ERROR)
                        && (bearer_lid != 0))
                {
                    // Last local index
                    uint8_t last_lid = bearer_lid - 1;

                    for (bearer_lid = 0; bearer_lid < last_lid; bearer_lid++)
                    {
                        gatt_cli_event_unregister(con_lid, p_tbc_env->user_lid,
                                                  p_bearer_info->tbs_info.svc_info.shdl,
                                                  p_bearer_info->tbs_info.svc_info.ehdl);
                    }

                    break;
                }
            }
        }

        if (status != GAF_ERR_NO_ERROR)
        {
            // Free the allocated Connection information structure
            acc_tbc_con_env_free(con_lid);
        }

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(ACC_TBC_DISCOVER, status, con_lid, 0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Extract received Client Characteristic Configuration descriptor value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] p_buf             Pointer to buffer containing the received value
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbc_extract_cli_cfg(uint8_t con_lid, acc_tbc_bearer_t* p_bearer_info,
                                          co_buf_t* p_buf, uint8_t char_type)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    // Check length of written data
    if (co_buf_data_len(p_buf) == PRF_CCC_DESC_LEN)
    {
        // Pointer to Data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract the value
        uint16_t cli_cfg = co_btohs(co_read16p(p_data));

        if ((cli_cfg == PRF_CLI_STOP_NTFIND)
                || (cli_cfg == PRF_CLI_START_NTF))
        {
            // Pointer to set of callback for communication with upper layer
            const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;

            // Inform upper layers about the new client configuration
            p_cb->cb_cfg(con_lid, p_bearer_info->lid, char_type,
                         (cli_cfg != PRF_CLI_STOP_NTFIND));

            status = GAF_ERR_NO_ERROR;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract value of Bearer List Current Calls characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] len               Length of characteristic value
 * @param[in] p_data            Pointer to characteristic value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbc_extract_curr_calls_list(uint8_t con_lid, acc_tbc_bearer_t* p_bearer_info,
                                                  uint16_t len, uint8_t* p_data)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Pointer to set of callback for communication with upper layer
    const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;

    while (len >= ACC_TB_CURR_CALL_MIN_LEN)
    {
        /// List Item length
        uint8_t item_len = *(p_data + ACC_TB_CURR_CALL_LIST_ITEM_LEN_POS);

        if ((item_len >= ACC_TB_CURR_CALL_MIN_LIST_ITEM_LEN)
                && (item_len < len))
        {
            /// Call Index
            uint8_t call_id = *(p_data + ACC_TB_CURR_CALL_INDEX_POS);
            /// Call State
            uint8_t call_state = *(p_data + ACC_TB_CURR_CALL_STATE_POS);
            /// Call Flags
            uint8_t call_flags = *(p_data + ACC_TB_CURR_CALL_FLAGS_POS);
            /// URI length
            uint8_t uri_len = (item_len - ACC_TB_CURR_CALL_MIN_LIST_ITEM_LEN);
            /// Pointer to URI value
            uint8_t* p_uri = (uri_len != 0) ? (p_data + ACC_TB_CURR_CALL_URI_POS) : NULL;

            // Check parameters
            if ((call_id != 0)
                    && (call_state < ACC_TB_CALL_STATE_MAX)
                    && ((call_flags & ~ACC_TB_CALL_FLAGS_MASK) == 0))
            {
                // Forward the value to the upper layer
                p_cb->cb_call_state_long(con_lid, p_bearer_info->lid, call_id,
                                         call_flags, call_state, uri_len, p_uri);
            }

            len -= (item_len + 1);
            p_data += (item_len + 1);
        }
        else
        {
            break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract value of Call State characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] len               Length of characteristic value
 * @param[in] p_data            Pointer to characteristic value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbc_extract_call_state(uint8_t con_lid, acc_tbc_bearer_t* p_bearer_info,
                                             uint16_t len, uint8_t* p_data)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Pointer to set of callback for communication with upper layer
    const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;

    while (len >= ACC_TB_CALL_STATE_MIN_LEN)
    {
        /// Call Index
        uint8_t call_id = *(p_data + ACC_TB_CALL_STATE_INDEX_POS);
        /// Call State
        uint8_t call_state = *(p_data + ACC_TB_CALL_STATE_STATE_POS);
        /// Call Flags
        uint8_t call_flags = *(p_data + ACC_TB_CALL_STATE_FLAGS_POS);

        // Check parameters
        if ((call_id != 0)
                && (call_state < ACC_TB_CALL_STATE_MAX)
                && ((call_flags & ~ACC_TB_CALL_FLAGS_MASK) == 0))
        {
            // Forward the value to the upper layer
            p_cb->cb_call_state(con_lid, p_bearer_info->lid, call_id, call_flags, call_state);
        }

        len -= ACC_TB_CALL_STATE_MIN_LEN;
        p_data += ACC_TB_CALL_STATE_MIN_LEN;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract received characteristic value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] p_buf             Pointer to buffer containing the received value
 * @param[in] char_type         Characteristic type
 * @param[in] event             Indicate if value has been received in a notification or as
 * a read response
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbc_extract_val(uint8_t con_lid, acc_tbc_bearer_t* p_bearer_info,
                                      co_buf_t* p_buf, uint8_t char_type)
{
    // Pointer to set of callback for communication with upper layer
    const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;
    // Pointer to Data part
    uint8_t* p_data = co_buf_data(p_buf);
    // Data length
    uint16_t length = co_buf_data_len(p_buf);
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    switch (char_type)
    {
        case (ACC_TB_CHAR_TYPE_PROV_NAME):
        case (ACC_TB_CHAR_TYPE_UCI):
        case (ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST):
        {
            // Forward the value to the upper layer
            p_cb->cb_value_long(con_lid, p_bearer_info->lid, 0, char_type, length,
                                (length != 0) ? p_data : NULL);
            status = GAF_ERR_NO_ERROR;
        } break;

        case (ACC_TB_CHAR_TYPE_TECHNO):
        case (ACC_TB_CHAR_TYPE_SIGN_STRENGTH):
        case (ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV):
        case (ACC_TB_CHAR_TYPE_CCID):
        {
            if (length == sizeof(uint8_t))
            {
                // Extract value
                uint8_t val = *p_data;

                // Forward the value to the upper layer
                p_cb->cb_value(con_lid, p_bearer_info->lid, 0, char_type, val);
                status = GAF_ERR_NO_ERROR;
            }
        } break;

        case (ACC_TB_CHAR_TYPE_CURR_CALLS_LIST):
        {
            status = acc_tbc_extract_curr_calls_list(con_lid, p_bearer_info, length, p_data);
        } break;

        case (ACC_TB_CHAR_TYPE_STATUS_FLAGS):
        {
            if (length == sizeof(uint16_t))
            {
                // Extract Status Flags value
                uint16_t status_flags = co_btohs(co_read16p(p_data));

                // Check there is no reserved bit set to 1
                if ((status_flags & ~ACC_TB_STATUS_FLAGS_MASK) == 0)
                {
                    // Forward the value to the upper layer
                    p_cb->cb_value(con_lid, p_bearer_info->lid, 0, char_type, status_flags);
                    status = GAF_ERR_NO_ERROR;
                }
            }
        } break;

        case (ACC_TB_CHAR_TYPE_CALL_CTL_PT_OPT_OPCODES):
        {
            if (length == sizeof(uint16_t))
            {
                // Extract Call Control Point Optional Opcodes value
                uint16_t opt_opcodes = co_btohs(co_read16p(p_data));

                // Check there is no reserved bit set to 1
                if ((opt_opcodes & ~ACC_TB_OPT_OPCODES_MASK) == 0)
                {
                    // Forward the value to the upper layer
                    p_cb->cb_value(con_lid, p_bearer_info->lid, 0, char_type, opt_opcodes);
                    status = GAF_ERR_NO_ERROR;
                }
            }
        } break;

        case (ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID):
        case (ACC_TB_CHAR_TYPE_INCOMING_CALL):
        case (ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME):
        {
            // These 3 characteristic values contain a Call Index followed by a variable-length string
            if (length >= ACC_TB_INCOMING_CALL_MIN_LEN)
            {
                // Extract Call Index
                uint8_t call_id = *(p_data + ACC_TB_INCOMING_CALL_INDEX_POS);

                if (call_id != 0)
                {
                    // Value length
                    uint16_t val_len = length - ACC_TB_INCOMING_CALL_MIN_LEN;
                    // Pointer to long value
                    uint8_t* p_val = (val_len != 0) ? p_data + ACC_TB_INCOMING_CALL_URI_POS : NULL;

                    // Forward the value to the upper layer
                    p_cb->cb_value_long(con_lid, p_bearer_info->lid, call_id,
                                        char_type, val_len, p_val);
                    status = GAF_ERR_NO_ERROR;
                }
            }
            else
            {
                status = GAF_ERR_NO_ERROR;
            }
        } break;

        case (ACC_TB_CHAR_TYPE_CALL_STATE):
        {
            status = acc_tbc_extract_call_state(con_lid, p_bearer_info, length, p_data);
        } break;

        case (ACC_TB_CHAR_TYPE_CALL_CTL_PT):
        {
            // Check if this notification is expected and has not been already received
            if (GETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_WAIT_CP_NTF)
                    && !GETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_NTF_RX))
            {
                // Pointer to Connection information structure
                acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];

                // Notification has been received
                SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_NTF_RX, 1);

                // Consider procedure as failed by default
                p_bearer_info->cp_result = ACC_TB_CP_NTF_RESULT_MAX;

                if (length == ACC_TB_CP_NTF_LEN)
                {
                    // Extract parameters
                    uint8_t opcode = *(p_data + ACC_TB_CP_NTF_OPCODE_POS);
                    uint8_t call_id = *(p_data + ACC_TB_CP_NTF_CALL_INDEX_POS);
                    uint8_t result = *(p_data + ACC_TB_CP_NTF_RESULT_POS);

                    if ((opcode == p_bearer_info->opcode)
                            && (result < ACC_TB_CP_NTF_RESULT_MAX))
                    {
                        // Keep received result
                        p_bearer_info->cp_result = result;

                        if (result != ACC_TB_CP_NTF_RESULT_OPCODE_NOT_SUPPORTED)
                        {
                            if ((opcode != ACC_TB_OPCODE_ORIGINATE)
                                    && (call_id != p_bearer_info->call_id))
                            {
                                p_bearer_info->cp_result = ACC_TB_CP_NTF_RESULT_MAX;
                            }
                        }
                    }
                }

                // Continue write control point procedure
                acc_tbc_continue_wr_cp(p_con_info, p_bearer_info, GAF_ERR_NO_ERROR);
            }
        } break;

        // case (ACC_TB_CHAR_TYPE_TERM_REASON):
        default:
        {
            if (length == ACC_TB_TERM_REASON_LEN)
            {
                // Extract Call Index
                uint8_t call_id = *(p_data + ACC_TB_TERM_REASON_INDEX_POS);

                if (call_id != 0)
                {
                    // Extract Reason Code
                    uint8_t reason_code = *(p_data + ACC_TB_TERM_REASON_CODE_POS);

                    if (reason_code < ACC_TB_TERM_REASON_MAX)
                    {
                        // Forward the value to the upper layer
                        p_cb->cb_value(con_lid, p_bearer_info->lid, call_id, char_type, reason_code);
                    }
                }
            }
        } break;
    }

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
__STATIC void acc_tbc_cb_gatt_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                           uint16_t status)
{
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];

    if (status == GAP_ERR_NO_ERROR)
    {
        if (p_con_info->nb_bearers == 0)
        {
            // Generic Telephone Bearer Service has not been found
            status = PRF_ERR_STOP_DISC_CHAR_MISSING;
        }
    }
    else
    {
        if (GETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_STATE)
                                            == ACC_TBC_DISC_STATE_SEEK_TBS)
        {
            status = GAF_ERR_NO_ERROR;
        }
    }

    // Continue the Discovery procedure
    acc_tbc_continue_discovery(p_con_info, status, 0);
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
__STATIC void acc_tbc_cb_gatt_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    if (!GETB(dummy, ACC_TBC_GATT_DUMMY_LOCAL_READ))
    {
        // Pointer to Connection information structure
        acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];
        // Command code index
        uint8_t cmd_code_idx = GETF(dummy, ACC_TBC_GATT_DUMMY_CODE);
        // Bearer local index
        uint8_t bearer_lid = GETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID);
        // Pointer to Bearer information structure
        acc_tbc_bearer_t* p_bearer_info = &p_con_info->p_bearer_info[bearer_lid];

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if a read error has been detected
            if (GETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_READ_ERROR))
            {
                status = GAF_ERR_READ_ERROR;
            }
        }

        // Clear read error bit
        SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_READ_ERROR, 0);

        if (cmd_code_idx == GAF_CODE_IDX(ACC_TBC_DISCOVER))
        {
            // Continue the Discovery procedure
            acc_tbc_continue_discovery(p_con_info, status, bearer_lid);
        }
        else
        {
            // Characteristic type
            uint8_t type = GETF(dummy, ACC_TBC_GATT_DUMMY_TYPE);
            // Pointer to set of callback for communication with upper layer
            const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;

            if (cmd_code_idx == GAF_CODE_IDX(ACC_TBC_GET_CFG))
            {
                // Use of descriptor attribute is no more busy
                p_bearer_info->desc_busy_bf &= ~CO_BIT(type);
            }
            else // if (cmd_code == ACC_TBC_GET)
            {
                // Use of characteristic value attribute is no more busy
                p_bearer_info->char_busy_bf &= ~CO_BIT(type);
            }

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(GAF_CODE(ACC, TBC, cmd_code_idx), status, con_lid, bearer_lid, type, 0, 0);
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
__STATIC void acc_tbc_cb_gatt_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];
    // Bearer local index
    uint8_t bearer_lid = GETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID);
    // Command code index
    uint8_t cmd_code_idx = GETF(dummy, ACC_TBC_GATT_DUMMY_CODE);

    if (cmd_code_idx == GAF_CODE_IDX(ACC_TBC_DISCOVER))
    {
        // Continue the Discovery procedure
        acc_tbc_continue_discovery(p_con_info, status, bearer_lid);
    }
    else
    {
        do
        {
            // Type
            uint8_t type = GETF(dummy, ACC_TBC_GATT_DUMMY_TYPE);
            // Pointer to Bearer information structure
            acc_tbc_bearer_t* p_bearer_info = &p_con_info->p_bearer_info[bearer_lid];
            // Pointer to set of callback for communication with upper layer
            const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;

            if (cmd_code_idx == GAF_CODE_IDX(ACC_TBC_SET_CFG))
            {
                // Use of descriptor attribute is no more busy
                p_bearer_info->desc_busy_bf &= ~CO_BIT(type);

                if ((type == ACC_TB_CHAR_TYPE_CALL_CTL_PT)
                        && (status == GAF_ERR_NO_ERROR))
                {
                    // Retrieve if sending of notification has been enabled or not for Call
                    // Control Point characteristic
                    uint8_t enabled = GETB(p_bearer_info->status_bf,
                                           ACC_TBC_BEARER_STATUS_CP_NTF_ENABLING);

                    // Update status
                    SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_NTF, enabled);
                }
            }
            else
            {
                if (type == ACC_TB_CHAR_TYPE_CALL_CTL_PT)
                {
                    // Command complete event has been received
                    SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_CP_CMP_EVT_RX, 1);

                    // Continue write control point procedure
                    acc_tbc_continue_wr_cp(p_con_info, p_bearer_info, status);
                    break;
                }

                // Use of characteristic value attribute is no more busy
                p_bearer_info->char_busy_bf &= ~CO_BIT(type);
            }

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(GAF_CODE(ACC, TBC, cmd_code_idx), status, con_lid, bearer_lid, type, 0, 0);
        } while (0);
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
__STATIC void acc_tbc_cb_gatt_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                  uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];

    do
    {
        // Pointer to Bearer information structure
        acc_tbc_bearer_t* p_bearer_info = &p_con_info->p_bearer_info[p_con_info->nb_bearers];

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_START))
        {
            // Clear discovery error bit
            SETB(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_ERR, 0);

            // Check if Telephone Bearer Service instance are being discovered
            if (GETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_STATE)
                                                        == ACC_TBC_DISC_STATE_SEEK_TBS)
            {
                // A new service instance has been discovered
                if (p_con_info->nb_bearers != 0)
                {
                    if ((p_con_info->nb_tbs_max != 0)
                            && (p_con_info->nb_bearers == (p_con_info->nb_tbs_max + 1)))
                    {
                        // Ignore the new service
                        SETB(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_ERR, 1);
                        break;
                    }

                    // Need to stored information for one more instance
                    p_bearer_info = ke_malloc((p_con_info->nb_bearers + 1) * sizeof(acc_tbc_bearer_t),
                                              KE_MEM_ENV);

                    if (p_bearer_info != NULL)
                    {
                        // Copy information about the previously discovered services
                        memcpy(p_bearer_info, p_con_info->p_bearer_info,
                               p_con_info->nb_bearers * sizeof(acc_tbc_bearer_t));

                        // Replace the Bearer information structures
                        ke_free(p_con_info->p_bearer_info);
                        p_con_info->p_bearer_info = p_bearer_info;

                        // Get structure for the newly discovered service
                        p_bearer_info = &p_con_info->p_bearer_info[p_con_info->nb_bearers];

                        // Initialize information structure
                        memset(p_bearer_info, 0, sizeof(acc_tbc_bearer_t));
                        p_bearer_info->lid = p_con_info->nb_bearers;
                    }
                    else
                    {
                        SETB(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_ERR, 1);
                        break;
                    }
                }
            }

            // Keep start handle of the service
            p_bearer_info->tbs_info.svc_info.shdl = hdl;
        }

        if (GETB(p_con_info->status_bf, ACC_TBC_CON_STATUS_DISC_ERR))
        {
            break;
        }

        // Extract service content information
        prf_extract_svc_info(hdl, nb_att, p_atts,
                             ACC_TB_CHAR_TYPE_MAX, &acc_tbc_tbs_char[0], &p_bearer_info->tbs_info.char_info[0],
                             ACC_TB_DESC_TYPE_MAX, &acc_tbc_tbs_desc[0], &p_bearer_info->tbs_info.desc_info[0]);

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_END))
        {
            // Status
            uint16_t status;

            // Update service end handle
            p_bearer_info->tbs_info.svc_info.ehdl = hdl + nb_att - 1;

            // Check service content
            status = acc_tbc_check_svc(&p_bearer_info->tbs_info);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Pointer to set of callback for communication with upper layer
                const acc_tbc_cb_t* p_cb = p_tbc_env->p_cb;
                // UUID
                uint16_t uuid = (p_con_info->nb_bearers == 0)
                                ? GATT_SVC_GENERIC_TELEPHONE_BEARER : GATT_SVC_TELEPHONE_BEARER;

                // Update number of discovered instances
                p_con_info->nb_bearers++;

                // Inform upper layer about the found service instance
                p_cb->cb_bond_data(con_lid, p_bearer_info->lid, uuid, &p_bearer_info->tbs_info);
            }
        }
    } while (0);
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
__STATIC void acc_tbc_cb_gatt_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                      uint16_t offset, co_buf_t* p_buf)
{
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];
    // Bearer local index
    uint8_t bearer_lid = GETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID);
    // Command code index
    uint16_t cmd_code_idx = GETF(dummy, ACC_TBC_GATT_DUMMY_CODE);
    // Type
    uint8_t type = GETF(dummy, ACC_TBC_GATT_DUMMY_TYPE);
    // Pointer to Bearer information structure
    acc_tbc_bearer_t* p_bearer_info = &p_con_info->p_bearer_info[bearer_lid];
    // Status
    uint16_t status;

    if (cmd_code_idx == GAF_CODE_IDX(ACC_TBC_GET_CFG))
    {
        // Extract the received value
        status = acc_tbc_extract_cli_cfg(p_con_info->con_lid, p_bearer_info, p_buf, type);
    }
    else // if ((cmd_code_idx == GAF_CODE_IDX(ACC_TBC_GET)) || (cmd_code_idx == GAF_CODE_IDX(ACC_TBC_DISCOVER)))
    {
        // Extract the received value
        status = acc_tbc_extract_val(p_con_info->con_lid, p_bearer_info, p_buf, type);
    }

    if ((status != GAF_ERR_NO_ERROR)
            && !GETB(dummy, ACC_TBC_GATT_DUMMY_LOCAL_READ))
    {
        // Keep in mind that an error has been detected
        SETB(p_bearer_info->status_bf, ACC_TBC_BEARER_STATUS_READ_ERROR, 1);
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
__STATIC void acc_tbc_cb_gatt_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                          uint8_t event_type, bool complete, uint16_t hdl,
                                          co_buf_t* p_buf)
{
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info = p_tbc_env->p_con_info[con_lid];

    // Check that a notification has well been received
    if (event_type == GATT_NOTIFY)
    {
        // Bearer local index
        uint8_t bearer_lid;

        for (bearer_lid = 0; bearer_lid < p_con_info->nb_bearers; bearer_lid++)
        {
            // Pointer to Bearer information structure
            acc_tbc_bearer_t* p_bearer_info = &p_con_info->p_bearer_info[bearer_lid];

            if ((hdl >= p_bearer_info->tbs_info.svc_info.shdl)
                    && (hdl <= p_bearer_info->tbs_info.svc_info.ehdl))
            {
                // Characteristic type
                uint8_t char_type;

                for (char_type = 0; char_type < ACC_TB_CHAR_TYPE_MAX; char_type++)
                {
                    if ((char_type == ACC_TB_CHAR_TYPE_UCI)
                            || (char_type == ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV)
                            || (char_type == ACC_TB_CHAR_TYPE_CCID)
                            || (char_type == ACC_TB_CHAR_TYPE_CALL_CTL_PT_OPT_OPCODES))
                    {
                        continue;
                    }

                    if (hdl == p_bearer_info->tbs_info.char_info[char_type].val_hdl)
                    {
                        // Check if complete value has been received
                        if (complete == true)
                        {
                            // Extract the received value
                            acc_tbc_extract_val(p_con_info->con_lid, p_bearer_info,
                                                p_buf, char_type);
                        }
                        else
                        {
                            // Dummy value
                            uint16_t dummy = 0;

                            // Set dummy value
                            SETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID, bearer_lid);
                            SETF(dummy, ACC_TBC_GATT_DUMMY_TYPE, char_type);
                            SETF(dummy, ACC_TBC_GATT_DUMMY_CODE, GAF_CODE_IDX(ACC_TBC_GET));
                            SETB(dummy, ACC_TBC_GATT_DUMMY_LOCAL_READ, 1);

                            // Inform GATT that an attribute needs to be read
                            gatt_cli_read(con_lid, p_tbc_env->user_lid, dummy, hdl, 0, 0);
                        }
                        break;
                    }
                }

                break;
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
__STATIC void acc_tbc_cb_gatt_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                          uint16_t shdl, uint16_t ehdl)
{
    // TODO [LT]
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t acc_tbc_cb_gatt = {
    .cb_discover_cmp = acc_tbc_cb_gatt_discover_cmp,
    .cb_read_cmp = acc_tbc_cb_gatt_read_cmp,
    .cb_write_cmp = acc_tbc_cb_gatt_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = acc_tbc_cb_gatt_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = acc_tbc_cb_gatt_att_val,
    .cb_att_val_evt = acc_tbc_cb_gatt_att_val_evt,
    .cb_svc_changed = acc_tbc_cb_gatt_svc_changed,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void acc_tbc_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_tbc_env != NULL)
        {
            // Connection local index
            uint8_t con_lid;

            for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
            {
                // Free the Connection information structure
                acc_tbc_con_env_free(con_lid);
            }

            // Free the environment
            ke_free(p_tbc_env);
        }
    }

    // Reset pointer to environment
    p_tbc_env = NULL;
}

void acc_tbc_disconnect(uint8_t con_lid)
{
    if (p_tbc_env)
    {
        // Free the Connection information structure
        acc_tbc_con_env_free(con_lid);
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t acc_tbc_configure(const acc_tbc_cb_t* p_cb, uint16_t pref_mtu)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Telephone Bearer Client block is not already configured
    if (p_tbc_env == NULL)
    {
        // Check provided callback function
        if ((p_cb != NULL)
                && (p_cb->cb_cmp_evt != NULL)
                && (p_cb->cb_cfg != NULL)
                && (p_cb->cb_call_state != NULL)
                && (p_cb->cb_call_state_long != NULL)
                && (p_cb->cb_value_long != NULL)
                && (p_cb->cb_value != NULL)
                && (p_cb->cb_bond_data != NULL)
                && (p_cb->cb_svc_changed != NULL))
        {
            p_tbc_env = (acc_tbc_env_t*)ke_malloc(sizeof(acc_tbc_env_t), KE_MEM_ENV);

            if (p_tbc_env != NULL)
            {
                // Initialize Environment structure
                memset(p_tbc_env, 0, sizeof(acc_tbc_env_t));

                // Keep pointer to set of callback functions
                p_tbc_env->p_cb = p_cb;

                // Register as GATT User Client
                status = gatt_user_cli_register(co_max(L2CAP_COC_MTU_MIN, pref_mtu), 0, &acc_tbc_cb_gatt,
                                                &p_tbc_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_tbc_env);
                    p_tbc_env = NULL;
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

uint16_t acc_tbc_restore_bond_data(uint8_t con_lid, uint8_t nb_bearers, acc_tbc_tbs_info_t* p_tbs_info)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    if (p_tbc_env != NULL)
    {
        // Check provided parameters
        if ((con_lid < BLE_CONNECTION_MAX)
                && (nb_bearers != 0)
                && (p_tbs_info != NULL))
        {
            // Pointer to Connection information structure
            acc_tbc_con_t* p_con_info = NULL;
            // Pointer to Bearer information structure
            acc_tbc_bearer_t* p_bearer_info = NULL;

            do
            {
                // Bearer local index
                uint8_t bearer_lid;

                if (p_tbc_env->p_con_info[con_lid] != NULL)
                {
                    // Module is not already used for the connection
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAF_ERR_INVALID_CONNECTION;
                    break;
                }

                // Check content of provided services
                for (bearer_lid = 0; bearer_lid < nb_bearers; bearer_lid++)
                {
                    status = acc_tbc_check_svc(&p_tbs_info[bearer_lid]);

                    if (status != GAF_ERR_NO_ERROR)
                    {
                        break;
                    }
                }

                if (status != GAF_ERR_NO_ERROR)
                {
                    break;
                }

                // Allocate Connection information structure
                p_con_info = (acc_tbc_con_t*)ke_malloc(sizeof(acc_tbc_con_t), KE_MEM_ENV);
                // Allocate memory for one Bearer information structures
                p_bearer_info
                    = (acc_tbc_bearer_t*)ke_malloc(nb_bearers * sizeof(acc_tbc_bearer_t), KE_MEM_ENV);

                if ((p_con_info == NULL)
                        || (p_bearer_info == NULL))
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }

                // Fill the Connection information structure
                p_con_info->con_lid = con_lid;
                p_con_info->nb_bearers = nb_bearers;
                p_con_info->status_bf = 0;
                p_con_info->p_bearer_info = p_bearer_info;

                // Go to IDLE state for the connection
                SETF(p_con_info->status_bf, ACC_TBC_CON_STATUS_STATE, ACC_TBC_CON_STATE_IDLE);

                // Fill the Bearer information structures
                for (bearer_lid = 0; bearer_lid < p_con_info->nb_bearers; bearer_lid++)
                {
                    p_bearer_info = &p_con_info->p_bearer_info[bearer_lid];

                    // Keep provided service content
                    memcpy(&p_bearer_info->tbs_info, &p_tbs_info[bearer_lid], sizeof(acc_tbc_tbs_info_t));

                    // Register for reception of events
                    status = gatt_cli_event_register(con_lid, p_tbc_env->user_lid,
                                                     p_bearer_info->tbs_info.svc_info.shdl,
                                                     p_bearer_info->tbs_info.svc_info.ehdl);

                    if ((status != GAP_ERR_NO_ERROR)
                            && (bearer_lid != 0))
                    {
                        // Last local index
                        uint8_t last_lid = bearer_lid - 1;

                        for (bearer_lid = 0; bearer_lid < last_lid; bearer_lid++)
                        {
                            gatt_cli_event_unregister(con_lid, p_tbc_env->user_lid,
                                                      p_bearer_info->tbs_info.svc_info.shdl,
                                                      p_bearer_info->tbs_info.svc_info.ehdl);
                        }

                        break;
                    }
                }
            } while (0);

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the allocated structure
                if (p_con_info != NULL)
                {
                    ke_free(p_con_info);
                }

                if (p_bearer_info != NULL)
                {
                    ke_free(p_bearer_info);
                }
            }
            else
            {
                p_tbc_env->p_con_info[con_lid] = p_con_info;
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

uint16_t acc_tbc_discover(uint8_t con_lid, uint8_t nb_tbs_max)
{
    // Status
    uint16_t status;

    if (p_tbc_env != NULL)
    {
        // Check provided parameters
        if ((con_lid < BLE_CONNECTION_MAX)
                && (nb_tbs_max <= ACC_TBC_NB_TBS_MAX))
        {
            // Pointer to Connection information structure
            acc_tbc_con_t* p_con_info = NULL;
            // Pointer to Bearer information structure
            acc_tbc_bearer_t* p_bearer_info = NULL;

            do
            {
                // Service UUID
                uint16_t svc_uuid = GATT_SVC_GENERIC_TELEPHONE_BEARER;

                if (p_tbc_env->p_con_info[con_lid] != NULL)
                {
                    // Module is already used for the connection
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAF_ERR_INVALID_CONNECTION;
                    break;
                }

                // Allocate Connection information structure
                p_con_info = (acc_tbc_con_t*)ke_malloc(sizeof(acc_tbc_con_t), KE_MEM_ENV);
                // Allocate memory for one Bearer information structure
                p_bearer_info = (acc_tbc_bearer_t*)ke_malloc(sizeof(acc_tbc_bearer_t), KE_MEM_ENV);

                if ((p_con_info == NULL)
                        || (p_bearer_info == NULL))
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }

                // Start the discovery
                status = gatt_cli_discover_svc(con_lid, p_tbc_env->user_lid, 0,
                                               GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true, GATT_MIN_HDL,
                                               GATT_MAX_HDL, GATT_UUID_16, (uint8_t*)&svc_uuid);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Keep address of Connection information
                    p_tbc_env->p_con_info[con_lid] = p_con_info;

                    // Initialize Bearer information structure
                    memset(p_bearer_info, 0, sizeof(acc_tbc_bearer_t));

                    // Fill the Connection information structure
                    p_con_info->con_lid = con_lid;
                    p_con_info->nb_tbs_max = nb_tbs_max;
                    p_con_info->nb_bearers = 0;
                    p_con_info->status_bf = 0;
                    p_con_info->p_bearer_info = p_bearer_info;
                }
            } while (0);

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the allocated structures
                if (p_con_info != NULL)
                {
                    ke_free(p_con_info);
                }

                if (p_bearer_info != NULL)
                {
                    ke_free(p_bearer_info);
                }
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

uint16_t acc_tbc_get(uint8_t con_lid, uint8_t bearer_lid, uint8_t char_type)
{
    // Pointer to Bearer information structure
    acc_tbc_bearer_t* p_bearer_info;
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info;
    // Status
    uint16_t status = acc_tbc_get_con_env(con_lid, bearer_lid, &p_con_info, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type < ACC_TB_CHAR_TYPE_MAX)
                && (char_type != ACC_TB_CHAR_TYPE_CALL_CTL_PT)
                && (char_type != ACC_TB_CHAR_TYPE_TERM_REASON))
        {
            // Handle
            uint16_t hdl = p_bearer_info->tbs_info.char_info[char_type].val_hdl;

            // Check if indicated characteristic is supported
            if (hdl != GATT_INVALID_HDL)
            {
                // Check if indicated characteristic can be used
                if ((p_bearer_info->char_busy_bf & CO_BIT(char_type)) == 0)
                {
                    // Dummy value
                    uint16_t dummy = 0;

                    // Set dummy value
                    SETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID, bearer_lid);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_TYPE, char_type);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_CODE, GAF_CODE_IDX(ACC_TBC_GET));

                    // Inform GATT that an attribute needs to be read
                    status = gatt_cli_read(con_lid, p_tbc_env->user_lid, dummy, hdl, 0, 0);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Use of characteristic value attribute is busy
                        p_bearer_info->char_busy_bf |= CO_BIT(char_type);
                    }
                }
                else
                {
                    status = GAF_ERR_BUSY;
                }
            }
            else
            {
                status = GAF_ERR_PEER_NOT_SUPPORT;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_tbc_set_cfg(uint8_t con_lid, uint8_t bearer_lid, uint8_t char_type,
                         uint8_t enable)
{
    // Pointer to Bearer information structure
    acc_tbc_bearer_t* p_bearer_info;
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info;
    // Status
    uint16_t status = acc_tbc_get_con_env(con_lid, bearer_lid, &p_con_info, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type < ACC_TB_NTF_CHAR_TYPE_MAX)
                && (char_type != ACC_TB_CHAR_TYPE_TERM_REASON))
        {
            // Handle
            uint16_t hdl = p_bearer_info->tbs_info.desc_info[char_type].desc_hdl;

            // Check if sending of notifications is well supported for the indicated characteristic
            if (hdl != GATT_INVALID_HDL)
            {
                // Check if indicated descriptor can be used
                if ((p_bearer_info->desc_busy_bf & CO_BIT(char_type)) == 0)
                {
                    // Dummy value
                    uint16_t dummy = 0;
                    // Client configuration
                    uint16_t cli_cfg = co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND);

                    // Set dummy value
                    SETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID, bearer_lid);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_TYPE, char_type);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_CODE, GAF_CODE_IDX(ACC_TBC_SET_CFG));

                    // Inform GATT that an attribute needs to be written
                    status = prf_gatt_write(p_con_info->con_lid, p_tbc_env->user_lid, dummy, GATT_WRITE,
                                            hdl, sizeof(uint16_t), (uint8_t *)&cli_cfg);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Use of descriptor attribute is busy
                        p_bearer_info->desc_busy_bf |= CO_BIT(char_type);

                        if (char_type == ACC_TB_CHAR_TYPE_CALL_CTL_PT)
                        {
                            // Keep in mind if sending of notifications is being enabled or disabled
                            SETB(p_bearer_info->status_bf,
                                 ACC_TBC_BEARER_STATUS_CP_NTF_ENABLING, enable);
                        }
                    }
                }
                else
                {
                    status = GAF_ERR_BUSY;
                }
            }
            else
            {
                status = GAF_ERR_PEER_NOT_SUPPORT;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_tbc_get_cfg(uint8_t con_lid, uint8_t bearer_lid, uint8_t char_type)
{
    // Pointer to Bearer information structure
    acc_tbc_bearer_t* p_bearer_info;
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info;
    // Status
    uint16_t status = acc_tbc_get_con_env(con_lid, bearer_lid, &p_con_info, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (char_type < ACC_TB_NTF_CHAR_TYPE_MAX)
        {
            // Handle
            uint16_t hdl = p_bearer_info->tbs_info.desc_info[char_type].desc_hdl;

            // Check if sending of notifications is well supported for the indicated characteristic
            if (hdl != GATT_INVALID_HDL)
            {
                // Check if indicated descriptor can be used
                if ((p_bearer_info->desc_busy_bf & CO_BIT(char_type)) == 0)
                {
                    // Dummy value
                    uint16_t dummy = 0;

                    // Set dummy value
                    SETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID, bearer_lid);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_TYPE, char_type);
                    SETF(dummy, ACC_TBC_GATT_DUMMY_CODE, GAF_CODE_IDX(ACC_TBC_GET_CFG));

                    // Inform GATT that an attribute needs to be read
                    status = gatt_cli_read(con_lid, p_tbc_env->user_lid, dummy, hdl, 0, 0);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Use of descriptor attribute is busy
                        p_bearer_info->desc_busy_bf |= CO_BIT(char_type);
                    }
                }
                else
                {
                    status = GAF_ERR_BUSY;
                }
            }
            else
            {
                status = GAF_ERR_PEER_NOT_SUPPORT;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_tbc_set_report_intv(uint8_t con_lid, uint8_t bearer_lid, uint8_t reliable,
                                 uint8_t sign_strength_intv_s)
{
    // Pointer to Bearer information structure
    acc_tbc_bearer_t* p_bearer_info;
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info;
    // Status
    uint16_t status = acc_tbc_get_con_env(con_lid, bearer_lid, &p_con_info, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Handle
        uint16_t hdl = p_bearer_info->tbs_info.char_info[ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV].val_hdl;

        // Check if sending of notifications is well supported for the indicated characteristic
        if (hdl != GATT_INVALID_HDL)
        {
            // Check if indicated characteristic can be used
            if ((p_bearer_info->char_busy_bf & CO_BIT(ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV)) == 0)
            {
                // Dummy value
                uint16_t dummy = 0;

                // Set dummy value
                SETF(dummy, ACC_TBC_GATT_DUMMY_BEARER_LID, bearer_lid);
                SETF(dummy, ACC_TBC_GATT_DUMMY_TYPE, ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV);
                SETF(dummy, ACC_TBC_GATT_DUMMY_CODE, GAF_CODE_IDX(ACC_TBC_SET_REPORT_INTV));

                // Inform GATT that an attribute needs to be written
                status = prf_gatt_write(p_con_info->con_lid, p_tbc_env->user_lid, dummy,
                                        (reliable) ? GATT_WRITE : GATT_WRITE_NO_RESP,
                                        hdl, sizeof(uint8_t), &sign_strength_intv_s);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Use of characteristic attribute is busy
                    p_bearer_info->char_busy_bf |= CO_BIT(ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV);
                }
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_PEER_NOT_SUPPORT;
        }
    }

    return (status);
}

uint16_t acc_tbc_call_outgoing(uint8_t con_lid, uint8_t bearer_lid, uint8_t reliable,
                               uint8_t uri_len, uint8_t* p_uri)
{
    // Pointer to Bearer information structure
    acc_tbc_bearer_t* p_bearer_info;
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info;
    // Status
    uint16_t status = acc_tbc_get_con_env(con_lid, bearer_lid, &p_con_info, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (!((uri_len != 0) && (p_uri == NULL))
                && (uri_len <= ACC_TB_URI_MAX_LEN))
        {
            // Check if indicated characteristic can be used
            if (((p_bearer_info->char_busy_bf & CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT)) == 0)
                    && ((p_bearer_info->desc_busy_bf & CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT)) == 0))
            {
                // Pointer to Buffer
                co_buf_t* p_buf;

                // Allocate a Buffer
                status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN,
                                      ACC_TB_CP_MIN_LEN + uri_len, GATT_BUFFER_TAIL_LEN);

                if (status == CO_BUF_ERR_NO_ERROR)
                {
                    // Pointer to Buffer Data part
                    uint8_t* p_data = co_buf_data(p_buf);

                    // Fill the buffer
                    *(p_data + ACC_TB_CP_OPCODE_POS) = ACC_TB_OPCODE_ORIGINATE;
                    memcpy(p_data + ACC_TB_CP_URI_POS, p_uri, uri_len);

                    // Write the Call Control Point characteristic
                    status = acc_tbc_write_cp(p_buf, p_bearer_info, con_lid, ACC_TB_OPCODE_ORIGINATE,
                                              0, reliable);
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

uint16_t acc_tbc_call_action(uint8_t con_lid, uint8_t bearer_lid, uint8_t reliable,
                             uint8_t call_id, uint8_t opcode)
{
    // Pointer to Bearer information structure
    acc_tbc_bearer_t* p_bearer_info;
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info;
    // Status
    uint16_t status = acc_tbc_get_con_env(con_lid, bearer_lid, &p_con_info, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((opcode < ACC_TB_OPCODE_MAX)
                && (opcode != ACC_TB_OPCODE_ORIGINATE)
                && (opcode != ACC_TB_OPCODE_JOIN)
                && (call_id != 0))
        {
            // Check if indicated characteristic can be used
            if (((p_bearer_info->char_busy_bf & CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT)) == 0)
                    && ((p_bearer_info->desc_busy_bf & CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT)) == 0))
            {
                // Pointer to Buffer
                co_buf_t* p_buf;

                // Allocate a Buffer
                status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN,
                                      ACC_TB_CP_CALL_ID_LEN, GATT_BUFFER_TAIL_LEN);

                if (status == CO_BUF_ERR_NO_ERROR)
                {
                    // Pointer to Buffer Data part
                    uint8_t* p_data = co_buf_data(p_buf);

                    // Fill the buffer
                    *(p_data + ACC_TB_CP_OPCODE_POS) = opcode;
                    *(p_data + ACC_TB_CP_CALL_ID_POS) = call_id;

                    // Write the Call Control Point characteristic
                    status = acc_tbc_write_cp(p_buf, p_bearer_info, con_lid, opcode,
                                              call_id, reliable);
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

uint16_t acc_tbc_call_join(uint8_t con_lid, uint8_t bearer_lid, uint8_t reliable,
                           uint8_t nb_calls, uint8_t* p_call_ids)
{
    // Pointer to Bearer information structure
    acc_tbc_bearer_t* p_bearer_info;
    // Pointer to Connection information structure
    acc_tbc_con_t* p_con_info;
    // Status
    uint16_t status = acc_tbc_get_con_env(con_lid, bearer_lid, &p_con_info, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((nb_calls >= ACC_TB_JOIN_NB_CALL_MIN)
                && (p_call_ids != NULL))
        {
            // Check if indicated characteristic can be used
            if (((p_bearer_info->char_busy_bf & CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT)) == 0)
                    && ((p_bearer_info->desc_busy_bf & CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT)) == 0))
            {
                // Pointer to Buffer
                co_buf_t* p_buf;

                // Allocate a Buffer
                status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN,
                                      ACC_TB_CP_MIN_LEN + nb_calls, GATT_BUFFER_TAIL_LEN);

                if (status == CO_BUF_ERR_NO_ERROR)
                {
                    // Pointer to Buffer Data part
                    uint8_t* p_data = co_buf_data(p_buf);

                    // Fill the buffer
                    *(p_data + ACC_TB_CP_OPCODE_POS) = ACC_TB_OPCODE_JOIN;
                    memcpy(p_data + ACC_TB_CP_CALL_ID_POS, p_call_ids, nb_calls);

                    // Write the Call Control Point characteristic
                    status = acc_tbc_write_cp(p_buf, p_bearer_info, con_lid, ACC_TB_OPCODE_JOIN,
                                              p_call_ids[0], reliable);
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

#endif //(GAF_ACC_TBC)

/// @} ACC_TBC
