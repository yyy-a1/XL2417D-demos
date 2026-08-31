/**
 ****************************************************************************************
 *
 * @file arc_vocs.c
 *
 * @brief Audio Rendering Control - Volume Offset Control Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_VOCS Audio Rendering Control - Volume Offset Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_vocs.h"        // Volume Offset Control Server Definitions

#if (GAF_ARC_VOCS)

#include "gaf_int.h"         // Generic Audio Internal Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Length of attribute mask for Volume Offset Control Service
#define ARC_VOCS_ATT_MASK_LEN            (2)
/// Attribute mask for mandatory attributes of Volume Offset Control Service
#define ARC_VOCS_ATT_MASK_MANDATORY      {0xFF, 0x06}
/// Mask for Client Configuration bit field value
#define ARC_VOCS_CLI_CFG_BF_MASK         (CO_BIT(ARC_VOC_CHAR_TYPE_OFFSET)         \
                                            | CO_BIT(ARC_VOC_CHAR_TYPE_LOC)        \
                                            | CO_BIT(ARC_VOC_CHAR_TYPE_DESC))

/*
 * MACROS
 ****************************************************************************************
 */

/// Set bit in attribute mask provided to GATT
#define ARC_VOCS_ATT_MASK_SET(att_mask, att_idx)          \
                        (att_mask[att_idx / 8] |= CO_BIT(att_idx % 8))

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Index of attributes for Volume Offset Control Service
enum arc_vocs_att
{
    /// Volume Offset Control Service Declaration
    ARC_VOCS_ATT_SVC,

    /// Offset State Characteristic Declaration
    ARC_VOCS_ATT_OFFSET_CHAR,
    /// Offset State Characteristic Value
    ARC_VOCS_ATT_OFFSET_VAL,
    /// Offset State Characteristic Client Characteristic Configuration Descriptor
    ARC_VOCS_ATT_OFFSET_CFG,

    /// Volume Offset Control Point Characteristic Declaration
    ARC_VOCS_ATT_CP_CHAR,
    /// Volume Offset Control Point Characteristic Value
    ARC_VOCS_ATT_CP_VAL,

    /// Audio Location Characteristic Declaration
    ARC_VOCS_ATT_LOC_CHAR,
    /// Audio Location Characteristic Value
    ARC_VOCS_ATT_LOC_VAL,
    /// Audio Location Characteristic Client Characteristic Configuration Descriptor - Optional
    ARC_VOCS_ATT_LOC_CFG,

    /// Audio Output Description Characteristic Declaration
    ARC_VOCS_ATT_DESC_CHAR,
    /// Audio Output Description Characteristic Value
    ARC_VOCS_ATT_DESC_VAL,
    /// Audio Output Description Characteristic Client Characteristic Configuration Descriptor - Optional
    ARC_VOCS_ATT_DESC_CFG,

    /// Maximum number of attributes that can be present in the service
    ARC_VOCS_ATT_ATT_MAX_NB,
    /// Minimum number of attributes that can be present in the service (2 are optional)
    ARC_VOCS_ATT_ATT_MIN_NB = ARC_VOCS_ATT_ATT_MAX_NB - 2,
};

/// Status bit field meaning
enum arc_vocs_status_bf
{
    /// Indicate if module is enabled
    ARC_VOCS_STATUS_ENABLED_POS = 0,
    ARC_VOCS_STATUS_ENABLED_BIT = CO_BIT(ARC_VOCS_STATUS_ENABLED_POS),

    /// Indicate if a notification is being sent
    ARC_VOCS_STATUS_NTF_POS = 1,
    ARC_VOCS_STATUS_NTF_BIT = CO_BIT(ARC_VOCS_STATUS_NTF_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure for Notification procedure
typedef struct arc_vocs_buf_metadata_ntf
{
    /// Connection local index
    uint8_t con_lid;
    /// Output local index
    uint8_t output_lid;
    /// Characteristic type
    uint8_t char_type;
} arc_vocs_buf_metadata_ntf_t;

/// Output information structure
typedef struct arc_vocs_out
{
    /// Start handle
    uint16_t shdl;
    /// End handle
    uint16_t ehdl;
    /// Offset
    int16_t offset;
    /// Client configuration for each connection
    uint8_t cli_cfg_bf[BLE_CONNECTION_MAX];
    /// Change Counter
    uint8_t change_cnt;
    /// Maximum length for Audio Output Description value
    uint8_t desc_max_len;
    /// Length of Audio Output Description value
    uint8_t desc_len;
    /// Output configuration bit field
    uint8_t cfg_bf;
    /// Audio Location
    uint8_t location;
    /// Offset of Audio Output Description characteristic in the service
    uint8_t desc_char_offset;
    /// Output local index
    uint8_t output_lid;
    /// Offset of Characteristic Value attributes in the service
    uint8_t val_offset[ARC_VOC_CHAR_TYPE_MAX];
    /// Audio Output Description value
    uint8_t desc[__ARRAY_EMPTY];
} arc_vocs_out_t;

/// Volume Offset Control Server environment structure
typedef struct arc_vocs_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const arc_vocs_cb_t* p_cb;
    /// Notification queue
    co_list_t queue_ntf;
    /// GATT User local index
    uint8_t user_lid;
    /// Maximum number of outputs
    uint8_t nb_outputs_max;
    /// Number of outputs
    uint8_t nb_outputs;
    /// Status
    uint8_t status_bf;
    /// Pointer to Output information structures
    arc_vocs_out_t* p_out_info[__ARRAY_EMPTY];
} arc_vocs_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Volume Offset Control Server environment
__STATIC arc_vocs_env_t* p_vocs_env;

/// Full Volume Control Service description
__STATIC const gatt_att16_desc_t arc_vocs_att[ARC_VOCS_ATT_ATT_MAX_NB] =
{
    /// Volume Offset Control Service Declaration
    [ARC_VOCS_ATT_SVC] = {GATT_DECL_SECONDARY_SERVICE, PROP(RD), 0},

    /// Volume State Characteristic Declaration
    [ARC_VOCS_ATT_OFFSET_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Volume State Characteristic Value
    [ARC_VOCS_ATT_OFFSET_VAL] = {GATT_CHAR_OFFSET_STATE, PROP(RD) | PROP(N), ARC_VOC_OFFSET_LEN},
    /// Volume State Characteristic Client Characteristic Configuration Descriptor
    [ARC_VOCS_ATT_OFFSET_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Volume Offset Control Point Characteristic Declaration
    [ARC_VOCS_ATT_CP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Volume Offset Control Point Characteristic Value
    [ARC_VOCS_ATT_CP_VAL] = {GATT_CHAR_OFFSET_CP, PROP(WR), OPT(NO_OFFSET) | ARC_VOC_CP_LEN},

    /// Audio Location Characteristic Declaration
    [ARC_VOCS_ATT_LOC_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Audio Location Characteristic Value
    [ARC_VOCS_ATT_LOC_VAL] = {GATT_CHAR_AUDIO_LOC, PROP(RD), ARC_VOC_LOCATION_LEN},
    /// Audio Location Characteristic Client Characteristic Configuration Descriptor
    [ARC_VOCS_ATT_LOC_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Audio Output Description Characteristic Declaration
    [ARC_VOCS_ATT_DESC_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Audio Output Description Characteristic Value
    [ARC_VOCS_ATT_DESC_VAL] = {GATT_CHAR_OUTPUT_DESC, PROP(RD), 0},
    /// Audio Output Description Characteristic Client Characteristic Configuration Descriptor
    [ARC_VOCS_ATT_DESC_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Get output environment structure
 *
 * @param[in] output_lid     Output local index
 * @param[out] pp_out_info   Pointer at which output environment is returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_env_get(uint8_t output_lid, arc_vocs_out_t** pp_out_info)
{
    // Status
    uint16_t status;

    // Check if Volume Offset Control Server module is supported
    if (p_vocs_env)
    {
        // Check if provided output local index is valid
        if (output_lid < p_vocs_env->nb_outputs_max)
        {
            *pp_out_info = p_vocs_env->p_out_info[output_lid];

            if (*pp_out_info)
            {
                status = GAF_ERR_NO_ERROR;
            }
            else
            {
                status = GAF_ERR_INVALID_OUTPUT;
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
 * @brief Add instance of Volume Offset Control Service in the database
 *
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] nb_att_rsvd    Number of attributes reserved for the service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_vocs_add(arc_vocs_out_t* p_out_info, uint16_t nb_att_rsvd)
{
    // Status
    uint16_t status;
    // Attribute mask
    uint8_t att_mask[ARC_VOCS_ATT_MASK_LEN] = ARC_VOCS_ATT_MASK_MANDATORY;
    // Service description
    gatt_att16_desc_t vocs_att[ARC_VOCS_ATT_ATT_MAX_NB];
    // Number of attributes in the service
    uint8_t nb_atts = ARC_VOCS_ATT_ATT_MIN_NB;

    // Copy default service description
    memcpy(&vocs_att, &arc_vocs_att[0], ARC_VOCS_ATT_ATT_MAX_NB * sizeof(gatt_att16_desc_t));

    // Check if Audio Location characteristic is notification-capable
    if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_LOC_NTF))
    {
        // Add support of Client Characteristic Configuration description for Audio Location
        // characteristic
        ARC_VOCS_ATT_MASK_SET(att_mask, ARC_VOCS_ATT_LOC_CFG);
        nb_atts++;

        // Update service description
        vocs_att[ARC_VOCS_ATT_LOC_VAL].info |= PROP(N);

        // Set offset of Audio Output Description characteristic
        p_out_info->desc_char_offset = ARC_VOCS_ATT_DESC_CHAR;
    }
    else
    {
        // Set offset of Audio Output Description characteristic
        p_out_info->desc_char_offset = ARC_VOCS_ATT_DESC_CHAR - 1;
    }

    // Check if Audio Location characteristic is writable
    if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_LOC_WR))
    {
        // Update service description
        vocs_att[ARC_VOCS_ATT_LOC_VAL].info |= PROP(WC);
    }

    // Check if Audio Output Description characteristic is notification-capable
    if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_DESC_NTF))
    {
        // Add support of Client Characteristic Configuration description for Audio Output Description
        // characteristic
        ARC_VOCS_ATT_MASK_SET(att_mask, ARC_VOCS_ATT_DESC_CFG);
        nb_atts++;

        // Update service description
        vocs_att[ARC_VOCS_ATT_DESC_VAL].info |= PROP(N);
    }

    // Check if Audio Output Description characteristic is writable
    if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_DESC_WR))
    {
        // Update service description
        vocs_att[ARC_VOCS_ATT_DESC_VAL].info |= PROP(WC);
        vocs_att[ARC_VOCS_ATT_DESC_VAL].ext_info = p_out_info->desc_max_len;
    }

    // Add the service in the database
    status = gatt_db_svc16_add(p_vocs_env->user_lid, 0, GATT_SVC_VOLUME_OFFSET_CONTROL,
                               ARC_VOCS_ATT_ATT_MAX_NB, (const uint8_t*)&att_mask,
                               &vocs_att[0], co_max(nb_att_rsvd, nb_atts), &p_out_info->shdl);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Compute service end handle
        p_out_info->ehdl = p_out_info->shdl + nb_atts;

        if (GETB(p_vocs_env->status_bf, ARC_VOCS_STATUS_ENABLED))
        {
            // Hide the service for now
            gatt_db_svc_ctrl(p_vocs_env->user_lid, p_out_info->shdl, true, GATT_SVC_HIDE);
        }

        // Keep offset of Characteristic Value attributes
        p_out_info->val_offset[ARC_VOC_CHAR_TYPE_OFFSET] = ARC_VOCS_ATT_OFFSET_VAL;
        p_out_info->val_offset[ARC_VOC_CHAR_TYPE_LOC] = ARC_VOCS_ATT_LOC_VAL;
        p_out_info->val_offset[ARC_VOC_CHAR_TYPE_CP] = ARC_VOCS_ATT_CP_VAL;
        p_out_info->val_offset[ARC_VOC_CHAR_TYPE_DESC] = ARC_VOCS_ATT_DESC_VAL;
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
__STATIC uint16_t arc_vocs_prepare_buf_cfg(co_buf_t** pp_buf, uint8_t cli_cfg_bf, uint8_t char_type)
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
 * @brief Allocate and prepare a buffer containing value of Offset State characteristic
 *
 * @param[out] pp_buf        Pointer at which address of allocated buffer must be returned
 * @param[in] p_out_info     Pointer to Output information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_prepare_buf_offset(co_buf_t** pp_buf, arc_vocs_out_t* p_out_info)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_VOC_OFFSET_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        co_write16p(p_data + ARC_VOC_OFFSET_POS_OFFSET, co_htobs(p_out_info->offset));
        *(p_data + ARC_VOC_OFFSET_POS_CHANGE_CNT) = p_out_info->change_cnt;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Audio Location characteristic
 *
 * @param[out] pp_buf        Pointer at which address of allocated buffer must be returned
 * @param[in] p_out_info     Pointer to Output information structure

 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_prepare_buf_loc(co_buf_t** pp_buf, arc_vocs_out_t* p_out_info)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_VOC_LOCATION_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *p_data = p_out_info->location;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Audio Output Description characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 * @param[in] p_out_info    Pointer to Output information structure
 * @param[in] offset        Offset
 * @param[in] max_len       Maximum length

 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_prepare_buf_desc(co_buf_t** pp_buf, arc_vocs_out_t* p_out_info,
                                            uint16_t offset, uint16_t max_len)
{
    // Allocate a buffer
    uint16_t status = prf_buf_alloc(pp_buf, p_out_info->desc_len);

    if ((status == GAF_ERR_NO_ERROR)
            && (p_out_info->desc_len != 0))
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        memcpy(p_data, &p_out_info->desc[0], p_out_info->desc_len);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check content of notification queue
 ****************************************************************************************
 */
__STATIC void arc_vocs_check_ntf_queue(void)
{
    while (!GETB(p_vocs_env->status_bf, ARC_VOCS_STATUS_NTF)
               && co_list_pick(&p_vocs_env->queue_ntf))
    {
        // Status
        uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
        // Pointer to Buffer structure
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_vocs_env->queue_ntf);
        // Pointer to Buffer Metadata structure
        arc_vocs_buf_metadata_ntf_t* p_buf_metadata = (arc_vocs_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
        // Pointer to Output environment
        arc_vocs_out_t* p_out_info = p_vocs_env->p_out_info[p_buf_metadata->output_lid];
        // Handle
        uint16_t hdl = p_out_info->shdl + p_out_info->val_offset[p_buf_metadata->char_type];

        do
        {
            if (p_buf_metadata->con_lid == GAP_INVALID_CONIDX)
            {
                // Connection bit field
                uint32_t con_bf = prf_evt_get_con_bf(&p_out_info->cli_cfg_bf[0], p_buf_metadata->char_type);

                if (con_bf == 0)
                {
                    break;
                }

                // Inform the GATT that notification must be sent
                status = gatt_srv_event_mtp_send(con_bf, p_vocs_env->user_lid, 0, GATT_NOTIFY, hdl, p_buf, true);
            }
            else
            {
                // Check that sending of notification is enabled for the connection
                if ((p_out_info->cli_cfg_bf[p_buf_metadata->con_lid] & CO_BIT(p_buf_metadata->char_type)) == 0)
                {
                    break;
                }

                // Inform the GATT that notification must be sent
                status = gatt_srv_event_send(p_buf_metadata->con_lid, p_vocs_env->user_lid, 0, GATT_NOTIFY, hdl,
                                             p_buf);
            }
        } while (0);

        if (status == GAP_ERR_NO_ERROR)
        {
            SETB(p_vocs_env->status_bf, ARC_VOCS_STATUS_NTF, 1);
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Send a notification to a client device
 *
 * @param[in] p_out_info         Pointer to Output information structure
 * @param[in] char_type          Characteristic type
 * @param[in] con_lid            Connection local index
 ****************************************************************************************
 */
__STATIC void arc_vocs_ntf_send(arc_vocs_out_t* p_out_info, uint8_t char_type, uint8_t con_lid)
{
    // Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status;

    // Prepare the buffer containing the value to transmit
    if (char_type == ARC_VOC_CHAR_TYPE_OFFSET)
    {
        status = arc_vocs_prepare_buf_offset(&p_buf, p_out_info);
    }
    else if (char_type == ARC_VOC_CHAR_TYPE_LOC)
    {
        status = arc_vocs_prepare_buf_loc(&p_buf, p_out_info);
    }
    else // if (char_type == ARC_VOC_CHAR_TYPE_DESC)
    {
        status = arc_vocs_prepare_buf_desc(&p_buf, p_out_info, 0, 0);
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Buffer Metadata structure
        arc_vocs_buf_metadata_ntf_t* p_buf_metadata = (arc_vocs_buf_metadata_ntf_t*)co_buf_metadata(p_buf);

        // Keep the indicated connection local index
        p_buf_metadata->con_lid = con_lid;
        p_buf_metadata->char_type = char_type;
        p_buf_metadata->output_lid = p_out_info->output_lid;

        // Insert the Buffer structure in the notification queue
        co_list_push_back(&p_vocs_env->queue_ntf, &p_buf->hdr);

        // Check if notification can be sent now
        arc_vocs_check_ntf_queue();
    }
}

/**
 ****************************************************************************************
 * @brief Handle information written in Volume Offset Control Point characteristic.
 *
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] opcode         Operation code
 * @param[in] change_cnt     Change counter
 * @param[in] value          Value
 *
 * @param[in] An handling status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_offset_update(arc_vocs_out_t* p_out_info, uint16_t opcode,
                                         uint8_t change_cnt, uint32_t value, bool local)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check change counter
    if (change_cnt == p_out_info->change_cnt)
    {
        if (opcode == ARC_VOC_OPCODE_SET_OFFSET)
        {
            // Offset
            int16_t offset = (int16_t)value;

            if ((offset >= ARC_VOC_OFFSET_MIN)
                    && (offset <= ARC_VOC_OFFSET_MAX))
            {
                // Check if offset value is different
                if (p_out_info->offset != offset)
                {
                    // Set new offset value
                    p_out_info->offset = offset;
                    // Update the Change Counter
                    p_out_info->change_cnt++;

                    if (!local)
                    {
                        // Inform upper layers about the new offset
                        p_vocs_env->p_cb->cb_offset(p_out_info->output_lid, offset);
                    }

                    // Send a notification for the Offset State characteristic
                    arc_vocs_ntf_send(p_out_info, ARC_VOC_CHAR_TYPE_OFFSET, GAP_INVALID_CONIDX);
                }
            }
            else
            {
                if (local)
                {
                    status = GAF_ERR_INVALID_PARAM;
                }
                else
                {
                    status = ARC_VOC_ERR_VALUE_OUT_OF_RANGE;
                }
            }
        }
        else
        {
            status = ARC_VOC_ERR_OPCODE_NOT_SUPP;
        }
    }
    else
    {
        status = ARC_VOC_ERR_INVALID_CHANGE_CNT;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle information written in Audio Location characteristic.
 *
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] location       Audio Location
 *
 * @param[in] An handling status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_loc_update(arc_vocs_out_t* p_out_info, uint8_t location)
{
    // Check if location value is different
    if (p_out_info->location != location)
    {
        // Set new location value
        p_out_info->location = location;

        // Check if notifications can be sent for Audio Location characteristic
        if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_LOC_NTF))
        {
            // Send a notification for the Audio Location characteristic
            arc_vocs_ntf_send(p_out_info, ARC_VOC_CHAR_TYPE_LOC, GAP_INVALID_CONIDX);
        }
    }

    return (GAF_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Handle update of Audio Output Description characteristic value
 *
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] desc_len       Value length
 * @param[in] p_desc         Pointer to value
 *
 * @param[in] An handling status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_desc_update(arc_vocs_out_t* p_out_info, uint8_t desc_len, uint8_t* p_desc)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    if (p_desc &&
            (desc_len <= p_out_info->desc_max_len))
    {
        // Keep the value
        memcpy(&p_out_info->desc[0], p_desc, desc_len);
        p_out_info->desc_len = desc_len;

        // Check if notifications can be sent for Audio Output Description characteristic
        if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_DESC_NTF))
        {
            // Send a notification for the Audio Output Description characteristic
            arc_vocs_ntf_send(p_out_info, ARC_VOC_CHAR_TYPE_DESC, GAP_INVALID_CONIDX);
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
 * @param[in] p_out_info        Pointer to Output information structure
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_cli_cfg_written(co_buf_t* p_buf, arc_vocs_out_t* p_out_info,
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
        uint8_t cur_cli_cfg = p_out_info->cli_cfg_bf[con_lid];

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            // Disable sending of notifications for this connection
            p_out_info->cli_cfg_bf[con_lid] &= ~CO_BIT(char_type);
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            // Enable sending of notifications for this connection
            p_out_info->cli_cfg_bf[con_lid] |= CO_BIT(char_type);
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if client configuration has been updated
            if (cur_cli_cfg != p_out_info->cli_cfg_bf[con_lid])
            {
                // Inform upper layers about the new client configuration so that it can be kept as
                // bond data
                p_vocs_env->p_cb->cb_bond_data(p_out_info->output_lid, con_lid, p_out_info->cli_cfg_bf[con_lid]);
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
 * @brief Handle write of Volume Offset Control Point characteristic by a peer client device
 *
 * @param[in] p_buf          Pointer to buffer containing the received data
 * @param[in] p_out_info     Pointer to Output information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_cp_written(co_buf_t* p_buf, arc_vocs_out_t* p_out_info)
{
    // Status
    uint16_t status;

    // Check length
    if (p_buf->data_len == ARC_VOC_CP_LEN)
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract operation code
        uint8_t opcode = *(p_data + ARC_VOC_CP_POS_OPCODE);
        // Extract change counter
        uint8_t change_cnt = *(p_data + ARC_VOC_CP_POS_CHANGE_CNT);
        // Offset value
        int16_t offset = (int16_t)co_btohs(co_read16p(p_data + ARC_VOC_CP_POS_OFFSET));

        // Update Offset State following received operation code
        status = arc_vocs_offset_update(p_out_info, opcode, change_cnt, offset, false);
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Audio Location characteristic by a peer client device
 *
 * @param[in] p_buf          Pointer to buffer containing the received data
 * @param[in] p_out_info     Pointer to Output information structure
 * @param[in] con_lid        Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vocs_loc_written(co_buf_t* p_buf, arc_vocs_out_t* p_out_info, uint8_t con_lid)
{
    // Status
    uint16_t status;

    // Check length
    if (p_buf->data_len == ARC_VOC_LOCATION_LEN)
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Location
        uint32_t location = co_btohl(co_read32p(p_data + ARC_VOC_LOCATION_POS_LOC));

        // Inform upper layers about the written value
        p_vocs_env->p_cb->cb_location(p_out_info->output_lid, con_lid, location);
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    return (status);
}

/*
 * GATT CALLBACK FUNCTIONS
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
__STATIC void arc_vocs_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Notification is no more being sent
    SETB(p_vocs_env->status_bf, ARC_VOCS_STATUS_NTF, 0);

    // Check content of notification queue
    arc_vocs_check_ntf_queue();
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
__STATIC void arc_vocs_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                           uint16_t hdl, uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Output local index
    uint8_t output_lid;
    // Buffer
    co_buf_t* p_buf = NULL;
    // Attribute length
    uint16_t att_len = 0;
    // Wait for upper layers
    bool wait_ul = false;

    for (output_lid = 0; output_lid < p_vocs_env->nb_outputs; output_lid++)
    {
        // Pointer to Output information structure
        arc_vocs_out_t* p_out_info = p_vocs_env->p_out_info[output_lid];
        // Attribute offset in the service
        uint8_t att_offset;

        // Check if the handle belongs to this service
        if ((hdl < p_out_info->shdl)
                || (hdl > p_out_info->ehdl))
        {
            continue;
        }

        // Get position of attribute in the service
        att_offset = hdl - p_out_info->shdl;

        if (att_offset == ARC_VOCS_ATT_OFFSET_VAL)
        {
            // Offset State characteristic value read
            status = arc_vocs_prepare_buf_offset(&p_buf, p_out_info);
        }
        else if (att_offset == ARC_VOCS_ATT_OFFSET_CFG)
        {
            // Client Characteristic Configuration descriptor value for Offset State characteristic read
            status = arc_vocs_prepare_buf_cfg(&p_buf, p_out_info->cli_cfg_bf[con_lid], ARC_VOC_CHAR_TYPE_OFFSET);
        }
        else if (att_offset == ARC_VOCS_ATT_LOC_VAL)
        {
            // Audio Location characteristic value read
            status = arc_vocs_prepare_buf_loc(&p_buf, p_out_info);
        }
        else if (att_offset == (p_out_info->desc_char_offset + PRF_ATT_OFFSET_CHAR_VAL))
        {
            status = arc_vocs_prepare_buf_desc(&p_buf, p_out_info, offset, max_length);
            break;
        }
        else
        {
            // Check if Audio Location characteristic is notification-capable
            if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_LOC_NTF)
                    && (att_offset == ARC_VOCS_ATT_LOC_CFG))
            {
                // Client Characteristic Configuration descriptor value for Audio Location characteristic
                status = arc_vocs_prepare_buf_cfg(&p_buf, p_out_info->cli_cfg_bf[con_lid], ARC_VOC_CHAR_TYPE_LOC);
            }
            // Check if Audio Output Description characteristic is notification-capable
            else if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_DESC_NTF)
                    && (att_offset == (p_out_info->desc_char_offset + PRF_ATT_OFFSET_FIRST_DESC)))
            {
                // Client Characteristic Configuration descriptor value for Audio Output Description
                // characteristic
                status = arc_vocs_prepare_buf_cfg(&p_buf, p_out_info->cli_cfg_bf[con_lid], ARC_VOC_CHAR_TYPE_DESC);
            }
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
__STATIC void arc_vocs_gatt_cb_att_info_get(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl)
{
    // Output local index
    uint8_t output_lid;
    // Length
    uint16_t length = 0;

    for (output_lid = 0; output_lid < p_vocs_env->nb_outputs; output_lid++)
    {
        // Pointer to Output information structure
        arc_vocs_out_t* p_out_info = p_vocs_env->p_out_info[output_lid];
        // Attribute offset in the service
        uint8_t att_offset;

        // Check if the handle belongs to this service
        if ((hdl < p_out_info->shdl)
                || (hdl > p_out_info->ehdl))
        {
            continue;
        }

        // Get position of attribute in the service
        att_offset = hdl - p_out_info->shdl;

        if (att_offset == (p_out_info->desc_char_offset + 1))
        {
            length = p_out_info->desc_max_len;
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
__STATIC void arc_vocs_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                           uint16_t offset, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Output local index
    uint8_t output_lid;

    for (output_lid = 0; output_lid < p_vocs_env->nb_outputs; output_lid++)
    {
        // Pointer to Output information structure
        arc_vocs_out_t* p_out_info = p_vocs_env->p_out_info[output_lid];
        // Attribute offset in the service
        uint8_t att_offset;

        // Check if the handle belongs to this service
        if ((hdl < p_out_info->shdl)
                || (hdl > p_out_info->ehdl))
        {
            continue;
        }

        // Get position of attribute in the service
        att_offset = hdl - p_out_info->shdl;

        if (att_offset == ARC_VOCS_ATT_OFFSET_CFG)
        {
            // Client Characteristic Configuration descriptor for Offset State characteristic written
            status = arc_vocs_cli_cfg_written(p_buf, p_out_info, con_lid, ARC_VOC_CHAR_TYPE_OFFSET);
        }
        else if (att_offset == ARC_VOCS_ATT_CP_VAL)
        {
            // Volume Offset Control Point characteristic written
            status = arc_vocs_cp_written(p_buf, p_out_info);
        }
        else
        {
            // Check if Audio Location characteristic is notification-capable
            if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_LOC_NTF)
                    && (att_offset == ARC_VOCS_ATT_LOC_CFG))
            {
                // Client Characteristic Configuration descriptor for Audio Location characteristic written
                status = arc_vocs_cli_cfg_written(p_buf, p_out_info, con_lid, ARC_VOC_CHAR_TYPE_LOC);
            }
            // Check if Audio Location characteristic is writable
            else if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_LOC_WR)
                        && (att_offset == ARC_VOCS_ATT_LOC_VAL))
            {
                // Audio Location characteristic written
                arc_vocs_loc_written(p_buf, p_out_info, con_lid);
            }
            // Check if Audio Output Description characteristic is notification-capable
            else if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_DESC_NTF)
                        && (att_offset == (p_out_info->desc_char_offset + 2)))
            {

                // Client Characteristic Configuration descriptor for Audio Output Description characteristic
                // written
                status = arc_vocs_cli_cfg_written(p_buf, p_out_info, con_lid, ARC_VOC_CHAR_TYPE_DESC);
            }
            // Check if Audio Output Description characteristic is writable
            else if (GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_DESC_WR)
                        && (att_offset == (p_out_info->desc_char_offset + 1))
                        && (p_buf->data_len <= p_out_info->desc_max_len))
            {
                // Inform upper layers about the written value
                p_vocs_env->p_cb->cb_description(p_out_info->output_lid, con_lid, p_buf->data_len,
                                                     co_buf_data(p_buf));
            }
        }

        break;
    }

    // Inform GATT about handling
    gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t arc_vocs_gatt_cb = {
    .cb_event_sent = arc_vocs_gatt_cb_event_sent,
    .cb_att_read_get = arc_vocs_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = arc_vocs_gatt_cb_att_info_get,
    .cb_att_val_set = arc_vocs_gatt_cb_att_val_set,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void arc_vocs_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_vocs_env)
        {
            // Counter
            uint8_t output_lid;

            for (output_lid = 0; output_lid < p_vocs_env->nb_outputs_max; output_lid++)
            {
                // Get pointer to output environment
                arc_vocs_out_t* p_out_info = p_vocs_env->p_out_info[output_lid];

                if (p_out_info)
                {
                    // Free output environment
                    ke_free(p_out_info);
                }
            }

            // Free environment
            ke_free(p_vocs_env);
        }
    }

    // Reset pointer to environment
    p_vocs_env = NULL;
}

void arc_vocs_vocs_get(uint8_t* p_nb_vocs, uint16_t** pp_shdls)
{
    // Initialize returned values
    *p_nb_vocs = 0;
    *pp_shdls = NULL;

    if (p_vocs_env)
    {
        // Allocate an array that will contain the handles
        *pp_shdls = (uint16_t*)ke_malloc(p_vocs_env->nb_outputs * sizeof(uint16_t), KE_MEM_ATT_DB);

        if (*pp_shdls)
        {
            // Output local index
            uint8_t output_lid;

            // Return number of outputs
            *p_nb_vocs = p_vocs_env->nb_outputs;

            for (output_lid = 0; output_lid < p_vocs_env->nb_outputs; output_lid++)
            {
                // Pointer to Output information structure
                arc_vocs_out_t* p_out_info = p_vocs_env->p_out_info[output_lid];

                // Return the start handle
                *(*pp_shdls + output_lid) = p_out_info->shdl;
            }
        }
    }
}

void arc_vocs_disconnect(uint8_t con_lid)
{
    if (p_vocs_env)
    {
        // Output local index
        uint8_t output_lid;

        for (output_lid = 0; output_lid < p_vocs_env->nb_outputs; output_lid++)
        {
            // Pointer to Output information structure
            arc_vocs_out_t* p_out_info = p_vocs_env->p_out_info[output_lid];

            // Clear client configuration for the indicated connection
            p_out_info->cli_cfg_bf[con_lid] = 0;
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t arc_vocs_configure(const arc_vocs_cb_t* p_cb, uint8_t nb_outputs, uint16_t pref_mtu)
{
    // Status
    uint16_t status;

    do
    {
        // Environment size
        uint16_t env_size;

        if (p_vocs_env)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check provided parameters
        if (!p_cb
                || !p_cb->cb_bond_data
                || !p_cb->cb_offset
                || !p_cb->cb_description
                || !p_cb->cb_location
                || !nb_outputs)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        env_size = sizeof(arc_vocs_env_t) + (nb_outputs * sizeof(arc_vocs_out_t*));

        // Allocate environment
        p_vocs_env = (arc_vocs_env_t*)ke_malloc(env_size, KE_MEM_ENV);

        if (!p_vocs_env)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_vocs_env, 0, env_size);

        // Register as GATT User
        status = gatt_user_srv_register(co_max(L2CAP_COC_MTU_MIN, pref_mtu), 0,
                                        &arc_vocs_gatt_cb, &p_vocs_env->user_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep provided information
            p_vocs_env->nb_outputs_max = nb_outputs;
            p_vocs_env->p_cb = p_cb;
        }
        else
        {
            // Free the environment
            ke_free(p_vocs_env);
            p_vocs_env = NULL;
        }
    } while (0);

    return (status);
}

uint16_t arc_vocs_add(uint8_t desc_max_len, uint8_t cfg_bf, uint16_t nb_att_rsvd, uint8_t* p_output_lid)
{
    // Status
    uint16_t status;

    // Check if an output can be added
    if (p_vocs_env
            && (p_vocs_env->nb_outputs < p_vocs_env->nb_outputs_max))
    {
        // Allocate environment for the added output
        arc_vocs_out_t* p_out_info = ke_malloc(sizeof(arc_vocs_out_t) + desc_max_len, KE_MEM_ENV);

        if (p_out_info)
        {
            // Initialize content of allocated structure
            memset(p_out_info, 0, sizeof(arc_vocs_out_t));

            // Force support of notifications for writable characteristics
            if (GETB(cfg_bf, ARC_VOCS_CFG_LOC_WR))
            {
                SETB(cfg_bf, ARC_VOCS_CFG_LOC_NTF, 1);
            }

            if (GETB(cfg_bf, ARC_VOCS_CFG_DESC_WR))
            {
                SETB(cfg_bf, ARC_VOCS_CFG_DESC_NTF, 1);
            }

            // Keep provided parameters
            p_out_info->desc_max_len = desc_max_len;
            p_out_info->cfg_bf = cfg_bf;
            p_out_info->output_lid = p_vocs_env->nb_outputs;

            // Add service in the database
            status = arc_vocs_vocs_add(p_out_info, nb_att_rsvd);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Store output environment address and return output local index
                p_vocs_env->p_out_info[p_vocs_env->nb_outputs] = p_out_info;
                *p_output_lid = p_out_info->output_lid;
                p_vocs_env->nb_outputs++;
            }
            else
            {
                // Free the allocated environment
                ke_free(p_out_info);
            }
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t arc_vocs_enable(void)
{
    // Status
    uint16_t status;

    // Check that module has been configured and is not enabled
    if (p_vocs_env
            && !GETB(p_vocs_env->status_bf, ARC_VOCS_STATUS_ENABLED))
    {
        // Output local index
        uint8_t output_lid;

        // Make all instances of Volume Offset Control Service visible
        for (output_lid = 0; output_lid < p_vocs_env->nb_outputs; output_lid++)
        {
            // Pointer to Output information structure
            arc_vocs_out_t* p_out_info = p_vocs_env->p_out_info[output_lid];

            // Set service visibility
            gatt_db_svc_ctrl(p_vocs_env->user_lid, p_out_info->shdl, true, GATT_SVC_VISIBLE);
        }

        // Keep in mind that module has been enabled
        SETB(p_vocs_env->status_bf, ARC_VOCS_STATUS_ENABLED, 1);

        // No error detected
        status = GAF_ERR_NO_ERROR;
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t arc_vocs_restore_bond_data(uint8_t output_lid, uint8_t con_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf)
{
    // Pointer to Output information structure
    arc_vocs_out_t* p_out_info;
    // Get output environment
    uint16_t status = arc_vocs_env_get(output_lid, &p_out_info);

    // Check if bonding parameters can be provided
    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided connection handle
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Clear bits for non supported optional features
            if (!GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_LOC_NTF))
            {
                cli_cfg_bf &= ~CO_BIT(ARC_VOC_CHAR_TYPE_LOC);
            }

            if (!GETB(p_out_info->cfg_bf, ARC_VOCS_CFG_DESC_NTF))
            {
                cli_cfg_bf &= ~CO_BIT(ARC_VOC_CHAR_TYPE_DESC);
            }

            cli_cfg_bf &= ARC_VOCS_CLI_CFG_BF_MASK;

            // Store the provided client configuration bit field
            p_out_info->cli_cfg_bf[con_lid] = cli_cfg_bf;

            evt_cfg_bf &= cli_cfg_bf;
            if (evt_cfg_bf != 0)
            {
                // Characteristic type
                uint8_t char_type;

                for (char_type = 0; char_type < ARC_VOC_CHAR_TYPE_MAX; char_type++)
                {
                    if (evt_cfg_bf & CO_BIT(char_type))
                    {
                        // Notify the characteristic value
                        arc_vocs_ntf_send(p_out_info, char_type, con_lid);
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

uint16_t arc_vocs_set(uint8_t output_lid, uint8_t set_type, uint32_t val)
{
    // Pointer to Output information structure
    arc_vocs_out_t* p_out_info;
    // Check if request can be handled
    uint16_t status = arc_vocs_env_get(output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (set_type == ARC_VOC_SET_TYPE_OFFSET)
        {
            // Update the Control Point state machine
            status = arc_vocs_offset_update(p_out_info, ARC_VOC_OPCODE_SET_OFFSET,
                                            p_out_info->change_cnt, val, true);
        }
        else if (set_type == ARC_VOC_SET_TYPE_LOCATION)
        {
            // Update Audio Location characteristic value
            status = arc_vocs_loc_update(p_out_info, val);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t arc_vocs_set_description(uint8_t output_lid, uint8_t desc_len, uint8_t *p_desc)
{
    // Pointer to Output information structure
    arc_vocs_out_t* p_out_info;
    // Check if request can be handled
    uint16_t status = arc_vocs_env_get(output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Update Audio Output Description characteristic value
        status = arc_vocs_desc_update(p_out_info, desc_len, p_desc);
    }

    return (status);
}

void arc_vocs_cfm_set_description(uint16_t cfm_status, uint8_t output_lid, uint8_t desc_len, uint8_t *p_desc)
{
    // Pointer to Output information structure
    arc_vocs_out_t* p_out_info;
    // Check if request can be handled
    uint16_t status = arc_vocs_env_get(output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Store received value
        arc_vocs_desc_update(p_out_info, desc_len, p_desc);
    }
}

void arc_vocs_cfm_set_location(uint16_t cfm_status, uint8_t output_lid, uint8_t location)
{
    // Pointer to Output information structure
    arc_vocs_out_t* p_out_info;
    // Check if request can be handled
    uint16_t status = arc_vocs_env_get(output_lid, &p_out_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Update Audio Location characteristic value
        status = arc_vocs_loc_update(p_out_info, location);
    }
}

#endif //(GAF_ARC_VOCS)

/// @} ARC_VOCS
