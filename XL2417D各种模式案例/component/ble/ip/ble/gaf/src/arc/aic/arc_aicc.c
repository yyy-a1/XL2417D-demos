/**
 ****************************************************************************************
 *
 * @file arc_aicc.c
 *
 * @brief Audio Rendering Control - Audio Input Control Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_AICC Audio Rendering Control - Audio Input Control Client
 * @{
****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_aicc.h"        // Audio Input Control Client Definitions

#if (GAF_ARC_AICC)

#include "gaf_int.h"         // Generic Audio Internal Definitions

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// States for a connection
enum arc_aicc_con_state
{
    /// Discovering
    ARC_AICC_CON_STATE_DISCOVERING = 0,
    /// Ready
    ARC_AICC_CON_STATE_READY,
};

/// Connection status bit field meaning
enum arc_aicc_con_status_bf
{
    /// State
    ARC_AICC_CON_STATUS_STATE_LSB = 0,
    ARC_AICC_CON_STATUS_STATE_MASK = 0x03,
};

/// Input management status bit field meaning
enum arc_aicc_in_status_bf
{
    /// Indicate if an error has been detected in a read value
    ARC_AICC_IN_STATUS_READ_ERROR_POS = 0,
    ARC_AICC_IN_STATUS_READ_ERROR_BIT = CO_BIT(ARC_AICC_IN_STATUS_READ_ERROR_POS),

    /// Indicate if Change Counter is known
    ARC_AICC_IN_STATUS_CHANGE_CNT_POS = 1,
    ARC_AICC_IN_STATUS_CHANGE_CNT_BIT = CO_BIT(ARC_AICC_IN_STATUS_CHANGE_CNT_POS),

    /// Indicate if a procedure is in progress
    ARC_AICC_IN_STATUS_BUSY_POS = 2,
    ARC_AICC_IN_STATUS_BUSY_BIT = CO_BIT(ARC_AICC_IN_STATUS_BUSY_POS),
};

/// Dummy value bit field meaning
enum arc_aicc_dummy_bf
{
    /// Input local index
    ARC_AICC_DUMMY_INPUT_LID_LSB = 0,
    ARC_AICC_DUMMY_INPUT_LID_MASK = 0x00FF,

    /// (Notification-capable) Characteristic type
    ARC_AICC_DUMMY_TYPE_LSB = 8,
    ARC_AICC_DUMMY_TYPE_MASK = 0x0F00,

    /// Indicate if read request is a local read request (not triggered by reception of upper layer command)
    /// Only for Audio Input Description characteristic
    ARC_AICC_DUMMY_LOCAL_POS = 12,
    ARC_AICC_DUMMY_LOCAL_BIT = CO_BIT(ARC_AICC_DUMMY_LOCAL_POS),
};

/*
 * MACROS
 ****************************************************************************************
 */

/// Create dummy value provided to GATT
#define ARC_AICC_DUMMY(type, input_lid)         (input_lid | (type << ARC_AICC_DUMMY_TYPE_LSB))
/// Extract output value from dummy value provided to GATT
#define ARC_AICC_DUMMY_GET_INPUT_LID(dummy)     (GETF(dummy, ARC_AICC_DUMMY_INPUT_LID))
/// Extract type value from dummy value provided to GATT
#define ARC_AICC_DUMMY_GET_TYPE(dummy)          (GETF(dummy, ARC_AICC_DUMMY_TYPE))

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Input information structure
typedef struct arc_aicc_in
{
    /// Command code of command currently handled
    uint16_t cmd_code;
    /// Opcode for ARC_AICC_CONTROL command
    uint8_t opcode;
    /// Gain Setting for ARC_AICC_CONTROL command
    int8_t gain;
    /// Remaining number of attempts for ARC_AICC_CONTROL command
    uint8_t rem_nb_attempts;
    /// Change Counter
    uint8_t change_cnt;
    /// Status bit field (@see enum arc_aicc_in_status_bf)
    uint8_t status_bf;
    /// Input local index
    uint8_t input_lid;
    /// Rendering of Audio Input Control Service
    arc_aicc_aics_t aics_info;
} arc_aicc_in_t;

/// Connection information structure
typedef struct arc_aicc_con
{
    /// Status bit field (@see enum arc_aicc_con_status_bf)
    uint8_t status_bf;
    /// Number of inputs supported by peer device
    uint8_t nb_inputs;
    /// Connection local index
    uint8_t con_lid;
    /// Found number of services
    uint8_t svc_cnt;
    /// Input information structure
    arc_aicc_in_t in_info[__ARRAY_EMPTY];
} arc_aicc_con_t;

/// Audio Input Control Client environment structure
typedef struct arc_aicc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const arc_aicc_cb_t* p_cb;
    /// Pointer to Connection information structures
    arc_aicc_con_t* p_con_info[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
} arc_aicc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Audio Input Control Client environment
__STATIC arc_aicc_env_t* p_aicc_env;

/// State machine used to retrieve Audio Input Control Service characteristics information
__STATIC const prf_char_def_t arc_aicc_aics_char[ARC_AIC_CHAR_TYPE_MAX] =
{
    /// Input State characteristic
    [ARC_AIC_CHAR_TYPE_STATE] = {GATT_CHAR_INPUT_STATE, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Gain Setting Properties characteristic
    [ARC_AIC_CHAR_TYPE_GAIN_PROP] = {GATT_CHAR_GAIN_PROP, ATT_REQ(PRES, MAND),  PROP(RD)},
    /// Input Type characteristic
    [ARC_AIC_CHAR_TYPE_TYPE] = {GATT_CHAR_INPUT_TYPE, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Input Status characteristic
    [ARC_AIC_CHAR_TYPE_STATUS] = {GATT_CHAR_INPUT_STATUS, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Audio Input Control Point characteristic
    [ARC_AIC_CHAR_TYPE_CP] = {GATT_CHAR_INPUT_CP, ATT_REQ(PRES, MAND), PROP(WR)},
    /// Audio Input Description characteristic
    [ARC_AIC_CHAR_TYPE_DESC] = {GATT_CHAR_INPUT_DESC, ATT_REQ(PRES, MAND), PROP(RD)},
};

/// State machine used to retrieve Audio Input Control Service descriptors information
__STATIC const prf_desc_def_t arc_aicc_aics_desc[ARC_AIC_DESC_TYPE_MAX] =
{
    /// Input State client characteristic configuration descriptor
    [ARC_AIC_DESC_TYPE_CCC_STATE] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ARC_AIC_CHAR_TYPE_STATE},
    /// Audio Location client characteristic configuration descriptor
    [ARC_AIC_DESC_TYPE_CCC_STATUS] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ARC_AIC_CHAR_TYPE_STATUS},
    /// Audio Input Description client characteristic configuration descriptor
    [ARC_AIC_DESC_TYPE_CCC_DESC] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ARC_AIC_CHAR_TYPE_DESC},
};

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

void arc_aicc_disconnect(uint8_t con_lid);

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Allocate, prepare a buffer and start a write procedure for Client Characteristic Configuration descriptor
 * of either Input State or Input Status or Audio Input Description characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] p_in_info          Pointer to Input information structure
 * @param[in] char_type          Characteristic type
 * @param[in] enable             Indicate if sending of notifications must be enabled or not
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_write_cli_cfg(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, uint8_t char_type,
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
        uint16_t dummy = ARC_AICC_DUMMY(char_type, p_in_info->input_lid);
        // Handle
        uint16_t hdl = p_in_info->aics_info.desc_info[char_type].desc_hdl;

        // Fill the buffer
        co_write16p(p_data, co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND));

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_aicc_env->user_lid, dummy, GATT_WRITE, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the input
            SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY, 1);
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
 * @brief Allocate, prepare a buffer and start a write procedure for Audio Input Control Point characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_in_info      Pointer to Input information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_write_cp(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info)
{
    // Status
    uint16_t status;
    // Buffer provided to GATT
    co_buf_t* p_buf;
    // Data length
    uint16_t data_len = (p_in_info->opcode == ARC_AIC_OPCODE_SET_GAIN) ? ARC_AIC_CP_LEN_MAX : ARC_AIC_CP_LEN_MIN;

    // Allocate a buffer
    if (prf_buf_alloc(&p_buf, data_len) == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Dummy parameter provided to GATT
        uint16_t dummy = ARC_AICC_DUMMY(ARC_AIC_CHAR_TYPE_CP, p_in_info->input_lid);
        // Handle
        uint16_t hdl = p_in_info->aics_info.char_info[ARC_AIC_CHAR_TYPE_CP].val_hdl;

        // Fill the buffer
        *(p_data + ARC_AIC_CP_POS_OPCODE) = p_in_info->opcode;
        *(p_data + ARC_AIC_CP_POS_CHANGE_CNT) = p_in_info->change_cnt;

        if (p_in_info->opcode == ARC_AIC_OPCODE_SET_GAIN)
        {
            *(p_data + ARC_AIC_CP_POS_GAIN) = p_in_info->gain;
        }

        // Decrease remaining number of attempts if needed
        if (p_in_info->rem_nb_attempts != 0)
        {
            p_in_info->rem_nb_attempts--;
        }

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_aicc_env->user_lid, dummy, GATT_WRITE, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the input
            SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY, 1);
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
 * @brief Allocate, prepare a buffer and start a write procedure for Audio Input Description characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_in_info      Pointer to Input information structure
 * @param[in] val_len        Value length
 * @param[in] p_val          Pointer to value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_write_long(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, uint16_t val_len,
                                      uint8_t *p_val)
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
        uint16_t dummy = ARC_AICC_DUMMY(ARC_AIC_CHAR_TYPE_DESC, p_in_info->input_lid);;
        // Handle
        uint16_t hdl = p_in_info->aics_info.char_info[ARC_AIC_CHAR_TYPE_DESC].val_hdl;

        // Fill the buffer
        memcpy(p_data, p_val, val_len);

        // Provide the buffer to GATT
        status = gatt_cli_write(p_con_info->con_lid, p_aicc_env->user_lid, dummy, GATT_WRITE_NO_RESP, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to BUSY state for the input
            SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY, 1);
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
 * @brief Initiate a read procedure for Client Characteristic Configuration descriptor for either Input State or
 * Input Status or Audio Input Description characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] p_in_info          Pointer to Input information structure
 * @param[in] char_type          Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_read_cli_cfg(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, uint8_t char_type)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_in_info->aics_info.desc_info[char_type].desc_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = ARC_AICC_DUMMY(char_type, p_in_info->input_lid);

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_aicc_env->user_lid, dummy, hdl, 0, 0);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Go to BUSY state for the input
        SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY, 1);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Initiate a read procedure for either Input State or Gain Setting Properties or Input Type or Input Status
 * or Audio Input Description characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_in_info      Pointer to Input information structure
 * @param[in] char_type      Characteristic type
 * @param[in] local          Indicate if read is locally triggered
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_read(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, uint8_t char_type, bool local)
{
    // Status
    uint16_t status;
    // Handle
    uint16_t hdl = p_in_info->aics_info.char_info[char_type].val_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = ARC_AICC_DUMMY(char_type, p_in_info->input_lid);

    // Set local bit in the dummy value
    SETB(dummy, ARC_AICC_DUMMY_LOCAL, local);

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_aicc_env->user_lid, dummy, hdl, 0, 0);

    if ((status == GAF_ERR_NO_ERROR)
            && (local == false))
    {
        // Go to BUSY state for the input
        SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY, 1);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Client Characteristic Configuration descriptor for
 * either Input State or Input Status or Audio Input Description characteristic
 *
 * @param[in] p_con_info         Pointer to Connection information structure
 * @param[in] p_in_info          Pointer to Input information structure
 * @param[in] p_buf              Pointer to Buffer structure
 * @param[in] char_type          Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_extract_cli_cfg(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, co_buf_t* p_buf,
                                           uint8_t char_type)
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
            p_aicc_env->p_cb->cb_cfg(p_con_info->con_lid, p_in_info->input_lid, char_type,
                                         (cli_cfg_val == PRF_CLI_START_NTF) ? true : false);

            // No error detected
            status = GAF_ERR_NO_ERROR;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Input State characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_in_info      Pointer to Input information structure
 * @param[in] p_buf          Pointer to Buffer structure
 * @param[in] event          Indicate if value has been receive through a notification or through the read procedure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_extract_state(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, co_buf_t* p_buf,
                                         bool event)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    // Check length of received data
    if (p_buf->data_len == ARC_AIC_STATE_LEN)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract Gain Setting, Mute, Gain Mode and Change Counter values
        int8_t gain = (int8_t)(*(p_data + ARC_AIC_STATE_POS_GAIN));
        uint8_t mute = *(p_data + ARC_AIC_STATE_POS_MUTE);
        uint8_t mode = *(p_data + ARC_AIC_STATE_POS_GAIN_MODE);
        uint8_t change_cnt = *(p_data + ARC_AIC_STATE_POS_CHANGE_CNT);

        // Check received values
        if ((mute < ARC_AIC_MUTE_MAX)
                && (mode < ARC_AIC_GAIN_MODE_MAX))
        {
            // Keep the received Change Counter value
            p_in_info->change_cnt = change_cnt;

            // Change counter is now known
            SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_CHANGE_CNT, 1);

            if (event || (p_in_info->cmd_code == ARC_AICC_GET))
            {
                // Inform the upper layer about the received value
                p_aicc_env->p_cb->cb_gain(p_con_info->con_lid, p_in_info->input_lid, gain, mute, mode);
            }

            // No error detected
            status = GAF_ERR_NO_ERROR;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Gain Setting Properties characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_in_info      Pointer to Input information structure
 * @param[in] p_buf          Pointer to Buffer structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_extract_gain_prop(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    // Check length of received data
    if (p_buf->data_len == ARC_AIC_GAIN_PROP_LEN)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Gain Setting Units, Gain Setting Minimum and Gain Settings Maximum values
        uint8_t unit = *(p_data + ARC_AIC_GAIN_PROP_POS_UNITS);
        int8_t min = *(p_data + ARC_AIC_GAIN_PROP_POS_MIN);
        int8_t max = *(p_data + ARC_AIC_GAIN_PROP_POS_MAX);

        // Check received values
        if (min <= max)
        {
            // Inform the upper layer about the received value
            p_aicc_env->p_cb->cb_gain_prop(p_con_info->con_lid, p_in_info->input_lid, unit, min, max);

            // No error detected
            status = GAF_ERR_NO_ERROR;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for either Input Type or Input Status characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_in_info      Pointer to Input information structure
 * @param[in] p_buf          Pointer to Buffer structure
 * @param[in] char_type      Characteristic type

 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_extract_short(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, co_buf_t* p_buf,
                                         uint8_t char_type)
{
    // Pointer to buffer data part
    uint8_t* p_data = co_buf_data(p_buf);
    // Value
    uint8_t val = *p_data;

    // Inform the upper layer about the received value
    p_aicc_env->p_cb->cb_value(p_con_info->con_lid, p_in_info->input_lid, char_type, val);

    return (GAF_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Audio Input Description characteristic
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 * @param[in] p_in_info      Pointer to Input information structure
 * @param[in] p_buf          Pointer to Buffer structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_extract_long(arc_aicc_con_t* p_con_info, arc_aicc_in_t* p_in_info, co_buf_t* p_buf)
{
    // Inform the upper layer about the received value
    p_aicc_env->p_cb->cb_description(p_con_info->con_lid, p_in_info->input_lid, p_buf->data_len,
                                         co_buf_data(p_buf));

    return (GAF_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Check that Audio Input Control Service content is valid
 *
 * @param[in] p_aics_info       Pointer to Audio Input Control Service content description structure
 *
 * @return An error status (@see enum arc_err)
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_check_svc(arc_aicc_aics_t* p_aics_info)
{
    // Status
    uint16_t status;

    if ((p_aics_info->svc_info.shdl != GATT_INVALID_HDL)
            && (p_aics_info->svc_info.ehdl != GATT_INVALID_HDL)
            && (p_aics_info->svc_info.shdl < p_aics_info->svc_info.ehdl))
    {
        // Check provided service information
        status = prf_check_svc_validity(ARC_AIC_CHAR_TYPE_MAX, &p_aics_info->char_info[0], &arc_aicc_aics_char[0],
                                        ARC_AIC_DESC_TYPE_MAX, &p_aics_info->desc_info[0], &arc_aicc_aics_desc[0]);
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
 * @param[in] input_lid      Input local index
 * @param[out] pp_in_info    Pointer at which pointer to Input information structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_command_check(uint8_t con_lid, arc_aicc_con_t** pp_con_info, uint8_t input_lid,
                                         arc_aicc_in_t** pp_in_info)
{
    // Status
    uint16_t status;

    // Check that module has been initialized
    if (p_aicc_env && p_aicc_env->p_cb)
    {
        // Check provided connection index
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Get pointer to environment for the indicated connection
            arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

            // Check if command can be performed for the indicated connection
            if (p_con_info)
            {
                if (GETF(p_con_info->status_bf, ARC_AICC_CON_STATUS_STATE) == ARC_AICC_CON_STATE_READY)
                {
                    // Return the Connection information structure
                    *pp_con_info = p_con_info;

                    // Check output local index
                    if (input_lid < p_con_info->nb_inputs)
                    {
                        // Return the Input information structure
                        *pp_in_info = &p_con_info->in_info[input_lid];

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
 * @brief
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_con_alloc(uint8_t con_lid, uint8_t nb_inputs)
{
    // Status
    uint16_t status;
    // Size of Connection information structure
    uint16_t env_size = sizeof(arc_aicc_con_t) + (nb_inputs * sizeof(arc_aicc_in_t));
    // Allocate Connection information structure
    arc_aicc_con_t* p_con_info = (arc_aicc_con_t*)ke_malloc(env_size, KE_MEM_ENV);

    if (p_con_info)
    {
        // Input local index
        uint8_t input_lid;

        // Initialize memory content
        memset(p_con_info, 0, env_size);

        // Keep address of allocated environment
        p_aicc_env->p_con_info[con_lid] = p_con_info;

        // Fill the environment
        p_con_info->con_lid = con_lid;
        p_con_info->nb_inputs = nb_inputs;

        // Keep provided service handles
        for (input_lid = 0; input_lid < nb_inputs; input_lid++)
        {
            // Pointer to service information
            arc_aicc_in_t* p_in_info = &p_con_info->in_info[input_lid];

            p_in_info->input_lid = input_lid;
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
__STATIC void arc_aicc_con_free(uint8_t con_lid)
{
    if (p_aicc_env->p_con_info[con_lid])
    {
        // Free the indicated Connection information structure
        ke_free(p_aicc_env->p_con_info[con_lid]);
        p_aicc_env->p_con_info[con_lid] = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief
 ****************************************************************************************
 */
__STATIC uint16_t arc_aicc_discover_continue(arc_aicc_con_t* p_con_info, uint16_t status)
{
    // Indicated if discovery is finished
    bool finished = (p_con_info->svc_cnt == p_con_info->nb_inputs);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (!finished)
        {
            // Pointer to Input environemnt
            arc_aicc_in_t* p_in_info = &p_con_info->in_info[p_con_info->svc_cnt];
            // Service UUID
            uint16_t uuid = GATT_SVC_AUDIO_INPUT_CONTROL;

            // Start discovery of Audio Input Control Service in peer device database
            status = gatt_cli_discover_svc(p_con_info->con_lid, p_aicc_env->user_lid, 0,
                                           GATT_DISCOVER_SVC_SECONDARY_BY_UUID, true,
                                           p_in_info->aics_info.svc_info.shdl, p_in_info->aics_info.svc_info.ehdl,
                                           GATT_UUID_16, (const uint8_t*)&uuid);

            if (status == GAF_ERR_NO_ERROR)
            {
                p_in_info->aics_info.svc_info.shdl = GATT_INVALID_HDL;
                p_in_info->aics_info.svc_info.ehdl = GATT_INVALID_HDL;
            }
        }
    }

    if (finished
            || (status != GAF_ERR_NO_ERROR))
    {
        // Pointer to set of callback functions for communication with upper layer
        const arc_aicc_cb_t* p_cb = p_aicc_env->p_cb;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Input local index
            uint8_t input_lid;

            // Module ready for this connection
            SETF(p_con_info->status_bf, ARC_AICC_CON_STATUS_STATE, ARC_AICC_CON_STATE_READY);

            for (input_lid = 0; input_lid < p_con_info->nb_inputs; input_lid++)
            {
                // Pointer to Input environment
                arc_aicc_in_t* p_in_info = &p_con_info->in_info[input_lid];

                // Register for reception of events
                gatt_cli_event_register(p_con_info->con_lid, p_aicc_env->user_lid,
                                        p_in_info->aics_info.svc_info.shdl, p_in_info->aics_info.svc_info.ehdl);
            }
        }
        else
        {
            // Free the Connection information structure
            arc_aicc_con_free(p_con_info->con_lid);
        }

        // Inform upper layers about end of procedure
        p_cb->cb_cmp_evt(ARC_AICC_DISCOVER, status, p_con_info->con_lid, 0, 0);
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
__STATIC void arc_aicc_gatt_cb_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                            uint16_t status)
{
    // Get environment for indicated connection
    arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

    if (status == GAP_ERR_NO_ERROR)
    {
        // Pointer to Input environment
        arc_aicc_in_t* p_in_info = &p_con_info->in_info[p_con_info->svc_cnt];
        // Pointer to Audio Input Control Service content description structure
        arc_aicc_aics_t* p_aics_info = &p_in_info->aics_info;

        // Check content of service
        status = arc_aicc_check_svc(p_aics_info);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to set of callback functions for communication with upper layer
            const arc_aicc_cb_t* p_cb = p_aicc_env->p_cb;

            // Inform upper layer about found service
            p_cb->cb_bond_data(p_con_info->con_lid, p_con_info->svc_cnt, p_aics_info);

            // Increase service counter
            p_con_info->svc_cnt++;
        }
    }

    // Continue discovery
    arc_aicc_discover_continue(p_con_info, status);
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
__STATIC void arc_aicc_gatt_cb_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

    if (p_con_info)
    {
        do
        {
            // Extract input local index from dummy value
            uint8_t input_lid = ARC_AICC_DUMMY_GET_INPUT_LID(dummy);
            // Pointer to service information
            arc_aicc_in_t* p_in_info = &p_con_info->in_info[input_lid];
            // Characteristic type or notification-capable characteristic type
            uint8_t char_type = GETF(dummy, ARC_AICC_DUMMY_TYPE);

            // Check if value was read after reception of an incomplete notification
            if (GETB(dummy, ARC_AICC_DUMMY_LOCAL))
            {
                break;
            }

            // Sanity check
            ASSERT_INFO(GETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY), con_lid, input_lid);

            // Go back to READY state for the connection
            SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY, 0);

            if (status == CO_ERROR_NO_ERROR)
            {
                if (GETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_READ_ERROR))
                {
                    status = GAF_ERR_READ_ERROR;
                }
                else if (p_in_info->cmd_code == ARC_AICC_CONTROL)
                {
                    // Check that Change Counter value has well been retrieved
                    if (GETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_CHANGE_CNT))
                    {
                        // Write Audio Input Control Point characteristic
                        status = arc_aicc_write_cp(p_con_info, p_in_info);
                        break;
                    }
                    else
                    {
                        status = GAF_ERR_FAILED;
                    }
                }
            }

            // Clear read error bit
            SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_READ_ERROR, 0);

            // Inform upper layer about command handling completion
            p_aicc_env->p_cb->cb_cmp_evt(p_in_info->cmd_code, status, con_lid, input_lid, char_type);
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
__STATIC void arc_aicc_gatt_cb_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Get environment for indicated connection
    arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

    // Check that connection still exists
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_AICC_CON_STATUS_STATE) == ARC_AICC_CON_STATE_READY))
    {
        // Extract input local index from dummy value
        uint8_t input_lid = ARC_AICC_DUMMY_GET_INPUT_LID(dummy);
        // Pointer to Input information structure
        arc_aicc_in_t* p_in_info = &p_con_info->in_info[input_lid];
        // Additional parameter for command complete event
        uint8_t param = 0;

        // Sanity check
        ASSERT_INFO(GETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY), con_lid, input_lid);

        // Go back to READY state for the input
        SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_BUSY, 0);

        do
        {
            if (p_in_info->cmd_code == ARC_AICC_CONTROL)
            {
                if (status == ARC_AIC_ERR_INVALID_CHANGE_CNT)
                {
                    // Consider that the Change Counter value is no more known
                    SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_CHANGE_CNT, 0);

                    // Check if remaining attempts are allowed
                    if (p_in_info->rem_nb_attempts)
                    {
                        // Read the Input State characteristic in order to read the current
                        // Change Counter value
                        status = arc_aicc_read(p_con_info, p_in_info, ARC_AIC_CHAR_TYPE_STATE, false);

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

                // Additional parameter is the operation code
                param = p_in_info->opcode;
            }
            else
            {
                // Additional parameter is the notification-capable characteristic type
                param = GETF(dummy, ARC_AICC_DUMMY_TYPE);
            }

            if (status == GAF_ERR_NO_ERROR)
            {
                // Increase change counter
                p_in_info->change_cnt++;
            }

            // Inform upper layer about command completion
            p_aicc_env->p_cb->cb_cmp_evt(p_in_info->cmd_code, status, con_lid, input_lid, param);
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
__STATIC void arc_aicc_gatt_cb_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                   uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Get environment for indicated connection
    arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];
    // Pointer to Input environment
    arc_aicc_in_t* p_in_info = &p_con_info->in_info[p_con_info->svc_cnt];

    if ((disc_info == GATT_SVC_CMPLT)
                    || (disc_info == GATT_SVC_START))
    {
        // Keep start handle
        p_in_info->aics_info.svc_info.shdl = hdl;
    }

    // Extract service content information
    prf_extract_svc_info(hdl, nb_att, p_atts,
                         ARC_AIC_CHAR_TYPE_MAX, &arc_aicc_aics_char[0], &p_in_info->aics_info.char_info[0],
                         ARC_AIC_DESC_TYPE_MAX, &arc_aicc_aics_desc[0], &p_in_info->aics_info.desc_info[0]);

    if ((disc_info == GATT_SVC_CMPLT)
            || (disc_info == GATT_SVC_END))
    {
        // Keep end handle
        p_in_info->aics_info.svc_info.ehdl = hdl + nb_att - 1;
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
__STATIC void arc_aicc_gatt_cb_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                      uint16_t offset, co_buf_t* p_buf)
{
    // Get environment for indicated connection
    arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

    // Check that connection still exists
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_AICC_CON_STATUS_STATE) == ARC_AICC_CON_STATE_READY))
    {
        // Extract input local index from dummy value
        uint8_t input_lid = ARC_AICC_DUMMY_GET_INPUT_LID(dummy);
        // Pointer to Input information structure
        arc_aicc_in_t* p_in_info = &p_con_info->in_info[input_lid];
        // Status
        uint16_t status;

        if (p_in_info->cmd_code == ARC_AICC_GET_CFG)
        {
            // Retrieve notification-capable characteristic type from dummy value
            uint8_t char_type = ARC_AICC_DUMMY_GET_TYPE(dummy);

            // Client Characteristic Configuration descriptor
            status = arc_aicc_extract_cli_cfg(p_con_info, p_in_info, p_buf, char_type);
        }
        else // if ((p_in_info->cmd_code == ARC_AICC_GET) || (p_in_info->cmd_code == ARC_AICC_CONTROL))
        {
            // Characteristic type
            uint8_t char_type = ARC_AICC_DUMMY_GET_TYPE(dummy);

            if (char_type == ARC_AIC_CHAR_TYPE_STATE)
            {
                // Input State characteristic
                status = arc_aicc_extract_state(p_con_info, p_in_info, p_buf, false);
            }
            else if (char_type == ARC_AIC_CHAR_TYPE_GAIN_PROP)
            {
                // Gain Setting Properties characteristic
                status = arc_aicc_extract_gain_prop(p_con_info, p_in_info, p_buf);
            }
            else if ((char_type == ARC_AIC_CHAR_TYPE_TYPE)
                        || (char_type == ARC_AIC_CHAR_TYPE_STATUS))
            {
                // Input Type or Input Status characteristic
                status = arc_aicc_extract_short(p_con_info, p_in_info, p_buf, char_type);
            }
            else // if (char_type == ARC_AIC_CHAR_TYPE_DESC)
            {
                // Audio Input Description characteristic
                status = arc_aicc_extract_long(p_con_info, p_in_info, p_buf);
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                && !GETB(dummy, ARC_AICC_DUMMY_LOCAL))
        {
            // Keep in mind that requested value has been received with an error
            SETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_READ_ERROR, 1);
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
__STATIC void arc_aicc_gatt_cb_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                          uint8_t event_type, bool complete, uint16_t hdl, co_buf_t* p_buf)
{
    // Get environment for indicated connection
    arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

    // Check that connection state is correct and that a notification has well been received
    if (p_con_info
            && (GETF(p_con_info->status_bf, ARC_AICC_CON_STATUS_STATE) == ARC_AICC_CON_STATE_READY)
            && (event_type == GATT_NOTIFY))
    {
        // Input local index
        uint8_t input_lid;

        // Look for which attribute a notification has been received
        for (input_lid = 0; input_lid < p_con_info->nb_inputs; input_lid++)
        {
            // Pointer to Input information structure
            arc_aicc_in_t* p_in_info = &p_con_info->in_info[input_lid];

            if (hdl == p_in_info->aics_info.char_info[ARC_AIC_CHAR_TYPE_STATE].val_hdl)
            {
                // Input State characteristic
                arc_aicc_extract_state(p_con_info, p_in_info, p_buf, true);
                break;
            }
            else if (hdl == p_in_info->aics_info.char_info[ARC_AIC_CHAR_TYPE_STATUS].val_hdl)
            {
                // Input Status characteristic
                arc_aicc_extract_short(p_con_info, p_in_info, p_buf, ARC_AIC_CHAR_TYPE_STATUS);
                break;
            }
            else if (hdl == p_in_info->aics_info.char_info[ARC_AIC_CHAR_TYPE_DESC].val_hdl)
            {
                if (!complete)
                {
                    // Read the complete Audio Input Description value
                    arc_aicc_read(p_con_info, p_in_info, ARC_AIC_CHAR_TYPE_DESC, true);
                }
                else
                {
                    // Audio Input Description characteristic
                    arc_aicc_extract_long(p_con_info, p_in_info, p_buf);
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
 * @brief Callback function called by GATT when it is notified about a service changed for a range of attributes
 * handles or when an attribute transaction is ended due to an out of ynchronization error
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] out_of_sync   Indicate if synchronization has been lost
 * @param[in] shdl          Start handle
 * @param[in] ehdl          End handle
 ****************************************************************************************
 */
__STATIC void arc_aicc_gatt_cb_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync, uint16_t shdl,
                                           uint16_t ehdl)
{
    do
    {
        // Check that environment for the indicated connection exists
        arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

        if (!p_con_info)
        {
            break;
        }

        if ((GETF(p_con_info->status_bf, ARC_AICC_CON_STATUS_STATE) == ARC_AICC_CON_STATE_DISCOVERING))
        {
            // Discovery is in progress, cancel it
            gatt_cli_discover_cancel(con_lid, p_aicc_env->user_lid, 0);
        }
        else
        {
            // Counter
            uint8_t cnt;

            for (cnt = 0; cnt < p_con_info->nb_inputs; cnt++)
            {
                // Pointer to service information
                arc_aicc_in_t* p_in_info = &p_con_info->in_info[cnt];

                if ((p_in_info->aics_info.svc_info.shdl >= shdl)
                        && (p_in_info->aics_info.svc_info.shdl <= ehdl))
                {
                    // At least one of the instances is in the indicated range
                    break;
                }
            }

            if (cnt == p_con_info->nb_inputs)
            {
                break;
            }

            for (cnt = 0; cnt < p_con_info->nb_inputs; cnt++)
            {
                // Pointer to service information
                arc_aicc_in_t* p_in_info = &p_con_info->in_info[cnt];

                gatt_cli_event_unregister(con_lid, p_aicc_env->user_lid, p_in_info->aics_info.svc_info.shdl,
                                          p_in_info->aics_info.svc_info.ehdl);
            }
        }

        // Act as if a disconnection had occurred on the link
        arc_aicc_disconnect(con_lid);
    } while (0);
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t arc_aicc_gatt_cb = {
    .cb_discover_cmp = arc_aicc_gatt_cb_discover_cmp,
    .cb_read_cmp = arc_aicc_gatt_cb_read_cmp,
    .cb_write_cmp = arc_aicc_gatt_cb_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = arc_aicc_gatt_cb_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = arc_aicc_gatt_cb_att_val,
    .cb_att_val_evt = arc_aicc_gatt_cb_att_val_evt,
    .cb_svc_changed = arc_aicc_gatt_cb_svc_changed,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void arc_aicc_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_aicc_env)
        {
            // Counter
            uint8_t cnt;

            for (cnt = 0; cnt < BLE_CONNECTION_MAX; cnt++)
            {
                // Pointer to Connection information structure
                arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[cnt];

                if (p_con_info)
                {
                    // Free the Connection information structure
                    ke_free(p_con_info);
                }
            }

            // Free the environment
            ke_free(p_aicc_env);
        }
    }

    // Reset pointer to environment
    p_aicc_env = NULL;
}

void arc_aicc_disconnect(uint8_t con_lid)
{
    if (p_aicc_env)
    {
        // Free the Connection information structure
        arc_aicc_con_free(con_lid);
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t arc_aicc_configure(const arc_aicc_cb_t* p_cb, uint16_t pref_mtu)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Audio Input Control Client block is not already configured
    if (!p_aicc_env)
    {
        // Check provided callback function
        if (p_cb->cb_cmp_evt
                && p_cb->cb_cfg
                && p_cb->cb_gain
                && p_cb->cb_gain_prop
                && p_cb->cb_description
                && p_cb->cb_value
                && p_cb->cb_bond_data
                && (p_cb->cb_svc_changed != NULL))
        {
            p_aicc_env = (arc_aicc_env_t*)ke_malloc(sizeof(arc_aicc_env_t), KE_MEM_ENV);

            if (p_aicc_env)
            {
                // Initialize environment
                memset(p_aicc_env, 0, sizeof(arc_aicc_env_t));

                // Keep pointer to set of callback functions
                p_aicc_env->p_cb = p_cb;

                // Register as GATT User Client
                status = gatt_user_cli_register(co_max(L2CAP_COC_MTU_MIN, pref_mtu), 0,
                                                &arc_aicc_gatt_cb, &p_aicc_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_aicc_env);
                    p_aicc_env = NULL;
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

uint16_t arc_aicc_discover(uint8_t con_lid, uint8_t nb_inputs, prf_svc_t* p_svc_hdl)
{
    // Status
    uint16_t status;

    do
    {
        // Check that Audio Input Control Client block has well been configured and if a new discovery can be started
        if (!p_aicc_env
                || p_aicc_env->p_con_info[con_lid])
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check provided parameters
        if ((con_lid >= BLE_CONNECTION_MAX)
                || !nb_inputs)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Allocate Connection information structure
        status = arc_aicc_con_alloc(con_lid, nb_inputs);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to Connection information structure
            arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];
            // Input local index
            uint8_t input_lid;

            // Keep provided service handles
            for (input_lid = 0; input_lid < nb_inputs; input_lid++)
            {
                // Pointer to Input information structure
                arc_aicc_in_t* p_in_info = &p_con_info->in_info[input_lid];

                p_in_info->aics_info.svc_info.shdl = p_svc_hdl[input_lid].shdl;
                p_in_info->aics_info.svc_info.ehdl = p_svc_hdl[input_lid].ehdl;
            }

            // Start discovery
            status = arc_aicc_discover_continue(p_con_info, GAF_ERR_NO_ERROR);

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the Connection information structure
                arc_aicc_con_free(con_lid);
            }
        }
    } while (0);

    return (status);
}

uint16_t arc_aicc_restore_bond_data(uint8_t con_lid, uint8_t nb_inputs, arc_aicc_aics_t* p_aics_info)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check provided parameters
    if ((con_lid < BLE_CONNECTION_MAX)
            && nb_inputs
            && p_aics_info)
    {
        // Pointer to Connection information structure
        arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

        if (!p_con_info)
        {
            // Counter
            uint8_t cnt;

            // Check provided service information
            for (cnt = 0; cnt < nb_inputs; cnt++)
            {
                status = arc_aicc_check_svc(&p_aics_info[cnt]);

                if (status != CO_ERROR_NO_ERROR)
                {
                    break;
                }
            }

            if (status == CO_ERROR_NO_ERROR)
            {
                // Allocate Connection information structure
                status = arc_aicc_con_alloc(con_lid, nb_inputs);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Pointer to Connection information structure
                    arc_aicc_con_t* p_con_info = p_aicc_env->p_con_info[con_lid];

                    // Register for reception of events
                    for (cnt = 0; cnt < nb_inputs; cnt++)
                    {
                        // Pointer to service environment
                        arc_aicc_in_t* p_in_info = &p_con_info->in_info[cnt];

                        // Copy information for the service
                        memcpy(&p_in_info->aics_info, &p_aics_info[cnt], sizeof(arc_aicc_aics_t));

                        // Register for reception of events
                        gatt_cli_event_register(con_lid, p_aicc_env->user_lid, p_in_info->aics_info.svc_info.shdl,
                                                p_in_info->aics_info.svc_info.ehdl);
                    }

                    // Initialize connection state
                    SETF(p_con_info->status_bf, ARC_AICC_CON_STATUS_STATE, ARC_AICC_CON_STATE_READY);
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

uint16_t arc_aicc_control(uint8_t con_lid, uint8_t input_lid, uint8_t opcode, int8_t gain)
{
    // Pointer to environment for the indicated connection
    arc_aicc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_aicc_in_t* p_in_info;
    // Check if command can be handled now
    uint16_t status = arc_aicc_command_check(con_lid, &p_con_info, input_lid, &p_in_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((opcode >= ARC_AIC_OPCODE_SET_GAIN)
                && (opcode <= ARC_AIC_OPCODE_SET_AUTO_MODE))
        {
            // Keep provided parameters in mind
            p_in_info->opcode = opcode;
            p_in_info->gain = gain;
            p_in_info->rem_nb_attempts = 2;

            // Keep command code
            p_in_info->cmd_code = ARC_AICC_CONTROL;

            // Check if Change Counter value is already known for the service
            if (GETB(p_in_info->status_bf, ARC_AICC_IN_STATUS_CHANGE_CNT))
            {
                // Write the Audio Input Control Point characteristic
                status = arc_aicc_write_cp(p_con_info, p_in_info);
            }
            else
            {
                // Read the Input State characteristic in order to retrieve
                // the current Change Counter value
                status = arc_aicc_read(p_con_info, p_in_info, ARC_AIC_CHAR_TYPE_STATE, false);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_aicc_set_description(uint8_t con_lid, uint8_t input_lid, uint16_t desc_len, uint8_t* p_desc)
{
    // Pointer to environment for the indicated connection
    arc_aicc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_aicc_in_t* p_in_info;
    // Check if command can be handled now
    uint16_t status = arc_aicc_command_check(con_lid, &p_con_info, input_lid, &p_in_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if Audio Input Description characteristic is writable for the indicated instance
        if (p_in_info->aics_info.char_info[ARC_AIC_CHAR_TYPE_DESC].prop & PROP(WC))
        {
            // As write without response is used, check that length is not larger than minimum MTU
            // for the connection
            if (desc_len <= (gatt_bearer_mtu_min_get(con_lid) - GATT_WRITE_NO_RESP_HEADER_LEN))
            {
                // Keep command code
                p_in_info->cmd_code = ARC_AICC_SET_DESCRIPTION;

                // Write the Audio Input Description characteristic
                status = arc_aicc_write_long(p_con_info, p_in_info, desc_len, p_desc);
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

uint16_t arc_aicc_get(uint8_t con_lid, uint8_t input_lid, uint8_t char_type)
{
    // Pointer to environment for the indicated connection
    arc_aicc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_aicc_in_t* p_in_info;
    // Check if command can be handled now
    uint16_t status = arc_aicc_command_check(con_lid, &p_con_info, input_lid, &p_in_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if provided characteristic is readable
        if ((char_type < ARC_AIC_CHAR_TYPE_MAX)
                && (char_type != ARC_AIC_CHAR_TYPE_CP))
        {
            // Keep command code
            p_in_info->cmd_code = ARC_AICC_GET;

            // Read the indicated characteristic
            status = arc_aicc_read(p_con_info, p_in_info, char_type, false);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_aicc_get_cfg(uint8_t con_lid, uint8_t input_lid, uint8_t char_type)
{
    // Pointer to environment for the indicated connection
    arc_aicc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_aicc_in_t* p_in_info;
    // Check if command can be handled now
    uint16_t status = arc_aicc_command_check(con_lid, &p_con_info, input_lid, &p_in_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided notification-capable characteristic type
        if (char_type < ARC_AIC_NTF_CHAR_TYPE_MAX)
        {
            if ((char_type == ARC_AIC_CHAR_TYPE_DESC)
                    && !(p_in_info->aics_info.char_info[ARC_AIC_CHAR_TYPE_DESC].prop & PROP(N)))
            {
                status = GAF_ERR_PEER_NOT_SUPPORT;
            }
            else
            {
                // Keep command code
                p_in_info->cmd_code = ARC_AICC_GET_CFG;

                // Read value for the indicated Client Characteristic Configuration descriptor
                status = arc_aicc_read_cli_cfg(p_con_info, p_in_info, char_type);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_aicc_set_cfg(uint8_t con_lid, uint8_t input_lid, uint8_t char_type, uint8_t enable)
{
    // Pointer to environment for the indicated connection
    arc_aicc_con_t* p_con_info;
    // Pointer to environment for the indicated output
    arc_aicc_in_t* p_in_info;
    // Check if command can be handled now
    uint16_t status = arc_aicc_command_check(con_lid, &p_con_info, input_lid, &p_in_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided notification-capable characteristic type
        if (char_type < ARC_AIC_NTF_CHAR_TYPE_MAX)
        {
            if ((char_type == ARC_AIC_CHAR_TYPE_DESC)
                    && !(p_in_info->aics_info.char_info[ARC_AIC_CHAR_TYPE_DESC].prop & PROP(N)))
            {
                status = GAF_ERR_PEER_NOT_SUPPORT;
            }
            else
            {
                // Keep command code
                p_in_info->cmd_code = ARC_AICC_SET_CFG;

                // Write the indicated Client Characteristic Configuration descriptor
                status = arc_aicc_write_cli_cfg(p_con_info, p_in_info, char_type, enable);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

#endif //(GAF_ARC_AICC)

/// @} ARC_AICC
