/**
 ****************************************************************************************
 *
 * @file bap_bc_src_msg.c
 *
 * @brief Basic Audio Profile - Broadcast Source - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SRC Basic Audio Profile - Broadcast Source- Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_BAP_BC_SRC)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "bap_bc_src_msg.h"     // Basic Audio Profile - Broadcast Source Definitions

/*
 * EXTERNAL VARIABLES
 ****************************************************************************************
 */
//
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
 * @param[in] req_code          Request Code(@see enum bap_bc_src_req_codes)
 *                                  - BAP_BC_SRC_ADD_GROUP
 *                                  - BAP_BC_SRC_SET_GROUP
 *                                  - BAP_BC_SRC_REMOVE_GROUP
 * @param[in] status            Status of request execution (@see enum gaf_err)
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void bap_bc_src_msg_rsp_send(uint16_t req_code, uint16_t status, ke_task_id_t src_id, uint8_t grp_lid)
{
    // Allocate the response message
    bap_bc_src_rsp_t* p_rsp = (bap_bc_src_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(bap_bc_src_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status   = status;
        p_rsp->grp_lid  = grp_lid;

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
 * @brief Callback function called each time a Broadcast source command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum bap_bc_src_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 * @param[in] grp_lid       Broadcast group local index
 * @param[in] stream_lid    Stream local index bit field. Meaningful only for
 *                          BAP_BC_SRC_START_STREAMING and BAP_BC_SRC_STOP_STREAMING commands
 ****************************************************************************************
 */
__STATIC void bap_bc_src_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t grp_lid, uint32_t stream_lid_bf)
{
    // Allocate the command complete event message
    bap_bc_src_cmp_evt_t* p_cmp_evt = (bap_bc_src_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                          TASK_GAF, sizeof(bap_bc_src_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code      = cmd_code;
        p_cmp_evt->status        = status;
        p_cmp_evt->grp_lid       = grp_lid;
        p_cmp_evt->stream_lid_bf = stream_lid_bf;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Basic Audio Profile - Unicast Server
__STATIC const bap_bc_src_cb_t bap_bc_src_msg_cb = {
    .cb_cmp_evt = bap_bc_src_msg_cb_cmp_evt,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SRC_ENABLE_PA) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_enable_pa_cmd_handler(const bap_bc_src_enable_pa_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_src_enable_pa(p_cmd->grp_lid, p_cmd->adv_data_len, p_cmd->per_adv_data_len,
                                         &(p_cmd->data[0]), &(p_cmd->data[p_cmd->adv_data_len]));

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_src_msg_cb_cmp_evt(BAP_BC_SRC_ENABLE_PA, status, p_cmd->grp_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SRC_ENABLE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_enable_cmd_handler(const bap_bc_src_enable_cmd_t* p_cmd)
{
    const gaf_bcast_code_t* p_bcast_code = (p_cmd->encrypted ? &(p_cmd->bcast_code) : NULL);
    // Status
    uint16_t status =  bap_bc_src_enable(p_cmd->grp_lid, p_bcast_code);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_src_msg_cb_cmp_evt(BAP_BC_SRC_ENABLE, status, p_cmd->grp_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SRC_START_STREAMING) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_start_streaming_cmd_handler(const bap_bc_src_start_streaming_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_src_start_streaming(p_cmd->grp_lid, p_cmd->stream_lid_bf);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_src_msg_cb_cmp_evt(BAP_BC_SRC_START_STREAMING, status, p_cmd->grp_lid, p_cmd->stream_lid_bf);
    }
}


/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SRC_STOP_STREAMING) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_stop_streaming_cmd_handler(const bap_bc_src_stop_streaming_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_src_stop_streaming(p_cmd->grp_lid, p_cmd->stream_lid_bf);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_src_msg_cb_cmp_evt(BAP_BC_SRC_STOP_STREAMING, status, p_cmd->grp_lid, p_cmd->stream_lid_bf);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SRC_DISABLE_PA) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_disable_pa_cmd_handler(const bap_bc_src_disable_pa_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_src_disable_pa(p_cmd->grp_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_src_msg_cb_cmp_evt(BAP_BC_SRC_DISABLE_PA, status, p_cmd->grp_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SRC_DISABLE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_disable_cmd_handler(const bap_bc_src_disable_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_src_disable(p_cmd->grp_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_src_msg_cb_cmp_evt(BAP_BC_SRC_DISABLE, status, p_cmd->grp_lid, 0);
    }
}



/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_msg_dflt_cmd_handler(const gaf_cmd_t* p_cmd)
{
    bap_bc_src_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, GAF_INVALID_LID, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_BC_SRC_ADD_GROUP) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_add_group_req_handler(const bap_bc_src_add_group_req_t* p_req)
{
    uint8_t grp_lid = GAF_INVALID_LID;

    // Status
    uint16_t status = bap_bc_src_add_group(p_req->nb_streams, p_req->nb_subgroups, &(p_req->grp_param),
                                           &(p_req->adv_param), &(p_req->per_adv_param), &grp_lid);

    // Send the response
    bap_bc_src_msg_rsp_send(BAP_BC_SRC_ADD_GROUP, status, bap_msg_task_id, grp_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_BC_SRC_SET_GROUP) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_set_group_req_handler(const bap_bc_src_set_group_req_t* p_req)
{
    uint16_t status = GAF_ERR_INSUFFICIENT_RESOURCES;
    gaf_ltv_t* p_metadata = NULL;

    // allocate data
    p_metadata = (gaf_ltv_t*) ke_malloc(sizeof(gaf_ltv_t) + p_req->metadata_len, KE_MEM_KE_MSG);
    if((p_metadata != NULL))
    {
        p_metadata->len = p_req->metadata_len;
        memcpy(p_metadata->data, ((const uint8_t*) p_req->val) + p_req->cfg_len, p_req->metadata_len);

        // set group
        status = bap_bc_src_set_group(p_req->grp_lid, p_req->pres_delay_us, &(p_req->codec_id),
                                      &(p_req->val[0]), p_metadata);
    }

    // if an error occurs free allocated data
    if(status != GAF_ERR_NO_ERROR)
    {
        if(p_metadata)
        {
            ke_free(p_metadata);
        }
    }

    // Send the response
    bap_bc_src_msg_rsp_send(BAP_BC_SRC_SET_GROUP, status, bap_msg_task_id, p_req->grp_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_BC_SRC_SET_SUBGROUP) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_set_subgroup_req_handler(const bap_bc_src_set_subgroup_req_t* p_req)
{
    // Allocate the response message
    bap_bc_src_set_subgroup_rsp_t* p_rsp = (bap_bc_src_set_subgroup_rsp_t*)ke_msg_alloc(GAF_RSP, bap_msg_task_id, TASK_GAF,
                                                                                        sizeof(bap_bc_src_set_subgroup_rsp_t));

    if (p_rsp)
    {
        uint16_t status = GAF_ERR_INSUFFICIENT_RESOURCES;
        gaf_ltv_t* p_metadata = NULL;

        // allocate data
        p_metadata = (gaf_ltv_t*) ke_malloc(sizeof(gaf_ltv_t) + p_req->metadata_len, KE_MEM_KE_MSG);
        if((p_metadata != NULL))
        {
            p_metadata->len = p_req->metadata_len;
            memcpy(p_metadata->data, p_req->metadata, p_req->metadata_len);

            // set subgroup
            status = bap_bc_src_set_subgroup(p_req->grp_lid, p_req->sgrp_lid, p_metadata);
        }

        // if an error occurs free allocated data
        if((status != GAF_ERR_NO_ERROR) && (p_metadata != NULL))
        {
            ke_free(p_metadata);
        }

        // Send the response
        p_rsp->req_code = BAP_BC_SRC_SET_SUBGROUP;
        p_rsp->status   = status;
        p_rsp->grp_lid  = p_req->grp_lid;
        p_rsp->sgrp_lid = p_req->sgrp_lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_BC_SRC_SET_STREAM) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_set_stream_req_handler(const bap_bc_src_set_stream_req_t* p_req)
{

    // Allocate the response message
    bap_bc_src_set_stream_rsp_t* p_rsp = (bap_bc_src_set_stream_rsp_t*)ke_msg_alloc(GAF_RSP, bap_msg_task_id, TASK_GAF,
                                                                                    sizeof(bap_bc_src_set_stream_rsp_t));

    if (p_rsp)
    {
        uint16_t status = GAF_ERR_INSUFFICIENT_RESOURCES;
        gaf_ltv_t* p_cfg  = NULL;

        // allocate data
        p_cfg = (gaf_ltv_t*) ke_malloc(sizeof(gaf_ltv_t) + p_req->cfg_len, KE_MEM_KE_MSG);
        if(p_cfg != NULL)
        {
            p_cfg->len = p_req->cfg_len;
            memcpy(p_cfg->data, &(p_req->cfg[0]), p_req->cfg_len);

            // set subgroup
            status = bap_bc_src_set_stream(p_req->grp_lid, p_req->stream_lid, p_req->sgrp_lid, p_req->dp_id,
                                           p_req->ctl_delay_us, p_cfg);
        }

        // if an error occurs free allocated data
        if((status != GAF_ERR_NO_ERROR) && (p_cfg != NULL))
        {
            ke_free(p_cfg);
        }

        // Send the response
        p_rsp->req_code   = BAP_BC_SRC_SET_STREAM;
        p_rsp->status     = status;
        p_rsp->grp_lid    = p_req->grp_lid;
        p_rsp->sgrp_lid   = p_req->sgrp_lid;
        p_rsp->stream_lid = p_req->stream_lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_BC_SRC_REMOVE_GROUP) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_src_remove_group_req_handler(const bap_bc_src_remove_group_req_t* p_req)
{
    // Status
    uint16_t status = bap_bc_src_remove_group(p_req->grp_lid);

    // Send the response
    bap_bc_src_msg_rsp_send(BAP_BC_SRC_REMOVE_GROUP, status, bap_msg_task_id, p_req->grp_lid);
}



/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Unicast Server role)
 *
 * @param[in] p_req             Pointer to request message parameters
 * @param[in] src_id            Request message source identifier
 ****************************************************************************************
 */
__STATIC void bap_bc_src_msg_dflt_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Send the response
    bap_bc_src_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, bap_msg_task_id, GAF_INVALID_LID);
}

__STATIC void bap_bc_src_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cmd->cmd_code)
        {
            case BAP_BC_SRC_ENABLE_PA:       { bap_bc_src_enable_pa_cmd_handler((const bap_bc_src_enable_pa_cmd_t*)p_cmd);             } break;
            case BAP_BC_SRC_ENABLE:          { bap_bc_src_enable_cmd_handler((const bap_bc_src_enable_cmd_t*)p_cmd);                   } break;
            case BAP_BC_SRC_START_STREAMING: { bap_bc_src_start_streaming_cmd_handler((const bap_bc_src_start_streaming_cmd_t*)p_cmd); } break;
            case BAP_BC_SRC_STOP_STREAMING:  { bap_bc_src_stop_streaming_cmd_handler((const bap_bc_src_stop_streaming_cmd_t*)p_cmd);   } break;
            case BAP_BC_SRC_DISABLE_PA:      { bap_bc_src_disable_pa_cmd_handler((const bap_bc_src_disable_pa_cmd_t*)p_cmd);           } break;
            case BAP_BC_SRC_DISABLE:         { bap_bc_src_disable_cmd_handler((const bap_bc_src_disable_cmd_t*)p_cmd);                 } break;
            default:                         { bap_bc_src_msg_dflt_cmd_handler(p_cmd);                                                 } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void bap_bc_src_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_req->req_code)
        {
            case BAP_BC_SRC_ADD_GROUP:    { bap_bc_src_add_group_req_handler((const bap_bc_src_add_group_req_t*)p_req);       } break;
            case BAP_BC_SRC_SET_GROUP:    { bap_bc_src_set_group_req_handler((const bap_bc_src_set_group_req_t*)p_req);       } break;
            case BAP_BC_SRC_SET_SUBGROUP: { bap_bc_src_set_subgroup_req_handler((const bap_bc_src_set_subgroup_req_t*)p_req); } break;
            case BAP_BC_SRC_SET_STREAM:   { bap_bc_src_set_stream_req_handler((const bap_bc_src_set_stream_req_t*)p_req);     } break;
            case BAP_BC_SRC_REMOVE_GROUP: { bap_bc_src_remove_group_req_handler((const bap_bc_src_remove_group_req_t*)p_req); } break;
            default:                      { bap_bc_src_msg_dflt_req_handler(p_req, src_id);                                   } break;
        }
    }
    else
    {
        bap_bc_src_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, src_id, GAF_INVALID_LID);
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_bc_src_msg_cbs =
{
    .cb_init           = NULL,
    .cb_req_msg_handler = bap_bc_src_msg_req_handler,
    .cb_cmd_msg_handler = bap_bc_src_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};


/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_bc_src_msg_itf_get(void)
{
    return &(bap_bc_src_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Retrieve Message callback for Broadcast Source
 *
 * @return Pointer to message callbacks
 ****************************************************************************************
 */
const bap_bc_src_cb_t* bap_bc_src_msg_cb_get(void)
{
    return (&bap_bc_src_msg_cb);
}

#endif //(GAF_API_MSG && GAF_BAP_BC_SRC)

/// @} BAP_BC_SRC
