/**
 ****************************************************************************************
 *
 * @file iap_msg.c
 *
 * @brief Isochronous Access Profile - API Messages Handling
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_MSG Isochronous Access Profile - API Messages Handling
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "iap_msg.h"            // IAP Messages Definitions

#if (GAF_API_MSG)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "ke_msg.h"             // Kernel Message Definitions
#include "ke_mem.h"             // Kernel Memory Definitions
#include "iap_intf.h"           // IAP Interface Manager Definitions


/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Prepare and send a basic GAF_CMP_EVT message
 *
 * @param[in] cmd_code          Command code
 * @param[in] status            Status
 * @param[in] group_lid         Group local index
 * @param[in] stream_lid        Stream local index
 * @param[in] src_id            Command source task identifier
 ****************************************************************************************
 */
__STATIC void iap_msg_basic_cmp_evt_send(uint16_t cmd_code, uint16_t status, uint8_t group_lid,
                                         uint8_t stream_lid, ke_task_id_t src_id)
{
    // Allocate the command complete event message
    iap_cmp_evt_t* p_cmp_evt = (iap_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, src_id,
                                                            TASK_GAF, sizeof(iap_cmp_evt_t));

    p_cmp_evt->cmd_code = cmd_code;
    p_cmp_evt->status = status;
    p_cmp_evt->group_lid = group_lid;
    p_cmp_evt->stream_lid = stream_lid;

    // Send the message
    ke_msg_send(p_cmp_evt);
}

/**
 ****************************************************************************************
 * @brief Prepare and send a basic GAF_REQ message
 *
 * @param[in] req_code          Request code
 * @param[in] status            Status
 * @param[in] src_id            Command source task identifier
 ****************************************************************************************
 */
__STATIC void iap_msg_basic_rsp_send(uint16_t req_code, uint16_t status, ke_task_id_t src_id)
{
    // Allocate the response message
    iap_rsp_t* p_rsp = (iap_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(iap_rsp_t));

    p_rsp->req_code = req_code;
    p_rsp->status = status;

    // Send the message
    ke_msg_send(p_rsp);
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Command complete callback function sending an GAF_CMP_EVT message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] cmd_code          Command code
 * @param[in] status            Command status
 * @param[in] group_lid         Group local index
 * @param[in] stream_lid        Stream local index
 ****************************************************************************************
 */
__STATIC void iap_msg_cb_cmp_evt(uint8_t intf_lid, uint16_t cmd_code, uint16_t status,
                                 uint8_t group_lid, uint8_t stream_lid)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    if (task_id != KE_TASK_INVALID)
    {
        // Send the command complete event message
        iap_msg_basic_cmp_evt_send(cmd_code, status, group_lid, stream_lid, task_id);
    }
}

#if (GAF_UNICAST_SUPP)
/**
 ****************************************************************************************
 * @brief Unicast stream enabled callback function sending an GAF_IND(IAP_US_ENABLED) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] stream_lid        Stream local index
 ****************************************************************************************
 */
__STATIC void iap_msg_cb_us_enabled(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid,
                                    iap_ug_config_t* p_ug_cfg, iap_us_config_t* p_us_cfg)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    if (task_id != KE_TASK_INVALID)
    {
        // Allocate the indication message
        iap_us_enabled_ind_t* p_ind
                        = (iap_us_enabled_ind_t*)ke_msg_alloc(GAF_IND, task_id,
                                                              TASK_GAF, sizeof(iap_us_enabled_ind_t));

        p_ind->ind_code = IAP_US_ENABLED;
        p_ind->group_lid = group_lid;
        p_ind->stream_lid = stream_lid;
        memcpy(&p_ind->ug_config, p_ug_cfg, sizeof(iap_ug_config_t));
        memcpy(&p_ind->us_config, p_us_cfg, sizeof(iap_us_config_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Unicast stream disabled callback function sending an GAF_IND(IAP_US_DISABLED) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] stream_lid        Stream local index
 * @param[in] reason            Reason
 ****************************************************************************************
 */
__STATIC void iap_msg_cb_us_disabled(uint8_t intf_lid, uint8_t stream_lid, uint8_t reason)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    if (task_id != KE_TASK_INVALID)
    {
        // Allocate the indication message
        iap_us_disabled_ind_t* p_ind
                        = (iap_us_disabled_ind_t*)ke_msg_alloc(GAF_IND, task_id,
                                                               TASK_GAF, sizeof(iap_us_disabled_ind_t));

        p_ind->ind_code = IAP_US_DISABLED;
        p_ind->stream_lid = stream_lid;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}
#endif //(GAF_BROADCAST_SUPP)

#if (GAF_BROADCAST_SUPP)
/**
 ****************************************************************************************
 * @brief Broadcast group enabled callback function sending an GAF_IND(IAP_BG_ENABLED) message
 *
 * @param[in] intf_lid              Interface local index
 * @param[in] group_lid             Group local index
 * @param[in] transport_delay_us    Transport delay in microseconds
 ****************************************************************************************
 */
__STATIC void iap_msg_cb_bg_enabled(uint8_t intf_lid, uint8_t group_lid, iap_bg_config_t* p_cfg)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    if (task_id != KE_TASK_INVALID)
    {
        // Allocate the indication message
        iap_bg_enabled_ind_t* p_ind
                        = (iap_bg_enabled_ind_t*)ke_msg_alloc(GAF_IND, task_id,
                                                              TASK_GAF, sizeof(iap_bg_enabled_ind_t));

        p_ind->ind_code = IAP_BG_ENABLED;
        p_ind->group_lid = group_lid;
        memcpy(&p_ind->config, p_cfg, sizeof(iap_bg_config_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Broadcast stream disabled callback function sending an GAF_IND(IAP_BG_DISABLED) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] group_lid         Group local index
 * @param[in] reason            Reason
 ****************************************************************************************
 */
__STATIC void iap_msg_cb_bg_disabled(uint8_t intf_lid, uint8_t group_lid, uint8_t reason)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    if (task_id != KE_TASK_INVALID)
    {
        // Allocate the indication message
        iap_bg_disabled_ind_t* p_ind
                        = (iap_bg_disabled_ind_t*)ke_msg_alloc(GAF_IND, task_id,
                                                               TASK_GAF, sizeof(iap_bg_disabled_ind_t));

        p_ind->ind_code = IAP_BG_DISABLED;
        p_ind->group_lid = group_lid;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}
#endif //(GAF_BROADCAST_SUPP)

/**
 ****************************************************************************************
 * @brief Data path update callback function sending an GAF_IND(IAP_DP_UPDATE) message
 *
 * @param[in] intf_lid      Interface local index
 * @param[in] group_lid     Group local index
 * @param[in] stream_lid    Stream local index
 * @param[in] dp_update     Data path update type
 * @param[in] direction     Direction for setup update, direction bit field for remove update
 * @param[in] status        Update status
 ****************************************************************************************
 */
__STATIC void iap_msg_cb_dp_update(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid, uint8_t dp_update,
                                   uint8_t direction, uint16_t status)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    if (task_id != KE_TASK_INVALID)
    {
        // Allocate the indication message
        iap_dp_update_ind_t* p_ind
                        = (iap_dp_update_ind_t*)ke_msg_alloc(GAF_IND, task_id,
                                                             TASK_GAF, sizeof(iap_dp_update_ind_t));

        p_ind->ind_code = IAP_DP_UPDATE;
        p_ind->stream_lid = stream_lid;
        p_ind->dp_update = dp_update;
        p_ind->direction = direction;
        p_ind->status = status;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Test mode counters callback function sending an GAF_IND(IAP_TM_CNT) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] stream_lid        Stream local index
 * @param[in] nb_rx             Number of received packets
 * @param[in] nb_missed         Number of missed packets
 * @param[in] nb_failed         Number of failed packets
 ****************************************************************************************
 */
__STATIC void iap_msg_cb_tm_cnt(uint8_t intf_lid, uint8_t stream_lid, uint32_t nb_rx,
                                       uint32_t nb_missed, uint32_t nb_failed)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    if (task_id != KE_TASK_INVALID)
    {
        // Allocate the indication message
        iap_tm_cnt_ind_t* p_ind
                        = (iap_tm_cnt_ind_t*)ke_msg_alloc(GAF_IND, task_id,
                                                          TASK_GAF, sizeof(iap_tm_cnt_ind_t));

        p_ind->ind_code = IAP_TM_CNT;
        p_ind->stream_lid = stream_lid;
        p_ind->nb_rx = nb_rx;
        p_ind->nb_missed = nb_missed;
        p_ind->nb_failed = nb_failed;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Get link quality command complete event callback function sending an
 * GAF_CMP_EVT(IAP_GET_QUALITY) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] stream_lid        Stream local index
 ****************************************************************************************
 */
__STATIC void iap_msg_cb_quality_cmp_evt(uint8_t intf_lid, uint16_t status, uint8_t stream_lid,
                                         uint32_t tx_unacked_packets, uint32_t tx_flushed_packets,
                                         uint32_t tx_last_subevent_packets, uint32_t retransmitted_packets,
                                         uint32_t crc_error_packets, uint32_t rx_unreceived_packets,
                                         uint32_t duplicate_packets)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    if (task_id != KE_TASK_INVALID)
    {
        // Allocate the indication message
        iap_get_quality_cmp_evt_t* p_cmp_evt
                = (iap_get_quality_cmp_evt_t*)ke_msg_alloc(GAF_IND, task_id,
                                                           TASK_GAF, sizeof(iap_get_quality_cmp_evt_t));

        p_cmp_evt->cmd_code = IAP_GET_QUALITY;
        p_cmp_evt->status = status;
        p_cmp_evt->stream_lid = stream_lid;
        p_cmp_evt->tx_unacked_packets = tx_unacked_packets;
        p_cmp_evt->tx_flushed_packets = tx_flushed_packets;
        p_cmp_evt->tx_last_subevent_packets = tx_last_subevent_packets;
        p_cmp_evt->retransmitted_packets = retransmitted_packets;
        p_cmp_evt->crc_error_packets = crc_error_packets;
        p_cmp_evt->rx_unreceived_packets = rx_unreceived_packets;
        p_cmp_evt->duplicate_packets = duplicate_packets;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for an interface registered using kernel messages
__STATIC const iap_cb_t iap_msg_cb = {
    .cb_cmp_evt = iap_msg_cb_cmp_evt,
    #if (GAF_UNICAST_SUPP)
    .cb_us_enabled = iap_msg_cb_us_enabled,
    .cb_us_disabled = iap_msg_cb_us_disabled,
    #endif //(GAF_UNICAST_SUPP)
    #if (GAF_BROADCAST_SUPP)
    .cb_bg_enabled = iap_msg_cb_bg_enabled,
    .cb_bg_disabled = iap_msg_cb_bg_disabled,
    #endif //(GAF_BROADCAST_SUPP)
    .cb_dp_update = iap_msg_cb_dp_update,
    .cb_tm_cnt = iap_msg_cb_tm_cnt,
    .cb_quality_cmp_evt = iap_msg_cb_quality_cmp_evt,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_GET_QUALITY) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_get_quality_cmd_handler(iap_get_quality_cmd_t const* p_cmd)
{
    return (iap_gen_get_quality(p_cmd->stream_lid));
}

#if (GAF_UNICAST_SUPP)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_UG_UPDATE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_ug_update_cmd_handler(iap_ug_update_cmd_t const* p_cmd)
{
    return (iap_ug_update(p_cmd->group_lid));
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_US_ENABLE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_us_enable_cmd_handler(iap_us_enable_cmd_t const* p_cmd)
{
    return (iap_us_enable(p_cmd->group_lid));
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_US_DISABLE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_us_disable_cmd_handler(iap_us_disable_cmd_t const* p_cmd)
{
    // Call API function and return the status
    return (iap_us_disable(p_cmd->stream_lid));
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_UG_REMOVE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_ug_remove_cmd_handler(iap_ug_remove_cmd_t const* p_cmd)
{
    // Call API function and return the status
    return (iap_ug_remove(p_cmd->group_lid));
}
#endif //(GAF_UNICAST_SUPP)

#if (GAF_BROADCAST_SUPP)
#if (GAF_BROADCAST_MST_SUPP)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_BG_ENABLE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_bg_enable_cmd_handler(iap_bg_enable_cmd_t const* p_cmd)
{
    // Pointer to broadcast code
    uint8_t* p_broadcast_code = (p_cmd->encrypted) ? (uint8_t*)&p_cmd->broadcast_code[0] : NULL;
    // Call API function and return the status
    return (iap_bg_enable(p_cmd->group_lid, p_cmd->adv_actv_lid, p_broadcast_code));
}
#endif //(GAF_BROADCAST_MST_SUPP)

#if (GAF_BROADCAST_SLV_SUPP)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_BG_SYNC) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 * @param[in] intf_lid          Interface local index for the created group
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_bg_sync_cmd_handler(iap_bg_sync_cmd_t const* p_cmd, uint8_t intf_lid)
{
    // Pointer to broadcast code
    uint8_t* p_broadcast_code = (p_cmd->encrypted) ? (uint8_t*)&p_cmd->broadcast_code[0] : NULL;
    // Group local index
    uint8_t group_lid;
    // Stream local indexes
    uint8_t stream_lids[IAP_NB_STREAMS];

    uint8_t  nb_streams = CO_BIT_CNT(p_cmd->stream_pos_bf);

    // Status
    uint16_t status = iap_bg_sync(p_broadcast_code, p_cmd->stream_pos_bf,
                                  p_cmd->sync_timeout_10ms, p_cmd->big_handle, p_cmd->sync_actv_lid,
                                  p_cmd->mse, intf_lid, &group_lid, &stream_lids[0]);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Get task identifier for this interface
        ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);
        // Allocate an indication message
        iap_bg_sync_added_ind_t* p_ind
                = (iap_bg_sync_added_ind_t*)ke_msg_alloc(GAF_IND, task_id, TASK_GAF,
                                                         sizeof(iap_bg_sync_added_ind_t) + nb_streams);

        // Fill the message
        p_ind->ind_code = IAP_BG_SYNC_ADDED;
        p_ind->big_handle = p_cmd->big_handle;
        p_ind->nb_streams = nb_streams;
        p_ind->group_lid = group_lid;
        memcpy(&p_ind->stream_lids[0], &stream_lids[0], nb_streams);

        // Send the message
        ke_msg_send(p_ind);
    }

    return (status);
}
#endif //(GAF_BROADCAST_SLV_SUPP)

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_BG_DISABLE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_bg_disable_cmd_handler(iap_bg_disable_cmd_t const* p_cmd)
{
    // Call API function and return the status
    return (iap_bg_disable(p_cmd->group_lid));
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_BG_REMOVE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_bg_remove_cmd_handler(iap_bg_remove_cmd_t const* p_cmd)
{
    // Call API function and return the status
    return (iap_bg_remove(p_cmd->group_lid));
}
#endif //(GAF_BROADCAST_SUPP)

#if (BLE_EMB_PRESENT)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_DP_VS_SET_TRIGGER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_dp_vs_set_trigger_cmd_handler(iap_dp_vs_set_trigger_cmd_t const* p_cmd)
{
    // Call API function and return the status
    return (iap_dp_vs_set_trigger(p_cmd->stream_lid, p_cmd->direction, p_cmd->enable,
                                  p_cmd->trigger_offset_us));
}
#endif //(BLE_EMB_PRESENT)

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_TM_START) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_test_mode_start_cmd_handler(iap_tm_start_cmd_t const* p_cmd)
{
    // Call API function and return the status
    return (iap_tm_start(p_cmd->stream_lid, p_cmd->transmit, p_cmd->payload_type));
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_TM_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_tm_cnt_get_cmd_handler(iap_tm_cnt_get_cmd_t const* p_cmd)
{
    // Call API function and return the status
    return (iap_tm_cnt_get(p_cmd->stream_lid));
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(IAP_TM_STOP) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_test_mode_stop_cmd_handler(iap_tm_stop_cmd_t const* p_cmd)
{
    // Call API function and return the status
    return (iap_tm_stop(p_cmd->stream_lid));
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 * @param[in] intf_lid          Interface local index
 ****************************************************************************************
 */
__STATIC void iap_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd, uint8_t intf_lid)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    iap_msg_basic_cmp_evt_send(p_cmd->cmd_code, IAP_ERR_UNKNOWN_COMMAND, 0, 0, task_id);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_INTF_REGISTER) message
 *
 * @param[in] src_id            Message source task identifier
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_intf_register_req_handler(ke_task_id_t const src_id)
{
    uint16_t status = IAP_ERR_NO_ERROR;

    // Interface local index
    uint8_t intf_lid;

    // Check that no interface exists for the same task
    if (iap_intf_lid_get(src_id, &intf_lid) == IAP_ERR_NO_ERROR)
    {
        status = IAP_ERR_INTF_EXISTS;
    }
    else
    {
        status = iap_intf_register(&intf_lid, &iap_msg_cb);

        if(status == IAP_ERR_NO_ERROR)
        {
            iap_intf_task_id_set(intf_lid, src_id);
        }
    }

    return (status);
}

#if (GAF_UNICAST_SUPP)
/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_UG_ADD) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void iap_msg_ug_add_req_handler(uint8_t intf_lid, iap_ug_add_req_t const* p_req)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);
    // Allocate a response message
    iap_ug_add_rsp_t* p_rsp = (iap_ug_add_rsp_t*)ke_msg_alloc(GAF_RSP, task_id,
                                                              TASK_GAF, sizeof(iap_ug_add_rsp_t));

    // Fill the message
    p_rsp->req_code = p_req->req_code;
    p_rsp->cig_id = p_req->cig_id;
    p_rsp->status = iap_ug_add((iap_ug_param_t*)&p_req->group_info,
                               p_req->cig_id, intf_lid, &p_rsp->group_lid);

    // Send the message
    ke_msg_send(p_rsp);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_UG_TEST_ADD) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void iap_msg_ug_test_add_req_handler(uint8_t intf_lid, iap_ug_test_add_req_t const* p_req)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);
    // Allocate a response message
    iap_ug_add_rsp_t* p_rsp = (iap_ug_add_rsp_t*)ke_msg_alloc(GAF_RSP, task_id,
                                                              TASK_GAF, sizeof(iap_ug_add_rsp_t));

    // Fill the message
    p_rsp->req_code = p_req->req_code;
    p_rsp->cig_id = p_req->cig_id;
    p_rsp->status = iap_ug_test_add((iap_ug_test_param_t*)&p_req->group_info,
                                    p_req->cig_id, intf_lid, &p_rsp->group_lid);

    // Send the message
    ke_msg_send(p_rsp);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_US_CONFIG) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void iap_msg_us_config_req_handler(uint8_t intf_lid, iap_us_config_req_t const* p_req)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);
    // Allocate a response message
    iap_us_config_rsp_t* p_rsp = (iap_us_config_rsp_t*)ke_msg_alloc(GAF_RSP, task_id,
                                                                    TASK_GAF, sizeof(iap_us_config_rsp_t));

    // Fill the message
    p_rsp->req_code = p_req->req_code;
    p_rsp->group_lid = p_req->group_lid;
    p_rsp->cis_id = p_req->cis_id;
    p_rsp->status = iap_us_config(p_req->group_lid, (iap_us_param_t*)&p_req->stream_info,
                                  p_req->cis_id, &p_rsp->stream_lid);

    // Send the message
    ke_msg_send(p_rsp);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_US_TEST_CONFIG) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void iap_msg_us_test_config_req_handler(uint8_t intf_lid, iap_us_test_config_req_t const* p_req)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);
    // Allocate a response message
    iap_us_config_rsp_t* p_rsp = (iap_us_config_rsp_t*)ke_msg_alloc(GAF_RSP, task_id,
                                                                    TASK_GAF, sizeof(iap_us_config_rsp_t));

    // Fill the message
    p_rsp->req_code = p_req->req_code;
    p_rsp->group_lid = p_req->group_lid;
    p_rsp->cis_id = p_req->cis_id;
    p_rsp->status = iap_us_test_config(p_req->group_lid, (iap_us_test_param_t*)&p_req->stream_info,
                                       p_req->cis_id, &p_rsp->stream_lid);

    // Send the message
    ke_msg_send(p_rsp);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_US_PREPARE) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void iap_msg_us_prepare_req_handler(uint8_t intf_lid, iap_us_prepare_req_t const* p_req)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);
    // Allocate a response message
    iap_us_prepare_rsp_t* p_rsp = (iap_us_prepare_rsp_t*)ke_msg_alloc(GAF_RSP, task_id,
                                                                      TASK_GAF, sizeof(iap_us_prepare_rsp_t));

    // Fill the message
    p_rsp->req_code = p_req->req_code;
    p_rsp->con_lid = p_req->con_lid;
    p_rsp->cig_id = p_req->cig_id;
    p_rsp->cis_id = p_req->cis_id;
    p_rsp->status = iap_us_prepare(p_req->cig_id, p_req->cis_id, p_req->con_lid, intf_lid,
                                   &p_rsp->group_lid, &p_rsp->stream_lid);

    // Send the message
    ke_msg_send(p_rsp);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_US_BIND) message
 *
 * @param[in] p_req             Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_us_bind_req_handler(iap_us_bind_req_t const* p_req)
{
    // Call API function and return the status
    return (iap_us_bind(p_req->stream_lid, p_req->con_lid));
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_US_RELEASE) message
 *
 * @param[in] p_req             Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_us_release_req_handler(iap_us_release_req_t const* p_req)
{
    // Call API function and return the status
    return (iap_us_release(p_req->stream_lid));
}
#endif //(GAF_UNICAST_SUPP)

#if (GAF_BROADCAST_SUPP)
#if (GAF_BROADCAST_MST_SUPP)
/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_BG_ADD) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void iap_msg_bg_add_req_handler(uint8_t intf_lid, iap_bg_add_req_t const* p_req)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);
    // Allocate a response message
    iap_bg_add_rsp_t* p_rsp
            = (iap_bg_add_rsp_t*)ke_msg_alloc(GAF_RSP, task_id,
                                              TASK_GAF, sizeof(iap_bg_add_rsp_t) + p_req->nb_streams);

    // Fill the message
    p_rsp->req_code = p_req->req_code;
    p_rsp->big_handle = p_req->big_handle;
    p_rsp->nb_streams = p_req->nb_streams;
    p_rsp->status = iap_bg_add((iap_bg_param_t*)&p_req->group_info, p_req->big_handle, p_req->nb_streams,
                               intf_lid, &p_rsp->group_lid, &p_rsp->stream_lids[0]);

    // Send the message
    ke_msg_send(p_rsp);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_BG_TEST_ADD) message
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void iap_msg_bg_test_add_req_handler(uint8_t intf_lid, iap_bg_test_add_req_t const* p_req)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);
    // Allocate a response message
    iap_bg_add_rsp_t* p_rsp
            = (iap_bg_add_rsp_t*)ke_msg_alloc(GAF_RSP, task_id,
                                              TASK_GAF, sizeof(iap_bg_add_rsp_t) + p_req->nb_streams);

    // Fill the message
    p_rsp->req_code = p_req->req_code;
    p_rsp->big_handle = p_req->big_handle;
    p_rsp->nb_streams = p_req->nb_streams;
    p_rsp->status = iap_bg_test_add((iap_bg_test_param_t*)&p_req->group_info, p_req->big_handle,
                                    p_req->nb_streams, intf_lid, &p_rsp->group_lid,
                                    &p_rsp->stream_lids[0]);

    // Send the message
    ke_msg_send(p_rsp);
}
#endif //(GAF_BROADCAST_MST_SUPP)
#endif //(GAF_BROADCAST_SUPP)

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_DP_CONFIG) message
 *
 * @param[in] p_req             Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_dp_config_req_handler(iap_dp_config_req_t const* p_req)
{
    // Status
    uint16_t status;
    // Pointer to Data Path Configuration structure
    iap_dp_config_t* p_dp_config = NULL;
    // Pointer to Codec Configuration value
    uint8_t* p_codec_cfg = NULL;
    // Pointer to additional Codec Configuration value
    uint8_t* p_add_codec_cfg = NULL;

    do
    {
        p_dp_config = (iap_dp_config_t*)ke_malloc(sizeof(iap_dp_config_t), KE_MEM_KE_MSG);

        if (p_dp_config == NULL)
        {
            status = IAP_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        if (p_req->codec_cfg_len != 0)
        {
            p_codec_cfg = (uint8_t*)ke_malloc(p_req->codec_cfg_len, KE_MEM_KE_MSG);

            if (p_codec_cfg == NULL)
            {
                status = IAP_ERR_INSUFFICIENT_RESOURCES;
                break;
            }

            // Copy the provided configuration
            memcpy(p_codec_cfg, &p_req->codec_cfg[0], p_req->codec_cfg_len);
        }

        if (p_req->add_codec_cfg_len != 0)
        {
            p_add_codec_cfg = (uint8_t*)ke_malloc(p_req->add_codec_cfg_len, KE_MEM_KE_MSG);

            if (p_add_codec_cfg == NULL)
            {
                status = IAP_ERR_INSUFFICIENT_RESOURCES;
                break;
            }

            // Copy the provided configuration
            memcpy(p_add_codec_cfg, &p_req->codec_cfg[p_req->codec_cfg_len], p_req->add_codec_cfg_len);
        }

        p_dp_config->dp_id = p_req->dp_id;
        p_dp_config->ctl_delay_us = p_req->ctl_delay_us;
        p_dp_config->cfg_len = p_req->codec_cfg_len;
        p_dp_config->add_cfg_len = p_req->add_codec_cfg_len;
        memcpy(&p_dp_config->codec_id, &p_req->codec_id[0], GAF_CODEC_ID_LEN);
        p_dp_config->p_cfg = p_codec_cfg;
        p_dp_config->p_add_cfg = p_add_codec_cfg;

        // Call API function
        status = iap_dp_config(p_req->stream_lid, p_req->direction, p_dp_config);
    } while (0);

    if (status != IAP_ERR_NO_ERROR)
    {
        if (p_dp_config != NULL)
        {
            // Free the allocated memory
            ke_free(p_dp_config);
        }

        if (p_codec_cfg != NULL)
        {
            // Free the allocated memory
            ke_free(p_codec_cfg);
        }

        if (p_add_codec_cfg != NULL)
        {
            // Free the allocated memory
            ke_free(p_add_codec_cfg);
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_DP_SETUP) message
 *
 * @param[in] p_req             Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_dp_setup_req_handler(iap_dp_setup_req_t const* p_req)
{
    // Call API function and return the status
    return (iap_dp_setup(p_req->stream_lid, p_req->direction));
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_DP_REMOVE) message
 *
 * @param[in] p_req             Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_msg_dp_remove_req_handler(iap_dp_remove_req_t const* p_req)
{
    // Call API function and return the status
    return (iap_dp_remove(p_req->stream_lid, p_req->direction_bf));
}

#if (RW_DEBUG)
/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(IAP_DBG_FEATURES) message
 *
 * @param[in] dummy         Dummy parameter
 * @param[in] src_id        Source task identifier
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void iap_msg_dbg_features_req_handler(ke_task_id_t const src_id)
{
    // Allocate the response message
    iap_dbg_features_rsp_t* p_rsp
                = (iap_dbg_features_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                        TASK_GAF, sizeof(iap_dbg_features_rsp_t));

    p_rsp->req_code = IAP_DBG_FEATURES;
    p_rsp->status = IAP_ERR_NO_ERROR;
    p_rsp->nb_streams = IAP_NB_STREAMS;
    #if (GAF_UNICAST_SUPP)
    p_rsp->unicast = 1;
    #else //(GAF_UNICAST_SUPP)
    p_rsp->unicast = 0;
    #endif //(GAF_UNICAST_SUPP)
    #if (GAF_BROADCAST_SUPP)
    p_rsp->broadcast = 1;
    #else //(GAF_BROADCAST_SUPP)
    p_rsp->broadcast = 0;
    #endif //(GAF_BROADCAST_SUPP)

    // Send the message
    ke_msg_send(p_rsp);
}
#endif //(RW_DEBUG)

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 *
 * @param[in] p_req             Pointer to request parameters
 * @param[in] intf_lid          Interface local index
 ****************************************************************************************
 */
__STATIC void iap_msg_dflt_req_handler(gaf_req_t const* p_req, uint8_t intf_lid)
{
    // Get task identifier for this interface
    ke_task_id_t task_id = iap_intf_task_id_get(intf_lid);

    iap_msg_basic_rsp_send(p_req->req_code, IAP_ERR_UNKNOWN_REQUEST, task_id);
}

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

__STATIC void iap_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    // Send complete event
    bool send_cmp_evt = true;
    // Interface local index
    uint8_t intf_lid;
    // Check if message source task is registered
    uint16_t status = iap_intf_lid_get(src_id, &intf_lid);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (IAP_GET_QUALITY):
            {
                status = iap_msg_get_quality_cmd_handler((iap_get_quality_cmd_t const*)p_cmd);
            } break;

            #if (GAF_UNICAST_SUPP)
            case (IAP_UG_UPDATE):
            {
                status = iap_msg_ug_update_cmd_handler((iap_ug_update_cmd_t const*)p_cmd);
            } break;

            case (IAP_US_ENABLE):
            {
                status = iap_msg_us_enable_cmd_handler((iap_us_enable_cmd_t const*)p_cmd);
            } break;

            case (IAP_US_DISABLE):
            {
                status = iap_msg_us_disable_cmd_handler((iap_us_disable_cmd_t const*)p_cmd);
            } break;

            case (IAP_UG_REMOVE):
            {
                status = iap_msg_ug_remove_cmd_handler((iap_ug_remove_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_UNICAST_SUPP)

            #if (GAF_BROADCAST_SUPP)
            #if (GAF_BROADCAST_MST_SUPP)
            case (IAP_BG_ENABLE):
            {
                status = iap_msg_bg_enable_cmd_handler((iap_bg_enable_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_BROADCAST_MST_SUPP)

            #if (GAF_BROADCAST_SLV_SUPP)
            case (IAP_BG_SYNC):
            {
                status = iap_msg_bg_sync_cmd_handler((iap_bg_sync_cmd_t const*)p_cmd, intf_lid);
            } break;
            #endif //(GAF_BROADCAST_SLV_SUPP)

            case (IAP_BG_DISABLE):
            {
                status = iap_msg_bg_disable_cmd_handler((iap_bg_disable_cmd_t const*)p_cmd);
            } break;

            case (IAP_BG_REMOVE):
            {
                status = iap_msg_bg_remove_cmd_handler((iap_bg_remove_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_BROADCAST_SUPP)

            #if (BLE_EMB_PRESENT)
            case (IAP_DP_VS_SET_TRIGGER):
            {
                status = iap_msg_dp_vs_set_trigger_cmd_handler((iap_dp_vs_set_trigger_cmd_t const*)p_cmd);
            } break;
            #endif //(BLE_EMB_PRESENT)

            case (IAP_TM_START):
            {
                status = iap_msg_test_mode_start_cmd_handler((iap_tm_start_cmd_t const*)p_cmd);
            } break;

            case (IAP_TM_CNT_GET):
            {
                status = iap_msg_tm_cnt_get_cmd_handler((iap_tm_cnt_get_cmd_t const*)p_cmd);
            } break;

            case (IAP_TM_STOP):
            {
                status = iap_msg_test_mode_stop_cmd_handler((iap_tm_stop_cmd_t const*)p_cmd);
            } break;

            default:
            {
                send_cmp_evt = false;
                iap_msg_dflt_cmd_handler(p_cmd, intf_lid);
            } break;
        }
    }

    if (send_cmp_evt
            && (status != IAP_ERR_NO_ERROR))
    {
        iap_msg_basic_cmp_evt_send(p_cmd->cmd_code, status, 0, 0, src_id);
    }
}

__STATIC void iap_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Send response
    bool send_rsp = true;
    // Status
    uint16_t status = IAP_ERR_NO_ERROR;
    // Interface local index
    uint8_t intf_lid;

    if ((p_req->req_code != IAP_INTF_REGISTER)
            #if (RW_DEBUG)
            && (p_req->req_code != IAP_DBG_FEATURES)
            #endif //(RW_DEBUG)
            )
    {
        // Check if message source task is registered
        status = iap_intf_lid_get(src_id, &intf_lid);
    }

    if (status == IAP_ERR_NO_ERROR)
    {
        switch (p_req->req_code)
        {
            case (IAP_INTF_REGISTER):
            {
                status = iap_msg_intf_register_req_handler(src_id);
            } break;

            #if (GAF_UNICAST_SUPP)
            case (IAP_UG_ADD):
            {
                iap_msg_ug_add_req_handler(intf_lid, (iap_ug_add_req_t const*)p_req);
                send_rsp = false;
            } break;

            case (IAP_UG_TEST_ADD):
            {
                iap_msg_ug_test_add_req_handler(intf_lid, (iap_ug_test_add_req_t const*)p_req);
                send_rsp = false;
            } break;

            case (IAP_US_CONFIG):
            {
                iap_msg_us_config_req_handler(intf_lid, (iap_us_config_req_t const*)p_req);
                send_rsp = false;
            } break;

            case (IAP_US_TEST_CONFIG):
            {
                iap_msg_us_test_config_req_handler(intf_lid, (iap_us_test_config_req_t const*)p_req);
                send_rsp = false;
            } break;

            case (IAP_US_PREPARE):
            {
                iap_msg_us_prepare_req_handler(intf_lid, (iap_us_prepare_req_t const*)p_req);
                send_rsp = false;
            } break;

            case (IAP_US_BIND):
            {
                status = iap_msg_us_bind_req_handler((iap_us_bind_req_t const*)p_req);
            } break;

            case (IAP_US_RELEASE):
            {
                status = iap_msg_us_release_req_handler((iap_us_release_req_t const*)p_req);
            } break;
            #endif //(GAF_UNICAST_SUPP)

            #if (GAF_BROADCAST_SUPP)
            #if (GAF_BROADCAST_MST_SUPP)
            case (IAP_BG_ADD):
            {
                iap_msg_bg_add_req_handler(intf_lid, (iap_bg_add_req_t const*)p_req);
                send_rsp = false;
            } break;

            case (IAP_BG_TEST_ADD):
            {
                iap_msg_bg_test_add_req_handler(intf_lid, (iap_bg_test_add_req_t const*)p_req);
                send_rsp = false;
            } break;
            #endif //(GAF_BROADCAST_MST_SUPP)
            #endif //(GAF_BROADCAST_SUPP)

            case (IAP_DP_CONFIG):
            {
                status = iap_msg_dp_config_req_handler((iap_dp_config_req_t const*)p_req);
            } break;

            case (IAP_DP_SETUP):
            {
                status = iap_msg_dp_setup_req_handler((iap_dp_setup_req_t const*)p_req);
            } break;

            case (IAP_DP_REMOVE):
            {
                status = iap_msg_dp_remove_req_handler((iap_dp_remove_req_t const*)p_req);
            } break;

            #if (RW_DEBUG)
            case (IAP_DBG_FEATURES):
            {
                iap_msg_dbg_features_req_handler(src_id);
                send_rsp = false;
            } break;
            #endif //(RW_DEBUG)

            default:
            {
                send_rsp = false;
                iap_msg_dflt_req_handler(p_req, intf_lid);
            } break;
        }
    }

    if (send_rsp)
    {
        // Send the response message
        iap_msg_basic_rsp_send(p_req->req_code, status, src_id);
    }
}

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t iap_msg_cbs =
{
    .cb_init           = NULL,
    .cb_req_msg_handler = iap_msg_req_handler,
    .cb_cmd_msg_handler = iap_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/*
 * EXTERNAL FUNCTION
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * Get message interface for specific module in a layer
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* iap_msg_module_itf_get(uint8_t module)
{
    const gaf_msg_cbs_t* p_ret = NULL;
    if (module < IAP_MODULE_MAX)
    {
        p_ret = &(iap_msg_cbs);
    }
    return (p_ret);
}

#endif //(GAF_API_MSG)

/// @} IAP_MSG
