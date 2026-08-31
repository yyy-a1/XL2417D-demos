/**
 ****************************************************************************************
 *
 * @file arc_aics.c
 *
 * @brief Audio Rendering Control - Audio Input Control Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_AICS Audio Rendering Control - Audio Input Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_aics.h"        // Audio Input Control Server Definitions

#if (GAF_ARC_AICS)

#include "gaf_int.h"         // Generic Audio Internal Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Length of attribute mask for Audio Input Control Service
#define ARC_AICS_ATT_MASK_LEN            (2)
/// Attribute mask for mandatory attributes of Audio Input Control Service
#define ARC_AICS_ATT_MASK_MANDATORY      {0xFF, 0x7F}
/// Mask for Client Configuration bit field value
#define ARC_AICS_CLI_CFG_BF_MASK         (CO_BIT(ARC_AIC_CHAR_TYPE_STATE)             \
                                            | CO_BIT(ARC_AIC_CHAR_TYPE_STATUS)        \
                                            | CO_BIT(ARC_AIC_CHAR_TYPE_DESC))

/*
 * MACROS
 ****************************************************************************************
 */

/// Set bit in attribute mask provided to GATT
#define ARC_AICS_ATT_MASK_SET(att_mask, att_idx)          \
                        (att_mask[att_idx / 8] |= CO_BIT(att_idx % 8))

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Index of attributes for Audio Input Control Service
enum arc_aics_att
{
    /// Audio Input Control Service Declaration
    ARC_AICS_ATT_SVC,

    /// Input State Characteristic Declaration
    ARC_AICS_ATT_STATE_CHAR,
    /// Input State Characteristic Value
    ARC_AICS_ATT_STATE_VAL,
    /// Input State Characteristic Client Characteristic Configuration Descriptor
    ARC_AICS_ATT_STATE_CFG,

    /// Gain Setting Properties Characteristic Declaration
    ARC_AICS_ATT_GAIN_PROP_CHAR,
    /// Gain Setting Properties Characteristic Value
    ARC_AICS_ATT_GAIN_PROP_VAL,

    /// Input Type Characteristic Declaration
    ARC_AICS_ATT_TYPE_CHAR,
    /// Input Type Characteristic Value
    ARC_AICS_ATT_TYPE_VAL,

    /// Input Status Characteristic Declaration
    ARC_AICS_ATT_STATUS_CHAR,
    /// Input Status Characteristic Value
    ARC_AICS_ATT_STATUS_VAL,
    /// Input Status Characteristic Client Characteristic Configuration Descriptor
    ARC_AICS_ATT_STATUS_CFG,

    /// Audio Input Control Point Characteristic Declaration
    ARC_AICS_ATT_CP_CHAR,
    /// Audio Input Control Point Characteristic Value
    ARC_AICS_ATT_CP_VAL,

    /// Audio Input Description Characteristic Declaration
    ARC_AICS_ATT_DESC_CHAR,
    /// Audio Input Description Characteristic Value
    ARC_AICS_ATT_DESC_VAL,
    /// Audio Input Description Characteristic Client Characteristic Configuration Descriptor
    ARC_AICS_ATT_DESC_CFG,

    /// Maximum number of attributes that can be present in the service
    ARC_AICS_ATT_ATT_MAX_NB,
    /// Minimum number of attributes that can be present in the service (1 is optional)
    ARC_AICS_ATT_ATT_MIN_NB = ARC_AICS_ATT_ATT_MAX_NB - 1,
};

/// Status bit field meaning
enum arc_aics_status_bf
{
    /// Indicate if module is enabled
    ARC_AICS_STATUS_ENABLED_POS = 0,
    ARC_AICS_STATUS_ENABLED_BIT = CO_BIT(ARC_AICS_STATUS_ENABLED_POS),

    /// Indicate if a notification is being sent
    ARC_AICS_STATUS_NTF_POS = 1,
    ARC_AICS_STATUS_NTF_BIT = CO_BIT(ARC_AICS_STATUS_NTF_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure for Notification procedure
typedef struct arc_aics_buf_metadata_ntf
{
    /// Connection local index
    uint8_t con_lid;
    /// Input local index
    uint8_t input_lid;
    /// Characteristic type
    uint8_t char_type;
} arc_aics_buf_metadata_ntf_t;

/// Input information structure
typedef struct arc_aics_in
{
    /// Start handle
    uint16_t shdl;
    /// End handle
    uint16_t ehdl;
    /// Input State
    arc_aic_state_t state;
    /// Gain Setting Properties
    arc_aic_gain_prop_t gain_prop;
    /// Client configuration for each connection
    uint8_t cli_cfg_bf[BLE_CONNECTION_MAX];
    /// Input type
    uint8_t input_type;
    /// Input status
    uint8_t input_status;
    /// Input configuration bit field
    uint8_t cfg_bf;
    /// Input local index
    uint8_t input_lid;
    /// Change counter
    uint8_t change_cnt;
    /// Maximum length for Audio Input Description value
    uint8_t desc_max_len;
    /// Offset of Characteristic Value attributes in the service
    uint8_t val_offset[ARC_AIC_CHAR_TYPE_MAX];
    /// Length of Audio Input Description value
    uint8_t desc_len;
    /// Audio Input Description
    uint8_t desc[__ARRAY_EMPTY];
} arc_aics_in_t;

/// Audio Input Control Server environment structure
typedef struct arc_aics_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const arc_aics_cb_t* p_cb;
    /// Notification queue
    co_list_t queue_ntf;
    /// GATT User local index
    uint8_t user_lid;
    /// Maximum number of inputs
    uint8_t nb_inputs_max;
    /// Number of inputs
    uint8_t nb_inputs;
    /// Status
    uint8_t status_bf;
    /// Pointer to Input information structures
    arc_aics_in_t* p_in_info[__ARRAY_EMPTY];
} arc_aics_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Audio Input Control Server environment
__STATIC arc_aics_env_t* p_aics_env;

/// Full Audio Input Control Service description
__STATIC const gatt_att16_desc_t arc_aics_att[ARC_AICS_ATT_ATT_MAX_NB] =
{
    /// Audio Input Control Service Declaration
    [ARC_AICS_ATT_SVC] = {GATT_DECL_SECONDARY_SERVICE, PROP(RD), 0},

    /// Input State Characteristic Declaration
    [ARC_AICS_ATT_STATE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Input State Characteristic Value
    [ARC_AICS_ATT_STATE_VAL] = {GATT_CHAR_INPUT_STATE, PROP(RD) | PROP(N), ARC_AIC_STATE_LEN},
    /// Input State Characteristic Client Characteristic Configuration Descriptor
    [ARC_AICS_ATT_STATE_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Gain Setting Properties Characteristic Declaration
    [ARC_AICS_ATT_GAIN_PROP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Gain Setting Properties Characteristic Value
    [ARC_AICS_ATT_GAIN_PROP_VAL] = {GATT_CHAR_GAIN_PROP, PROP(RD), ARC_AIC_GAIN_PROP_LEN},

    /// Input Type Characteristic Declaration
    [ARC_AICS_ATT_TYPE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Input Type Characteristic Value
    [ARC_AICS_ATT_TYPE_VAL] = {GATT_CHAR_INPUT_TYPE, PROP(RD), ARC_AIC_TYPE_LEN},

    /// Input Status Characteristic Declaration
    [ARC_AICS_ATT_STATUS_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Input Status Characteristic Value
    [ARC_AICS_ATT_STATUS_VAL] = {GATT_CHAR_INPUT_STATUS, PROP(RD) | PROP(N), ARC_AIC_STATUS_LEN},
    /// Input Status Characteristic Client Characteristic Configuration Descriptor
    [ARC_AICS_ATT_STATUS_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Audio Input Control Point Characteristic Declaration
    [ARC_AICS_ATT_CP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Audio Input Control Point Characteristic Value
    [ARC_AICS_ATT_CP_VAL] = {GATT_CHAR_INPUT_CP, PROP(WR), OPT(NO_OFFSET) | ARC_AIC_CP_LEN_MAX},

    /// Audio Input Description Characteristic Declaration
    [ARC_AICS_ATT_DESC_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Audio Input Description Characteristic Value
    [ARC_AICS_ATT_DESC_VAL] = {GATT_CHAR_INPUT_DESC, PROP(RD), 0},
    /// Audio Input Description Characteristic Client Characteristic Configuration Descriptor
    [ARC_AICS_ATT_DESC_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Get input environment structure
 *
 * @param[in] input_lid     Input local index
 * @param[out] pp_in_info   Pointer at which input environment is returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_env_get(uint8_t input_lid, arc_aics_in_t** pp_in_info)
{
    // Status
    uint16_t status;

    // Check if Audio Input Control Server module is supported
    if (p_aics_env)
    {
        // Check if provided input local index is valid
        if (input_lid < p_aics_env->nb_inputs_max)
        {
            *pp_in_info = p_aics_env->p_in_info[input_lid];

            if (*pp_in_info)
            {
                status = GAF_ERR_NO_ERROR;
            }
            else
            {
                status = GAF_ERR_INVALID_INPUT;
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
 * @brief Add instance of Audio Input Control Service in the database
 *
 * @param[in] p_in_info     Pointer to input environment
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_aics_add(arc_aics_in_t* p_in_info)
{
    // Status
    uint16_t status;
    // Attribute mask
    uint8_t att_mask[ARC_AICS_ATT_MASK_LEN] = ARC_AICS_ATT_MASK_MANDATORY;
    // Number of attributes in the service
    uint8_t nb_atts = ARC_AICS_ATT_ATT_MIN_NB;
    // Service description
    gatt_att16_desc_t aics_att[ARC_AICS_ATT_ATT_MAX_NB];

    // Copy default service description
    memcpy(&aics_att, &arc_aics_att[0], ARC_AICS_ATT_ATT_MAX_NB * sizeof(gatt_att16_desc_t));

    // Check if Audio Input Description characteristic is writable
    if (GETB(p_in_info->cfg_bf, ARC_AICS_CFG_DESC_WR))
    {
        // Update service description
        aics_att[ARC_AICS_ATT_DESC_VAL].info |= PROP(WC);
        aics_att[ARC_AICS_ATT_DESC_VAL].ext_info = p_in_info->desc_max_len;
    }

    // Check if Audio Input Description characteristic is notification-capable
    if (GETB(p_in_info->cfg_bf, ARC_AICS_CFG_DESC_NTF))
    {
        // Add support of Client Characteristic Configuration description for Audio Input Description
        // characteristic
        ARC_AICS_ATT_MASK_SET(att_mask, ARC_AICS_ATT_DESC_CFG);
        nb_atts++;

        // Update service description
        aics_att[ARC_AICS_ATT_DESC_VAL].info |= PROP(N);
    }

    // Add the service in the database
    status = gatt_db_svc16_add(p_aics_env->user_lid, 0, GATT_SVC_AUDIO_INPUT_CONTROL,
                               ARC_AICS_ATT_ATT_MAX_NB, NULL, &aics_att[0], 0, &p_in_info->shdl);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (!GETB(p_aics_env->status_bf, ARC_AICS_STATUS_ENABLED))
        {
            // Hide the service for now
            gatt_db_svc_ctrl(p_aics_env->user_lid, p_in_info->shdl, true, GATT_SVC_HIDE);
        }

        // Keep offset of Characteristic Value attributes
        p_in_info->val_offset[ARC_AIC_CHAR_TYPE_STATE] = ARC_AICS_ATT_STATE_VAL;
        p_in_info->val_offset[ARC_AIC_CHAR_TYPE_STATUS] = ARC_AICS_ATT_STATUS_VAL;
        p_in_info->val_offset[ARC_AIC_CHAR_TYPE_DESC] = ARC_AICS_ATT_DESC_VAL;
        p_in_info->val_offset[ARC_AIC_CHAR_TYPE_GAIN_PROP] = ARC_AICS_ATT_GAIN_PROP_VAL;
        p_in_info->val_offset[ARC_AIC_CHAR_TYPE_TYPE] = ARC_AICS_ATT_TYPE_VAL;
        p_in_info->val_offset[ARC_AIC_CHAR_TYPE_CP] = ARC_AICS_ATT_CP_VAL;

        // Keep end handle
        p_in_info->ehdl = p_in_info->shdl + ARC_AICS_ATT_ATT_MAX_NB;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for a Client Characteristic Configuration descriptor
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer must be returned
 * @param[in] cli_cfg_bf        Client configuration bit field
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_prepare_buf_cfg(co_buf_t** pp_buf, uint8_t cli_cfg_bf, uint8_t char_type)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, PRF_CCC_DESC_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Value
        uint16_t value = ((cli_cfg_bf & CO_BIT(char_type)) != 0) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;

        // Fill the buffer
        co_write16p(p_data, co_htobs(value));
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Input State characteristic
 *
 * @param[out] pp_buf        Pointer at which address of allocated buffer must be returned
 * @param[in] p_in_info      Pointer to input environment
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_prepare_buf_state(co_buf_t** pp_buf, arc_aics_in_t* p_in_info)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_AIC_STATE_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *(p_data + ARC_AIC_STATE_POS_GAIN) = p_in_info->state.gain;
        *(p_data + ARC_AIC_STATE_POS_MUTE) = p_in_info->state.mute;
        *(p_data + ARC_AIC_STATE_POS_GAIN_MODE) = p_in_info->state.gain_mode;
        *(p_data + ARC_AIC_STATE_POS_CHANGE_CNT) = p_in_info->change_cnt;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Gain Setting Properties characteristic
 *
 * @param[out] pp_buf        Pointer at which address of allocated buffer must be returned
 * @param[in] p_in_info      Pointer to input environment
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_prepare_buf_gain_prop(co_buf_t** pp_buf, arc_aics_in_t* p_in_info)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_AIC_GAIN_PROP_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *(p_data + ARC_AIC_GAIN_PROP_POS_UNITS) = p_in_info->gain_prop.gain_units;
        *(p_data + ARC_AIC_GAIN_PROP_POS_MIN) = p_in_info->gain_prop.gain_min;
        *(p_data + ARC_AIC_GAIN_PROP_POS_MAX) = p_in_info->gain_prop.gain_max;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Input Type characteristic
 *
 * @param[out] pp_buf        Pointer at which address of allocated buffer must be returned
 * @param[in] p_in_info      Pointer to input environment
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_prepare_buf_type(co_buf_t** pp_buf, arc_aics_in_t* p_in_info)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_AIC_TYPE_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *(p_data + ARC_AIC_TYPE_POS_TYPE) = p_in_info->input_type;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Input Status characteristic
 *
 * @param[out] pp_buf        Pointer at which address of allocated buffer must be returned
 * @param[in] p_in_info      Pointer to input environment
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_prepare_buf_status(co_buf_t** pp_buf, arc_aics_in_t* p_in_info)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_AIC_STATUS_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *(p_data + ARC_AIC_STATUS_POS_STATUS) = p_in_info->input_status;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Audio Input Description characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 * @param[in] p_in_info     Pointer to Input information structure
 * @param[in] offset        Offset
 * @param[in] max_len       Maximum length

 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_prepare_buf_desc(co_buf_t** pp_buf, arc_aics_in_t* p_in_info,
                                            uint16_t offset, uint16_t max_len)
{
    // Allocate a buffer
    uint16_t status = prf_buf_alloc(pp_buf, p_in_info->desc_len);

    if ((status == GAF_ERR_NO_ERROR)
            && (p_in_info->desc_len != 0))
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        memcpy(p_data, &p_in_info->desc[0], p_in_info->desc_len);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check content of notification queue
 ****************************************************************************************
 */
__STATIC void arc_aics_check_ntf_queue(void)
{
    while (!GETB(p_aics_env->status_bf, ARC_AICS_STATUS_NTF)
               && co_list_pick(&p_aics_env->queue_ntf))
    {
        // Status
        uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
        // Pointer to Buffer structure
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_aics_env->queue_ntf);
        // Pointer to Buffer Metadata structure
        arc_aics_buf_metadata_ntf_t* p_buf_metadata = (arc_aics_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
        // Pointer to Input environment
        arc_aics_in_t* p_in_info = p_aics_env->p_in_info[p_buf_metadata->input_lid];
        // Handle
        uint16_t hdl = p_in_info->shdl + p_in_info->val_offset[p_buf_metadata->char_type];

        do
        {
            if (p_buf_metadata->con_lid == GAP_INVALID_CONIDX)
            {
                // Connection bit field
                uint32_t con_bf = prf_evt_get_con_bf(&p_in_info->cli_cfg_bf[0], p_buf_metadata->char_type);

                if (con_bf == 0)
                {
                    break;
                }

                // Inform the GATT that notification must be sent
                status = gatt_srv_event_mtp_send(con_bf, p_aics_env->user_lid, 0, GATT_NOTIFY, hdl, p_buf, true);
            }
            else
            {
                // Check that sending of notification is enabled for the connection
                if ((p_in_info->cli_cfg_bf[p_buf_metadata->con_lid] & CO_BIT(p_buf_metadata->char_type)) == 0)
                {
                    break;
                }

                // Inform the GATT that notification must be sent
                status = gatt_srv_event_send(p_buf_metadata->con_lid, p_aics_env->user_lid, 0, GATT_NOTIFY, hdl,
                                             p_buf);
            }
        } while (0);

        if (status == GAP_ERR_NO_ERROR)
        {
            SETB(p_aics_env->status_bf, ARC_AICS_STATUS_NTF, 1);
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Send a notification
 *
 * @param[in] p_in_info     Pointer to Input information structure
 * @param[in] char_type     Characteristic type
 * @param[in] con_lid       Connection local index
 *                          GAP_INVALID_CONIDX is must be sent to all Client devices
 ****************************************************************************************
 */
__STATIC void arc_aics_ntf_send(arc_aics_in_t* p_in_info, uint8_t char_type, uint8_t con_lid)
{
    // Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status;

    // Prepare the buffer containing the value to transmit
    if (char_type == ARC_AIC_CHAR_TYPE_STATE)
    {
        status = arc_aics_prepare_buf_state(&p_buf, p_in_info);
    }
    else if (char_type == ARC_AIC_CHAR_TYPE_STATUS)
    {
        status = arc_aics_prepare_buf_status(&p_buf, p_in_info);
    }
    else // if (char_type == ARC_AIC_CHAR_TYPE_DESC)
    {
        status = arc_aics_prepare_buf_desc(&p_buf, p_in_info, 0, 0);
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Buffer Metadata structure
        arc_aics_buf_metadata_ntf_t* p_buf_metadata = (arc_aics_buf_metadata_ntf_t*)co_buf_metadata(p_buf);

        // Keep the indicated connection local index
        p_buf_metadata->con_lid = con_lid;
        p_buf_metadata->char_type = char_type;
        p_buf_metadata->input_lid = p_in_info->input_lid;

        // Insert the Buffer structure in the notification queue
        co_list_push_back(&p_aics_env->queue_ntf, &p_buf->hdr);

        // Check if notification can be sent now
        arc_aics_check_ntf_queue();
    }
}

/**
 ****************************************************************************************
 * @brief Update Input State characteristic upon upper layer request
 *
 * @param[in] p_in_info     Pointer to input environment
 * @param[in] set_type      Set type
 * @param[in] value         Value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_state_update_local(arc_aics_in_t* p_in_info, uint8_t set_type,
                                              uint32_t value)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Current gain, gain mode and mute values
    int8_t cur_gain = p_in_info->state.gain;
    uint8_t cur_gain_mode = p_in_info->state.gain_mode;
    uint8_t cur_mute = p_in_info->state.mute;

    switch (set_type)
    {
        case (ARC_AICS_SET_TYPE_GAIN):
        {
            // Gain
            int8_t gain = (int8_t)value;

            // Check that provided gain value is in the range
            if ((gain >= p_in_info->gain_prop.gain_min)
                    && (gain <= p_in_info->gain_prop.gain_max))
            {
                if ((cur_gain_mode == ARC_AIC_GAIN_MODE_MANUAL_ONLY)
                        || (cur_gain_mode == ARC_AIC_GAIN_MODE_MANUAL))
                {
                    p_in_info->state.gain = gain;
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
        } break;

        case (ARC_AICS_SET_TYPE_MUTE):
        {
            // Mute
            uint8_t mute = (uint8_t)value;

            if (mute < ARC_AIC_MUTE_MAX)
            {
                p_in_info->state.mute = mute;
            }
            else
            {
                status = GAF_ERR_INVALID_PARAM;
            }
        } break;

        // case (ARC_AICS_SET_TYPE_GAIN_MODE):
        default:
        {
            // Gain Mode
            uint8_t gain_mode = (uint8_t)value;

            if (gain_mode < ARC_AIC_GAIN_MODE_MAX)
            {
                p_in_info->state.gain_mode = gain_mode;
            }
            else
            {
                status = GAF_ERR_INVALID_PARAM;
            }
        } break;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if Input State has been updated
        if ((p_in_info->state.gain != cur_gain)
                || (p_in_info->state.gain_mode != cur_gain_mode)
                || (p_in_info->state.mute != cur_mute))
        {
            // Update the Change Counter
            p_in_info->change_cnt++;

            // Check if module is enabled
            if (GETB(p_aics_env->status_bf, ARC_AICS_STATUS_ENABLED))
            {
                // Send a notification for the Input State characteristic
                arc_aics_ntf_send(p_in_info, ARC_AIC_CHAR_TYPE_STATE, GAP_INVALID_CONIDX);
            }
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle information written in Audio Input Control Point characteristic.
 *
 * @param[in] p_in_info     Pointer to input environment
 * @param[in] opcode        Operation code
 * @param[in] change_cnt    Change counter
 * @param[in] value         Value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_state_update_peer(arc_aics_in_t* p_in_info, uint8_t opcode,
                                             uint8_t change_cnt, uint32_t value)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check change counter value
    if (change_cnt == p_in_info->change_cnt)
    {
        // Current gain, gain mode and mute values
        int8_t cur_gain = p_in_info->state.gain;
        uint8_t cur_gain_mode = p_in_info->state.gain_mode;
        uint8_t cur_mute = p_in_info->state.mute;

        switch (opcode)
        {
            case (ARC_AIC_OPCODE_SET_GAIN):
            {
                // Gain
                int8_t gain = (int8_t)value;

                // Check that provided gain value is in the range
                if ((gain >= p_in_info->gain_prop.gain_min)
                        && (gain <= p_in_info->gain_prop.gain_max))
                {
                    p_in_info->state.gain = gain;
                }
                else
                {
                    status = ARC_AIC_ERR_OUT_OF_RANGE;
                }
            } break;

            case (ARC_AIC_OPCODE_UNMUTE):
            {
                // Check if mute state can be updated
                if (p_in_info->state.mute != ARC_AIC_MUTE_DISABLED)
                {
                    p_in_info->state.mute = ARC_AIC_MUTE_NOT_MUTED;
                }
                else
                {
                    status = ARC_AIC_ERR_MUTE_DISABLED;
                }
            } break;

            case (ARC_AIC_OPCODE_MUTE):
            {
                // Check if mute state can be updated
                if (p_in_info->state.mute != ARC_AIC_MUTE_DISABLED)
                {
                    p_in_info->state.mute = ARC_AIC_MUTE_MUTED;
                }
                else
                {
                    status = ARC_AIC_ERR_MUTE_DISABLED;
                }
            } break;

            case (ARC_AIC_OPCODE_SET_MANUAL_MODE):
            {
                // Check if Mode can be changed
                if (p_in_info->state.gain_mode > ARC_AIC_GAIN_MODE_AUTO_ONLY)
                {
                    p_in_info->state.gain_mode = ARC_AIC_GAIN_MODE_MANUAL;
                }
                else
                {
                    status = ARC_AIC_ERR_GAIN_MODE_CHANGE_NOT_ALLOWED;
                }
            } break;

            case (ARC_AIC_OPCODE_SET_AUTO_MODE):
            {
                // Check if Mode can be changed
                if (p_in_info->state.gain_mode > ARC_AIC_GAIN_MODE_AUTO_ONLY)
                {
                    p_in_info->state.gain_mode = ARC_AIC_GAIN_MODE_AUTO;
                }
                else
                {
                    status = ARC_AIC_ERR_GAIN_MODE_CHANGE_NOT_ALLOWED;
                }
            } break;

            default:
            {
                status = ARC_AIC_ERR_OPCODE_NOT_SUPP;
            } break;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if Input State has been updated
            if ((p_in_info->state.gain != cur_gain)
                    || (p_in_info->state.gain_mode != cur_gain_mode)
                    || (p_in_info->state.mute != cur_mute))
            {
                // Update the Change Counter
                p_in_info->change_cnt++;

                // Send a notification for the Input State characteristic
                arc_aics_ntf_send(p_in_info, ARC_AIC_CHAR_TYPE_STATE, GAP_INVALID_CONIDX);

                // Inform upper layers about the new Input State
                p_aics_env->p_cb->cb_state(p_in_info->input_lid, &p_in_info->state);
            }
        }
    }
    else
    {
        status = ARC_AIC_ERR_INVALID_CHANGE_CNT;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle information written in Input Status characteristic.
 *
 * @param[in] p_in_info         Pointer to input environment
 * @param[in] input_status      Input Status value
 *
 * @param[in] An handling status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_status_update(arc_aics_in_t* p_in_info, uint8_t input_status)
{
    // Status
    uint16_t status;

    if (input_status < ARC_AIC_INPUT_STATUS_MAX)
    {
        status = GAF_ERR_NO_ERROR;

        // Check if Input Status value is different
        if (p_in_info->input_status != input_status)
        {
            // Set new Input Status value
            p_in_info->input_status = input_status;

            // Check if module is enabled
            if (GETB(p_aics_env->status_bf, ARC_AICS_STATUS_ENABLED))
            {
                // Send a notification for the Input Status characteristic
                arc_aics_ntf_send(p_in_info, ARC_AIC_CHAR_TYPE_STATUS, GAP_INVALID_CONIDX);
            }
        }
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle update of Audio Input Description characteristic value
 *
 * @param[in] p_in_info     Pointer to input environment
 * @param[in] desc_len      Value length
 * @param[in] p_desc        Pointer to value
 *
 * @param[in] An handling status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_desc_update(arc_aics_in_t* p_in_info, uint8_t desc_len, uint8_t* p_desc)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    if (p_desc &&
            (desc_len <= p_in_info->desc_max_len))
    {
        // Keep the value
        memcpy(&p_in_info->desc[0], p_desc, desc_len);
        p_in_info->desc_len = desc_len;

        // Check if module is enabled
        if (GETB(p_aics_env->status_bf, ARC_AICS_STATUS_ENABLED))
        {
            // Check if notifications can be sent for Audio Input Description characteristic
            if (GETB(p_in_info->cfg_bf, ARC_AICS_CFG_DESC_NTF))
            {
                // Send a notification for the Audio Input Description characteristic
                arc_aics_ntf_send(p_in_info, ARC_AIC_CHAR_TYPE_DESC, GAP_INVALID_CONIDX);
            }
        }
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of a Client Characteristic Configuration descriptor by a peer client
 * device
 *
 * @param[in] p_buf             Pointer to buffer containing the received data
 * @param[in] p_in_info         Pointer to input environment
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_cli_cfg_written(co_buf_t* p_buf, arc_aics_in_t* p_in_info,
                                          uint8_t con_lid, uint8_t char_type)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check written length
    if (p_buf->data_len == PRF_CCC_DESC_LEN)
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract the written configuration
        uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));
        // Keep current client configuration
        uint8_t cur_cli_cfg = p_in_info->cli_cfg_bf[con_lid];

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            // Disable sending of notifications for this connection
            p_in_info->cli_cfg_bf[con_lid] &= ~CO_BIT(char_type);
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            // Enable sending of notifications for this connection
            p_in_info->cli_cfg_bf[con_lid] |= CO_BIT(char_type);
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if client configuration has been updated
            if (cur_cli_cfg != p_in_info->cli_cfg_bf[con_lid])
            {
                // Inform upper layers about the new client configuration so that it can be kept as
                // bond data
                p_aics_env->p_cb->cb_bond_data(p_in_info->input_lid, con_lid, p_in_info->cli_cfg_bf[con_lid]);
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
 * @brief Handle write of Audio Input Control Point characteristic by a peer client device
 *
 * @param[in] p_buf         Pointer to buffer containing the received data
 * @param[in] p_in_info     Pointer to input environment
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_aics_cp_written(co_buf_t* p_buf, arc_aics_in_t* p_in_info)
{
    // Status
    uint16_t status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;

    // Check received length
    if ((p_buf->data_len >= ARC_AIC_CP_LEN_MIN)
            && (p_buf->data_len <= ARC_AIC_CP_LEN_MAX))
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract operation code
        uint8_t opcode = *(p_data + ARC_AIC_CP_POS_OPCODE);
        // Extract change counter
        uint8_t change_cnt = *(p_data + ARC_AIC_CP_POS_CHANGE_CNT);
        // Gain
        int8_t gain = 0;

        if (opcode == ARC_AIC_OPCODE_SET_GAIN)
        {
            if (p_buf->data_len == ARC_AIC_CP_LEN_MAX)
            {
                gain = (int8_t)(*(p_data + ARC_AIC_CP_POS_GAIN));
                status = GAF_ERR_NO_ERROR;
            }
        }
        else
        {
            if (p_buf->data_len == ARC_AIC_CP_LEN_MIN)
            {
                status = GAF_ERR_NO_ERROR;
            }
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Update Input State characteristic value
            status = arc_aics_state_update_peer(p_in_info, opcode, change_cnt, gain);
        }
    }

    return (status);
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when a notification has been sent
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void arc_aics_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Notification is no more being sent
    SETB(p_aics_env->status_bf, ARC_AICS_STATUS_NTF, 0);

    // Check content of notification queue
    arc_aics_check_ntf_queue();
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
__STATIC void arc_aics_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                           uint16_t hdl, uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Input local index
    uint8_t input_lid;
    // Buffer
    co_buf_t* p_buf;
    // Attribute length
    uint16_t att_len = 0;
    // Wait for value provided by upper layers
    bool wait_ul = false;

    for (input_lid = 0; input_lid < p_aics_env->nb_inputs; input_lid++)
    {
        // Pointer to input environment
        arc_aics_in_t* p_in_info = p_aics_env->p_in_info[input_lid];
        // Attribute offset in the service
        uint8_t att_offset;

        if ((hdl <= p_in_info->shdl)
                || (hdl >= p_in_info->ehdl))
        {
            continue;
        }

        att_offset = hdl - p_in_info->shdl;

        if (att_offset == ARC_AICS_ATT_STATE_VAL)
        {
            // Input State characteristic read
            status = arc_aics_prepare_buf_state(&p_buf, p_in_info);
        }
        else if (att_offset == ARC_AICS_ATT_STATE_CFG)
        {
            // Client Characteristic Configuration descriptor for Input State characteristic read
            status = arc_aics_prepare_buf_cfg(&p_buf, p_in_info->cli_cfg_bf[con_lid], ARC_AIC_CHAR_TYPE_STATE);
        }
        else if (att_offset == ARC_AICS_ATT_GAIN_PROP_VAL)
        {
            // Gain Setting Properties characteristic read
            status = arc_aics_prepare_buf_gain_prop(&p_buf, p_in_info);
        }
        else if (att_offset == ARC_AICS_ATT_TYPE_VAL)
        {
            // Input Type characteristic read
            status = arc_aics_prepare_buf_type(&p_buf, p_in_info);
        }
        else if (att_offset == ARC_AICS_ATT_STATUS_VAL)
        {
            // Input Status characteristic read
            status = arc_aics_prepare_buf_status(&p_buf, p_in_info);
        }
        else if (att_offset == ARC_AICS_ATT_STATUS_CFG)
        {
            // Client Characteristic Configuration descriptor for Input Status characteristic read
            status = arc_aics_prepare_buf_cfg(&p_buf, p_in_info->cli_cfg_bf[con_lid], ARC_AIC_CHAR_TYPE_STATUS);
        }
        else if (att_offset == ARC_AICS_ATT_DESC_VAL)
        {
            status = arc_aics_prepare_buf_desc(&p_buf, p_in_info, offset, max_length);
        }
        else // if (att_offset == ARC_AICS_ATT_DESC_CFG)
        {
            // Client Characteristic Configuration descriptor for Audio Input Description characteristic read
            status = arc_aics_prepare_buf_cfg(&p_buf, p_in_info->cli_cfg_bf[con_lid], ARC_AIC_CHAR_TYPE_DESC);
        }

        if (p_buf)
        {
            att_len = p_buf->data_len;
        }
        break;
    }
    if (!wait_ul)
    {
        // Provide the prepared buffer to GATT
        gatt_srv_att_read_get_cfm(con_lid, user_lid, token, status, att_len, p_buf);

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called during a write procedure to get information about a
 *        specific attribute handle
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] token         Procedure token that must be returned in confirmation function
 * @param[in] hdl           Attribute handle
 ****************************************************************************************
 */
__STATIC void arc_aics_gatt_cb_att_info_get(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl)
{
    // Input local index
    uint8_t input_lid;
    // Length
    uint16_t length = 0;

    for (input_lid = 0; input_lid < p_aics_env->nb_inputs; input_lid++)
    {
        // Pointer to Input information structure
        arc_aics_in_t* p_out_env = p_aics_env->p_in_info[input_lid];
        // Attribute offset in the service
        uint8_t att_offset;

        // Check if the handle belongs to this service
        if ((hdl < p_out_env->shdl)
                || (hdl > p_out_env->ehdl))
        {
            continue;
        }

        // Get position of attribute in the service
        att_offset = hdl - p_out_env->shdl;

        if (att_offset == ARC_AICS_ATT_DESC_VAL)
        {
            length = p_out_env->desc_max_len;
        }

        break;
    }

    // Inform GATT about handling
    gatt_srv_att_info_get_cfm(con_lid, user_lid, token, GAF_ERR_NO_ERROR, length);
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
__STATIC void arc_aics_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                          uint16_t offset, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Input local index
    uint8_t input_lid;

    for (input_lid = 0; input_lid < p_aics_env->nb_inputs; input_lid++)
    {
        // Pointer to input environment
        arc_aics_in_t* p_in_info = p_aics_env->p_in_info[input_lid];
        // Attribute offset in the service
        uint8_t att_offset;

        // Check if the handle belongs to this service
        if ((hdl < p_in_info->shdl)
                || (hdl > p_in_info->ehdl))
        {
            continue;
        }

        // Get position of attribute in the service
        att_offset = hdl - p_in_info->shdl;

        if (att_offset == ARC_AICS_ATT_STATE_CFG)
        {
            // Client Characteristic Configuration descriptor for Input State characteristic written
            status = arc_aics_cli_cfg_written(p_buf, p_in_info, con_lid, ARC_AIC_CHAR_TYPE_STATE);
        }
        else if (att_offset == ARC_AICS_ATT_STATUS_CFG)
        {
            // Client Characteristic Configuration descriptor for Input Status characteristic written
            status = arc_aics_cli_cfg_written(p_buf, p_in_info, con_lid, ARC_AIC_CHAR_TYPE_STATUS);
        }
        else if (att_offset == ARC_AICS_ATT_CP_VAL)
        {
            // Audio Input Control Point characteristic written
            status = arc_aics_cp_written(p_buf, p_in_info);
        }
        else if (att_offset == ARC_AICS_ATT_DESC_CFG)
        {
            // Client Characteristic Configuration descriptor for Audio Input Description characteristic written
            status = arc_aics_cli_cfg_written(p_buf, p_in_info, con_lid, ARC_AIC_CHAR_TYPE_DESC);
        }
        else
        {
            // Check if Audio Input Description characteristic is writable
            if (GETB(p_in_info->cfg_bf, ARC_AICS_CFG_DESC_WR)
                    && (att_offset == ARC_AICS_ATT_DESC_VAL)
                    && (p_buf->data_len <= p_in_info->desc_max_len))
            {
                // Inform upper layers about the written value
                p_aics_env->p_cb->cb_description(p_in_info->input_lid, con_lid, p_buf->data_len,
                                                     co_buf_data(p_buf));
            }
        }

        break;
    }

    // Inform GATT about handling
    gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t arc_aics_gatt_cb = {
    .cb_event_sent = arc_aics_gatt_cb_event_sent,
    .cb_att_read_get = arc_aics_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = arc_aics_gatt_cb_att_info_get,
    .cb_att_val_set = arc_aics_gatt_cb_att_val_set,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void arc_aics_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_aics_env)
        {
            // Counter
            uint8_t input_lid;

            for (input_lid = 0; input_lid < p_aics_env->nb_inputs_max; input_lid++)
            {
                // Pointer to Input information structure
                arc_aics_in_t* p_in_info = p_aics_env->p_in_info[input_lid];

                if (p_in_info)
                {
                    // Free Input information structure
                    ke_free(p_in_info);
                }
            }

            // Free environment
            ke_free(p_aics_env);
        }
    }

    // Reset pointer to environment
    p_aics_env = NULL;
}

void arc_aics_aics_get(uint8_t* p_nb_aics, uint16_t** pp_shdls)
{
    // Initialize returned values
    *p_nb_aics = 0;
    *pp_shdls = NULL;

    if (p_aics_env)
    {
        // Allocate an array that will contain the handles
        *pp_shdls = (uint16_t*)ke_malloc(p_aics_env->nb_inputs * sizeof(uint16_t), KE_MEM_ATT_DB);

        if (*pp_shdls)
        {
            // Output local index
            uint8_t input_lid;

            // Return number of outputs
            *p_nb_aics = p_aics_env->nb_inputs;

            for (input_lid = 0; input_lid < p_aics_env->nb_inputs; input_lid++)
            {
                // Pointer to Input information structure
                arc_aics_in_t* p_in_info = p_aics_env->p_in_info[input_lid];

                // Return the start handle
                *(*pp_shdls + input_lid) = p_in_info->shdl;
            }
        }
    }
}

void arc_aics_disconnect(uint8_t con_lid)
{
    if (p_aics_env)
    {
        // Input local index
        uint8_t input_lid;

        for (input_lid = 0; input_lid < p_aics_env->nb_inputs; input_lid++)
        {
            // Pointer to input environment
            arc_aics_in_t* p_in_info = p_aics_env->p_in_info[input_lid];

            // Clear client configuration for the indicated connection
            p_in_info->cli_cfg_bf[con_lid] = 0;
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t arc_aics_configure(const arc_aics_cb_t* p_cb, uint8_t nb_inputs, uint16_t pref_mtu)
{
    // Status
    uint16_t status;

    do
    {
        // Environment size
        uint16_t env_size;

        if (p_aics_env)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check provided parameters
        if (!p_cb
                || !p_cb->cb_bond_data
                || !p_cb->cb_state
                || !p_cb->cb_description
                || !nb_inputs)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Allocate environment
        env_size = sizeof(arc_aics_env_t) + (nb_inputs * sizeof(arc_aics_in_t*));
        p_aics_env = (arc_aics_env_t*)ke_malloc(env_size, KE_MEM_ENV);

        if (!p_aics_env)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_aics_env, 0, env_size);

        // Register as GATT User
        status = gatt_user_srv_register(co_max(L2CAP_COC_MTU_MIN, pref_mtu), 0,
                                        &arc_aics_gatt_cb, &p_aics_env->user_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep provided information
            p_aics_env->nb_inputs_max = nb_inputs;
            p_aics_env->p_cb = p_cb;
        }
        else
        {
            // Free the environment
            ke_free(p_aics_env);
            p_aics_env = NULL;
        }
    } while (0);

    return (status);
}

uint16_t arc_aics_add(arc_aic_gain_prop_t* p_gain_prop, uint8_t input_type,
                      uint8_t desc_max_len, uint8_t cfg_bf, uint16_t nb_att_rsvd, uint8_t* p_input_lid)
{
    // Handling status
    uint16_t status;

    // Check if an input can be added
    if (p_aics_env
            && (p_aics_env->nb_inputs < p_aics_env->nb_inputs_max))
    {
        // Check provided parameters
        if ((input_type < ARC_AIC_INPUT_TYPE_MAX)
                && (p_gain_prop->gain_min <= p_gain_prop->gain_max))
        {
            // Allocate environment for the added input
            arc_aics_in_t* p_in_info = ke_malloc(sizeof(arc_aics_in_t) + desc_max_len, KE_MEM_ENV);

            if (p_in_info)
            {
                // Clear the allocated structure
                memset(p_in_info, 0, sizeof(arc_aics_in_t));

                // Keep provided parameters
                p_in_info->change_cnt = 0;
                p_in_info->gain_prop.gain_units = p_gain_prop->gain_units;
                p_in_info->gain_prop.gain_min = p_gain_prop->gain_min;
                p_in_info->gain_prop.gain_max = p_gain_prop->gain_max;
                p_in_info->input_type = input_type;
                p_in_info->desc_max_len = desc_max_len;
                p_in_info->cfg_bf = cfg_bf;
                p_in_info->input_lid = p_aics_env->nb_inputs;

                // Add service in the database
                status = arc_aics_aics_add(p_in_info);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Store input environment address and return input local index
                    p_aics_env->p_in_info[p_aics_env->nb_inputs] = p_in_info;
                    *p_input_lid = p_in_info->input_lid;
                    p_aics_env->nb_inputs++;
                }
                else
                {
                    // Free the allocated environment
                    ke_free(p_in_info);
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

uint16_t arc_aics_enable(void)
{
    // Status
    uint16_t status;

    // Check that module has been configured and is not enabled
    if (p_aics_env
            && !GETB(p_aics_env->status_bf, ARC_AICS_STATUS_ENABLED))
    {
        // Input local index
        uint8_t input_lid;

        // Make all instances of Audio Input Control Service visible
        for (input_lid = 0; input_lid < p_aics_env->nb_inputs; input_lid++)
        {
            // Pointer to input environment
            arc_aics_in_t* p_in_info = p_aics_env->p_in_info[input_lid];

            // Set service visibility
            gatt_db_svc_ctrl(p_aics_env->user_lid, p_in_info->shdl, true, GATT_SVC_VISIBLE);
        }

        // Keep in mind that module has been enabled
        SETB(p_aics_env->status_bf, ARC_AICS_STATUS_ENABLED, 1);

        // No error detected
        status = GAF_ERR_NO_ERROR;
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t arc_aics_restore_bond_data(uint8_t input_lid, uint8_t con_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf)
{
    // Pointer to input environment
    arc_aics_in_t* p_in_info;
    // Handling status
    uint16_t status = arc_aics_env_get(input_lid, &p_in_info);

    // Check if bonding parameters can be provided
    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided connection handle
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Clear bits for non supported optional features
            if (!GETB(p_in_info->cfg_bf, ARC_AICS_CFG_DESC_NTF))
            {
                cli_cfg_bf &= ~CO_BIT(ARC_AIC_CHAR_TYPE_DESC);
            }

            cli_cfg_bf &= ARC_AICS_CLI_CFG_BF_MASK;

            // Store the provided client configuration bit field
            p_in_info->cli_cfg_bf[con_lid] = cli_cfg_bf;

            evt_cfg_bf &= cli_cfg_bf;
            if (evt_cfg_bf != 0)
            {
                // Characteristic type
                uint8_t char_type;

                for (char_type = 0; char_type < ARC_AIC_CHAR_TYPE_MAX; char_type++)
                {
                    if (evt_cfg_bf & CO_BIT(char_type))
                    {
                        // Notify the characteristic value
                        arc_aics_ntf_send(p_in_info, char_type, con_lid);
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

uint16_t arc_aics_set(uint8_t input_lid, uint8_t set_type, uint32_t val)
{
    // Pointer to input environment
    arc_aics_in_t* p_in_info;
    // Handling status
    uint16_t status = arc_aics_env_get(input_lid, &p_in_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (set_type < ARC_AICS_SET_TYPE_MAX)
        {
            if (set_type == ARC_AICS_SET_TYPE_INPUT_STATUS)
            {
                // Update Input Status characteristic value
                status = arc_aics_status_update(p_in_info, val);
            }
            else
            {
                // Update Input State characteristic value
                status = arc_aics_state_update_local(p_in_info, set_type, val);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_aics_set_description(uint8_t input_lid, uint8_t desc_len, uint8_t *p_desc)
{
    // Pointer to input environment
    arc_aics_in_t* p_in_info;
    // Handling status
    uint16_t status = arc_aics_env_get(input_lid, &p_in_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Update Audio Input Description characteristic value
        status = arc_aics_desc_update(p_in_info, desc_len, p_desc);
    }

    return (status);
}

void arc_aics_cfm_set_description(uint16_t cfm_status, uint8_t input_lid, uint8_t desc_len, uint8_t *p_desc)
{
    // Pointer to input environment
    arc_aics_in_t* p_in_info;
    // Check if request can be handled
    uint16_t status = arc_aics_env_get(input_lid, &p_in_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Store received value
        arc_aics_desc_update(p_in_info, desc_len, p_desc);
    }
}

#endif //(GAF_ARC_AICS)

/// @} ARC_AICS
