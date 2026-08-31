/**
 ****************************************************************************************
 *
 * @file arc_vcc.c
 *
 * @brief Audio Rendering Control - Volume Control Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_VCC Audio Rendering Control - Volume Control Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_vcc.h"         // Volume Control Definitions

#if (GAF_ARC_VCC)

#include "gaf_int.h"         // Generic Audio Internal Definitions

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// States for a connection
enum arc_vcc_con_state
{
    /// Discovering
    ARC_VCC_CON_STATE_DISCOVERING = 0,
    /// Ready
    ARC_VCC_CON_STATE_READY,
    /// Busy
    ARC_VCC_CON_STATE_BUSY,
};

/// Discovery state
enum arc_vcc_disc_state
{
    /// Discovering service
    ARC_VCC_DISC_STATE_SVC = 0,
    /// Read characteristic value
    ARC_VCC_DISC_STATE_READ,
    /// Enable sending of notifications
    ARC_VCC_DISC_STATE_NTF,
};

/// Connection status bit field meaning
enum arc_vcc_con_status_bf
{
    /// State
    ARC_VCC_CON_STATUS_STATE_LSB = 0,
    ARC_VCC_CON_STATUS_STATE_MASK = 0x03,

    /// Discovery state
    ARC_VCC_CON_STATUS_DISC_STATE_LSB = 2,
    ARC_VCC_CON_STATUS_DISC_STATE_MASK = 0x0C,

    /// Indicate if an error has been detected in a read value
    ARC_VCC_CON_STATUS_READ_ERROR_POS = 6,
    ARC_VCC_CON_STATUS_READ_ERROR_BIT = CO_BIT(ARC_VCC_CON_STATUS_READ_ERROR_POS),

    /// Indicate if Change Counter is known
    ARC_VCC_CON_STATUS_CHANGE_CNT_POS = 7,
    ARC_VCC_CON_STATUS_CHANGE_CNT_BIT = CO_BIT(ARC_VCC_CON_STATUS_CHANGE_CNT_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Structure containing information for handling of ARC_VCC_CONTROL command
typedef struct arc_vcc_ctrl_param
{
    /// Remaining number of attempts
    uint8_t rem_nb_attempts;
    /// Opcode
    uint8_t opcode;
    /// Absolute Volume Setting
    uint8_t abs_volume;
} arc_vcc_ctrl_param_t;

/// Connection information structure
typedef struct arc_vcc_con
{
    /// Rendering of Volume Control Service discovered in peer device database
    arc_vcc_vcs_t vcs_info;
    /// Information for handling of ARC_VCC_CONTROL command
    arc_vcc_ctrl_param_t ctrl_param;
    /// Pointer to buffer used
    /// Command code of command currently handled
    uint16_t cmd_code;
    /// Change Counter
    uint8_t change_cnt;
    /// Status bit field (@see enum arc_vcc_con_status_bf)
    uint8_t status_bf;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
} arc_vcc_con_t;

/// Volume Control Client environment structure
typedef struct arc_vcc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const arc_vcc_cb_t* p_cb_set;
    /// Pointer to per-connection environments
    arc_vcc_con_t* p_con_info[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
} arc_vcc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Volume Control Client environment
__STATIC arc_vcc_env_t* p_vcc_env;

/// State machine used to retrieve Volume Control Service characteristics information
__STATIC const prf_char_def_t arc_vcc_vcs_char[ARC_VC_CHAR_TYPE_MAX] =
{
    /// Volume State characteristic
    [ARC_VC_CHAR_TYPE_STATE] = {GATT_CHAR_VOLUME_STATE, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Volume Control Point characteristic
    [ARC_VC_CHAR_TYPE_CP] = {GATT_CHAR_VOLUME_CP, ATT_REQ(PRES, MAND),  PROP(WR)},
    /// Volume Flags characteristic
    [ARC_VC_CHAR_TYPE_FLAGS] = {GATT_CHAR_VOLUME_FLAGS, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
};

/// State machine used to retrieve Volume Control Service descriptors information
__STATIC const prf_desc_def_t arc_vcc_vcs_desc[ARC_VC_DESC_TYPE_MAX] =
{
    /// Volume State client characteristic configuration descriptor
    [ARC_VC_DESC_TYPE_CCC_STATE] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ARC_VC_CHAR_TYPE_STATE},
    /// Volume Flags client characteristic configuration descriptor
    [ARC_VC_DESC_TYPE_CCC_FLAGS] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ARC_VC_CHAR_TYPE_FLAGS},
};

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

void arc_vcc_disconnect(uint8_t con_lid);

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Allocate, prepare a buffer and start a write procedure for Client Characteristic Configuration descriptor
 * of either Volume State or Volume Flags characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] char_type          Characteristic type
 * @param[in] enable             Indicate if sending of notifications must be enabled or not
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcc_write_cli_cfg(arc_vcc_con_t* p_con_info, uint8_t char_type,  uint8_t enable)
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
        // Dummy parameter for GATT
        uint16_t dummy = char_type;
        // Handle
        uint16_t hdl = p_con_info->vcs_info.desc_info[char_type].desc_hdl;

        // Fill the buffer
        co_write16p(p_data, co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND));

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_vcc_env->user_lid, dummy, GATT_WRITE, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the connection
            SETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE, ARC_VCC_CON_STATE_BUSY);
        }
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate, prepare a buffer and start a write procedure for Volume Control Point characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcc_write_cp(arc_vcc_con_t* p_con_info)
{
    // Status
    uint16_t status;
    // Buffer provided to GATT
    co_buf_t* p_buf;
    // Data length
    uint16_t data_len = (p_con_info->ctrl_param.opcode == ARC_VC_OPCODE_VOL_SET_ABS)
                                                                            ? ARC_VC_CP_LEN_MAX : ARC_VC_CP_LEN_MIN;

    // Allocate a buffer
    if (prf_buf_alloc(&p_buf, data_len) == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Dummy parameter provided to GATT
        uint16_t dummy = ARC_VC_CHAR_TYPE_CP;
        // Handle
        uint16_t hdl = p_con_info->vcs_info.char_info[ARC_VC_CHAR_TYPE_CP].val_hdl;

        // Fill the buffer
        *(p_data + ARC_VC_CP_POS_OPCODE) = p_con_info->ctrl_param.opcode;
        *(p_data + ARC_VC_CP_POS_CHANGE_CNT) = p_con_info->change_cnt;

        if (p_con_info->ctrl_param.opcode == ARC_VC_OPCODE_VOL_SET_ABS)
        {
            *(p_data + ARC_VC_CP_POS_SETTING) = p_con_info->ctrl_param.abs_volume;
        }

        // Decrease remaining number of attempts if needed
        if (p_con_info->ctrl_param.rem_nb_attempts != 0)
        {
            p_con_info->ctrl_param.rem_nb_attempts--;
        }

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_vcc_env->user_lid, dummy, GATT_WRITE, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            SETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE, ARC_VCC_CON_STATE_BUSY);
        }
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Initiate a read procedure for Client Characteristic Configuration descriptor for either Volume State
 * characteristic or Volume Flags characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] char_type          Characteristic type
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcc_read_cli_cfg(arc_vcc_con_t* p_con_info, uint8_t char_type)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_con_info->vcs_info.desc_info[char_type].desc_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = char_type;

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_vcc_env->user_lid, dummy, hdl, 0, 0);

    if (status == GAF_ERR_NO_ERROR)
    {
        SETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE, ARC_VCC_CON_STATE_BUSY);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Initiate a read procedure for either Volume State characteristic or Volume Flags characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] char_type      Characteristic type
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcc_read(arc_vcc_con_t* p_con_info, uint8_t char_type)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_con_info->vcs_info.char_info[char_type].val_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = char_type;

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_vcc_env->user_lid, dummy, hdl, 0, 0);

    if (status == GAF_ERR_NO_ERROR)
    {
        SETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE, ARC_VCC_CON_STATE_BUSY);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Client Characteristic Configuration descriptor for
 * either Volume State or Volume Flags characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] p_buf              Pointer to Buffer structure
 * @param[in] char_type          Characteristic type
 ****************************************************************************************
 */
__STATIC void arc_vcc_extract_cli_cfg(arc_vcc_con_t* p_con_info, co_buf_t* p_buf, uint8_t char_type)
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
                // Inform the upper layer about the received value
                p_vcc_env->p_cb_set->cb_cfg(p_con_info->con_lid, char_type,
                                            (cli_cfg_val == PRF_CLI_START_NTF) ? true : false);
                break;
            }
        }

        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_READ_ERROR, 1);
    } while (0);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Volume State characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_buf          Pointer to Buffer structure
 * @param[in] event          Indicate if value has been receive through a notification or through the read procedure
 ****************************************************************************************
 */
__STATIC void arc_vcc_extract_state(arc_vcc_con_t* p_con_info, co_buf_t* p_buf, bool event)
{
    // Check length of received data
    if (p_buf->data_len == ARC_VC_STATE_LEN)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Volume setting, mute and change counter
        uint8_t volume = *(p_data + ARC_VC_STATE_POS_SETTING);
        uint8_t mute = *(p_data + ARC_VC_STATE_POS_MUTE);
        uint8_t change_cnt = *(p_data + ARC_VC_STATE_POS_CHANGE_CNT);

        // Keep the received Change Counter value
        p_con_info->change_cnt = change_cnt;

        // Change counter is now known
        SETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_CHANGE_CNT, 1);

        if (event || (p_con_info->cmd_code == ARC_VCC_GET))
        {
            // Inform the upper layer about the received value
            p_vcc_env->p_cb_set->cb_volume(p_con_info->con_lid, volume, mute);
        }
    }
    else if (!event)
    {
        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_READ_ERROR, 1);
    }
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Volume Flags characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_buf          Pointer to Buffer structure
 * @param[in] event          Indicate if value has been receive through a notification or through the read procedure
 ****************************************************************************************
 */
__STATIC void arc_vcc_extract_flags(arc_vcc_con_t* p_con_info, co_buf_t* p_buf, bool event)
{
    // Check length of received data
    if (p_buf->data_len == ARC_VC_FLAGS_LEN)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Volume Flags value
        uint8_t flags = *(p_data + ARC_VC_FLAGS_POS_FLAGS);

        // Inform the upper layer about the received value
        p_vcc_env->p_cb_set->cb_flags(p_con_info->con_lid, flags);
    }
    else if (!event)
    {
        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_READ_ERROR, 1);
    }
}

/**
 ****************************************************************************************
 * @brief Check that Volume Control Service content is valid
 *
 * @param[in] p_vcs_info       Pointer to Volume Control Service content description structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcc_check_svc(arc_vcc_vcs_t* p_vcs_info)
{
    // Status
    uint16_t status;

    if ((p_vcs_info->svc_info.shdl != GATT_INVALID_HDL)
            && (p_vcs_info->svc_info.ehdl != GATT_INVALID_HDL)
            && (p_vcs_info->svc_info.shdl < p_vcs_info->svc_info.ehdl))
    {
        // Check provided service information
        status = prf_check_svc_validity(ARC_VC_CHAR_TYPE_MAX, &p_vcs_info->char_info[0], &arc_vcc_vcs_char[0],
                                        ARC_VC_DESC_TYPE_MAX, &p_vcs_info->desc_info[0], &arc_vcc_vcs_desc[0]);
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check if a received command can be handled
 *
 * @param[in] con_lid        Connection local index
 * @param[out] pp_con_info   Pointer at which pointer to Connection information structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcc_check_command(uint8_t con_lid, arc_vcc_con_t** pp_con_info)
{
    // Status
    uint16_t status;

    // Check that module has been initialized
    if (p_vcc_env && p_vcc_env->p_cb_set)
    {
        // Check provided connection index
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Get pointer to environment for the indicated connection
            arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

            // Check if command can be performed for the indicated connection
            if (p_con_info)
            {
                if (GETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE) == ARC_VCC_CON_STATE_READY)
                {
                    // Return the connection environment
                    *pp_con_info = p_con_info;

                    // Command can be handled now
                    status = GAF_ERR_NO_ERROR;
                }
                else
                {
                    status = GAF_ERR_BUSY;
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
 * @brief Check if Volume Control Client can be enabled for a connection
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcc_check_enable(uint8_t con_lid)
{
    // Status
    uint16_t status;

    // Check that Volume Control Client module has been configured
    if (p_vcc_env)
    {
        // Check that connection is well established
        status = gaf_check_con_lid(con_lid);

        // Check that connection is well established
        if (status == GAF_ERR_NO_ERROR)
        {
            // Get pointer to environment for the indicated connection
            arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

            // Check that module is not already enabled for this connection
            if (!p_con_info)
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
__STATIC void arc_vcc_gatt_cb_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                           uint16_t status)
{
    // Pointer to Connection information structure
    arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE) == ARC_VCC_CON_STATE_DISCOVERING))
    {
        // Pointer to Service content description structure
        arc_vcc_vcs_t* p_vcs_info = &p_con_info->vcs_info;
        // Pointer to set of callback functions for communication with upper layer
        const arc_vcc_cb_t* p_cb = p_vcc_env->p_cb_set;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check content of service
            status = arc_vcc_check_svc(p_vcs_info);
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to READY state for the connection
            SETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE, ARC_VCC_CON_STATE_READY);

            // Register for reception of events
            gatt_cli_event_register(con_lid, p_vcc_env->user_lid, p_vcs_info->svc_info.shdl,
                                    p_vcs_info->svc_info.ehdl);

            // Inform upper layer about content of service
            p_cb->cb_bond_data(con_lid, &p_con_info->vcs_info);
        }
        else
        {
            // Free the allocated connection environment
            ke_free(p_con_info);
            p_vcc_env->p_con_info[con_lid] = NULL;
        }

        // Inform upper layer about command handling completion
        p_cb->cb_cmp_evt(ARC_VCC_DISCOVER, status, con_lid, 0);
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
__STATIC void arc_vcc_gatt_cb_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE) == ARC_VCC_CON_STATE_BUSY))
    {
        do
        {
            // Characteristic type or notification-capable characteristic type
            uint8_t char_type = (uint8_t)dummy;

            // Go back to READY state for the connection
            SETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE, ARC_VCC_CON_STATE_READY);

            if (status == GAF_ERR_NO_ERROR)
            {
                    if (GETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_READ_ERROR))
                    {
                        status = GAF_ERR_READ_ERROR;
                    }
                    else if (p_con_info->cmd_code == ARC_VCC_CONTROL)
                    {
                        // Check that Change Counter value has well been retrieved
                        if (GETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_CHANGE_CNT))
                        {
                            // Write Volume Control Point characteristic
                            status = arc_vcc_write_cp(p_con_info);
                            break;
                        }
                        else
                        {
                            status = GAF_ERR_FAILED;
                        }
                    }
            }

            // Clear read error bit
            SETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_READ_ERROR, 0);

            // Inform upper layer about command handling completion
            p_vcc_env->p_cb_set->cb_cmp_evt(p_con_info->cmd_code, status, con_lid, char_type);
        } while (0);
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
__STATIC void arc_vcc_gatt_cb_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE) == ARC_VCC_CON_STATE_BUSY))
    {
        // Go back to READY state for the connection
        SETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE, ARC_VCC_CON_STATE_READY);

        do
        {
            // Additional parameter for command complete event
            uint8_t param;

            if (p_con_info->cmd_code == ARC_VCC_CONTROL)
            {
                if (status == GAF_ERR_NO_ERROR)
                {
                    // Increase Change Counter
                    p_con_info->change_cnt++;
                }
                else if (status == ARC_VC_ERR_INVALID_CHANGE_CNT)
                {
                    // Consider that the Change Counter value is no more known
                    SETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_CHANGE_CNT, 0);

                    // Check if remaining attempts are allowed
                    if (p_con_info->ctrl_param.rem_nb_attempts)
                    {
                        // Read the Volume State characteristic in order to read the current
                        // Change Counter value
                        status = arc_vcc_read(p_con_info, ARC_VC_CHAR_TYPE_STATE);

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            break;
                        }
                    }
                }

                // Additional parameter is the operation code
                param = p_con_info->ctrl_param.opcode;
            }
            else
            {
                // Additional parameter is the notification-capable characteristic type
                param = (uint8_t)dummy;
            }

            // Inform upper layer about command completion
            p_vcc_env->p_cb_set->cb_cmp_evt(p_con_info->cmd_code, status, con_lid, param);
        } while (0);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when content of a full service has been discovered in a peer device database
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
__STATIC void arc_vcc_gatt_cb_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint8_t disc_info,
                                  uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Check that environment still exists for this connection
    arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

    // Also check that reception of service information was expected
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE) == ARC_VCC_CON_STATE_DISCOVERING))
    {
        #if (GAF_ARC_AICC || GAF_ARC_VOCC)
        // Counter
        uint8_t cnt;
        // Pointer to set of callback functions for communication with upper layer
        const arc_vcc_cb_t* p_cb = p_vcc_env->p_cb_set;
        #endif // (GAF_ARC_AICC || GAF_ARC_VOCC)

        if ((disc_info == GATT_SVC_CMPLT)
                        || (disc_info == GATT_SVC_START))
        {
            // Keep start handle
            p_con_info->vcs_info.svc_info.shdl = hdl;
        }

        // Extract service content information
        prf_extract_svc_info(hdl, nb_att, p_atts,
                             ARC_VC_CHAR_TYPE_MAX, &arc_vcc_vcs_char[0], &p_con_info->vcs_info.char_info[0],
                             ARC_VC_DESC_TYPE_MAX, &arc_vcc_vcs_desc[0], &p_con_info->vcs_info.desc_info[0]);

        #if (GAF_ARC_AICC || GAF_ARC_VOCC)
        // Seek for included Audio Input Control Service or Volume Offset Control Service
        for (cnt = 0; cnt < nb_att; cnt++)
        {
            gatt_svc_att_t* p_att = (gatt_svc_att_t*)&p_atts[cnt];

            if (p_att->att_type == GATT_ATT_INCL_SVC)
            {
                if (p_att->info.svc.start_hdl < p_att->info.svc.end_hdl)
                {
                    // UUID
                    uint16_t uuid;

                    do
                    {
                        if (gatt_uuid16_comp(&p_att->uuid[0], p_att->uuid_type, GATT_SVC_AUDIO_INPUT_CONTROL))
                        {
                            uuid = GATT_SVC_AUDIO_INPUT_CONTROL;
                        }
                        else if (gatt_uuid16_comp(&p_att->uuid[0], p_att->uuid_type, GATT_SVC_VOLUME_OFFSET_CONTROL))
                        {
                            uuid = GATT_SVC_VOLUME_OFFSET_CONTROL;
                        }
                        else
                        {
                            break;
                        }

                        // Inform upper layer about the found service instance
                        p_cb->cb_included_svc(con_lid, uuid, p_att->info.svc.start_hdl, p_att->info.svc.end_hdl);
                    } while (0);
                }
            }
        }
        #endif //(GAF_ARC_AICC || GAF_ARC_VOCC)

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_END))
        {
            // Keep end handle
            p_con_info->vcs_info.svc_info.ehdl = hdl + nb_att - 1;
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
__STATIC void arc_vcc_gatt_cb_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                      uint16_t offset, co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

    // Also check that reception of attribute value is expected
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE) == ARC_VCC_CON_STATE_BUSY))
    {
        if (p_con_info->cmd_code == ARC_VCC_GET_CFG)
        {
            // Characteristic type
            uint8_t char_type = (uint8_t)dummy;

            // Client Characteristic Configuration descriptor
            arc_vcc_extract_cli_cfg(p_con_info, p_buf, char_type);
        }
        else // if ((p_con_info->cmd_code == ARC_VCC_GET) || (p_con_info->cmd_code == ARC_VCC_CONTROL))
        {
            // Characteristic type
            uint8_t char_type = (uint8_t)dummy;

            if (char_type == ARC_VC_CHAR_TYPE_STATE)
            {
                // Volume State characteristic
                arc_vcc_extract_state(p_con_info, p_buf, false);
            }
            else // if (char_type == ARC_VC_CHAR_TYPE_FLAGS)
            {
                // Volume Flags characteristic
                arc_vcc_extract_flags(p_con_info, p_buf, false);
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
__STATIC void arc_vcc_gatt_cb_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                          uint8_t event_type, bool complete, uint16_t hdl,
                                          co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

    // Also check that connection state is correct and that a notification has well been received
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE) >= ARC_VCC_CON_STATE_READY)
            && (event_type == GATT_NOTIFY))
    {
        if (hdl == p_con_info->vcs_info.char_info[ARC_VC_CHAR_TYPE_STATE].val_hdl)
        {
            // Volume State characteristic
            arc_vcc_extract_state(p_con_info, p_buf, true);
        }
        else if (hdl == p_con_info->vcs_info.char_info[ARC_VC_CHAR_TYPE_FLAGS].val_hdl)
        {
            // Volume Flags characteristic
            arc_vcc_extract_flags(p_con_info, p_buf, true);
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
__STATIC void arc_vcc_gatt_cb_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                          uint16_t shdl, uint16_t ehdl)
{
    do
    {
        // Check that environment for the indicated connection exists
        arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

        if (!p_con_info)
        {
            break;
        }

        if ((GETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE) == ARC_VCC_CON_STATE_DISCOVERING))
        {
            // Discovery is in progress, cancel it
            gatt_cli_discover_cancel(con_lid, p_vcc_env->user_lid, 0);
        }
        else if ((p_con_info->vcs_info.svc_info.shdl >= shdl)
                    && (p_con_info->vcs_info.svc_info.shdl <= ehdl))
        {
            // Volume Control Service is in the indicating range, unregister from reception of events
            gatt_cli_event_unregister(con_lid, p_vcc_env->user_lid, p_con_info->vcs_info.svc_info.shdl,
                                      p_con_info->vcs_info.svc_info.ehdl);
        }
        else
        {
            break;
        }

        // Act as if a disconnection had occured on the link
        arc_vcc_disconnect(con_lid);
    } while (0);
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t arc_vcc_gatt_cb = {
    .cb_discover_cmp = arc_vcc_gatt_cb_discover_cmp,
    .cb_read_cmp = arc_vcc_gatt_cb_read_cmp,
    .cb_write_cmp = arc_vcc_gatt_cb_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = arc_vcc_gatt_cb_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = arc_vcc_gatt_cb_att_val,
    .cb_att_val_evt = arc_vcc_gatt_cb_att_val_evt,
    .cb_svc_changed = arc_vcc_gatt_cb_svc_changed,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void arc_vcc_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_vcc_env)
        {
            // Counter
            uint8_t cnt;

            for (cnt = 0; cnt < BLE_CONNECTION_MAX; cnt++)
            {
                // Get pointer to environment for the connection
                arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[cnt];

                if (p_con_info)
                {
                    // Free the connection environment
                    ke_free(p_con_info);
                }
            }

            // Free the environment
            ke_free(p_vcc_env);
        }
    }

    // Reset pointer to environment
    p_vcc_env = NULL;
}

void arc_vcc_disconnect(uint8_t con_lid)
{
    if (p_vcc_env)
    {
        // Get pointer to environment for the indicated connection
        arc_vcc_con_t* p_con_info = p_vcc_env->p_con_info[con_lid];

        // Check if command can be performed for the indicated connection
        if (p_con_info)
        {
            // Free the environment
            ke_free(p_con_info);
            p_vcc_env->p_con_info[con_lid] = NULL;
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t arc_vcc_configure(const arc_vcc_cb_t* p_cb)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Volume Control Client block is not already configured
    if (!p_vcc_env)
    {
        // Check provided callback function
        if (p_cb->cb_cmp_evt
                && p_cb->cb_cfg
                && p_cb->cb_volume
                && p_cb->cb_flags
                #if (GAF_ARC_AICC || GAF_ARC_VOCC)
                && p_cb->cb_included_svc
                #endif //(GAF_ARC_AICC || GAF_ARC_VOCC)
                && p_cb->cb_bond_data
                && (p_cb->cb_svc_changed != NULL))
        {
            p_vcc_env = (arc_vcc_env_t*)ke_malloc(sizeof(arc_vcc_env_t), KE_MEM_ENV);

            if (p_vcc_env)
            {
                // Initialize environment
                memset(p_vcc_env, 0, sizeof(arc_vcc_env_t));

                // Keep pointer to set of callback functions
                p_vcc_env->p_cb_set = p_cb;

                // Register as GATT User Client
                status = gatt_user_cli_register(L2CAP_LE_MTU_MIN, 0, &arc_vcc_gatt_cb, &p_vcc_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_vcc_env);
                    p_vcc_env = NULL;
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

uint16_t arc_vcc_discover(uint8_t con_lid)
{
    // Check if module can be enabled for the indicated connection
    uint16_t status = arc_vcc_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Connection information structure
        arc_vcc_con_t* p_con_info = (arc_vcc_con_t*)ke_malloc(sizeof(arc_vcc_con_t), KE_MEM_ENV);

        if (p_con_info)
        {
            // Service UUID
            uint16_t uuid = GATT_SVC_VOLUME_CONTROL;

            // Start discovery of Volume Control Service in peer device database
            status = gatt_cli_discover_svc(con_lid, p_vcc_env->user_lid, 0, GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true,
                                           0x0001, 0xFFFF, GATT_UUID_16, (const uint8_t*)&uuid);

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the allocated environment
                ke_free(p_con_info);
            }
            else
            {
                // Initialize connection environment content
                memset(p_con_info, 0, sizeof(arc_vcc_con_t));
                p_con_info->con_lid = con_lid;

                // Keep pointer to allocated environment
                p_vcc_env->p_con_info[con_lid] = p_con_info;
            }
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }
    }

    return (status);
}

uint16_t arc_vcc_restore_bond_data(uint8_t con_lid, arc_vcc_vcs_t* p_vcs_info)
{
    // Check if module can be enabled for the indicated connection
    uint16_t status = arc_vcc_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided service information
        status = arc_vcc_check_svc(p_vcs_info);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Allocate an environment for the connection
            arc_vcc_con_t* p_con_info
                    = (arc_vcc_con_t*)ke_malloc(sizeof(arc_vcc_con_t), KE_MEM_ENV);

            if (p_con_info)
            {
                // Register for reception of events
                status = gatt_cli_event_register(con_lid, p_vcc_env->user_lid,
                                                 p_vcs_info->svc_info.shdl,
                                                 p_vcs_info->svc_info.ehdl);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Initialize connection environment content
                    p_con_info->con_lid = con_lid;
                    SETF(p_con_info->status_bf, ARC_VCC_CON_STATUS_STATE, ARC_VCC_CON_STATE_READY);

                    // Keep provided service information
                    memcpy(&p_con_info->vcs_info, p_vcs_info, sizeof(arc_vcc_vcs_t));

                    // Keep address of allocated structure
                    p_vcc_env->p_con_info[con_lid] = p_con_info;
                }
                else
                {
                    // Free the allocated environment
                    ke_free(p_con_info);
                }
            }
            else
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
            }
        }
    }

    return (status);
}

uint16_t arc_vcc_control(uint8_t con_lid, uint8_t opcode, uint8_t volume)
{
    // Pointer to Connection information structure
    arc_vcc_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = arc_vcc_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided operation code
        if (opcode < ARC_VC_OPCODE_MAX)
        {
            // Keep provided parameters in mind
            p_con_info->ctrl_param.opcode = opcode;
            p_con_info->ctrl_param.abs_volume = volume;
            p_con_info->ctrl_param.rem_nb_attempts = 2;

            // Keep command code
            p_con_info->cmd_code = ARC_VCC_CONTROL;

            // Check if Change Counter value is already known
            if (GETB(p_con_info->status_bf, ARC_VCC_CON_STATUS_CHANGE_CNT))
            {
                // Write the Volume Control Point characteristic
                status = arc_vcc_write_cp(p_con_info);
            }
            else
            {
                // Read the Volume State characteristic in order to retrieve the current Change Counter value
                status = arc_vcc_read(p_con_info, ARC_VC_CHAR_TYPE_STATE);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_vcc_get(uint8_t con_lid, uint8_t char_type)
{
    // Pointer to Connection information structure
    arc_vcc_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = arc_vcc_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if provided characteristic is readable
        if ((char_type == ARC_VC_CHAR_TYPE_STATE)
                || (char_type == ARC_VC_CHAR_TYPE_FLAGS))
        {
            // Keep command code
            p_con_info->cmd_code = ARC_VCC_GET;

            // Read the indicated characteristic
            status = arc_vcc_read(p_con_info, char_type);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_vcc_get_cfg(uint8_t con_lid, uint8_t char_type)
{
    // Pointer to Connection information structure
    arc_vcc_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = arc_vcc_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided notification-capable characteristic type
        if (char_type < ARC_VC_NTF_CHAR_TYPE_MAX)
        {
            // Keep command code
            p_con_info->cmd_code = ARC_VCC_GET_CFG;

            // Read the indicated Client Characteristic Configuration descriptor
            status = arc_vcc_read_cli_cfg(p_con_info, char_type);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_vcc_set_cfg(uint8_t con_lid, uint8_t char_type, uint8_t enable)
{
    // Pointer to Connection information structure
    arc_vcc_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = arc_vcc_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided notification-capable characteristic type
        if (char_type < ARC_VC_NTF_CHAR_TYPE_MAX)
        {
            // Keep command code
            p_con_info->cmd_code = ARC_VCC_SET_CFG;

            // Write the indicated Client Characteristic Configuration descriptor
            status = arc_vcc_write_cli_cfg(p_con_info, char_type, enable);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

#endif //(GAF_ARC_VCC)

/// @} ARC_VCC
