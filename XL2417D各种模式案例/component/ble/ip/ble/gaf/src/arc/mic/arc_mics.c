/**
 ****************************************************************************************
 *
 * @file arc_mics.c
 *
 * @brief Audio Rendering Control - Microphone Control Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_MICS Audio Rendering Control - Microphone Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_mics.h"        // Microphone Control Server Definitions

#if (GAF_ARC_MICS)

#include "arc_int.h"         // Audio Rendering Control Internal Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Mask for Client Configuration bit field value
#define ARC_MICS_CLI_CFG_BF_MASK    (CO_BIT(ARC_MIC_CHAR_TYPE_MUTE))

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Index of attributes for Microphone Control Service
enum arc_mics_att
{
    /// Microphone Control Service Declaration
    ARC_MICS_ATT_SVC,

    /// Mute Characteristic Declaration
    ARC_MICS_ATT_MUTE_CHAR,
    /// Mute Characteristic Value
    ARC_MICS_ATT_MUTE_VAL,
    /// Mute Characteristic Client Characteristic Configuration Descriptor
    ARC_MICS_ATT_MUTE_CFG,

    /// Maximum number of attributes that can be present in the service
    ARC_MICS_ATT_ATT_MAX_NB,
};

/// Status bit field meaning
enum arc_mics_status_bf
{
    /// Indicate if module is enabled
    ARC_MICS_STATUS_ENABLED_POS = 0,
    ARC_MICS_STATUS_ENABLED_BIT = CO_BIT(ARC_MICS_STATUS_ENABLED_POS),

    /// Indicate if a notification is being sent
    ARC_MICS_STATUS_NTF_POS = 1,
    ARC_MICS_STATUS_NTF_BIT = CO_BIT(ARC_MICS_STATUS_NTF_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure for Notification procedure
typedef struct arc_mics_buf_metadata_ntf
{
    /// Connection local index
    uint8_t con_lid;
} arc_mics_buf_metadata_ntf_t;

/// Microphone Control Server environment structure
typedef struct arc_mics_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const arc_mics_cb_t* p_cb;
    /// Notification queue
    co_list_t queue_ntf;
    /// Start handle
    uint16_t shdl;
    /// Number of included services
    uint8_t nb_svc_inc;
    /// Client configuration for each connection (@see enum arc_tbs_cli_cfg_bf)
    uint8_t cli_cfg_bf[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
    /// Mute
    uint8_t mute;
    /// Status
    uint8_t status_bf;
} arc_mics_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Microphone Control Server environment
__STATIC arc_mics_env_t* p_mics_env;

/// Full Microphone Control Service description
/// TODO [LT] - Set bit indicating to GATT that offset must always be 0 for read and write
__STATIC const gatt_att16_desc_t arc_mics_att[ARC_MICS_ATT_ATT_MAX_NB] =
{
    /// Microphone Control Service Declaration
    [ARC_MICS_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// Mute Characteristic Declaration
    [ARC_MICS_ATT_MUTE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Mute Characteristic Value
    [ARC_MICS_ATT_MUTE_VAL] = {GATT_CHAR_MUTE, PROP(RD) | PROP(N) | PROP(WR), OPT(NO_OFFSET) | ARC_MIC_MUTE_LEN},
    /// Mute Characteristic Client Characteristic Configuration Descriptor
    [ARC_MICS_ATT_MUTE_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Add Microphone Control Service in the database
 *
 * @param[in] nb_att_rsvd       Number of attributes reserved in the service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_mics_mics_add(uint16_t nb_att_rsvd)
{
    // Status
    uint16_t status;
    // Number of attributes in the service
    uint8_t nb_atts;
    // List of attribute information
    gatt_att16_desc_t* p_mics_att;
    #if (GAF_ARC_AICS)
    // Number of Audio Input Control Service instances
    uint8_t nb_aics = 0;
    // Pointer to start handles of Audio Input Control Service instances
    uint16_t* p_aics_shdl = NULL;

    // Get information about Audio Input Control Service instances
    arc_srv_aics_get(&nb_aics, &p_aics_shdl);
    p_mics_env->nb_svc_inc += nb_aics;
    #endif //(GAF_ARC_AICS)

    // Get number of attributes in the service
    nb_atts = p_mics_env->nb_svc_inc + ARC_MICS_ATT_ATT_MAX_NB;

    // Allocate a structure in which attribute information will be set
    p_mics_att = (gatt_att16_desc_t*)ke_malloc(nb_atts * sizeof(gatt_att16_desc_t), KE_MEM_KE_MSG);

    if (p_mics_att)
    {
        // Attribute counter
        uint8_t att_cnt = 1;
        #if (GAF_ARC_AICS)
        // Counter
        uint8_t cnt;
        #endif //(GAF_ARC_AICS)

        // Copy information about service declaration attribute
        memcpy(&p_mics_att[ARC_MICS_ATT_SVC], &arc_mics_att[ARC_MICS_ATT_SVC], sizeof(gatt_att16_desc_t));

        #if (GAF_ARC_AICS)
        // Include Audio Input Control Service instances
        for (cnt = 0; cnt < nb_aics; cnt++)
        {
            p_mics_att[att_cnt].uuid16 = GATT_DECL_INCLUDE;
            p_mics_att[att_cnt].ext_info = p_aics_shdl[cnt];
            p_mics_att[att_cnt].info = PROP(RD);
            att_cnt++;
        }
        #endif //(GAF_ARC_AICS)

        // Copy information about mandatory attributes
        memcpy(&p_mics_att[att_cnt], &arc_mics_att[ARC_MICS_ATT_MUTE_CHAR],
               (ARC_MICS_ATT_ATT_MAX_NB - 1) * sizeof(gatt_att16_desc_t));

        // Add the service in the database
        status = gatt_db_svc16_add(p_mics_env->user_lid, 0, GATT_SVC_MICROPHONE_CONTROL, nb_atts, NULL, p_mics_att,
                                   co_max(nb_atts, nb_att_rsvd), &p_mics_env->shdl);

        // Release the allocated array
        ke_free(p_mics_att);
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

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
 * @brief Allocate and prepare a buffer containing value of Mute characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_mics_prepare_buf_mute(co_buf_t** pp_buf)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, ARC_MIC_MUTE_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *(p_data + ARC_MIC_MUTE_POS_MUTE) = p_mics_env->mute;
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
__STATIC uint16_t arc_mics_prepare_buf_cfg(co_buf_t** pp_buf, uint8_t cli_cfg_bf, uint8_t char_type)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, PRF_CCC_DESC_LEN, GATT_BUFFER_TAIL_LEN);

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
 * @brief Check content of notification queue
 ****************************************************************************************
 */
__STATIC void arc_mics_check_ntf_queue(void)
{
    while (!GETB(p_mics_env->status_bf, ARC_MICS_STATUS_NTF)
               && co_list_pick(&p_mics_env->queue_ntf))
    {
        // Status
        uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
        // Pointer to Buffer structure
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_mics_env->queue_ntf);
        // Pointer to Buffer Metadata structure
        arc_mics_buf_metadata_ntf_t* p_buf_metadata = (arc_mics_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
        // Handle
        uint16_t hdl = p_mics_env->shdl + p_mics_env->nb_svc_inc + ARC_MICS_ATT_MUTE_VAL;

        do
        {
            if (p_buf_metadata->con_lid == GAP_INVALID_CONIDX)
            {
                // Connection bit field
                uint32_t con_bf = prf_evt_get_con_bf(&p_mics_env->cli_cfg_bf[0], ARC_MIC_CHAR_TYPE_MUTE);

                if (con_bf == 0)
                {
                    break;
                }

                // Inform the GATT that notification must be sent
                status = gatt_srv_event_mtp_send(con_bf, p_mics_env->user_lid, 0, GATT_NOTIFY, hdl, p_buf, true);
            }
            else
            {
                // Check that sending of notification is enabled for the connection
                if ((p_mics_env->cli_cfg_bf[p_buf_metadata->con_lid] & CO_BIT(ARC_MIC_CHAR_TYPE_MUTE)) == 0)
                {
                    break;
                }

                // Inform the GATT that notification must be sent
                status = gatt_srv_event_send(p_buf_metadata->con_lid, p_mics_env->user_lid, 0, GATT_NOTIFY, hdl,
                                             p_buf);
            }
        } while (0);

        if (status == GAP_ERR_NO_ERROR)
        {
            SETB(p_mics_env->status_bf, ARC_MICS_STATUS_NTF, 1);
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Send a notification
 *
 * @param[in] con_lid       Connection local index
 *                          GAP_INVALID_CONIDX is must be sent to all Client devices
 ****************************************************************************************
 */
__STATIC void arc_mics_ntf_send(uint8_t con_lid)
{
    // Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status = arc_mics_prepare_buf_mute(&p_buf);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Buffer Metadata structure
        arc_mics_buf_metadata_ntf_t* p_buf_metadata = (arc_mics_buf_metadata_ntf_t*)co_buf_metadata(p_buf);

        // Keep the indicated connection local index
        p_buf_metadata->con_lid = con_lid;

        // Insert the Buffer structure in the notification queue
        co_list_push_back(&p_mics_env->queue_ntf, &p_buf->hdr);

        // Check if notification can be sent now
        arc_mics_check_ntf_queue();
    }
}

/**
 ****************************************************************************************
 * @brief Update Mute value
 *
 * @param[in] mute      Mute value
 * @param[in] local     Local update or not
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_mics_mute_update(uint8_t mute, bool local)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    do
    {
        // Keep current mute value
        uint8_t cur_mute = p_mics_env->mute;

        if (local)
        {
            if (mute >= ARC_MIC_MUTE_MAX)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }
        else
        {
            if (mute >= ARC_MIC_MUTE_DISABLED)
            {
                status = ARC_MIC_ERR_OUT_OF_RANGE;
                break;
            }
            else if (cur_mute == ARC_MIC_MUTE_DISABLED)
            {
                // Peer cannot change Mute state
                status = ARC_MIC_ERR_MUTE_DISABLED;
                break;
            }
        }

        // Update mute value
        p_mics_env->mute = mute;

        // Check if mute value has been modified
        if (cur_mute != p_mics_env->mute)
        {
            if (!local)
            {
                // Inform upper layers about the new mute value
                p_mics_env->p_cb->cb_mute(p_mics_env->mute);
            }

            if (GETB(p_mics_env->status_bf, ARC_MICS_STATUS_ENABLED))
            {
                // Send a notification for the Mute characteristic
                arc_mics_ntf_send(GAP_INVALID_CONIDX);
            }
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check value written by a peer client device for a Client Characteristic Configuration descriptor
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_buf             Pointer to buffer
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_mics_cli_cfg_written(uint8_t con_lid, co_buf_t* p_buf)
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
        uint8_t cur_cli_cfg = p_mics_env->cli_cfg_bf[con_lid];

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            // Disable sending of notifications for this connection
            p_mics_env->cli_cfg_bf[con_lid] &= ~CO_BIT(ARC_MIC_CHAR_TYPE_MUTE);
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            // Enable sending of notifications for this connection
            p_mics_env->cli_cfg_bf[con_lid] |= CO_BIT(ARC_MIC_CHAR_TYPE_MUTE);
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if client configuration has been updated
            if (cur_cli_cfg != p_mics_env->cli_cfg_bf[con_lid])
            {
                // Inform upper layers about the new client configuration so that it can be kept as bond data
                p_mics_env->p_cb->cb_bond_data(con_lid, p_mics_env->cli_cfg_bf[con_lid]);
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
 * @brief Check value written by a peer client device for Mute characteristic
 *
 * @param[in] p_buf            Pointer to buffer
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_mics_mute_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status;

    // Check data length
    if (p_buf->data_len == ARC_MIC_MUTE_LEN)
    {
        // Pointer to data
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract mute value
        uint8_t mute = *(p_data + ARC_MIC_MUTE_POS_MUTE);

        // Mute value is valid
        status = arc_mics_mute_update(mute, false);
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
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
__STATIC void arc_mics_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Notification is no more being sent
    SETB(p_mics_env->status_bf, ARC_MICS_STATUS_NTF, 0);

    // Check content of notification queue
    arc_mics_check_ntf_queue();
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
__STATIC void arc_mics_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                            uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status;
    // Attribute offset in the service
    uint8_t att_offset = hdl - p_mics_env->shdl - p_mics_env->nb_svc_inc;
    // Buffer
    co_buf_t* p_buf = NULL;

    if (att_offset == ARC_MICS_ATT_MUTE_VAL)
    {
        status = arc_mics_prepare_buf_mute(&p_buf);
    }
    else // if (att_offset == ARC_MICS_ATT_MUTE_CFG)
    {
        status = arc_mics_prepare_buf_cfg(&p_buf, p_mics_env->cli_cfg_bf[con_lid], ARC_MIC_CHAR_TYPE_MUTE);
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
__STATIC void arc_mics_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                           uint16_t offset, co_buf_t* p_buf)
{
    // Status
    uint16_t status;
    // Attribute offset in the service
    uint8_t att_offset = hdl - p_mics_env->shdl - p_mics_env->nb_svc_inc;

    if (att_offset == ARC_MICS_ATT_MUTE_CFG)
    {
        // Client Characteristic Configuration descriptor value for Mute Characteristic written
        status = arc_mics_cli_cfg_written(con_lid, p_buf);
    }
    else // if (att_offset == ARC_MICS_ATT_MUTE_VAL)
    {
        // Mute characteristic value written
        status = arc_mics_mute_written(p_buf);
    }

    // Inform GATT about handling
    gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t arc_mics_gatt_cb = {
    .cb_event_sent = arc_mics_gatt_cb_event_sent,
    .cb_att_read_get = arc_mics_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = arc_mics_gatt_cb_att_val_set,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void arc_mics_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_mics_env)
        {
            // Free the environment
            ke_free(p_mics_env);
        }
    }

    // Reset pointer to environment
    p_mics_env = NULL;
}

void arc_mics_disconnect(uint8_t con_lid)
{
    if (p_mics_env)
    {
        // Clear client configuration for the indicated connection
        p_mics_env->cli_cfg_bf[con_lid] = 0;
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t arc_mics_configure(const arc_mics_cb_t* p_cb)
{
    // Status
    uint16_t status;

    do
    {
        if (p_mics_env)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check provided parameters
        if (!p_cb
                || !p_cb->cb_bond_data
                || !p_cb->cb_mute)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Allocate environment
        p_mics_env = (arc_mics_env_t*)ke_malloc(sizeof(arc_mics_env_t), KE_MEM_ENV);

        if (!p_mics_env)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_mics_env, 0, sizeof(arc_mics_env_t));

        // Register as GATT User
        status = gatt_user_srv_register(L2CAP_LE_MTU_MIN, 0, &arc_mics_gatt_cb, &p_mics_env->user_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep provided information
            p_mics_env->p_cb = p_cb;
        }
        else
        {
            // Free the environment
            ke_free(p_mics_env);
            p_mics_env = NULL;
        }
    } while (0);

    return (status);
}

uint16_t arc_mics_enable(uint16_t nb_att_rsvd)
{
    // Status
    uint16_t status;

    // Check that module has been configured and is not enabled
    if (p_mics_env
            && !GETB(p_mics_env->status_bf, ARC_MICS_STATUS_ENABLED))
    {
        // Add Microphone Control Service in the database
        status = arc_mics_mics_add(nb_att_rsvd);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep in mind that module has been enabled
            SETB(p_mics_env->status_bf, ARC_MICS_STATUS_ENABLED, 1);
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t arc_mics_restore_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf)
{
    // Status
    uint16_t status;

    if (p_mics_env
            && GETB(p_mics_env->status_bf, ARC_MICS_STATUS_ENABLED))
    {
        // Check provided connection local index
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Mask the provided bit field values
            cli_cfg_bf &= ARC_MICS_CLI_CFG_BF_MASK;

            // Store the provided client configuration bit field
            p_mics_env->cli_cfg_bf[con_lid] = cli_cfg_bf;

            // Check if a notification must be sent
            evt_cfg_bf &= cli_cfg_bf;
            if (evt_cfg_bf != 0)
            {
                // Notify current value of Mute characteristic
                arc_mics_ntf_send(con_lid);
            }
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t arc_mics_set_mute(uint8_t mute)
{
    // Status
    uint16_t status;

    if (p_mics_env)
    {
        // Update mute value
        status = arc_mics_mute_update(mute, true);
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

#endif //(GAF_ARC_MICS)

/// @} ARC_MICS
