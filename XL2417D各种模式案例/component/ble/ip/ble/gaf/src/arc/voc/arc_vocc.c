/**
 ****************************************************************************************
 *
 * @file arc_vocc.c
 *
 * @brief Audio Rendering Control - Volume Offset Control Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_VOCC Audio Rendering Control - Volume Offset Control Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_vocc.h"        // Volume Offset Control Definitions

#if (GAF_ARC_VOCC)

#include "gaf_int.h"         // Generic Audio Internal Definitions

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// States for a connection
enum arc_vocc_con_state
{
    /// Discovering
    ARC_VOCC_CON_STATE_DISCOVERING = 0,
    /// Ready
    ARC_VOCC_CON_STATE_READY,
};

/// Connection status bit field meaning
enum arc_vocc_con_status_bf
{
    /// State
    ARC_VOCC_CON_STATUS_STATE_LSB = 0,
    ARC_VOCC_CON_STATUS_STATE_MASK = 0x03,
};

/// Output management status bit field meaning
enum arc_vocc_out_status_bf
{
    /// Indicate if an error has been detected in a read value
    ARC_VOCC_OUT_STATUS_READ_ERROR_POS = 0,
    ARC_VOCC_OUT_STATUS_READ_ERROR_BIT = CO_BIT(ARC_VOCC_OUT_STATUS_READ_ERROR_POS),

    /// Indicate if Change Counter is known
    ARC_VOCC_OUT_STATUS_CHANGE_CNT_POS = 1,
    ARC_VOCC_OUT_STATUS_CHANGE_CNT_BIT = CO_BIT(ARC_VOCC_OUT_STATUS_CHANGE_CNT_POS),

    /// Indicate if a procedure is in progress
    ARC_VOCC_OUT_STATUS_BUSY_POS = 2,
    ARC_VOCC_OUT_STATUS_BUSY_BIT = CO_BIT(ARC_VOCC_OUT_STATUS_BUSY_POS),
};

/// Dummy value bit field meaning
enum arc_vocc_dummy_bf
{
    /// Output local index
    ARC_VOCC_DUMMY_OUTPUT_LID_LSB = 0,
    ARC_VOCC_DUMMY_OUTPUT_LID_MASK = 0x00FF,

    /// (Notification-capable) Characteristic type
    ARC_VOCC_DUMMY_TYPE_LSB = 8,
    ARC_VOCC_DUMMY_TYPE_MASK = 0x0F00,

    /// Indicate if read request is a local read request (not triggered by reception of
    /// upper layer command) - Only for Audio Output Description characteristic
    ARC_VOCC_DUMMY_LOCAL_POS = 12,
    ARC_VOCC_DUMMY_LOCAL_BIT = CO_BIT(ARC_VOCC_DUMMY_LOCAL_POS),
};

/*
 * MACROS
 ****************************************************************************************
 */

/// Create dummy value provided to GATT
#define ARC_VOCC_DUMMY(type, output_lid)        (output_lid | (type << ARC_VOCC_DUMMY_TYPE_LSB))
/// Extract output value from dummy value provided to GATT
#define ARC_VOCC_DUMMY_GET_OUTPUT_LID(dummy)    (GETF(dummy, ARC_VOCC_DUMMY_OUTPUT_LID))
/// Extract type value from dummy value provided to GATT
#define ARC_VOCC_DUMMY_GET_TYPE(dummy)          (GETF(dummy, ARC_VOCC_DUMMY_TYPE))

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Output information structure
typedef struct arc_vocc_out
{
    /// Command code of command currently handled
    uint16_t cmd_code;
    /// Volume Offset for ARC_VOCC_SET command
    int16_t offset;
    /// Remaining number of attempts for ARC_VOCC_SET command
    uint8_t rem_nb_attempts;
    /// Change Counter
    uint8_t change_cnt;
    /// Status bit field (@see enum arc_vocc_out_status_bf)
    uint8_t status_bf;
    /// Output local index
    uint8_t output_lid;
    /// Rendering of each Volume Offset Control Service instance
    arc_vocc_vocs_t vocs_info;
} arc_vocc_out_t;

/// Connection information structure
typedef struct arc_vocc_con
{
    /// Status bit field (@see enum arc_vocc_con_status_bf)
    uint8_t status_bf;
    /// Number of outputs
    uint8_t nb_outputs;
    /// Connection local index
    uint8_t con_lid;
    /// Found number of services
    uint8_t svc_cnt;
    /// Output information structure
    arc_vocc_out_t out_info[__ARRAY_EMPTY];
} arc_vocc_con_t;

/// Volume Offset Control Client environment structure
typedef struct arc_vocc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const arc_vocc_cb_t* p_cb;
    /// Pointer to Connection information structures
    arc_vocc_con_t* p_con_info[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
} arc_vocc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Volume Offset Control Client environment
__STATIC arc_vocc_env_t* p_vocc_env;

/// State machine used to retrieve Volume Offset Control Service characteristics information
__STATIC const prf_char_def_t arc_vocc_vocs_char[ARC_VOC_CHAR_TYPE_MAX] =
{
    /// Offset State characteristic
    [ARC_VOC_CHAR_TYPE_OFFSET] = {GATT_CHAR_OFFSET_STATE, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Audio Location characteristic
    [ARC_VOC_CHAR_TYPE_LOC] = {GATT_CHAR_AUDIO_LOC, ATT_REQ(PRES, MAND),  PROP(RD)},
    /// Volume Offset Control Point characteristic
    [ARC_VOC_CHAR_TYPE_CP] = {GATT_CHAR_OFFSET_CP, ATT_REQ(PRES, MAND), PROP(WR)},
    /// Audio Output Description characteristic
    [ARC_VOC_CHAR_TYPE_DESC] = {GATT_CHAR_OUTPUT_DESC, ATT_REQ(PRES, MAND), PROP(RD)},
};

/// State machine used to retrieve Volume Offset Control Service descriptors information
__STATIC const prf_desc_def_t arc_vocc_vocs_desc[ARC_VOC_DESC_TYPE_MAX] =
{
    /// Offset State client characteristic configuration descriptor
    [ARC_VOC_DESC_TYPE_CCC_OFFSET] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ARC_VOC_CHAR_TYPE_OFFSET},
    /// Audio Location client characteristic configuration descriptor
    [ARC_VOC_DESC_TYPE_CCC_LOC] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ARC_VOC_CHAR_TYPE_LOC},
    /// Audio Output Description client characteristic configuration descriptor
    [ARC_VOC_DESC_TYPE_CCC_DESC] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ARC_VOC_CHAR_TYPE_DESC},
};

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

void arc_vocc_disconnect(uint8_t con_lid);

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Allocate, prepare a buffer and start a write procedure for Client Characteristic Configuration descriptor
 * of either Offset State or Audio Location or Audio Output Description characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] p_out_info         Pointer to Output information structure
 * @param[in] char_type          Characteristic type
 * @param[in] enable             Indicate if sending of notifications must be enabled or not
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_write_cli_cfg(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info, uint8_t char_type,
                                         uint8_t enable)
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
        uint16_t dummy = ARC_VOCC_DUMMY(char_type, p_out_info->output_lid);
        // Handle
        uint16_t hdl = p_out_info->vocs_info.desc_info[char_type].desc_hdl;

        // Fill the buffer
        co_write16p(p_data, co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND));

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_vocc_env->user_lid, dummy, GATT_WRITE, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the service
            SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY, 1);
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
 * @brief Allocate, prepare a buffer and start a write procedure for Volume Offset Control Point characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_out_info     Pointer to Output information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_write_cp(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info)
{
    // Status
    uint16_t status;
    // Buffer provided to GATT
    co_buf_t* p_buf;

    // Allocate a buffer
    if (prf_buf_alloc(&p_buf, ARC_VOC_CP_LEN) == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Dummy parameter provided to GATT
        uint16_t dummy = ARC_VOCC_DUMMY(ARC_VOC_CHAR_TYPE_CP, p_out_info->output_lid);;
        // Handle
        uint16_t hdl = p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_CP].val_hdl;

        // Fill the buffer
        *(p_data + ARC_VOC_CP_POS_OPCODE) = ARC_VOC_OPCODE_SET_OFFSET;
        *(p_data + ARC_VOC_CP_POS_CHANGE_CNT) = p_out_info->change_cnt;
        co_write16p(p_data + ARC_VOC_CP_POS_OFFSET, co_htobs(p_out_info->offset));

        // Decrease remaining number of attempts if needed
        if (p_out_info->rem_nb_attempts != 0)
        {
            p_out_info->rem_nb_attempts--;
        }

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_vocc_env->user_lid, dummy, GATT_WRITE, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the service
            SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY, 1);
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
 * @brief Allocate, prepare a buffer and start a write procedure for Audio Location characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] location       Audio Location value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_write_loc(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info,
                                    uint8_t location)
{
    // Status
    uint16_t status;
    // Buffer provided to GATT
    co_buf_t* p_buf;

    // Allocate a buffer
    if (prf_buf_alloc(&p_buf, ARC_VOC_LOCATION_LEN) == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Dummy parameter provided to GATT
        uint16_t dummy = ARC_VOCC_DUMMY(ARC_VOC_CHAR_TYPE_LOC, p_out_info->output_lid);;
        // Handle
        uint16_t hdl = p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_LOC].val_hdl;

        // Fill the buffer
        *(p_data + ARC_VOC_LOCATION_POS_LOC) = location;

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_vocc_env->user_lid, dummy, GATT_WRITE_NO_RESP,
                                hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the service
            SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY, 1);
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
 * @brief Allocate, prepare a buffer and start a write procedure for Audio Output Description
 * characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] str_len        String value length
 * @param[in] p_str          Pointer to string value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_write_desc(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info,
                                     uint16_t val_len, uint8_t* p_val)
{
    // Status
    uint16_t status;
    // Buffer provided to GATT
    co_buf_t* p_buf;

    // Allocate a buffer
    if (prf_buf_alloc(&p_buf, val_len) == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Dummy parameter provided to GATT
        uint16_t dummy = ARC_VOCC_DUMMY(ARC_VOC_CHAR_TYPE_DESC, p_out_info->output_lid);;
        // Handle
        uint16_t hdl = p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_DESC].val_hdl;

        // Fill the buffer
        memcpy(p_data, p_val, val_len);

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_vocc_env->user_lid, dummy, GATT_WRITE_NO_RESP,
                                hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the service
            SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY, 1);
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
 * @brief Initiate a read procedure for Client Characteristic Configuration descriptor for
 * either Offset State characteristic or Audio Location or Audio Output Description
 * characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] p_out_info         Pointer to Output information structure
 * @param[in] char_type          Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_read_cli_cfg(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info,
                                       uint8_t char_type)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_out_info->vocs_info.desc_info[char_type].desc_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = ARC_VOCC_DUMMY(char_type, p_out_info->output_lid);

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_vocc_env->user_lid, dummy, hdl, 0, 0);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Go to BUSY state for the service
        SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY, 1);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Initiate a read procedure for either Offset State characteristic or Audio Location
 * or Audio Output Description characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] char_type      Characteristic type
 * @param[in] local          Indicate if read is locally triggered
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_read(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info,
                               uint8_t char_type, bool local)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_out_info->vocs_info.char_info[char_type].val_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = ARC_VOCC_DUMMY(char_type, p_out_info->output_lid);

    // Set local bit in the dummy value
    SETB(dummy, ARC_VOCC_DUMMY_LOCAL, local);

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_vocc_env->user_lid, dummy, hdl, 0, 0);

    if ((status == GAF_ERR_NO_ERROR)
            && (local == false))
    {
        // Go to BUSY state for the service
        SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY, 1);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Client Characteristic
 * Configuration descriptor for either Offset State or Audio Location or Audio Output
 * Description characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] p_out_info         Pointer to Output information structure
 * @param[in] p_buf              Pointer to the buffer
 * @param[in] char_type          Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_extract_cli_cfg(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info,
                                          co_buf_t* p_buf, uint8_t char_type)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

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
            p_vocc_env->p_cb->cb_cfg(p_con_info->con_lid, p_out_info->output_lid, char_type,
                                        (cli_cfg_val == PRF_CLI_START_NTF) ? true : false);

            status = GAF_ERR_NO_ERROR;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Offset State characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] p_buf          Pointer to the buffer
 * @param[in] event          Indicate if value has been receive through a notification or
 *                           through the read procedure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_extract_offset(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info,
                                          co_buf_t* p_buf, bool event)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    // Check length of received data
    if (p_buf->data_len == ARC_VOC_OFFSET_LEN)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Volume Offset and Change Counter values
        int16_t offset = (int16_t)co_btohs(co_read16p(p_data + ARC_VOC_OFFSET_POS_OFFSET));
        uint8_t change_cnt = *(p_data + ARC_VOC_OFFSET_POS_CHANGE_CNT);

        // Keep the received Change Counter value
        p_out_info->change_cnt = change_cnt;

        // Change counter is now known
        SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_CHANGE_CNT, 1);

        if (event || (p_out_info->cmd_code == ARC_VOCC_GET))
        {
            // Inform the upper layer about the received value
            p_vocc_env->p_cb->cb_value(p_con_info->con_lid, p_out_info->output_lid,
                                           ARC_VOC_CHAR_TYPE_OFFSET, offset);
        }

        status = GAF_ERR_NO_ERROR;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Audio Location characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] p_buf          Pointer to the buffer
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_extract_location(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info,
                                            co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    // Check length of received data
    if (p_buf->data_len == ARC_VOC_LOCATION_LEN)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Audio Location value
        uint8_t location = *(p_data + ARC_VOC_LOCATION_POS_LOC);

        // Inform the upper layer about the received value
        p_vocc_env->p_cb->cb_value(p_con_info->con_lid, p_out_info->output_lid,
                                      ARC_VOC_CHAR_TYPE_LOC, location);

        status = GAF_ERR_NO_ERROR;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Audio Output Description
 * characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] p_buf          Pointer to the buffer
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_extract_desc(arc_vocc_con_t* p_con_info, arc_vocc_out_t* p_out_info, co_buf_t* p_buf)
{
    // Inform the upper layer about the received value
    p_vocc_env->p_cb->cb_description(p_con_info->con_lid, p_out_info->output_lid,
                                         p_buf->data_len, co_buf_data(p_buf));

    return (GAF_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Check that Volume Offset Control Service content is valid
 *
 * @param[in] p_aics_info       Pointer to Volume Offset Control Service content description structure
 *
 * @return An error status (@see enum arc_err)
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_check_svc(arc_vocc_vocs_t* p_vocs_info)
{
    // Status
    uint16_t status;

    if ((p_vocs_info->svc_info.shdl != GATT_INVALID_HDL)
            && (p_vocs_info->svc_info.ehdl != GATT_INVALID_HDL)
            && (p_vocs_info->svc_info.shdl < p_vocs_info->svc_info.ehdl))
    {
        // Check provided service information
        status = prf_check_svc_validity(ARC_VOC_CHAR_TYPE_MAX, &p_vocs_info->char_info[0], &arc_vocc_vocs_char[0],
                                        ARC_VOC_DESC_TYPE_MAX, &p_vocs_info->desc_info[0], &arc_vocc_vocs_desc[0]);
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
 * @param[in] out_lid        Output local index
 * @param[out] pp_out_info   Pointer at which pointer to output environment will be returned

 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_command_check(uint8_t con_lid, arc_vocc_con_t** pp_con_info,
                                         uint8_t output_lid, arc_vocc_out_t** pp_out_info)
{
    // Status
    uint16_t status;

    // Check that module has been initialized
    if (p_vocc_env && p_vocc_env->p_cb)
    {
        // Check provided connection index
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Get pointer to environment for the indicated connection
            arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

            // Check if command can be performed for the indicated connection
            if (p_con_info)
            {
                if (GETF(p_con_info->status_bf, ARC_VOCC_CON_STATUS_STATE) == ARC_VOCC_CON_STATE_READY)
                {
                    // Check output local index
                    if (output_lid < p_con_info->nb_outputs)
                    {
                        // Return the environments
                        *pp_con_info = p_con_info;
                        *pp_out_info = &p_con_info->out_info[output_lid];

                        // Command can be handled now
                        status = GAF_ERR_NO_ERROR;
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
 * @brief Check notyfiable characteristic type value provided by upper layers
 *
 * @param[in] p_out_info         Pointer to Output information structure
 * @param[in] char_type          Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_char_type_check(arc_vocc_out_t* p_out_info, uint8_t char_type)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    switch (char_type)
    {
        case (ARC_VOC_CHAR_TYPE_OFFSET):
        {
        } break;

        case (ARC_VOC_CHAR_TYPE_LOC):
        {
            if (!(p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_LOC].prop & PROP(N)))
            {
                status = GAF_ERR_PEER_NOT_SUPPORT;
            }
        } break;

        case (ARC_VOC_CHAR_TYPE_DESC):
        {
            if (!(p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_DESC].prop & PROP(N)))
            {
                status = GAF_ERR_PEER_NOT_SUPPORT;
            }
        } break;

        default:
        {
            status = GAF_ERR_INVALID_PARAM;
        } break;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_con_env_alloc(uint8_t con_lid, uint8_t nb_outputs)
{
    // Status
    uint16_t status;
    // Size of Connection information structure
    uint16_t env_size = sizeof(arc_vocc_con_t) + (nb_outputs * sizeof(arc_vocc_out_t));
    // Allocate Connection information structure
    arc_vocc_con_t* p_con_info
                    = (arc_vocc_con_t*)ke_malloc(env_size, KE_MEM_ENV);

    if (p_con_info)
    {
        // Output local index
        uint8_t output_lid;

        // Initialize memory content
        memset(p_con_info, 0, env_size);

        // Keep address of allocated environment
        p_vocc_env->p_con_info[con_lid] = p_con_info;

        // Fill the environment
        p_con_info->con_lid = con_lid;
        p_con_info->nb_outputs = nb_outputs;

        // Keep provided service handles
        for (output_lid = 0; output_lid < nb_outputs; output_lid++)
        {
            // Pointer to service information
            arc_vocc_out_t* p_out_info = &p_con_info->out_info[output_lid];

            p_out_info->output_lid = output_lid;
        }

        // Environment successfully allocated
        status = GAF_ERR_NO_ERROR;
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief
 ****************************************************************************************
 */
__STATIC void arc_vocc_con_free(uint8_t con_lid)
{
    if (p_vocc_env->p_con_info[con_lid] != NULL)
    {
        // Free the indicated Connection information structure
        ke_free(p_vocc_env->p_con_info[con_lid]);
        p_vocc_env->p_con_info[con_lid] = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocc_discover_continue(arc_vocc_con_t* p_con_info, uint16_t status)
{
    // Indicated if discovery is finished
    bool finished = (p_con_info->svc_cnt == p_con_info->nb_outputs);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (!finished)
        {
            // Pointer to Output environment
            arc_vocc_out_t* p_out_info = &p_con_info->out_info[p_con_info->svc_cnt];
            // Service UUID
            uint16_t uuid = GATT_SVC_VOLUME_OFFSET_CONTROL;

            // Start discovery of Audio Input Control Service in peer device database
            status = gatt_cli_discover_svc(p_con_info->con_lid, p_vocc_env->user_lid, 0,
                                           GATT_DISCOVER_SVC_SECONDARY_BY_UUID, true,
                                           p_out_info->vocs_info.svc_info.shdl, p_out_info->vocs_info.svc_info.ehdl,
                                           GATT_UUID_16, (const uint8_t*)&uuid);

            if (status == GAF_ERR_NO_ERROR)
            {
                p_out_info->vocs_info.svc_info.shdl = GATT_INVALID_HDL;
                p_out_info->vocs_info.svc_info.ehdl = GATT_INVALID_HDL;
            }
        }
    }

    if (finished
            || (status != GAF_ERR_NO_ERROR))
    {
        // Pointer to set of callback functions for communication with upper layer
        const arc_vocc_cb_t* p_cb = p_vocc_env->p_cb;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Output local index
            uint8_t output_lid;

            // Module ready for this connection
            SETF(p_con_info->status_bf, ARC_VOCC_CON_STATUS_STATE, ARC_VOCC_CON_STATE_READY);

            for (output_lid = 0; output_lid < p_con_info->nb_outputs; output_lid++)
            {
                // Pointer to Output environment
                arc_vocc_out_t* p_out_info = &p_con_info->out_info[output_lid];

                // Register for reception of events
                gatt_cli_event_register(p_con_info->con_lid, p_vocc_env->user_lid,
                                        p_out_info->vocs_info.svc_info.shdl, p_out_info->vocs_info.svc_info.ehdl);
            }
        }
        else
        {
            // Free the Connection information structure
            arc_vocc_con_free(p_con_info->con_lid);
        }

        // Inform upper layers about end of procedure
        p_cb->cb_cmp_evt(ARC_VOCC_DISCOVER, status, p_con_info->con_lid, 0, 0);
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
__STATIC void arc_vocc_gatt_cb_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Pointer to Connection information structure
    arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

    if (status == GAP_ERR_NO_ERROR)
    {
        // Pointer to Output environment
        arc_vocc_out_t* p_out_info = &p_con_info->out_info[p_con_info->svc_cnt];
        // Pointer to Volume Offset Control Service content description structure
        arc_vocc_vocs_t* p_vocs_info = &p_out_info->vocs_info;

        // Check content of service
        status = arc_vocc_check_svc(p_vocs_info);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to set of callback functions for communication with upper layer
            const arc_vocc_cb_t* p_cb = p_vocc_env->p_cb;

            // Inform upper layer about found service
            p_cb->cb_bond_data(p_con_info->con_lid, p_con_info->svc_cnt, p_vocs_info);

            // Increase service counter
            p_con_info->svc_cnt++;
        }
    }

    // Continue discovery
    arc_vocc_discover_continue(p_con_info, status);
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
__STATIC void arc_vocc_gatt_cb_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

    if (p_con_info)
    {
        do
        {
            // Extract output local index from dummy value
            uint8_t output_lid = ARC_VOCC_DUMMY_GET_OUTPUT_LID(dummy);
            // Pointer to service information
            arc_vocc_out_t* p_out_info = &p_con_info->out_info[output_lid];
            // Characteristic type or notification-capable characteristic type
            uint8_t char_type = GETF(dummy, ARC_VOCC_DUMMY_TYPE);

            // Check if value was read after reception of an incomplete notification
            if (GETB(dummy, ARC_VOCC_DUMMY_LOCAL))
            {
                break;
            }

            // Sanity check
            ASSERT_INFO(GETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY), con_lid, output_lid);

            // Go back to READY state for the connection
            SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY, 0);

            if (status == CO_ERROR_NO_ERROR)
            {
                if (GETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_READ_ERROR))
                {
                    status = GAF_ERR_READ_ERROR;
                }
                else if (p_out_info->cmd_code == ARC_VOCC_SET)
                {
                    // Check that Change Counter value has well been retrieved
                    if (GETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_CHANGE_CNT))
                    {
                        // Write Volume Offset Control Point characteristic
                        status = arc_vocc_write_cp(p_con_info, p_out_info);
                        break;
                    }
                    else
                    {
                        status = GAF_ERR_FAILED;
                    }
                }
            }

            // Clear read error bit
            SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_READ_ERROR, 0);

            // Inform upper layer about command handling completion
            p_vocc_env->p_cb->cb_cmp_evt(p_out_info->cmd_code, status, con_lid, output_lid, char_type);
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
__STATIC void arc_vocc_gatt_cb_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

    if (p_con_info)
    {
        // Extract output local index from dummy value
        uint8_t output_lid = ARC_VOCC_DUMMY_GET_OUTPUT_LID(dummy);
        // Pointer to service information
        arc_vocc_out_t* p_out_info = &p_con_info->out_info[output_lid];
        // Additional parameter for command complete event
        uint8_t param;

        // Sanity check
        ASSERT_INFO(GETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY), con_lid, output_lid);

        // Go back to READY state for the connection
        SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_BUSY, 0);

        do
        {
            if (p_out_info->cmd_code == ARC_VOCC_SET)
            {
                // Characteristic type
                uint8_t char_type = ARC_VOCC_DUMMY_GET_TYPE(dummy);

                if (char_type == ARC_VOC_CHAR_TYPE_CP)
                {
                    if (status == ARC_VOC_ERR_INVALID_CHANGE_CNT)
                    {
                        // Consider that the Change Counter value is no more known
                        SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_CHANGE_CNT, 0);

                        // Check if remaining attempts are allowed
                        if (p_out_info->rem_nb_attempts)
                        {
                            // Read the Offset State characteristic in order to read the current
                            // Change Counter value
                            status = arc_vocc_read(p_con_info, p_out_info, ARC_VOC_CHAR_TYPE_OFFSET, false);

                            if (status == GAF_ERR_NO_ERROR)
                            {
                                break;
                            }
                        }
                        else
                        {
                            status = GAF_ERR_FAILED;
                        }
                    }

                    param = ARC_VOC_SET_TYPE_OFFSET;
                }
                else
                {
                    param = ARC_VOC_SET_TYPE_LOCATION;
                }
            }
            else
            {
                // Additional parameter is the notification-capable characteristic type
                param = GETF(dummy, ARC_VOCC_DUMMY_TYPE);
            }

            if (status == GAF_ERR_NO_ERROR)
            {
                // Increase change counter
                p_out_info->change_cnt++;
            }

            // Inform upper layer about command completion
            p_vocc_env->p_cb->cb_cmp_evt(p_out_info->cmd_code, status, con_lid, output_lid, param);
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
__STATIC void arc_vocc_gatt_cb_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint8_t disc_info,
                                   uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Pointer to Connection information structure
    arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];
    // Pointer to Output information structure
    arc_vocc_out_t* p_out_info = &p_con_info->out_info[p_con_info->svc_cnt];

    if ((disc_info == GATT_SVC_CMPLT)
                    || (disc_info == GATT_SVC_START))
    {
        // Keep start handle
        p_out_info->vocs_info.svc_info.shdl = hdl;
    }

    // Extract service content information
    prf_extract_svc_info(hdl, nb_att, p_atts,
                         ARC_VOC_CHAR_TYPE_MAX, &arc_vocc_vocs_char[0], &p_out_info->vocs_info.char_info[0],
                         ARC_VOC_DESC_TYPE_MAX, &arc_vocc_vocs_desc[0], &p_out_info->vocs_info.desc_info[0]);

    if ((disc_info == GATT_SVC_CMPLT)
            || (disc_info == GATT_SVC_END))
    {
        // Keep end handle
        p_out_info->vocs_info.svc_info.ehdl = hdl + nb_att - 1;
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
__STATIC void arc_vocc_gatt_cb_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                      uint16_t offset, co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

    // Also check that reception of attribute value is expected
    if (p_con_info)
    {
        // Extract output local index from dummy value
        uint8_t output_lid = ARC_VOCC_DUMMY_GET_OUTPUT_LID(dummy);
        // Pointer to service information
        arc_vocc_out_t* p_out_info = &p_con_info->out_info[output_lid];
        // Status
        uint16_t status;

        if (p_out_info->cmd_code == ARC_VOCC_GET_CFG)
        {
            // Retrieve notification-capable characteristic type from dummy value
            uint8_t char_type = ARC_VOCC_DUMMY_GET_TYPE(dummy);

            // Client Characteristic Configuration descriptor
            status = arc_vocc_extract_cli_cfg(p_con_info, p_out_info, p_buf, char_type);
        }
        else // if ((p_out_info->cmd_code == ARC_VOCC_GET) || (p_out_info->cmd_code == ARC_VOCC_OFFSET_SET))
        {
            // Characteristic type
            uint8_t char_type = ARC_VOCC_DUMMY_GET_TYPE(dummy);

            if (char_type == ARC_VOC_CHAR_TYPE_OFFSET)
            {
                // Offset State characteristic
                status = arc_vocc_extract_offset(p_con_info, p_out_info, p_buf, false);
            }
            else if (char_type == ARC_VOC_CHAR_TYPE_LOC)
            {
                // Audio Location characteristic
                status = arc_vocc_extract_location(p_con_info, p_out_info, p_buf);
            }
            else // if (char_type == ARC_VOC_CHAR_TYPE_DESC)
            {
                // Audio Output Description characteristic
                status = arc_vocc_extract_desc(p_con_info, p_out_info, p_buf);
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                && !GETB(dummy, ARC_VOCC_DUMMY_LOCAL))
        {
            // Keep in mind that requested value has been received with an error
            SETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_READ_ERROR, 1);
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
__STATIC void arc_vocc_gatt_cb_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                           uint8_t event_type, bool complete, uint16_t hdl, co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

    // Also check that connection state is correct and that a notification has well been received
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_VOCC_CON_STATUS_STATE) == ARC_VOCC_CON_STATE_READY)
            && (event_type == GATT_NOTIFY))
    {
        // Output local index
        uint8_t output_lid;

        // Look for which attribute a notification has been received
        for (output_lid = 0; output_lid < p_con_info->nb_outputs; output_lid++)
        {
            // Pointer to service information
            arc_vocc_out_t* p_out_info = &p_con_info->out_info[output_lid];

            if (hdl == p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_OFFSET].val_hdl)
            {
                // Offset State characteristic
                arc_vocc_extract_offset(p_con_info, p_out_info, p_buf, true);
                break;
            }
            else if (hdl == p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_LOC].val_hdl)
            {
                // Audio Location characteristic
                arc_vocc_extract_location(p_con_info, p_out_info, p_buf);
                break;
            }
            else if (hdl == p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_DESC].val_hdl)
            {
                if (!complete)
                {
                    // Read the complete Audio Output Description value
                    arc_vocc_read(p_con_info, p_out_info, ARC_VOC_CHAR_TYPE_DESC, true);
                }
                else
                {
                    // Audio Output Description characteristic
                    arc_vocc_extract_desc(p_con_info, p_out_info, p_buf);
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
__STATIC void arc_vocc_gatt_cb_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                          uint16_t shdl, uint16_t ehdl)
{
    do
    {
        // Check that environment for the indicated connection exists
        arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

        if (!p_con_info)
        {
            break;
        }

        if ((GETF(p_con_info->status_bf, ARC_VOCC_CON_STATUS_STATE) == ARC_VOCC_CON_STATE_DISCOVERING))
        {
            // Discovery is in progress, cancel it
            gatt_cli_discover_cancel(con_lid, p_vocc_env->user_lid, 0);
        }
        else
        {
            // Counter
            uint8_t cnt;

            for (cnt = 0; cnt < p_con_info->nb_outputs; cnt++)
            {
                // Pointer to service information
                arc_vocc_out_t* p_out_info = &p_con_info->out_info[cnt];

                if ((p_out_info->vocs_info.svc_info.shdl >= shdl)
                        && (p_out_info->vocs_info.svc_info.shdl <= ehdl))
                {
                    // At least one of the instances is in the indicated range
                    break;
                }
            }

            if (cnt == p_con_info->nb_outputs)
            {
                break;
            }

            for (cnt = 0; cnt < p_con_info->nb_outputs; cnt++)
            {
                // Pointer to service information
                arc_vocc_out_t* p_out_info = &p_con_info->out_info[cnt];

                gatt_cli_event_unregister(con_lid, p_vocc_env->user_lid,
                                          p_out_info->vocs_info.svc_info.shdl,
                                          p_out_info->vocs_info.svc_info.ehdl);
            }
        }

        // Act as if a disconnection had occured on the link
        arc_vocc_disconnect(con_lid);
    } while (0);
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t arc_vocc_gatt_cb = {
    .cb_discover_cmp = arc_vocc_gatt_cb_discover_cmp,
    .cb_read_cmp = arc_vocc_gatt_cb_read_cmp,
    .cb_write_cmp = arc_vocc_gatt_cb_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = arc_vocc_gatt_cb_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = arc_vocc_gatt_cb_att_val,
    .cb_att_val_evt = arc_vocc_gatt_cb_att_val_evt,
    .cb_svc_changed = arc_vocc_gatt_cb_svc_changed,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void arc_vocc_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_vocc_env)
        {
            // Counter
            uint8_t cnt;

            for (cnt = 0; cnt < BLE_CONNECTION_MAX; cnt++)
            {
                // Get pointer to environment for the connection
                arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[cnt];

                if (p_con_info)
                {
                    // Free the Connection information structure
                    ke_free(p_con_info);
                }
            }

            // Free the environment
            ke_free(p_vocc_env);
        }
    }

    // Reset pointer to environment
    p_vocc_env = NULL;
}

void arc_vocc_disconnect(uint8_t con_lid)
{
    if (p_vocc_env)
    {
        // Free the Connection information structure
        arc_vocc_con_free(con_lid);
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t arc_vocc_configure(const arc_vocc_cb_t* p_cb, uint16_t pref_mtu)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Volume Offset Control Client block is not already configured
    if (!p_vocc_env)
    {
        // Check provided callback function
        if (p_cb->cb_cmp_evt
                && p_cb->cb_cfg
                && p_cb->cb_value
                && p_cb->cb_description
                && p_cb->cb_bond_data
                && (p_cb->cb_svc_changed != NULL))
        {
            p_vocc_env = (arc_vocc_env_t*)ke_malloc(sizeof(arc_vocc_env_t), KE_MEM_ENV);

            if (p_vocc_env)
            {
                // Initialize environment
                memset(p_vocc_env, 0, sizeof(arc_vocc_env_t));

                // Keep pointer to set of callback functions
                p_vocc_env->p_cb = p_cb;

                // Register as GATT User Client
                status = gatt_user_cli_register(co_max(L2CAP_COC_MTU_MIN, pref_mtu), 0,
                                                &arc_vocc_gatt_cb, &p_vocc_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_vocc_env);
                    p_vocc_env = NULL;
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

uint16_t arc_vocc_discover(uint8_t con_lid, uint8_t nb_outputs, prf_svc_t* p_svc_hdl)
{
    // Status
    uint16_t status;

    do
    {
        // Check that Volume Offset Control Client block has well been configured and if a new
        // discovery can be started
        if (!p_vocc_env
                || p_vocc_env->p_con_info[con_lid])
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check provided parameters
        if ((con_lid >= BLE_CONNECTION_MAX)
                || !nb_outputs)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Allocate Connection information structure
        status = arc_vocc_con_env_alloc(con_lid, nb_outputs);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to Connection information structure
            arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];
            // Output local index
            uint8_t output_lid;

            // Keep provided service handles
            for (output_lid = 0; output_lid < nb_outputs; output_lid++)
            {
                // Pointer to Output information structure
                arc_vocc_out_t* p_out_info = &p_con_info->out_info[output_lid];

                p_out_info->vocs_info.svc_info.shdl = p_svc_hdl[output_lid].shdl;
                p_out_info->vocs_info.svc_info.ehdl = p_svc_hdl[output_lid].ehdl;
            }

            // Start discovery
            status = arc_vocc_discover_continue(p_con_info, GAF_ERR_NO_ERROR);

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the Connection information structure
                arc_vocc_con_free(con_lid);
            }
        }
    } while (0);

    return (status);
}

uint16_t arc_vocc_restore_bond_data(uint8_t con_lid, uint8_t nb_outputs, arc_vocc_vocs_t* p_vocs_info)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check provided parameters
    if ((con_lid < BLE_CONNECTION_MAX)
            && nb_outputs
            && p_vocs_info)
    {
        // Get pointer to environment for the indicated connection
        arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

        if (!p_con_info)
        {
            // Counter
            uint8_t cnt;

            // Check provided service information
            for (cnt = 0; cnt < nb_outputs; cnt++)
            {
                status = arc_vocc_check_svc(&p_vocs_info[cnt]);

                if (status != CO_ERROR_NO_ERROR)
                {
                    break;
                }
            }

            if (status == CO_ERROR_NO_ERROR)
            {
                // Allocate Connection information structure
                status = arc_vocc_con_env_alloc(con_lid, nb_outputs);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Pointer to connection parameter
                    arc_vocc_con_t* p_con_info = p_vocc_env->p_con_info[con_lid];

                    // Register for reception of events
                    for (cnt = 0; cnt < nb_outputs; cnt++)
                    {
                        // Pointer to Output information structure
                        arc_vocc_out_t* p_out_info = &p_con_info->out_info[cnt];

                        // Copy information for the service
                        memcpy(&p_out_info->vocs_info, &p_vocs_info[cnt], sizeof(arc_vocc_vocs_t));

                        // Register for reception of events
                        gatt_cli_event_register(con_lid, p_vocc_env->user_lid,
                                                p_out_info->vocs_info.svc_info.shdl,
                                                p_out_info->vocs_info.svc_info.ehdl);
                    }

                    // Initialize connection state
                    p_con_info->status_bf = 0;
                    SETF(p_con_info->status_bf, ARC_VOCC_CON_STATUS_STATE, ARC_VOCC_CON_STATE_READY);
                }
            }
        }
        else
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
        }
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }

    return (status);
}

uint16_t arc_vocc_set(uint8_t con_lid, uint8_t output_lid, uint8_t set_type, uint32_t val)
{
    // Pointer to environment for the indicated connection
    arc_vocc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_vocc_out_t* p_out_info;
    // Check if command can be handled now
    uint16_t status = arc_vocc_command_check(con_lid, &p_con_info, output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (set_type == ARC_VOC_SET_TYPE_OFFSET)
        {
            // Offset value
            int16_t offset = (int16_t)val;

            // Check provided parameters
            if ((offset >= ARC_VOC_OFFSET_MIN)
                    && (offset <= ARC_VOC_OFFSET_MAX))
            {
                // Keep provided parameters in mind
                p_out_info->offset = offset;
                p_out_info->rem_nb_attempts = 2;

                // Check if Change Counter value is already known
                if (GETB(p_out_info->status_bf, ARC_VOCC_OUT_STATUS_CHANGE_CNT))
                {
                    // Write the Volume Offset Control Point characteristic
                    status = arc_vocc_write_cp(p_con_info, p_out_info);
                }
                else
                {
                    // Read the Offset State characteristic in order to read the current Change Counter value
                    status = arc_vocc_read(p_con_info, p_out_info, ARC_VOC_CHAR_TYPE_OFFSET, false);
                }
            }
            else
            {
                status = GAF_ERR_INVALID_PARAM;
            }
        }
        else if (set_type == ARC_VOC_SET_TYPE_LOCATION)
        {
            // Check if Audio Location characteristic is writable for the indicated instance
            if (p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_LOC].prop & PROP(WC))
            {
                // Write the Audio Location characteristic
                status = arc_vocc_write_loc(p_con_info, p_out_info, val);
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

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep command code
            p_out_info->cmd_code = ARC_VOCC_SET;
        }
    }

    return (status);
}

uint16_t arc_vocc_set_description(uint8_t con_lid, uint8_t output_lid, uint16_t desc_len, uint8_t* p_desc)
{
    // Pointer to environment for the indicated connection
    arc_vocc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_vocc_out_t* p_out_info;
    // Check if command can be handled now
    uint16_t status = arc_vocc_command_check(con_lid, &p_con_info, output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if Audio Output Description characteristic is writable for the indicated instance
        if (p_out_info->vocs_info.char_info[ARC_VOC_CHAR_TYPE_DESC].prop & PROP(WC))
        {
            // As write without response is used, check that length is not larger than minimum MTU
            // for the connection
            if (desc_len <= (gatt_bearer_mtu_min_get(con_lid) - GATT_WRITE_NO_RESP_HEADER_LEN))
            {
                // Keep command code
                p_out_info->cmd_code = ARC_VOCC_SET_DESCRIPTION;

                // Write the Audio Output Description characteristic
                status = arc_vocc_write_desc(p_con_info, p_out_info, desc_len, p_desc);
            }
            else
            {
                status = GAF_ERR_INVALID_PARAM;
            }
        }
        else
        {
            status = GAF_ERR_PEER_NOT_SUPPORT;
        }
    }

    return (status);
}

uint16_t arc_vocc_get(uint8_t con_lid, uint8_t output_lid, uint8_t char_type)
{
    // Pointer to environment for the indicated connection
    arc_vocc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_vocc_out_t* p_out_info;
    // Check if command can be handled now
    uint16_t status = arc_vocc_command_check(con_lid, &p_con_info, output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if provided characteristic is readable
        if ((char_type == ARC_VOC_CHAR_TYPE_OFFSET)
                || (char_type == ARC_VOC_CHAR_TYPE_LOC)
                || (char_type == ARC_VOC_CHAR_TYPE_DESC))
        {
            // Keep command code
            p_out_info->cmd_code = ARC_VOCC_GET;

            // Read the indicated characteristic
            status = arc_vocc_read(p_con_info, p_out_info, char_type, false);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_vocc_get_cfg(uint8_t con_lid, uint8_t output_lid, uint8_t char_type)
{
    // Pointer to environment for the indicated connection
    arc_vocc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_vocc_out_t* p_out_info;
    // Check if command can be handled now
    uint16_t status = arc_vocc_command_check(con_lid, &p_con_info, output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided notyfiable characteristic type
        status = arc_vocc_char_type_check(p_out_info, char_type);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep command code
            p_out_info->cmd_code = ARC_VOCC_GET_CFG;

            // Read the indicated Client Characteristic Configuration descriptor
            status = arc_vocc_read_cli_cfg(p_con_info, p_out_info, char_type);
        }
    }

    return (status);
}

uint16_t arc_vocc_set_cfg(uint8_t con_lid, uint8_t output_lid, uint8_t char_type, uint8_t enable)
{
    // Pointer to environment for the indicated connection
    arc_vocc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_vocc_out_t* p_out_info;
    // Check if command can be handled now
    uint16_t status = arc_vocc_command_check(con_lid, &p_con_info, output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided notyfiable characteristic type
        status = arc_vocc_char_type_check(p_out_info, char_type);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep command code
            p_out_info->cmd_code = ARC_VOCC_SET_CFG;

            // Write the indicated Client Characteristic Configuration descriptor
            status = arc_vocc_write_cli_cfg(p_con_info, p_out_info, char_type, enable);
        }
    }

    return (status);
}

#endif //(GAF_ARC_VOCC)

/// @} ARC_VOCC
