/**
 ****************************************************************************************
 *
 * @file bap_bc_assist_msg.c
 *
 * @brief Basic Audio Profile - Broadcast Assistant - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_ASSIST_MSG Basic Audio Profile - Broadcast Assistant - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"                 // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_BAP_BC_ASSIST)

#include "gaf_msg_int.h"            // Generic Audio Framework API Message Definitions
#include "bap_bc_assist_msg.h"      // Audio Stream Control Message Definitions (BASC)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
extern ke_task_id_t bap_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_rsp_send(uint16_t req_code, uint16_t status)
{
    // Allocate the response message
    gaf_rsp_t* p_rsp = (gaf_rsp_t*)ke_msg_alloc(GAF_RSP, bap_msg_task_id, TASK_GAF, sizeof(gaf_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_CMP_EVT message
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] con_lid       Connection local index
 * @param[in] src_lid       Source local index
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t src_lid)
{
    // Pointer to complete event message
    bap_bc_assist_cmp_evt_t* p_cmp_evt
                                = (bap_bc_assist_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                         TASK_GAF, sizeof(bap_bc_assist_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->src_lid = src_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_BC_ASSIST_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_bass_info       Pointer to Service description structure
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_cb_bond_data(uint8_t con_lid, const bap_bc_assist_bass_t* p_bass_info)
{
    // Pointer to indication message
    bap_bc_assist_bond_data_ind_t* p_ind;
    // Size of message to allocated
    uint16_t size = sizeof(bap_bc_assist_bond_data_ind_t)
                            + (p_bass_info->nb_rx_state * sizeof(bap_bc_assist_rx_state_char_t));

    // Allocate the indication message
    p_ind = (bap_bc_assist_bond_data_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF, size);

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_ASSIST_BOND_DATA;
        p_ind->con_lid = con_lid;
        memcpy(&p_ind->bass_info, p_bass_info, size);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_BC_ASSIST_SOURCE_STATE) message
 *
 * @param[in] con_lid               Connection local index
 * @param[in] src_lid               Source local index
 * @param[in] src_id                Source ID
 * @param[in] src_adv_sid           Source Advertiser SID
 * @param[in] src_addr_type         Source Address Type
 * @param[in] p_src_addr            Pointer to Source Address
 * @param[in] pa_sync               Synchronization state for PA
 * @param[in] big_enc               Encryption state for BIG
 * @param[in] big_sync_bf           Synchronization bit field for BIG
 * @param[in] metadata_len          Length of Metadata
 * @param[in] p_metadata            Pointer to Metadata
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_cb_source_state(uint8_t con_lid, uint8_t src_lid, uint8_t src_id, uint8_t src_adv_sid,
                                                uint8_t src_addr_type, const uint8_t* p_src_addr, uint8_t pa_sync,
                                                uint8_t big_enc, uint32_t big_sync_bf,
                                                const gaf_ltv_t* p_metadata)
{
    // Size of message to allocate
    uint16_t size = sizeof(bap_bc_assist_source_state_ind_t) + p_metadata->len;
    // Allocate the indication message
    bap_bc_assist_source_state_ind_t* p_ind
                = (bap_bc_assist_source_state_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF, size);

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_ASSIST_SOURCE_STATE;
        p_ind->con_lid = con_lid;
        p_ind->src_lid = src_lid;
        p_ind->src_id = src_id;
        p_ind->src_adv_sid = src_adv_sid;
        p_ind->src_addr_type = src_addr_type;
        memcpy(&p_ind->src_addr[0], p_src_addr, GAP_BD_ADDR_LEN);
        p_ind->pa_sync = pa_sync;
        p_ind->big_enc = big_enc;
        p_ind->big_sync_bf = big_sync_bf;
        memcpy(&p_ind->metadata, p_metadata, sizeof(gaf_ltv_t) + p_metadata->len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_BC_ASSIST_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] src_lid           Source local index
 * @param[in] enabled           Indicate if sending of event is enabled (!= 0) or not
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_cb_cfg(uint8_t con_lid, uint8_t src_lid, uint8_t enabled)
{
    // Allocate the indication message
    bap_bc_assist_cfg_ind_t* p_ind = (bap_bc_assist_cfg_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                            TASK_GAF, sizeof(bap_bc_assist_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_ASSIST_CFG;
        p_ind->con_lid = con_lid;
        p_ind->src_lid = src_lid;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}
#endif //(GAF_DBG)

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(BAP_BC_ASSIST_BCAST_CODE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] src_lid           Source local index
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_cb_bcast_code_req(uint8_t con_lid, uint8_t src_lid)
{
    // Allocate the indication message
    bap_bc_assist_bcast_code_req_ind_t* p_req_ind
            = (bap_bc_assist_bcast_code_req_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                TASK_GAF, sizeof(bap_bc_assist_bcast_code_req_ind_t));

    if (p_req_ind != NULL)
    {
        p_req_ind->req_ind_code = BAP_BC_ASSIST_BCAST_CODE;
        p_req_ind->con_lid = con_lid;
        p_req_ind->src_lid = src_lid;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_BC_ASSIST_SOLICITATION) message
 *
 * @param[in] addr_type         Address type
 * @param[in] p_addr            Pointer to address
 * @param[in] context_bf        Available audio contexts bit field
 * @param[in] length            Length of advertising data
 * @param[in] p_adv_data        Pointer to advertising data
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_cb_solicitation(uint8_t addr_type, const uint8_t* p_addr, uint32_t context_bf,
                                                uint16_t length, const uint8_t* p_adv_data)
{
    // Size of message to allocated
    uint16_t size = sizeof(bap_bc_assist_solicitation_ind_t) + length;
    // Allocate the indication message
    bap_bc_assist_solicitation_ind_t* p_ind
               = (bap_bc_assist_solicitation_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF, size);

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_ASSIST_SOLICITATION;
        p_ind->addr_type = addr_type;
        p_ind->context_bf = context_bf;
        p_ind->length = length;
        memcpy(&p_ind->adv_data[0], p_adv_data, length);
        memcpy(&p_ind->addr[0], p_addr, GAP_BD_ADDR_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_BC_ASSIST_SCAN_TIMEOUT) message
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_cb_timeout(void)
{
    // Allocate the indication message
    bap_bc_assist_scan_timeout_ind_t* p_ind
               = (bap_bc_assist_scan_timeout_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                 TASK_GAF, sizeof(bap_bc_assist_scan_timeout_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_ASSIST_SCAN_TIMEOUT;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_BC_ASSIST_SVC_CHANGED) message
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    bap_bc_assist_svc_changed_ind_t* p_ind
               = (bap_bc_assist_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                TASK_GAF, sizeof(bap_bc_assist_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_ASSIST_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Broadcast Audio Scan Service Client
__STATIC const bap_bc_assist_cb_t bap_bc_assist_msg_cb = {
    .cb_cmp_evt = bap_bc_assist_msg_cb_cmp_evt,
    .cb_source_state = bap_bc_assist_msg_cb_source_state,
    #if (GAF_DBG)
    .cb_cfg = bap_bc_assist_msg_cb_cfg,
    #endif //(GAF_DBG)
    .cb_bcast_code_req = bap_bc_assist_msg_cb_bcast_code_req,
    .cb_bond_data = bap_bc_assist_msg_cb_bond_data,
    .cb_solicitation = bap_bc_assist_msg_cb_solicitation,
    .cb_timeout = bap_bc_assist_msg_cb_timeout,
    .cb_svc_changed = bap_bc_assist_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_START_SCAN) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_start_scan_cmd_handler(bap_bc_assist_start_scan_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_start_scan(p_cmd->timeout_s);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_START_SCAN, status, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_STOP_SCAN) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_stop_scan_cmd_handler(bap_bc_assist_stop_scan_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_stop_scan();

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_STOP_SCAN, status, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_discover_cmd_handler(bap_bc_assist_discover_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_discover(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_DISCOVER, status, p_cmd->con_lid, 0);
    }
}

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_GET_STATE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_get_state_cmd_handler(bap_bc_assist_get_state_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_get_state(p_cmd->con_lid, p_cmd->src_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_GET_STATE, status, p_cmd->con_lid, p_cmd->src_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_get_cfg_cmd_handler(bap_bc_assist_get_cfg_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_get_cfg(p_cmd->con_lid, p_cmd->src_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_GET_CFG, status, p_cmd->con_lid, p_cmd->src_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_set_cfg_cmd_handler(bap_bc_assist_set_cfg_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_set_cfg(p_cmd->con_lid, p_cmd->src_lid, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_SET_CFG, status, p_cmd->con_lid, p_cmd->src_lid);
    }
}
#endif //(GAF_DBG)

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_UPDATE_SCAN) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_update_scan_cmd_handler(bap_bc_assist_update_scan_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_update_scan(p_cmd->con_lid, p_cmd->started);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_UPDATE_SCAN, status, p_cmd->con_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_SOURCE_ADD) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_source_add_cmd_handler(bap_bc_assist_source_add_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_source_add(p_cmd->con_lid, p_cmd->src_adv_sid, p_cmd->src_addr_type,
                                               &p_cmd->src_addr[0], p_cmd->pa_sync, p_cmd->big_sync_bf,
                                               &p_cmd->metadata);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_SOURCE_ADD, status, p_cmd->con_lid, 0);
    }
}

#if (GAF_BAP_BC_SRC)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_SOURCE_ADD_LOCAL) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_source_add_local_cmd_handler(bap_bc_assist_source_add_local_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_source_add_local(p_cmd->con_lid, p_cmd->grp_lid, p_cmd->pa_sync,
                                                     p_cmd->big_sync_bf, &p_cmd->metadata);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_SOURCE_ADD_LOCAL, status, p_cmd->con_lid, 0);
    }
}
#endif //(GAF_BAP_BC_SRC)

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_SOURCE_UPDATE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_source_update_cmd_handler(bap_bc_assist_source_update_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_source_update(p_cmd->con_lid, p_cmd->src_lid, p_cmd->pa_sync, p_cmd->big_sync_bf,
                                                  &p_cmd->metadata);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_SOURCE_UPDATE, status, p_cmd->con_lid, p_cmd->src_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_ASSIST_SOURCE_REMOVE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_source_remove_cmd_handler(bap_bc_assist_source_remove_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_bc_assist_source_remove(p_cmd->con_lid, p_cmd->src_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_assist_msg_cb_cmp_evt(BAP_BC_ASSIST_SOURCE_REMOVE, status, p_cmd->con_lid, p_cmd->src_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    bap_bc_assist_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_BC_ASSIST_RESTORE_BOND_DATA) message
 *
 * @param[in] src_id            Message source task identifier
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_restore_bond_data_req_handler(bap_bc_assist_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = bap_bc_assist_restore_bond_data(p_req->con_lid, &p_req->bass_info);

    // Send the response
    bap_bc_assist_msg_rsp_send(BAP_BC_ASSIST_RESTORE_BOND_DATA, status);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response
    bap_bc_assist_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST);
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_BC_ASSIST_BCAST_CODE) message
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_bcast_code_cfm_handler(bap_bc_assist_bcast_code_cfm_t const* p_cfm)
{
    bap_bc_assist_bcast_code_cfm(p_cfm->status, p_cfm->con_lid, p_cfm->src_lid, (uint8_t*)&p_cfm->bcast_code[0]);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message
 *
 * @param[in] p_cfm         Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_assist_msg_dflt_cfm_handler(gaf_cfm_t const* p_cfm)
{
}

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

__STATIC void bap_bc_assist_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (BAP_BC_ASSIST_START_SCAN):
            {
                bap_bc_assist_msg_start_scan_cmd_handler((bap_bc_assist_start_scan_cmd_t const*)p_cmd);
            } break;

            case (BAP_BC_ASSIST_STOP_SCAN):
            {
                bap_bc_assist_msg_stop_scan_cmd_handler((bap_bc_assist_stop_scan_cmd_t const*)p_cmd);
            } break;

            case (BAP_BC_ASSIST_DISCOVER):
            {
                bap_bc_assist_msg_discover_cmd_handler((bap_bc_assist_discover_cmd_t const*)p_cmd);
            } break;

            #if (GAF_DBG)
            case (BAP_BC_ASSIST_GET_STATE):
            {
                bap_bc_assist_msg_get_state_cmd_handler((bap_bc_assist_get_state_cmd_t const*)p_cmd);
            } break;

            case (BAP_BC_ASSIST_GET_CFG):
            {
                bap_bc_assist_msg_get_cfg_cmd_handler((bap_bc_assist_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (BAP_BC_ASSIST_SET_CFG):
            {
                bap_bc_assist_msg_set_cfg_cmd_handler((bap_bc_assist_set_cfg_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_DBG)

            case (BAP_BC_ASSIST_UPDATE_SCAN):
            {
                bap_bc_assist_msg_update_scan_cmd_handler((bap_bc_assist_update_scan_cmd_t const*)p_cmd);
            } break;

            case (BAP_BC_ASSIST_SOURCE_ADD):
            {
                bap_bc_assist_msg_source_add_cmd_handler((bap_bc_assist_source_add_cmd_t const*)p_cmd);
            } break;

            #if (GAF_BAP_BC_SRC)
            case (BAP_BC_ASSIST_SOURCE_ADD_LOCAL):
            {
                bap_bc_assist_msg_source_add_local_cmd_handler((bap_bc_assist_source_add_local_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_BAP_BC_SRC)

            case (BAP_BC_ASSIST_SOURCE_UPDATE):
            {
                bap_bc_assist_msg_source_update_cmd_handler((bap_bc_assist_source_update_cmd_t const*)p_cmd);
            } break;

            case (BAP_BC_ASSIST_SOURCE_REMOVE):
            {
                bap_bc_assist_msg_source_remove_cmd_handler((bap_bc_assist_source_remove_cmd_t const*)p_cmd);
            } break;

            default:
            {
                bap_bc_assist_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void bap_bc_assist_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_req->req_code)
        {
            case (BAP_BC_ASSIST_RESTORE_BOND_DATA):
            {
                bap_bc_assist_msg_restore_bond_data_req_handler((bap_bc_assist_restore_bond_data_req_t const*)p_req);
            } break;

            default:
            {
                bap_bc_assist_msg_dflt_req_handler(p_req);
            } break;
        }
    }
    else
    {
        gaf_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, GAF_RSP, src_id);
    }
}

__STATIC void bap_bc_assist_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            case (BAP_BC_ASSIST_BCAST_CODE):
            {
                bap_bc_assist_msg_bcast_code_cfm_handler((bap_bc_assist_bcast_code_cfm_t const*)p_cfm);
            } break;

            default:
            {
                bap_bc_assist_msg_dflt_cfm_handler(p_cfm);
            } break;
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_bc_assist_msg_cbs =
{
    .cb_init = NULL,
    .cb_req_msg_handler = bap_bc_assist_msg_req_handler,
    .cb_cmd_msg_handler = bap_bc_assist_msg_cmd_handler,
    .cb_cfm_msg_handler = bap_bc_assist_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * @brief Get message interface for BAP Broadcast Assistant block
 *
 * @return Pointer to message interface structure
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_bc_assist_msg_get_itf(void)
{
    return (&bap_bc_assist_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Get set of callback functions for BAP Broadcast Assistant block
 *
 * @return Pointer to set of callback functions
 ****************************************************************************************
 */
const bap_bc_assist_cb_t* bap_bc_assist_msg_get_cb(void)
{
    return (&bap_bc_assist_msg_cb);
}

#endif //(GAF_API_MSG && GAF_BAP_BC_ASSIST)

/// @} BAP_BC_ASSIST_MSG
