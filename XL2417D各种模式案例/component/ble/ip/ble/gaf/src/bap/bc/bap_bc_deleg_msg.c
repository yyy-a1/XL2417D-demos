/**
 ****************************************************************************************
 *
 * @file bap_bc_deleg_msg.c
 *
 * @brief Basic Audio Profile - Broadcast Delegator - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_DELEG_MSG Basic Audio Profile - Broadcast Delegator - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_deleg_msg.h"    // Message API Definitions for Broadcast Audio Scan Service Server

#if (GAF_API_MSG && GAF_BAP_BC_DELEG)

#include "gaf_msg_int.h"         // Generic Audio Framework API Message Internal Definitions
#include "gaf_int.h"             // Generic Audio Framework Internal Definitions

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
 * @param[in] req_code          Request code (@see enum bap_bc_deleg_req_code)
 * @param[in] status            Request execution status (@see enum gaf_err)
 * @param[in] lid               Connection local index for BAP_BC_DELEG_RESTORE_BOND_DATA, Source local index otherwise
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t lid)
{
    // Allocate the response message
    bap_bc_deleg_rsp_t* p_rsp = (bap_bc_deleg_rsp_t*)ke_msg_alloc(GAF_RSP, bap_msg_task_id,
                                                                  TASK_GAF, sizeof(bap_bc_deleg_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->lid = lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}



/**
 ****************************************************************************************
 * @brief Callback function called when a command execution completes
 *
 * @param[in] cmd_code      Command code (@see enum bap_bc_deleg_cmd_code)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 * @param[in] src_lid       Source local index
 *                          (valid only for BAP_BC_DELEG_PA_SYNCHRONIZE and BAP_BC_DELEG_BIG_SYNCHRONIZE)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t src_lid)
{
    bap_bc_deleg_cmp_evt_t* p_cmp_evt = (bap_bc_deleg_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                              TASK_GAF, sizeof(bap_bc_deleg_cmp_evt_t));
    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status   = status;
        p_cmp_evt->src_lid  = src_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when broadcast assitant solicitation requests has been stopped.
 *
 * @param[in] reason        Reason why sending of solicitation request has been stopped (@see enum bap_bc_deleg_reason)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_cb_solicite_stopped(uint16_t reason)
{
    bap_bc_deleg_solicite_stopped_ind_t* p_ind =
            (bap_bc_deleg_solicite_stopped_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                               TASK_GAF, sizeof(bap_bc_deleg_solicite_stopped_ind_t));
    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_DELEG_SOLICITE_STOPPED;
        p_ind->reason   = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when client configuration for Broadcast Audio Scan Service has been updated
 *
 * @param[in] con_lid       Connection local index
 * @param[in] cfg_bf        Client configuration bit field
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_cb_bond_data(uint8_t con_lid, uint16_t cli_cfg_bf)
{
    bap_bc_deleg_bond_data_ind_t* p_ind =
            (bap_bc_deleg_bond_data_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                        TASK_GAF, sizeof(bap_bc_deleg_bond_data_ind_t));
    if (p_ind != NULL)
    {
        p_ind->ind_code   = BAP_BC_DELEG_BOND_DATA;
        p_ind->con_lid    = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when Broadcast Assistant device updates its scanning status
 *
 * @param[in] con_lid       Connection local index
 * @param[in] state         Broadcast Assistant device scan state (@see enum bap_bc_deleg_scan_state)
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_cb_remote_scan(uint8_t con_lid, uint8_t state)
{
    bap_bc_deleg_bond_remote_scan_ind_t* p_ind =
            (bap_bc_deleg_bond_remote_scan_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                               TASK_GAF, sizeof(bap_bc_deleg_bond_remote_scan_ind_t));
    if (p_ind != NULL)
    {
        p_ind->ind_code   = BAP_BC_DELEG_BOND_REMOTE_SCAN;
        p_ind->con_lid    = con_lid;
        p_ind->state      = state;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when a broadcast source is asking to be added by a broadcast assistant
 *
 * @param[in] src_lid           Source local index
 * @param[in] con_lid           Connection local index
 * @param[in] p_addr            Pointer to periodic advertising address
 * @param[in] p_metadata        Pointer to metadata in LTV format
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_cb_source_add_req(uint8_t src_lid, uint8_t con_lid, const gap_per_adv_bdaddr_t* p_addr,
                                                 const gaf_ltv_t* p_metadata)
{
    uint8_t meta_len = (p_metadata != NULL) ? p_metadata->len : 0;
    bap_bc_deleg_source_add_req_ind_t* p_ind =
            (bap_bc_deleg_source_add_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id, TASK_GAF,
                                                             sizeof(bap_bc_deleg_source_add_req_ind_t) + meta_len);
    if (p_ind != NULL)
    {
        p_ind->req_ind_code = BAP_BC_DELEG_SOURCE_ADD_RI;
        p_ind->src_lid      = src_lid;
        p_ind->con_lid      = con_lid;
        p_ind->addr         = *p_addr;
        p_ind->metadata.len = meta_len;
        if(meta_len > 0)
        {
            memcpy(p_ind->metadata.data, p_metadata->data, meta_len);
        }
        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when a broadcast assistant asking for broadcast source metadata update
 *
 * @param[in] src_lid           Source local index
 * @param[in] con_lid           Connection local index
 * @param[in] p_metadata        Pointer to metadata in LTV format
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_cb_source_update_req(uint8_t src_lid, uint8_t con_lid, const gaf_ltv_t* p_metadata)
{
    uint8_t meta_len = (p_metadata != NULL) ? p_metadata->len : 0;
    bap_bc_deleg_source_update_req_ind_t* p_ind =
            (bap_bc_deleg_source_update_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id, TASK_GAF,
                                                                sizeof(bap_bc_deleg_source_update_req_ind_t) + meta_len);
    if (p_ind != NULL)
    {
        p_ind->req_ind_code = BAP_BC_DELEG_SOURCE_UPDATE_RI;
        p_ind->src_lid      = src_lid;
        p_ind->con_lid      = con_lid;
        p_ind->metadata.len = meta_len;
        if(meta_len > 0)
        {
            memcpy(p_ind->metadata.data, p_metadata->data, meta_len);
        }
        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when a broadcast assistant asking for broadcast source removal
 *
 * @param[in] src_lid       Source local index
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_cb_source_remove_req(uint8_t src_lid, uint8_t con_lid)
{
    bap_bc_deleg_source_remove_req_ind_t* p_ind =
            (bap_bc_deleg_source_remove_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id, TASK_GAF,
                                                                sizeof(bap_bc_deleg_source_remove_req_ind_t));
    if (p_ind != NULL)
    {
        p_ind->req_ind_code = BAP_BC_DELEG_SOURCE_REMOVE_RI;
        p_ind->src_lid      = src_lid;
        p_ind->con_lid      = con_lid;
        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Broadcast Audio Scan Service Server
__STATIC const bap_bc_deleg_cb_t bap_bc_deleg_msg_cb = {
    .cb_cmp_evt           = bap_bc_deleg_msg_cb_cmp_evt,
    .cb_solicite_stopped  = bap_bc_deleg_msg_cb_solicite_stopped,
    .cb_bond_data         = bap_bc_deleg_msg_cb_bond_data,
    .cb_remote_scan       = bap_bc_deleg_msg_cb_remote_scan,
    .cb_source_add_req    = bap_bc_deleg_msg_cb_source_add_req,
    .cb_source_update_req = bap_bc_deleg_msg_cb_source_update_req,
    .cb_source_remove_req = bap_bc_deleg_msg_cb_source_remove_req,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_DELEG_START_SOLICITE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_start_solicite_cmd_handler(const bap_bc_deleg_start_solicite_cmd_t* p_cmd)
{
    uint16_t status = bap_bc_deleg_start_solicite(p_cmd->timeout_s, p_cmd->context_bf, &(p_cmd->adv_param),
                                                  &(p_cmd->adv_data));

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_deleg_msg_cb_cmp_evt(BAP_BC_DELEG_START_SOLICITE, status, GAF_INVALID_LID);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_DELEG_STOP_SOLICITE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_stop_solicite_cmd_handler(const bap_bc_deleg_stop_solicite_cmd_t* p_cmd)
{
    uint16_t status = bap_bc_deleg_stop_solicite();

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_deleg_msg_cb_cmp_evt(BAP_BC_DELEG_STOP_SOLICITE, status, GAF_INVALID_LID);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_DELEG_PA_SYNCHRONIZE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_pa_synchronize_cmd_handler(const bap_bc_deleg_pa_synchronize_cmd_t* p_cmd)
{
    uint16_t status = bap_bc_deleg_pa_synchronize(p_cmd->src_lid, p_cmd->skip, p_cmd->report_filter_bf, p_cmd->sync_to,
                                                 p_cmd->timeout_s);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_deleg_msg_cb_cmp_evt(BAP_BC_DELEG_PA_SYNCHRONIZE, status, GAF_INVALID_LID);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_DELEG_BIG_SYNCHRONIZE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_big_synchronize_cmd_handler(const bap_bc_deleg_big_synchronize_cmd_t* p_cmd)
{
    const gaf_bcast_code_t* p_bcast_code = (p_cmd->bcast_code_present ? &(p_cmd->bcast_code) : NULL);
    uint16_t status = bap_bc_deleg_big_synchronize(p_cmd->src_lid, p_cmd->stream_pos_bf, p_bcast_code,
                                                  p_cmd->mse, p_cmd->timeout);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_deleg_msg_cb_cmp_evt(BAP_BC_DELEG_BIG_SYNCHRONIZE, status, GAF_INVALID_LID);
    }
}


/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_dflt_cmd_handler(const gaf_cmd_t* p_cmd)
{
    bap_bc_deleg_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, GAF_INVALID_LID);
}


__STATIC void bap_bc_deleg_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cmd->cmd_code)
        {
            case BAP_BC_DELEG_START_SOLICITE: { bap_bc_deleg_start_solicite_cmd_handler((const bap_bc_deleg_start_solicite_cmd_t*)p_cmd); } break;
            case BAP_BC_DELEG_STOP_SOLICITE:  { bap_bc_deleg_stop_solicite_cmd_handler((const bap_bc_deleg_stop_solicite_cmd_t*)p_cmd);   } break;
            case BAP_BC_DELEG_PA_SYNCHRONIZE:  { bap_bc_deleg_pa_synchronize_cmd_handler((const bap_bc_deleg_pa_synchronize_cmd_t*)p_cmd);   } break;
            case BAP_BC_DELEG_BIG_SYNCHRONIZE: { bap_bc_deleg_big_synchronize_cmd_handler((const bap_bc_deleg_big_synchronize_cmd_t*)p_cmd); } break;
            default:                          { bap_bc_deleg_msg_dflt_cmd_handler(p_cmd);                                                 } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for ACS_REQ(BAP_BC_DELEG_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_restore_bond_data_req_handler(bap_bc_deleg_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = bap_bc_deleg_restore_bond_data(p_req->con_lid, p_req->cfg_bf, p_req->evt_bf);

    // Send the response
    bap_bc_deleg_msg_rsp_send(BAP_BC_DELEG_RESTORE_BOND_DATA, status, p_req->con_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for ACS_REQ(BAP_BC_DELEG_SOURCE_ADD) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_source_add_req_handler(bap_bc_deleg_source_add_req_t const* p_req)
{
    uint8_t  src_lid = GAF_INVALID_LID;
    uint16_t status = bap_bc_deleg_source_add(&(p_req->addr), &(p_req->metadata), &src_lid);

    // Send the response
    bap_bc_deleg_msg_rsp_send(BAP_BC_DELEG_SOURCE_ADD, status, src_lid);
}
/**
 ****************************************************************************************
 * @brief Handler for ACS_REQ(BAP_BC_DELEG_SOURCE_UPDATE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_source_update_req_handler(bap_bc_deleg_source_update_req_t const* p_req)
{
    uint16_t status = bap_bc_deleg_source_update(p_req->src_lid, &(p_req->metadata));

    // Send the response
    bap_bc_deleg_msg_rsp_send(BAP_BC_DELEG_SOURCE_UPDATE, status, p_req->src_lid);
}
/**
 ****************************************************************************************
 * @brief Handler for ACS_REQ(BAP_BC_DELEG_SOURCE_REMOVE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_source_remove_req_handler(bap_bc_deleg_source_remove_req_t const* p_req)
{
    uint16_t status = bap_bc_deleg_source_remove(p_req->src_lid);

    // Send the response
    bap_bc_deleg_msg_rsp_send(BAP_BC_DELEG_SOURCE_REMOVE, status, p_req->src_lid);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Broadcast Audio Delegator)
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response
    bap_bc_deleg_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, GAF_INVALID_LID);
}

__STATIC void bap_bc_deleg_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_req->req_code)
        {
            case BAP_BC_DELEG_RESTORE_BOND_DATA:      { bap_bc_deleg_restore_bond_data_req_handler((const bap_bc_deleg_restore_bond_data_req_t*)p_req);           } break;
            case BAP_BC_DELEG_SOURCE_ADD:    { bap_bc_deleg_source_add_req_handler((const bap_bc_deleg_source_add_req_t*)p_req);       } break;
            case BAP_BC_DELEG_SOURCE_UPDATE: { bap_bc_deleg_source_update_req_handler((const bap_bc_deleg_source_update_req_t*)p_req); } break;
            case BAP_BC_DELEG_SOURCE_REMOVE: { bap_bc_deleg_source_remove_req_handler((const bap_bc_deleg_source_remove_req_t*)p_req); } break;
            default:                         { bap_bc_deleg_msg_dflt_req_handler(p_req);                                               } break;
        }
    }
    else
    {
        bap_bc_deleg_rsp_t* p_rsp = (bap_bc_deleg_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(bap_bc_deleg_rsp_t));
        if (p_rsp)
        {
            p_rsp->req_code = p_req->req_code;
            p_rsp->status   = GAF_ERR_NOT_CONFIGURED;
            p_rsp->lid      = GAF_INVALID_LID;

            ke_msg_send(p_rsp);
        }
    }
}

/*
 * CONFIRMATION MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_BC_DELEG_SOURCE_ADD_RI) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_source_add_cfm_handler(const bap_bc_deleg_source_add_cfm_t* p_cfm)
{
    bap_bc_deleg_source_add_cfm(p_cfm->src_lid, p_cfm->con_lid, p_cfm->accept);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_BC_DELEG_SOURCE_UPDATE_RI) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_source_update_cfm_handler(const bap_bc_deleg_source_update_cfm_t* p_cfm)
{
    bap_bc_deleg_source_update_cfm(p_cfm->src_lid, p_cfm->con_lid, p_cfm->accept);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_BC_DELEG_SOURCE_REMOVE_RI) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_deleg_source_remove_cfm_handler(const bap_bc_deleg_source_remove_cfm_t* p_cfm)
{
    bap_bc_deleg_source_remove_cfm(p_cfm->src_lid, p_cfm->con_lid, p_cfm->accept);
}


__STATIC void bap_bc_deleg_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            case BAP_BC_DELEG_SOURCE_ADD_RI:    { bap_bc_deleg_source_add_cfm_handler((const bap_bc_deleg_source_add_cfm_t*)p_cfm);       } break;
            case BAP_BC_DELEG_SOURCE_UPDATE_RI: { bap_bc_deleg_source_update_cfm_handler((const bap_bc_deleg_source_update_cfm_t*)p_cfm); } break;
            case BAP_BC_DELEG_SOURCE_REMOVE_RI: { bap_bc_deleg_source_remove_cfm_handler((const bap_bc_deleg_source_remove_cfm_t*)p_cfm); } break;
            default:                            { /* ignore */                                                                            } break;
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_bc_deleg_msg_cbs =
{
    .cb_init = NULL,
    .cb_req_msg_handler = bap_bc_deleg_msg_req_handler,
    .cb_cmd_msg_handler = bap_bc_deleg_msg_cmd_handler,
    .cb_cfm_msg_handler = bap_bc_deleg_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * @brief Get message interface for BAP Broadcast Delegator block
 *
 * @return Pointer to message interface structure
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_bc_deleg_msg_get_itf(void)
{
    return (&bap_bc_deleg_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Get set of callback functions for BAP Broadcast Delegator block
 *
 * @return Pointer to set of callback functions
 ****************************************************************************************
 */
const bap_bc_deleg_cb_t* bap_bc_deleg_msg_get_cb(void)
{
    return (&bap_bc_deleg_msg_cb);
}


#endif //(GAF_API_MSG && GAF_BAP_BC_DELEG)

/// @} BAP_BC_DELEG_MSG
