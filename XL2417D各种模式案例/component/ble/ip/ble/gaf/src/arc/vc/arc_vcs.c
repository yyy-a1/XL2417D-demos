/**
 ****************************************************************************************
 *
 * @file arc_vcs.c
 *
 * @brief Audio Rendering Control - Volume Control Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_VCS Audio Rendering Control - Volume Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_vcs.h"         // Volume Control Server Definitions

#if (GAF_ARC_VCS)

#include "arc_int.h"         // Audio Rendering Control Internal Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Mask for Client Configuration bit field value
#define ARC_VCS_CLI_CFG_BF_MASK     (CO_BIT(ARC_VC_CHAR_TYPE_STATE)         \
                                        | CO_BIT(ARC_VC_CHAR_TYPE_FLAGS))

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Index of attributes for Volume Control Service
enum arc_vcs_att
{
    /// Volume Control Service Declaration
    ARC_VCS_ATT_SVC,

    /// Volume State Characteristic Declaration
    ARC_VCS_ATT_STATE_CHAR,
    /// Volume State Characteristic Value
    ARC_VCS_ATT_STATE_VAL,
    /// Volume State Characteristic Client Characteristic Configuration Descriptor
    ARC_VCS_ATT_STATE_CFG,

    /// Volume Control Point Characteristic Declaration
    ARC_VCS_ATT_CP_CHAR,
    /// Volume Control Point Characteristic Value
    ARC_VCS_ATT_CP_VAL,

    /// Volume Flags Characteristic Declaration
    ARC_VCS_ATT_FLAGS_CHAR,
    /// Volume Flags Characteristic Value
    ARC_VCS_ATT_FLAGS_VAL,
    /// Volume Flags Characteristic Client Characteristic Configuration Descriptor
    ARC_VCS_ATT_FLAGS_CFG,

    /// Maximum number of attributes that can be present in the service
    ARC_VCS_ATT_ATT_MAX_NB,
};

/// Status bit field meaning
enum arc_vcs_status_bf
{
    /// Indicate if module is enabled
    ARC_VCS_STATUS_ENABLED_POS = 0,
    ARC_VCS_STATUS_ENABLED_BIT = CO_BIT(ARC_VCS_STATUS_ENABLED_POS),

    /// Indicate if a notification is being sent
    ARC_VCS_STATUS_NTF_POS = 1,
    ARC_VCS_STATUS_NTF_BIT = CO_BIT(ARC_VCS_STATUS_NTF_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure for Notification procedure
typedef struct arc_vcs_buf_metadata_ntf
{
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
} arc_vcs_buf_metadata_ntf_t;

/// Volume Control Server environment structure
typedef struct arc_vcs_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const arc_vcs_cb_t* p_cb;
    /// Notification queue
    co_list_t queue_ntf;
    /// Start handle
    uint16_t shdl;
    /// Number of included services
    uint8_t nb_svc_inc;
    /// Client configuration for each connection
    uint8_t cli_cfg_bf[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
    /// Volume Setting
    uint8_t volume;
    /// Mute
    uint8_t mute;
    /// Change Counter
    uint8_t change_cnt;
    /// Volume Flags
    uint8_t flags;
    /// Step size for Volume Setting Down/Up procedure
    uint8_t step_size;
    /// Status bit field
    uint8_t status_bf;
    /// Offset of Characteristic Value attributes in the service
    uint8_t val_offset[ARC_VC_CHAR_TYPE_MAX];
} arc_vcs_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Volume Control Server environment
__STATIC arc_vcs_env_t* p_vcs_env;

/// Full Volume Control Service description
__STATIC const gatt_att16_desc_t arc_vcs_att[ARC_VCS_ATT_ATT_MAX_NB] =
{
    /// Volume Control Service Declaration
    [ARC_VCS_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// Volume State Characteristic Declaration
    [ARC_VCS_ATT_STATE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Volume State Characteristic Value
    [ARC_VCS_ATT_STATE_VAL] = {GATT_CHAR_VOLUME_STATE, PROP(RD) | PROP(N), ARC_VC_STATE_LEN},
    /// Volume State Characteristic Client Characteristic Configuration Descriptor
    [ARC_VCS_ATT_STATE_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Volume Control Point Characteristic Declaration
    [ARC_VCS_ATT_CP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Volume Control Point Characteristic Value
    [ARC_VCS_ATT_CP_VAL] = {GATT_CHAR_VOLUME_CP, PROP(WR), OPT(NO_OFFSET) | ARC_VC_CP_LEN_MAX},

    /// Volume Flags Characteristic Declaration
    [ARC_VCS_ATT_FLAGS_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Volume Flags Characteristic Value
    [ARC_VCS_ATT_FLAGS_VAL] = {GATT_CHAR_VOLUME_FLAGS, PROP(RD) | PROP(N), ARC_VC_FLAGS_LEN},
    /// Volume Flags Characteristic Client Characteristic Configuration Descriptor
    [ARC_VCS_ATT_FLAGS_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Add Volume Control Service in the database
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcs_vcs_add(void)
{
    // Status
    uint16_t status;
    // Number of attributes in the service
    uint8_t nb_atts;
    // List of attribute information
    gatt_att16_desc_t* p_vcs_att;
    #if (GAF_ARC_VOCS)
    // Number of Volume Offset Control Service instances
    uint8_t nb_vocs;
    // Pointer to start handles of Volume Offset Control Service instances
    uint16_t* p_vocs_shdl;
    #endif //(GAF_ARC_VOCS)
    #if (GAF_ARC_AICS)
    // Number of Audio Input Control Service instances
    uint8_t nb_aics;
    // Pointer to start handles of Audio Input Control Service instances
    uint16_t* p_aics_shdl;
    #endif //(GAF_ARC_AICS)

    #if (GAF_ARC_VOCS)
    // Get information about Volume Offset Control Service instances
    arc_srv_vocs_get(&nb_vocs, &p_vocs_shdl);
    p_vcs_env->nb_svc_inc += nb_vocs;
    #endif //(GAF_ARC_VOCS)
    #if (GAF_ARC_AICS)
    // Get information about Audio Input Control Service instances
    arc_srv_aics_get(&nb_aics, &p_aics_shdl);
    p_vcs_env->nb_svc_inc += nb_aics;
    #endif //(GAF_ARC_AICS)

    // Get number of attributes in the service
    nb_atts = p_vcs_env->nb_svc_inc + ARC_VCS_ATT_ATT_MAX_NB;

    // Allocate a structure in which attribute information will be set
    p_vcs_att = (gatt_att16_desc_t*)ke_malloc(nb_atts * sizeof(gatt_att16_desc_t), KE_MEM_KE_MSG);

    if (p_vcs_att)
    {
        // Attribute counter
        uint8_t att_cnt = 1;
        #if (GAF_ARC_VOCS || GAF_ARC_AICS)
        // Counter
        uint8_t cnt;
        #endif //(GAF_ARC_VOCS || GAF_ARC_AICS)

        // Copy information about service declaration attribute
        memcpy(&p_vcs_att[ARC_VCS_ATT_SVC], &arc_vcs_att[ARC_VCS_ATT_SVC], sizeof(gatt_att16_desc_t));

        #if (GAF_ARC_VOCS)
        // Include Volume Offset Control Service instances
        for (cnt = 0; cnt < nb_vocs; cnt++)
        {
            p_vcs_att[att_cnt].uuid16 = GATT_DECL_INCLUDE;
            p_vcs_att[att_cnt].ext_info = p_vocs_shdl[cnt];
            p_vcs_att[att_cnt].info = PROP(RD);
            att_cnt++;
        }
        #endif //(GAF_ARC_VOCS)

        #if (GAF_ARC_AICS)
        // Include Audio Input Control Service instances
        for (cnt = 0; cnt < nb_aics; cnt++)
        {
            p_vcs_att[att_cnt].uuid16 = GATT_DECL_INCLUDE;
            p_vcs_att[att_cnt].ext_info = p_aics_shdl[cnt];
            p_vcs_att[att_cnt].info = PROP(RD);
            att_cnt++;
        }
        #endif //(GAF_ARC_AICS)

        // Copy information about mandatory attributes
        memcpy(&p_vcs_att[att_cnt], &arc_vcs_att[ARC_VCS_ATT_STATE_CHAR],
               (ARC_VCS_ATT_ATT_MAX_NB - 1) * sizeof(gatt_att16_desc_t));

        // Add the service in the database
        status = gatt_db_svc16_add(p_vcs_env->user_lid, 0, GATT_SVC_VOLUME_CONTROL, nb_atts, NULL, p_vcs_att, 0,
                                   &p_vcs_env->shdl);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep offset of Characteristic Value attributes
            p_vcs_env->val_offset[ARC_VC_CHAR_TYPE_STATE] = p_vcs_env->nb_svc_inc + ARC_VCS_ATT_STATE_VAL;
            p_vcs_env->val_offset[ARC_VC_CHAR_TYPE_CP] = p_vcs_env->nb_svc_inc + ARC_VCS_ATT_CP_VAL;
            p_vcs_env->val_offset[ARC_VC_CHAR_TYPE_FLAGS] = p_vcs_env->nb_svc_inc + ARC_VCS_ATT_FLAGS_VAL;
        }

        // Release the allocated structure
        ke_free(p_vcs_att);
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    #if (GAF_ARC_VOCS)
    if (p_vocs_shdl)
    {
        ke_free(p_vocs_shdl);
    }
    #endif //(GAF_ARC_VOCS)

    #if (GAF_ARC_AICS)
    if (p_aics_shdl)
    {
        ke_free(p_aics_shdl);
    }
    #endif //(GAF_ARC_AICS)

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
__STATIC uint16_t arc_vcs_prepare_buf_cfg(co_buf_t** pp_buf, uint8_t cli_cfg_bf, uint8_t char_type)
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
 * @brief Allocate and prepare a buffer containing value of Volume State characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcs_prepare_buf_state(co_buf_t** pp_buf)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_VC_STATE_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *(p_data + ARC_VC_STATE_POS_SETTING) = p_vcs_env->volume;
        *(p_data + ARC_VC_STATE_POS_MUTE) = p_vcs_env->mute;
        *(p_data + ARC_VC_STATE_POS_CHANGE_CNT) = p_vcs_env->change_cnt;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Volume Flags characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcs_prepare_buf_flags(co_buf_t** pp_buf)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_VC_FLAGS_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *p_data = p_vcs_env->flags;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check content of notification queue
 ****************************************************************************************
 */
__STATIC void arc_vcs_check_ntf_queue(void)
{
    while (!GETB(p_vcs_env->status_bf, ARC_VCS_STATUS_NTF)
               && co_list_pick(&p_vcs_env->queue_ntf))
    {
        // Status
        uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
        // Pointer to Buffer structure
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_vcs_env->queue_ntf);
        // Pointer to Buffer Metadata structure
        arc_vcs_buf_metadata_ntf_t* p_buf_metadata = (arc_vcs_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
        // Handle
        uint16_t hdl = p_vcs_env->shdl + p_vcs_env->val_offset[p_buf_metadata->char_type];

        do
        {
            if (p_buf_metadata->con_lid == GAP_INVALID_CONIDX)
            {
                // Connection bit field
                uint32_t con_bf = prf_evt_get_con_bf(&p_vcs_env->cli_cfg_bf[0], p_buf_metadata->char_type);

                if (con_bf == 0)
                {
                    break;
                }

                // Inform the GATT that notification must be sent
                status = gatt_srv_event_mtp_send(con_bf, p_vcs_env->user_lid, 0, GATT_NOTIFY, hdl, p_buf, true);
            }
            else
            {
                // Check that sending of notification is enabled for the connection
                if ((p_vcs_env->cli_cfg_bf[p_buf_metadata->con_lid] & CO_BIT(p_buf_metadata->char_type)) == 0)
                {
                    break;
                }

                // Inform the GATT that notification must be sent
                status = gatt_srv_event_send(p_buf_metadata->con_lid, p_vcs_env->user_lid, 0, GATT_NOTIFY, hdl,
                                             p_buf);
            }
        } while (0);

        if (status == GAP_ERR_NO_ERROR)
        {
            SETB(p_vcs_env->status_bf, ARC_VCS_STATUS_NTF, 1);
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Send a notification to all peer client devices which have enabled sending of notifications for a given
 * characteristic
 *
 * @param[in] char_type     Characteristic type
 ****************************************************************************************
 */
__STATIC void arc_vcs_ntf_send(uint8_t char_type, uint8_t con_lid)
{
    // Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status;

    // Prepare the buffer containing the value to transmit
    if (char_type == ARC_VC_CHAR_TYPE_STATE)
    {
        status = arc_vcs_prepare_buf_state(&p_buf);
    }
    else // if (char_type == ARC_VC_NTF_CHAR_TYPE_FLAGS)
    {
        status = arc_vcs_prepare_buf_flags(&p_buf);
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Buffer Metadata structure
        arc_vcs_buf_metadata_ntf_t* p_buf_metadata = (arc_vcs_buf_metadata_ntf_t*)co_buf_metadata(p_buf);

        // Keep the indicated connection local index
        p_buf_metadata->con_lid = con_lid;
        p_buf_metadata->char_type = char_type;

        // Insert the Buffer structure in the notification queue
        co_list_push_back(&p_vcs_env->queue_ntf, &p_buf->hdr);

        // Check if notification can be sent now
        arc_vcs_check_ntf_queue();
    }
}

/**
 ****************************************************************************************
 * @brief Update Volume State characteristic value
 *
 * @param[in] opcode        Operation code
 * @param[in] change_cnt    Change counter
 * @param[in] volume        Absolute volume
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcs_volume_update(uint8_t opcode, uint8_t change_cnt, uint32_t value)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Change Counter is valid
    if (change_cnt == p_vcs_env->change_cnt)
    {
        // Check that Operation Code is valid
        if (opcode < ARC_VC_OPCODE_MAX)
        {
            // Keep current Mute and current Volume Setting values
            uint8_t cur_mute = p_vcs_env->mute;
            uint8_t cur_volume = p_vcs_env->volume;

            if ((opcode == ARC_VC_OPCODE_VOL_DOWN_UNMUTE)
                    || (opcode == ARC_VC_OPCODE_VOL_UP_UNMUTE)
                    || (opcode == ARC_VC_OPCODE_VOL_UNMUTE))
            {
                // Unmute
                p_vcs_env->mute = ARC_VC_NOT_MUTED;
            }

            switch (opcode)
            {
                case (ARC_VC_OPCODE_VOL_DOWN):
                case (ARC_VC_OPCODE_VOL_DOWN_UNMUTE):
                {
                    if (p_vcs_env->volume >= p_vcs_env->step_size)
                    {
                        // Decrease the volume
                        p_vcs_env->volume -= p_vcs_env->step_size;
                    }
                    else
                    {
                        // Ensure volume do not wrap
                        p_vcs_env->volume = ARC_VC_VOLUME_MIN;
                    }
                } break;

                case (ARC_VC_OPCODE_VOL_UP):
                case (ARC_VC_OPCODE_VOL_UP_UNMUTE):
                {
                    if ((ARC_VC_VOLUME_MAX - p_vcs_env->volume) >= p_vcs_env->step_size)
                    {
                        // Increase the volume
                        p_vcs_env->volume += p_vcs_env->step_size;
                    }
                    else
                    {
                        // Ensure volume do not wrap
                        p_vcs_env->volume = ARC_VC_VOLUME_MAX;
                    }
                } break;

                case (ARC_VC_OPCODE_VOL_SET_ABS):
                {
                    // Volume
                    uint8_t volume = (uint8_t)value;

                    // Store the provided volume value
                    p_vcs_env->volume = volume;
                } break;

                case (ARC_VC_OPCODE_VOL_MUTE):
                {
                    p_vcs_env->mute = ARC_VC_MUTED;
                } break;

                default:
                {
                    // Should not happen, opcode value has been checked
                } break;
            }

            // Check if Volume State characteristic value has been modified
            if ((cur_mute != p_vcs_env->mute)
                    || (cur_volume != p_vcs_env->volume))
            {
                // Update the Change Counter
                p_vcs_env->change_cnt++;

                if (GETB(p_vcs_env->status_bf, ARC_VCS_STATUS_ENABLED))
                {
                    // Send a notification for the Volume State characteristic
                    arc_vcs_ntf_send(ARC_VC_CHAR_TYPE_STATE, GAP_INVALID_CONIDX);
                }

                // Inform upper layers about the new Volume State
                p_vcs_env->p_cb->cb_volume(p_vcs_env->volume, p_vcs_env->mute);
            }

            // Check if Volume Flags characteristic value must be updated
            if (!GETB(p_vcs_env->flags, ARC_VC_FLAGS_SETTING_PERSISTED)
                    && ((cur_volume != p_vcs_env->volume)))
            {
                // Update Volume Setting Persisted bit in Volume Flags value
                SETB(p_vcs_env->flags, ARC_VC_FLAGS_SETTING_PERSISTED, 1);

                if (GETB(p_vcs_env->status_bf, ARC_VCS_STATUS_ENABLED))
                {
                    // Send a notification for the Volume Flags characteristic
                    arc_vcs_ntf_send(ARC_VC_CHAR_TYPE_FLAGS, GAP_INVALID_CONIDX);
                }

                // Inform upper layers about the new Volume Flags
                p_vcs_env->p_cb->cb_flags(p_vcs_env->flags);
            }
        }
        else
        {
            status = ARC_VC_ERR_OPCODE_NOT_SUPP;
        }
    }
    else
    {
        status = ARC_VC_ERR_INVALID_CHANGE_CNT;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of a Client Characteristic Configuration descriptor by a peer client device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 * @param[in] p_buf             Pointer to Buffer structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcs_cli_cfg_written(uint8_t con_lid, uint8_t char_type, co_buf_t* p_buf)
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
        uint8_t cur_cli_cfg = p_vcs_env->cli_cfg_bf[con_lid];

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            // Disable sending of notifications for this connection
            p_vcs_env->cli_cfg_bf[con_lid] &= ~CO_BIT(char_type);
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            // Enable sending of notifications for this connection
            p_vcs_env->cli_cfg_bf[con_lid] |= CO_BIT(char_type);
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if client configuration has been updated
            if (cur_cli_cfg != p_vcs_env->cli_cfg_bf[con_lid])
            {
                // Pointer to set of callback functions for communication with upper layer
                const arc_vcs_cb_t* p_cb = p_vcs_env->p_cb;

                // Inform upper layers about the new client configuration so that it can be kept as bond data
                p_cb->cb_bond_data(con_lid, p_vcs_env->cli_cfg_bf[con_lid]);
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
 * @brief Handle write of Volume Control Point characteristic by a peer client device
 *
 * @param[in] p_buf    Pointer to Buffer structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_vcs_cp_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;

    // Check length
    if (p_buf->data_len >= ARC_VC_CP_LEN_MIN)
    {
        do
        {
            // Get pointer to data
            uint8_t *p_data = co_buf_data(p_buf);
            // Extract operation code
            uint8_t opcode = *(p_data + ARC_VC_CP_POS_OPCODE);
            // Extract change counter
            uint8_t change_cnt = *(p_data + ARC_VC_CP_POS_CHANGE_CNT);
            // Absolute volume value
            uint8_t abs_vol = 0;

            if (opcode == ARC_VC_OPCODE_VOL_SET_ABS)
            {
                if (p_buf->data_len != ARC_VC_CP_LEN_MAX)
                {
                    break;
                }

                // Extract absolute volume value
                abs_vol = *(p_data + ARC_VC_CP_POS_SETTING);
            }
            else if (p_buf->data_len != ARC_VC_CP_LEN_MIN)
            {
                break;
            }

            // Update Volume State following received operation code
            status = arc_vcs_volume_update(opcode, change_cnt, abs_vol);
        } while (0);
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
__STATIC void arc_vcs_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Notification is no more being sent
    SETB(p_vcs_env->status_bf, ARC_VCS_STATUS_NTF, 0);

    // Check content of notification queue
    arc_vcs_check_ntf_queue();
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
__STATIC void arc_vcs_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                           uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status;
    // Buffer
    co_buf_t* p_buf = NULL;
    // Attribute offset in the service
    uint8_t att_offset = hdl - p_vcs_env->shdl - p_vcs_env->nb_svc_inc;

    if (att_offset == ARC_VCS_ATT_STATE_VAL)
    {
        // Volume State characteristic read
        status = arc_vcs_prepare_buf_state(&p_buf);
    }
    else if (att_offset == ARC_VCS_ATT_STATE_CFG)
    {
        // Client Characteristic Configuration descriptor value for Volume State characteristic read
        status = arc_vcs_prepare_buf_cfg(&p_buf, p_vcs_env->cli_cfg_bf[con_lid], ARC_VC_CHAR_TYPE_STATE);
    }
    else if (att_offset == ARC_VCS_ATT_FLAGS_VAL)
    {
        // Volume Flags characteristic read
        status = arc_vcs_prepare_buf_flags(&p_buf);
    }
    else // if (att_offset == ARC_VCS_ATT_FLAGS_CFG)
    {
        // Client Characteristic Configuration descriptor value for Volume Flags characteristic read
        status = arc_vcs_prepare_buf_cfg(&p_buf, p_vcs_env->cli_cfg_bf[con_lid], ARC_VC_CHAR_TYPE_FLAGS);
    }

    // Provide the prepared buffer to GATT
    gatt_srv_att_read_get_cfm(con_lid, user_lid, token, status, p_buf->data_len, p_buf);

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
__STATIC void arc_vcs_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                          uint16_t offset, co_buf_t* p_buf)
{
    // Status
    uint16_t status;
    // Attribute offset in the service
    uint8_t att_offset = hdl - p_vcs_env->shdl - p_vcs_env->nb_svc_inc;

    if (att_offset == ARC_VCS_ATT_STATE_CFG)
    {
        // Update of Client Characteristic Configuration value for Volume State Characteristic
        status = arc_vcs_cli_cfg_written(con_lid, ARC_VC_CHAR_TYPE_STATE, p_buf);
    }
    else if (att_offset == ARC_VCS_ATT_CP_VAL)
    {
        // Volume Control Point characteristic value has been written
        status = arc_vcs_cp_written(p_buf);
    }
    else // if (att_offset == ARC_VCS_ATT_FLAGS_CFG)
    {
        // Update of Client Characteristic Configuration value for Volume Flags Characteristic
        status = arc_vcs_cli_cfg_written(con_lid, ARC_VC_CHAR_TYPE_FLAGS, p_buf);
    }

    // Inform GATT about handling
    gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t arc_vcs_gatt_cb = {
    .cb_event_sent = arc_vcs_gatt_cb_event_sent,
    .cb_att_read_get = arc_vcs_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = arc_vcs_gatt_cb_att_val_set,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void arc_vcs_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_vcs_env)
        {
            // Free the environment
            ke_free(p_vcs_env);
        }
    }

    // Reset pointer to environment
    p_vcs_env = NULL;
}

void arc_vcs_disconnect(uint8_t con_lid)
{
    if (p_vcs_env)
    {
        // Clear client configuration for the indicated connection
        p_vcs_env->cli_cfg_bf[con_lid] = 0;
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t arc_vcs_configure(const arc_vcs_cb_t* p_cb, uint8_t step_size, uint8_t flags)
{
    // Status
    uint16_t status;

    do
    {
        if (p_vcs_env)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check provided parameters
        if (!p_cb
                || !p_cb->cb_bond_data
                || !p_cb->cb_volume
                || !p_cb->cb_flags
                || !step_size)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Allocate environment
        p_vcs_env = (arc_vcs_env_t*)ke_malloc(sizeof(arc_vcs_env_t), KE_MEM_ENV);

        if (!p_vcs_env)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_vcs_env, 0, sizeof(arc_vcs_env_t));

        // Register as GATT User
        status = gatt_user_srv_register(L2CAP_LE_MTU_MIN, 0, &arc_vcs_gatt_cb, &p_vcs_env->user_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep provided information
            p_vcs_env->step_size = step_size;
            p_vcs_env->flags = flags;
            p_vcs_env->p_cb = p_cb;
        }
        else
        {
            // Free the environment
            ke_free(p_vcs_env);
            p_vcs_env = NULL;
        }
    } while (0);

    return (status);
}


uint16_t arc_vcs_enable()
{
    // Status
    uint16_t status;

    // Check that module has been configured and is not enabled
    if (p_vcs_env
            && !GETB(p_vcs_env->status_bf, ARC_VCS_STATUS_ENABLED))
    {
        // Add Volume Control Service in the database
        status = arc_vcs_vcs_add();

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep in mind that module has been enabled
            SETB(p_vcs_env->status_bf, ARC_VCS_STATUS_ENABLED, 1);
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t arc_vcs_restore_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf)
{
    // Status
    uint16_t status;

    if (p_vcs_env)
    {
        // Check provided connection local index
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Mask provided client configuration bit field
            cli_cfg_bf &= ARC_VCS_CLI_CFG_BF_MASK;

            // Store the provided client configuration bit field
            p_vcs_env->cli_cfg_bf[con_lid] = cli_cfg_bf;

            evt_cfg_bf &= cli_cfg_bf;
            if (evt_cfg_bf != 0)
            {
                // Characteristic type
                uint8_t char_type;

                for (char_type = 0; char_type < ARC_VC_NTF_CHAR_TYPE_MAX; char_type++)
                {
                    if (evt_cfg_bf & CO_BIT(char_type))
                    {
                        // Notify the characteristic value
                        arc_vcs_ntf_send(char_type, con_lid);
                    }
                }
            }
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t arc_vcs_control(uint8_t opcode, uint8_t volume)
{
    // Status
    uint16_t status;

    if (p_vcs_env)
    {
        // Update Volume State
        status = arc_vcs_volume_update(opcode, p_vcs_env->change_cnt, volume);
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

#endif //(GAF_ARC_VCS)

/// @} ARC_VCS
