/**
 ****************************************************************************************
 *
 * @file arc_micc.c
 *
 * @brief Audio Rendering Control - Microphone Control Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_MICC Audio Rendering Control - Microphone Control Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_micc.h"        // Microphone Control Client Definitions

#if (GAF_ARC_MICC)

#include "gaf_int.h"         // Generic Audio Internal Definitions

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// States for a connection
enum arc_micc_con_state
{
    /// Discovering
    ARC_MICC_CON_STATE_DISCOVERING = 0,
    /// Ready
    ARC_MICC_CON_STATE_READY,
    /// Busy
    ARC_MICC_CON_STATE_BUSY,
};

/// Connection status bit field meaning
enum arc_micc_con_status_bf
{
    /// State
    ARC_MICC_CON_STATUS_STATE_LSB = 0,
    ARC_MICC_CON_STATUS_STATE_MASK = 0x03,

    /// Indicate if an error has been detected in a read value
    ARC_MICC_CON_STATUS_READ_ERROR_POS = 7,
    ARC_MICC_CON_STATUS_READ_ERROR_BIT = CO_BIT(ARC_MICC_CON_STATUS_READ_ERROR_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Per-connection Microphone Control Client environment structure
typedef struct arc_micc_con_env
{
    /// Microphone Control Service content description structure
    arc_micc_mics_t mics_info;
    /// Command code of command currently handled
    uint16_t cmd_code;
    /// Status bit field (@see enum arc_micc_con_status_bf)
    uint8_t status_bf;
    /// Connection local index
    uint8_t con_lid;
} arc_micc_con_env_t;

/// Microphone Control Client environment structure
typedef struct arc_micc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const arc_micc_cb_t* p_cb;
    /// Pointer to per-connection environments
    arc_micc_con_env_t* p_con_env[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
} arc_micc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Microphone Control Client environment
__STATIC arc_micc_env_t* p_micc_env;

/// State machine used to retrieve Microphone Control Service characteristics information
__STATIC const prf_char_def_t arc_micc_mics_char[ARC_MIC_CHAR_TYPE_MAX] =
{
    /// Mute characteristic
    [ARC_MIC_CHAR_TYPE_MUTE] = {GATT_CHAR_MUTE, ATT_REQ(PRES, MAND), PROP(RD) | PROP(WR) | PROP(N)},
};

/// State machine used to retrieve Microphone Control Service descriptors information
__STATIC const prf_desc_def_t arc_micc_mics_desc[ARC_MIC_DESC_TYPE_MAX] =
{
    /// Mute client characteristic configuration descriptor
    [ARC_MIC_DESC_TYPE_CCC_MUTE] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ARC_MIC_CHAR_TYPE_MUTE},
};

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

void arc_micc_disconnect(uint8_t con_lid);

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Allocate, prepare a buffer and start a write procedure for Client Characteristic Configuration descriptor of
 * a Microphone Control Service characteristic
 *
 * @param[in] p_con_env         Pointer to connection environment
 * @param[in] enable            Indicate if sending of notifications must be enabled or not
 ****************************************************************************************
 */
__STATIC uint16_t arc_micc_write_cli_cfg(arc_micc_con_env_t* p_con_env, uint8_t enable)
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
        uint16_t dummy = ARC_MIC_CHAR_TYPE_MUTE;
        // Handle
        uint16_t hdl = p_con_env->mics_info.desc_info[ARC_MIC_CHAR_TYPE_MUTE].desc_hdl;

        // Fill the buffer
        co_write16p(p_data, co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND));

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_env->con_lid, p_micc_env->user_lid, dummy, GATT_WRITE, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the connection
            SETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE, ARC_MICC_CON_STATE_BUSY);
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
 * @brief Allocate, prepare a buffer and start a write procedure for the Mute characteristic
 *
 * @param[in] p_con_env     Pointer to connection environment
 * @param[in] mute          Mute
 ****************************************************************************************
 */
__STATIC uint16_t arc_micc_write_mute(arc_micc_con_env_t* p_con_env, uint8_t mute)
{
    // Status
    uint16_t status;
    // Buffer provided to GATT
    co_buf_t* p_buf;

    // Allocate a buffer
    if (prf_buf_alloc(&p_buf, ARC_MIC_MUTE_LEN) == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Dummy parameter provided to GATT
        uint16_t dummy = ARC_MIC_CHAR_TYPE_MUTE;
        // Handle
        uint16_t hdl = p_con_env->mics_info.char_info[ARC_MIC_CHAR_TYPE_MUTE].val_hdl;

        // Fill the buffer
        *(p_data + ARC_MIC_MUTE_POS_MUTE) = mute;

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_env->con_lid, p_micc_env->user_lid, dummy, GATT_WRITE, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            SETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE, ARC_MICC_CON_STATE_BUSY);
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
 * @brief Initiate a read procedure for Client Characteristic Configuration descriptor for a Microphone Control
 * Service characteristic
 *
 * @param[in] p_con_env         Pointer to connection environment
 * @param[in] char_type         Characteristic type
 ****************************************************************************************
 */
__STATIC uint16_t arc_micc_read_cli_cfg(arc_micc_con_env_t* p_con_env)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_con_env->mics_info.desc_info[ARC_MIC_CHAR_TYPE_MUTE].desc_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = ARC_MIC_CHAR_TYPE_MUTE;

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_env->con_lid, p_micc_env->user_lid, dummy, hdl, 0, 0);

    if (status == GAF_ERR_NO_ERROR)
    {
        SETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE, ARC_MICC_CON_STATE_BUSY);
        status = GAF_ERR_NO_ERROR;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Initiate a read procedure for Mute characteristic
 *
 * @param[in] p_con_env     Pointer to connection environment
 ****************************************************************************************
 */
__STATIC uint16_t arc_micc_read(arc_micc_con_env_t* p_con_env)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_con_env->mics_info.char_info[ARC_MIC_CHAR_TYPE_MUTE].val_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = ARC_MIC_CHAR_TYPE_MUTE;

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_env->con_lid, p_micc_env->user_lid, dummy, hdl, 0, 0);

    if (status == GAF_ERR_NO_ERROR)
    {
        SETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE, ARC_MICC_CON_STATE_BUSY);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Client Characteristic Configuration descriptor for
 * a Microphone Control Service characteristic
 *
 * @param[in] p_con_env         Pointer to connection environment
 * @param[in] p_buf             Pointer to the buffer
 * @param[in] char_type         Characteristic type
 ****************************************************************************************
 */
__STATIC void arc_micc_extract_cli_cfg(arc_micc_con_env_t* p_con_env, co_buf_t* p_buf, uint8_t char_type)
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
                p_micc_env->p_cb->cb_cfg(p_con_env->con_lid, (cli_cfg_val == PRF_CLI_START_NTF) ? true : false);
                break;
            }
        }

        // Keep in mind that requested value has been received with an error
        SETB(p_con_env->status_bf, ARC_MICC_CON_STATUS_READ_ERROR, 1);
    } while (0);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Mute characteristic
 *
 * @param[in] p_con_env     Pointer to connection environment
 * @param[in] p_buf         Pointer to the buffer
 * @param[in] event         Indicate if value has been receive through a notification or through the read procedure
 ****************************************************************************************
 */
__STATIC void arc_micc_extract_mute(arc_micc_con_env_t* p_con_env, co_buf_t* p_buf, bool event)
{
    do
    {
        // Check length of received data
        if (p_buf->data_len == ARC_MIC_MUTE_LEN)
        {
            // Pointer to buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Extract mute value
            uint8_t mute = *(p_data + ARC_MIC_MUTE_POS_MUTE);

            if (mute < ARC_MIC_MUTE_MAX)
            {
                // Inform the upper layer about the received value
                p_micc_env->p_cb->cb_mute(p_con_env->con_lid, mute);
                break;
            }
        }

        if (!event)
        {
            // Keep in mind that requested value has been received with an error
            SETB(p_con_env->status_bf, ARC_MICC_CON_STATUS_READ_ERROR, 1);
        }
    } while (0);
}

/**
 ****************************************************************************************
 * @brief Check that Microphone Control Service content is valid
 *
 * @param[in] p_mics_info       Pointer to Microphone Control Service content description structure
 *
 * @return An error status (@see enum arc_err)
 ****************************************************************************************
 */
__STATIC uint16_t arc_micc_check_svc(arc_micc_mics_t* p_mics_info)
{
    // Status
    uint16_t status;

    if ((p_mics_info->svc_info.shdl != GATT_INVALID_HDL)
            && (p_mics_info->svc_info.ehdl != GATT_INVALID_HDL)
            && (p_mics_info->svc_info.shdl < p_mics_info->svc_info.ehdl))
    {
        // Check provided service information
        status = prf_check_svc_validity(ARC_MIC_CHAR_TYPE_MAX, &p_mics_info->char_info[0], &arc_micc_mics_char[0],
                                        ARC_MIC_DESC_TYPE_MAX, &p_mics_info->desc_info[0], &arc_micc_mics_desc[0]);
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
 * @param[in] con_lid       Connection local index
 * @param[out] pp_con_env   Pointer at which pointer to connection environment will be returned
 *
 * @return An error status (@see enum arc_err)
 ****************************************************************************************
 */
__STATIC uint16_t arc_micc_check_command(uint8_t con_lid, arc_micc_con_env_t** pp_con_env)
{
    // Status
    uint16_t status;

    // Check that module has been initialized
    if (p_micc_env && p_micc_env->p_cb)
    {
        // Check provided connection index
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Get pointer to environment for the indicated connection
            arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

            // Check if command can be performed for the indicated connection
            if (p_con_env)
            {
                if (GETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE) == ARC_MICC_CON_STATE_READY)
                {
                    // Return the connection environment
                    *pp_con_env = p_con_env;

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
 * @brief Check if Microphone Control Client can be enabled for a connection
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status (@see enum arc_err)
 ****************************************************************************************
 */
__STATIC uint16_t arc_micc_check_enable(uint8_t con_lid)
{
    // Status
    uint16_t status;

    // Check that Microphone Control Client module has been configured
    if (p_micc_env)
    {
        // Check that connection is well established
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Get pointer to environment for the indicated connection
            arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

            // Check that module is not already enabled for this connection
            if (!p_con_env)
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
__STATIC void arc_micc_gatt_cb_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                            uint16_t status)
{
    // Check that environment for the indicated connection exists
    arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

    // Check that reception of complete event is expected
    if (p_con_env
            && (GETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE) == ARC_MICC_CON_STATE_DISCOVERING))
    {
        // Get pointer to service content
        arc_micc_mics_t* p_mics_info = &p_con_env->mics_info;
        // Pointer to set of callback functions for communication with upper layer
        const arc_micc_cb_t* p_cb = p_micc_env->p_cb;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check content of service
            status = arc_micc_check_svc(p_mics_info);
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to READY state for the connection
            SETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE, ARC_MICC_CON_STATE_READY);

            // Register for reception of events
            gatt_cli_event_register(con_lid, p_micc_env->user_lid, p_mics_info->svc_info.shdl,
                                    p_mics_info->svc_info.ehdl);

            // Inform upper layer about content of service
            p_cb->cb_bond_data(con_lid, &p_con_env->mics_info);
        }
        else
        {
            // Free the allocated connection environment
            ke_free(p_con_env);
            p_micc_env->p_con_env[con_lid] = NULL;
        }

        // Inform upper layer about command handling completion
        p_cb->cb_cmp_evt(ARC_MICC_DISCOVER, status, con_lid);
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
__STATIC void arc_micc_gatt_cb_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

    // Check that reception of complete event is expected
    if (p_con_env
            && (GETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE) == ARC_MICC_CON_STATE_BUSY))
    {
        // Go back to READY state for the connection
        SETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE, ARC_MICC_CON_STATE_READY);

        if (status == CO_ERROR_NO_ERROR)
        {
            if (GETB(p_con_env->status_bf, ARC_MICC_CON_STATUS_READ_ERROR))
            {
                status = GAF_ERR_READ_ERROR;
            }
        }

        // Clear read error bit
        SETB(p_con_env->status_bf, ARC_MICC_CON_STATUS_READ_ERROR, 0);

        // Inform upper layer about command handling completion
        p_micc_env->p_cb->cb_cmp_evt(p_con_env->cmd_code, status, con_lid);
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
__STATIC void arc_micc_gatt_cb_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

    // Check that reception of complete event is expected
    if (p_con_env
            && (GETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE) == ARC_MICC_CON_STATE_BUSY))
    {
        // Go back to READY state for the connection
        SETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE, ARC_MICC_CON_STATE_READY);

        // Inform upper layer about command completion
        p_micc_env->p_cb->cb_cmp_evt(p_con_env->cmd_code, status, con_lid);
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
__STATIC void arc_micc_gatt_cb_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                  uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Check that environment still exists for this connection
    arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

    // Also check that reception of service information was expected
    if (p_con_env
            && (GETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE) == ARC_MICC_CON_STATE_DISCOVERING))
    {
        // Counter
        uint8_t cnt;
        // Pointer to set of callback functions for communication with upper layer
        const arc_micc_cb_t* p_cb = p_micc_env->p_cb;

        if ((disc_info == GATT_SVC_CMPLT)
                        || (disc_info == GATT_SVC_START))
        {
            // Keep start handle
            p_con_env->mics_info.svc_info.shdl = hdl;
        }

        // Extract service content information
        prf_extract_svc_info(hdl, nb_att, p_atts,
                             ARC_MIC_CHAR_TYPE_MAX, &arc_micc_mics_char[0], &p_con_env->mics_info.char_info[0],
                             ARC_MIC_DESC_TYPE_MAX, &arc_micc_mics_desc[0], &p_con_env->mics_info.desc_info[0]);

        #if (GAF_ARC_AICC)
        // Seek for included Audio Input Control Service
        for (cnt = 0; cnt < nb_att; cnt++)
        {
            gatt_svc_att_t* p_att = (gatt_svc_att_t*)&p_atts[cnt];

            if (p_att->att_type == GATT_ATT_INCL_SVC)
            {
                if ((p_att->info.svc.start_hdl < p_att->info.svc.end_hdl)
                        && (gatt_uuid16_comp(&p_att->uuid[0], p_att->uuid_type, GATT_SVC_AUDIO_INPUT_CONTROL)))
                {
                    // Inform upper layer about the found service instance
                    p_cb->cb_included_svc(con_lid, p_att->info.svc.start_hdl, p_att->info.svc.end_hdl);
                }
            }
        }
        #endif //(GAF_ARC_AICC)

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_END))
        {
            // Keep end handle
            p_con_env->mics_info.svc_info.ehdl = hdl + nb_att - 1;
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
__STATIC void arc_micc_gatt_cb_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                       uint16_t offset, co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

    // Also check that reception of attribute value is expected
    if (p_con_env
            && (GETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE) == ARC_MICC_CON_STATE_BUSY))
    {
        if (p_con_env->cmd_code == ARC_MICC_GET_CFG)
        {
            // Characteristic type
            uint8_t char_type = (uint8_t)dummy;

            // Client Characteristic Configuration descriptor
            arc_micc_extract_cli_cfg(p_con_env, p_buf, char_type);
        }
        else // if (p_con_env->cmd_code == ARC_MICC_GET)
        {
            // Mute characteristic
            arc_micc_extract_mute(p_con_env, p_buf, false);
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
__STATIC void arc_micc_gatt_cb_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                           uint8_t event_type, bool complete, uint16_t hdl,
                                           co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

    // Also check that connection state is correct and that a notification has well been received
    if (p_con_env
            && (GETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE) >= ARC_MICC_CON_STATE_READY)
            && (event_type == GATT_NOTIFY))
    {
        if (hdl == p_con_env->mics_info.char_info[ARC_MIC_CHAR_TYPE_MUTE].val_hdl)
        {
            // Mute characteristic
            arc_micc_extract_mute(p_con_env, p_buf, true);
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
__STATIC void arc_micc_gatt_cb_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                          uint16_t shdl, uint16_t ehdl)
{
    do
    {
        // Check that environment for the indicated connection exists
        arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

        if (!p_con_env)
        {
            break;
        }

        if ((GETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE) == ARC_MICC_CON_STATE_DISCOVERING))
        {
            // Discovery is in progress, cancel it
            gatt_cli_discover_cancel(con_lid, p_micc_env->user_lid, 0);
        }
        else if ((p_con_env->mics_info.svc_info.shdl >= shdl)
                    && (p_con_env->mics_info.svc_info.shdl <= ehdl))
        {
            // Microphone Control Service is in the indicating range, unregister from reception of events
            gatt_cli_event_unregister(con_lid, p_micc_env->user_lid, p_con_env->mics_info.svc_info.shdl,
                                      p_con_env->mics_info.svc_info.ehdl);
        }
        else
        {
            break;
        }

        // Act as if a disconnection had occured on the link
        arc_micc_disconnect(con_lid);
    } while (0);
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t arc_micc_gatt_cb = {
    .cb_discover_cmp = arc_micc_gatt_cb_discover_cmp,
    .cb_read_cmp = arc_micc_gatt_cb_read_cmp,
    .cb_write_cmp = arc_micc_gatt_cb_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = arc_micc_gatt_cb_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = arc_micc_gatt_cb_att_val,
    .cb_att_val_evt = arc_micc_gatt_cb_att_val_evt,
    .cb_svc_changed = arc_micc_gatt_cb_svc_changed,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void arc_micc_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_micc_env)
        {
            // Counter
            uint8_t cnt;

            for (cnt = 0; cnt < BLE_CONNECTION_MAX; cnt++)
            {
                // Get pointer to environment for the connection
                arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[cnt];

                if (p_con_env)
                {
                    // Free the connection environment
                    ke_free(p_con_env);
                }
            }

            // Free the environment
            ke_free(p_micc_env);
        }
    }

    // Reset pointer to environment
    p_micc_env = NULL;
}

void arc_micc_disconnect(uint8_t con_lid)
{
    if (p_micc_env)
    {
        // Get pointer to environment for the indicated connection
        arc_micc_con_env_t* p_con_env = p_micc_env->p_con_env[con_lid];

        // Check if command can be performed for the indicated connection
        if (p_con_env)
        {
            // Free the environment
            ke_free(p_con_env);
            p_micc_env->p_con_env[con_lid] = NULL;
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t arc_micc_configure(const arc_micc_cb_t* p_cb)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Microphone Control Client block is not already configured
    if (!p_micc_env)
    {
        // Check provided callback function
        if (p_cb->cb_cmp_evt
                && p_cb->cb_cfg
                && p_cb->cb_mute
                && p_cb->cb_bond_data
                && p_cb->cb_included_svc
                && (p_cb->cb_svc_changed != NULL))
        {
            p_micc_env = (arc_micc_env_t*)ke_malloc(sizeof(arc_micc_env_t), KE_MEM_ENV);

            if (p_micc_env)
            {
                // Initialize environment
                memset(p_micc_env, 0, sizeof(arc_micc_env_t));

                // Keep pointer to set of callback functions
                p_micc_env->p_cb = p_cb;

                // Register as GATT User Client
                status = gatt_user_cli_register(L2CAP_LE_MTU_MIN, 0, &arc_micc_gatt_cb, &p_micc_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_micc_env);
                    p_micc_env = NULL;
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

uint16_t arc_micc_discover(uint8_t con_lid)
{
    // Check if module can be enabled
    uint16_t status = arc_micc_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Allocate connection environment
        arc_micc_con_env_t* p_con_env = (arc_micc_con_env_t*)ke_malloc(sizeof(arc_micc_con_env_t), KE_MEM_ENV);

        if (p_con_env)
        {
            // Service UUID
            uint16_t uuid = GATT_SVC_MICROPHONE_CONTROL;

            // Start discovery of Microphone Control Service in peer device database
            status = gatt_cli_discover_svc(con_lid, p_micc_env->user_lid, 0, GATT_DISCOVER_SVC_PRIMARY_BY_UUID,
                                           true, 0x0001, 0xFFFF, GATT_UUID_16, (const uint8_t*)&uuid);

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the allocated environment
                ke_free(p_con_env);
            }
            else
            {
                // Initialize connection environment content
                memset(p_con_env, 0, sizeof(arc_micc_con_env_t));
                p_con_env->con_lid = con_lid;

                // Keep pointer to allocated environment
                p_micc_env->p_con_env[con_lid] = p_con_env;
            }
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }
    }

    return (status);
}

uint16_t arc_micc_restore_bond_data(uint8_t con_lid, arc_micc_mics_t* p_mics_info)
{
    // Check if module can be enabled
    uint16_t status = arc_micc_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided service information
        status = arc_micc_check_svc(p_mics_info);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Allocate an environment for the connection
            arc_micc_con_env_t* p_con_env = (arc_micc_con_env_t*)ke_malloc(sizeof(arc_micc_con_env_t), KE_MEM_ENV);

            if (p_con_env)
            {
                // Register for reception of events
                status = gatt_cli_event_register(con_lid, p_micc_env->user_lid, p_mics_info->svc_info.shdl,
                                                 p_mics_info->svc_info.ehdl);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Initialize connection environment content
                    p_con_env->con_lid = con_lid;
                    p_con_env->status_bf = 0;
                    SETF(p_con_env->status_bf, ARC_MICC_CON_STATUS_STATE, ARC_MICC_CON_STATE_READY);

                    // Keep provided service information
                    memcpy(&p_con_env->mics_info, p_mics_info, sizeof(arc_micc_mics_t));

                    // Keep address of allocated structure
                    p_micc_env->p_con_env[con_lid] = p_con_env;
                }
                else
                {
                    // Free the allocated environment
                    ke_free(p_con_env);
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

uint16_t arc_micc_set_mute(uint8_t con_lid, uint8_t mute)
{
    // Pointer to environment for the indicated connection
    arc_micc_con_env_t* p_con_env;
    // Check if command can be handled now
    uint16_t status = arc_micc_check_command(con_lid, &p_con_env);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided operation code
        if (mute <= ARC_MIC_MUTE_MUTED)
        {
            // Keep command code
            p_con_env->cmd_code = ARC_MICC_SET_MUTE;

            // Write value of the indicated characteristic
            status = arc_micc_write_mute(p_con_env, mute);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_micc_get_mute(uint8_t con_lid)
{
    // Pointer to environment for the indicated connection
    arc_micc_con_env_t* p_con_env;
    // Check if command can be handled now
    uint16_t status = arc_micc_check_command(con_lid, &p_con_env);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep command code
        p_con_env->cmd_code = ARC_MICC_GET_MUTE;

        // Read value of the indicated characteristic
        status = arc_micc_read(p_con_env);
    }

    return (status);
}

uint16_t arc_micc_get_cfg(uint8_t con_lid)
{
    // Pointer to environment for the indicated connection
    arc_micc_con_env_t* p_con_env;
    // Check if command can be handled now
    uint16_t status = arc_micc_check_command(con_lid, &p_con_env);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep command code
        p_con_env->cmd_code = ARC_MICC_GET_CFG;

        // Read the indicated Client Characteristic Configuration descriptor
        status = arc_micc_read_cli_cfg(p_con_env);
    }

    return (status);
}

uint16_t arc_micc_set_cfg(uint8_t con_lid, uint8_t enable)
{
    // Pointer to environment for the indicated connection
    arc_micc_con_env_t* p_con_env;
    // Check if command can be handled now
    uint16_t status = arc_micc_check_command(con_lid, &p_con_env);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep command code
        p_con_env->cmd_code = ARC_MICC_SET_CFG;

        // Write the indicated Client Characteristic Configuration descriptor
        status = arc_micc_write_cli_cfg(p_con_env, enable);
    }

    return (status);
}

#endif //(GAF_ARC_MICC)

/// @} ARC_MICC
