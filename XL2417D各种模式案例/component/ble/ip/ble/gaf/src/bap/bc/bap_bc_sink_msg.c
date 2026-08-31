/**
 ****************************************************************************************
 *
 * @file bap_bc_sink_msg.c
 *
 * @brief Basic Audio Profile - Broadcast Sink - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SINK Basic Audio Profile - Broadcast Sink- Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_BAP_BC_SINK)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "bap_bc_sink_msg.h"     // Basic Audio Profile - Broadcast Sink Definitions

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

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a Broadcast Sink command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum bap_bc_sink_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 * @param[in] grp_lid       Broadcast group local index
 * @param[in] stream_pos    Stream position in group. Meaningful only for
 *                          BAP_BC_SINK_START_STREAMING and BAP_BC_SINK_STOP_STREAMING commands
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t grp_lid, uint8_t stream_pos)
{
    // Allocate the command complete event message
    bap_bc_sink_cmp_evt_t* p_cmp_evt = (bap_bc_sink_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                            TASK_GAF, sizeof(bap_bc_sink_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code      = cmd_code;
        p_cmp_evt->status        = status;
        p_cmp_evt->grp_lid       = grp_lid;
        p_cmp_evt->stream_pos    = stream_pos;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}


/**
 ****************************************************************************************
 * @brief Inform upper layer about status of synchronization with a Broadcast Group
 *
 * Group local index is removed in case of sync termination (if state != BAP_BC_SINK_ESTABLISHED).
 *
 * @param[in] grp_lid           Broadcast group local index
 * @param[in] state             Broadcast Sink state (@see enum bap_bc_sink_state)
 * @param[in] stream_pos_bf     Stream position bit field in broadcast group to receive
 * @param[in] p_bg_cfg          When sync established, provides information about broadcast group
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_msg_cb_status(uint8_t grp_lid, uint8_t state, uint32_t stream_pos_bf,
                                        const iap_bg_config_t* p_bg_cfg)
{
    // Allocate the command complete event message
    bap_bc_sink_status_ind_t* p_ind = (bap_bc_sink_status_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                              TASK_GAF, sizeof(bap_bc_sink_status_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code      = BAP_BC_SINK_STATUS;
        p_ind->grp_lid       = grp_lid;
        p_ind->state         = state;
        p_ind->stream_pos_bf = stream_pos_bf;
        if(p_bg_cfg != NULL)
        {
            p_ind->bg_cfg        = *p_bg_cfg;
        }
        else
        {
            memset(&(p_ind->bg_cfg), 0, sizeof(iap_bg_config_t));
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback executed when scan delegator receives request to establish a broadcast sink
 *        @see bap_bc_sink_enable_cfm must be called to accept or reject Broadcast sink establishment
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  src_lid           Source local index (@see todo information in scan delegator)
 * @param[in]  con_lid           Connection Local Identifier of requester
 * @param[in]  stream_pos_bf     Stream position bit field indicating streams to synchronize with.
 *
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_msg_cb_enable_req(uint8_t grp_lid, uint8_t src_lid, uint8_t con_lid, uint32_t stream_pos_bf)
{
    // Allocate the command complete event message
    bap_bc_sink_enable_req_ind_t* p_req_ind = (bap_bc_sink_enable_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id,
                                                                                          TASK_GAF, sizeof(bap_bc_sink_enable_req_ind_t));

    if (p_req_ind != NULL)
    {
        p_req_ind->req_ind_code   = BAP_BC_SINK_ENABLE_RI;
        p_req_ind->grp_lid        = grp_lid;
        p_req_ind->src_lid        = src_lid;
        p_req_ind->con_lid        = con_lid;
        p_req_ind->stream_pos_bf  = stream_pos_bf;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback executed when scan delegator receives request to terminate a broadcast sink
 *        @see bap_bc_sink_disable_cfm must be called to accept or reject Broadcast sink termination
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  src_lid           Source local index (@see todo information in scan delegator)
 * @param[in]  con_lid           Connection Local Identifier of requester
 *
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_msg_cb_disable_req(uint8_t grp_lid, uint8_t src_lid, uint8_t con_lid)
{
    // Allocate the command complete event message
    bap_bc_sink_disable_req_ind_t* p_req_ind = (bap_bc_sink_disable_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id,
                                                                                            TASK_GAF, sizeof(bap_bc_sink_disable_req_ind_t));

    if (p_req_ind != NULL)
    {
        p_req_ind->req_ind_code   = BAP_BC_SINK_DISABLE_RI;
        p_req_ind->grp_lid        = grp_lid;
        p_req_ind->src_lid        = src_lid;
        p_req_ind->con_lid        = con_lid;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Basic Audio Profile - Unicast Server
__STATIC const bap_bc_sink_cb_t bap_bc_sink_msg_cb = {
    .cb_cmp_evt     = bap_bc_sink_msg_cb_cmp_evt,
    .cb_status      = bap_bc_sink_msg_cb_status,
    .cb_enable_req  = bap_bc_sink_msg_cb_enable_req,
    .cb_disable_req = bap_bc_sink_msg_cb_disable_req,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SINK_ENABLE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_enable_cmd_handler(const bap_bc_sink_enable_cmd_t* p_cmd)
{
    const gaf_bcast_code_t* p_bcast_code = (p_cmd->encrypted ? &(p_cmd->bcast_code) : NULL);
    uint8_t grp_lid = GAF_INVALID_LID;

    // Status
    uint16_t status = bap_bc_sink_enable(p_cmd->pa_lid, p_cmd->stream_pos_bf, p_bcast_code, p_cmd->mse, p_cmd->timeout_s,
                                         &grp_lid);

    bap_bc_sink_msg_cb_cmp_evt(BAP_BC_SINK_ENABLE, status, grp_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SINK_DISABLE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_disable_cmd_handler(const bap_bc_sink_disable_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_sink_disable(p_cmd->grp_lid);

    bap_bc_sink_msg_cb_cmp_evt(BAP_BC_SINK_DISABLE, status, p_cmd->grp_lid, 0);
}


/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SINK_START_STREAMING) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_start_streaming_cmd_handler(const bap_bc_sink_start_streaming_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_sink_start_streaming(p_cmd->grp_lid, p_cmd->stream_pos, &(p_cmd->codec_id), p_cmd->dp_id,
                                                  p_cmd->ctl_delay_us, (void*) p_cmd->cfg);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_sink_msg_cb_cmp_evt(BAP_BC_SINK_START_STREAMING, status, p_cmd->grp_lid, p_cmd->stream_pos);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SINK_STOP_STREAMING) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_stop_streaming_cmd_handler(const bap_bc_sink_stop_streaming_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_sink_stop_streaming(p_cmd->grp_lid, p_cmd->stream_pos);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_sink_msg_cb_cmp_evt(BAP_BC_SINK_STOP_STREAMING, status, p_cmd->grp_lid, p_cmd->stream_pos);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_msg_dflt_cmd_handler(const gaf_cmd_t* p_cmd)
{
    bap_bc_sink_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, GAF_INVALID_LID, 0);
}


__STATIC void bap_bc_sink_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cmd->cmd_code)
        {
            case BAP_BC_SINK_ENABLE:          { bap_bc_sink_enable_cmd_handler((const bap_bc_sink_enable_cmd_t*)p_cmd);                   } break;
            case BAP_BC_SINK_DISABLE:         { bap_bc_sink_disable_cmd_handler((const bap_bc_sink_disable_cmd_t*)p_cmd);                 } break;
            case BAP_BC_SINK_START_STREAMING: { bap_bc_sink_start_streaming_cmd_handler((const bap_bc_sink_start_streaming_cmd_t*)p_cmd); } break;
            case BAP_BC_SINK_STOP_STREAMING:  { bap_bc_sink_stop_streaming_cmd_handler((const bap_bc_sink_stop_streaming_cmd_t*)p_cmd);   } break;
            default:                          { bap_bc_sink_msg_dflt_cmd_handler(p_cmd);                                                  } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

/*
 * REQUEST INDICATION HANDLERS
 ****************************************************************************************
 */

#if (GAF_BAP_BC_DELEG)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_BC_SINK_ENABLE_RI) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_enable_cfm_handler(const bap_bc_sink_enable_cfm_t* p_cfm)
{
    bap_bc_sink_enable_cfm(p_cfm->grp_lid, p_cfm->accept, p_cfm->timeout_s, p_cfm->mse);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_BC_SINK_DISABLE_RI) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_disable_cfm_handler(const bap_bc_sink_disable_cfm_t* p_cfm)
{
    bap_bc_sink_disable_cfm(p_cfm->grp_lid, p_cfm->accept);
}
#endif // (GAF_BAP_BC_DELEG)

__STATIC void bap_bc_sink_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            #if (GAF_BAP_BC_DELEG)
            case BAP_BC_SINK_ENABLE_RI:  { bap_bc_sink_enable_cfm_handler((const bap_bc_sink_enable_cfm_t*)p_cfm);   } break;
            case BAP_BC_SINK_DISABLE_RI: { bap_bc_sink_disable_cfm_handler((const bap_bc_sink_disable_cfm_t*)p_cfm); } break;
            #endif // (GAF_BAP_BC_DELEG)
            default:                      { /* Nothing more to do*/                                                   } break;
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_bc_sink_msg_cbs =
{
    .cb_init           = NULL,
    .cb_req_msg_handler = NULL,
    .cb_cmd_msg_handler = bap_bc_sink_msg_cmd_handler,
    .cb_cfm_msg_handler = bap_bc_sink_msg_cfm_handler,
};


/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_bc_sink_msg_itf_get(void)
{
    return &(bap_bc_sink_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Retrieve Message callback for Broadcast Sink
 *
 * @return Pointer to message callbacks
 ****************************************************************************************
 */
const bap_bc_sink_cb_t* bap_bc_sink_msg_cb_get(void)
{
    return (&bap_bc_sink_msg_cb);
}

#endif //(GAF_API_MSG && GAF_BAP_BC_SINK)

/// @} BAP_BC_SINK
