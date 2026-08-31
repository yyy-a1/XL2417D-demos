/**
 ****************************************************************************************
 *
 * @file bap_bc_scan_msg.c
 *
 * @brief Basic Audio Profile - Broadcast Scan - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SCAN Basic Audio Profile - Broadcast Scan- Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_BAP_BC_SCAN)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "bap_bc_scan_msg.h"    // Basic Audio Profile - Broadcast Scan Definitions

/*
 * EXTERNAL VARIABLES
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
 * @param[in] req_code          Request Code(@see enum bap_bc_scan_req_codes)
 *                                  - BAP_BC_SCAN_ADD_GROUP
 *                                  - BAP_BC_SCAN_SET_GROUP
 *                                  - BAP_BC_SCAN_REMOVE_GROUP
 * @param[in] status            Status of request execution (@see enum gaf_err)
 * @param[in] src_id            Request scan ID
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_rsp_send(uint16_t req_code, uint16_t status, ke_task_id_t src_id)
{
    // Allocate the response message
    gaf_rsp_t* p_rsp = (gaf_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(gaf_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status   = status;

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
 * @brief Callback function called each time a Broadcast scan command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum bap_bc_scan_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 * @param[in] pa_lid        Periodic Advertising local index
 *                          meaningful only for periodic advertising sync command,
 *                          equals to GAF_INVALID_LID otherwise
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t pa_lid)
{
    // Allocate the command complete event message
    bap_bc_scan_pa_synchronize_cmp_evt_t* p_cmp_evt = (bap_bc_scan_pa_synchronize_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                                            TASK_GAF,
                                                                                            sizeof(bap_bc_scan_pa_synchronize_cmp_evt_t));
    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code      = cmd_code;
        p_cmp_evt->status        = status;
        p_cmp_evt->pa_lid        = pa_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when scan has timeout
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_timeout(void)
{
    // Allocate the indication event message
    bap_bc_scan_timeout_ind_t* p_ind = (bap_bc_scan_timeout_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                                sizeof(bap_bc_scan_timeout_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code      = BAP_BC_SCAN_TIMEOUT;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when a Broadcast Source device has been discovered.
 *
 * @param[in] p_addr    Pointer to address that report event
 * @param[in] adv_sid   Advertising SID
 * @param[in] length    Length of complete advertising data
 * @param[in] p_data    Pointer to complete advertising data containing the complete Broadcast Audio Announcement
 *
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_found(const gap_bdaddr_t* p_addr, uint8_t adv_sid,
                                       uint8_t length, const uint8_t* p_data)
{
    // Allocate the indication event message
    bap_bc_scan_report_ind_t* p_ind = (bap_bc_scan_report_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                              sizeof(bap_bc_scan_report_ind_t) + length);

    if (p_ind != NULL)
    {
        p_ind->ind_code      = BAP_BC_SCAN_REPORT;
        p_ind->addr          = *p_addr;
        p_ind->adv_sid       = adv_sid;
        p_ind->length        = length;
        memcpy(p_ind->data,    p_data, length);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when periodic sync has been established
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] p_adv_addr    Pointer to periodic advertising address information
 * @param[in] serv_data     Only valid for a Periodic Advertising Sync Transfer, else ignore
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_pa_established(uint8_t pa_lid, const gap_per_adv_bdaddr_t* p_adv_addr, uint16_t serv_data)
{
    // Allocate the indication event message
    bap_bc_scan_pa_established_ind_t* p_ind = (bap_bc_scan_pa_established_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                                              sizeof(bap_bc_scan_pa_established_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code    = BAP_BC_SCAN_PA_ESTABLISHED;
        p_ind->pa_lid      = pa_lid;
        p_ind->adv_addr    = *p_adv_addr;
        p_ind->serv_data   = serv_data;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see bap_bc_scan_pa_terminate function or if
 *        the periodic sync establishment is canceled or periodic sync is lost
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_pa_terminated(uint8_t pa_lid, uint16_t reason)
{
    // Allocate the indication event message
    bap_bc_scan_pa_terminated_ind_t* p_ind = (bap_bc_scan_pa_terminated_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                                              sizeof(bap_bc_scan_pa_terminated_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_SCAN_PA_TERMINATED;
        p_ind->pa_lid   = pa_lid;
        p_ind->reason   = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Function called when a periodic advertising report is received *
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] length        Length of advertising data
 * @param[in] p_data        Pointer to complete periodic advertising report
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_pa_report(uint8_t pa_lid, uint8_t length, const uint8_t* p_data)
{
    // Allocate the indication event message
    bap_bc_scan_pa_report_ind_t* p_ind = (bap_bc_scan_pa_report_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                                    sizeof(bap_bc_scan_pa_report_ind_t) + length);

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_SCAN_PA_REPORT;
        p_ind->pa_lid   = pa_lid;
        p_ind->length   = length;
        memcpy(p_ind->data, p_data, length);

        // Send the message
        ke_msg_send(p_ind);
    }
}



/**
 ****************************************************************************************
 * @brief Callback function called when a BIG Info report is received
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] p_report      Pointer to structure that contains Big Info data
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_big_info_report(uint8_t pa_lid, const gap_big_info_t* p_report)
{
    // Allocate the indication event message
    bap_bc_scan_big_info_report_ind_t* p_ind = (bap_bc_scan_big_info_report_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                                                sizeof(bap_bc_scan_big_info_report_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_BC_SCAN_BIG_INFO_REPORT;
        p_ind->pa_lid   = pa_lid;
        p_ind->report   = *p_report;

        // Send the message
        ke_msg_send(p_ind);
    }
}


/**
 ****************************************************************************************
 * @brief Callback function called when an advertising report is received with audio announcement
 *        It provides information about Broadcast Group
 *
 * @note Triggered when audio announcement filtering level 1 is set (@ see enum bap_bc_scan_report_filter_bf)
 *
 * @param[in] pa_lid            Periodic Advertising local index
 * @param[in] nb_subgroups      Number of subgroups in the Broadcast Group
 * @param[in] nb_streams        Total number of streams in the Broadcast Group
 * @param[in] pres_delay_us  Presentation delay in microseconds
 * @param[in] p_codec_id        Pointer to codec identifier
 * @param[in] p_cfg             Pointer to group codec configuration in LTV format, NULL if no codec configuration
 * @param[in] p_metadata        Pointer to group metadata in LTV format, NULL if no metadata
 *
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_group_report(uint8_t pa_lid, uint8_t nb_subgroups, uint8_t nb_streams,
                                       uint32_t pres_delay_us, const gaf_codec_id_t* p_codec_id,
                                       const gaf_ltv_t* p_cfg, const gaf_ltv_t* p_metadata)
{
    uint8_t val_len = ((p_cfg != NULL) ? p_cfg->len : 0) + ((p_metadata != NULL) ? p_metadata->len : 0);

    // Allocate the indication event message
    bap_bc_scan_group_report_ind_t* p_ind = (bap_bc_scan_group_report_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                                          sizeof(bap_bc_scan_group_report_ind_t) + val_len);

    if (p_ind != NULL)
    {
        p_ind->ind_code            = BAP_BC_SCAN_GROUP_REPORT;
        p_ind->pa_lid              = pa_lid;
        p_ind->nb_subgroups        = nb_subgroups;
        p_ind->nb_streams          = nb_streams;
        p_ind->codec_id            = *p_codec_id;
        p_ind->pres_delay_us  = pres_delay_us;

        p_ind->cfg_len             = ((p_cfg != NULL) ? p_cfg->len : 0);
        if(p_cfg != NULL)
        {
            memcpy(&(p_ind->val[0]), p_cfg->data, p_cfg->len);
        }

        p_ind->metadata_len        = ((p_metadata != NULL) ? p_metadata->len : 0);
        if(p_metadata != NULL)
        {
            memcpy(&(p_ind->val[p_ind->cfg_len]), p_metadata->data, p_metadata->len);
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when an advertising report is received with audio announcement
 *        It provides information about Broadcast Sub-Group
 *
 * @note Triggered when audio announcement filtering level 2 is set (@ see enum bap_bc_scan_report_filter_bf)
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] sgrp_id       Subgroup identifier
 * @param[in] stream_pos_bf Stream position index bit field indicating for which streams are part of the subgroup
 * @param[in] p_codec_id    Pointer to codec identifier if codec group surcharged, NULL otherwise
 * @param[in] p_cfg         Pointer to subgroup codec configuration in LTV format, NULL if no codec configuration
 * @param[in] p_metadata    Pointer to subgroup metadata, NULL if no metadata

 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_subgroup_report(uint8_t pa_lid, uint8_t sgrp_id, uint32_t stream_pos_bf,
                                          const gaf_codec_id_t* p_codec_id, const gaf_ltv_t* p_cfg,
                                          const gaf_ltv_t* p_metadata)
{
    uint8_t val_len = ((p_cfg != NULL) ? p_cfg->len : 0) + ((p_metadata != NULL) ? p_metadata->len : 0);

    // Allocate the indication event message
    bap_bc_scan_subgroup_report_ind_t* p_ind = (bap_bc_scan_subgroup_report_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                                                sizeof(bap_bc_scan_subgroup_report_ind_t) + val_len);

    if (p_ind != NULL)
    {
        p_ind->ind_code            = BAP_BC_SCAN_SUBGROUP_REPORT;
        p_ind->pa_lid              = pa_lid;
        p_ind->sgrp_id             = sgrp_id;
        p_ind->stream_pos_bf       = stream_pos_bf;
        if(p_codec_id != NULL)
        {
            p_ind->codec_id        = *p_codec_id;
        }
        else
        {
            p_ind->codec_id.codec_id[0] = GAF_CODEC_TYPE_SAME;
            p_ind->codec_id.codec_id[1] = 0;
            p_ind->codec_id.codec_id[2] = 0;
            p_ind->codec_id.codec_id[3] = 0;
            p_ind->codec_id.codec_id[4] = 0;
        }

        p_ind->cfg_len             = ((p_cfg != NULL) ? p_cfg->len : 0);
        if(p_cfg != NULL)
        {
            memcpy(&(p_ind->val[0]), p_cfg->data, p_cfg->len);
        }

        p_ind->metadata_len        = ((p_metadata != NULL) ? p_metadata->len : 0);
        if(p_metadata != NULL)
        {
            memcpy(&(p_ind->val[p_ind->cfg_len]), p_metadata->data, p_metadata->len);
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when an advertising report is received with audio announcement
 *        It provides information about Broadcast Streams
 *
 * @note Triggered when audio announcement filtering level 3 is set (@ see enum bap_bc_scan_report_filter_bf)
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] stream_pos    Stream position
 * @param[in] p_cfg         Pointer to stream codec configuration in LTV format, NULL if no codec configuration
 *
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_stream_report(uint8_t pa_lid, uint8_t stream_pos, const gaf_ltv_t* p_cfg)
{
    uint8_t val_len = ((p_cfg != NULL) ? p_cfg->len : 0);

    // Allocate the indication event message
    bap_bc_scan_stream_report_ind_t* p_ind = (bap_bc_scan_stream_report_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF,
                                                                                            sizeof(bap_bc_scan_stream_report_ind_t) + val_len);

    if (p_ind != NULL)
    {
        p_ind->ind_code            = BAP_BC_SCAN_STREAM_REPORT;
        p_ind->pa_lid              = pa_lid;
        p_ind->stream_pos          = stream_pos;

        p_ind->cfg_len             = ((p_cfg != NULL) ? p_cfg->len : 0);
        if(p_cfg != NULL)
        {
            memcpy(&(p_ind->cfg[0]), p_cfg->data, p_cfg->len);
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback executed when scan delegator receives request to establish a periodic advertising sync
 *        @see bap_bc_scan_pa_synchronize_cfm must be called to accept or reject request
 *
 * @param[in]  pa_lid        Periodic Advertising local index
 * @param[in]  src_lid       Source local index
 * @param[in]  con_lid       Connection Local Identifier of requester
 * @param[in]  p_adv_addr    Pointer to targeted periodic advertiser
 *
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_pa_sync_req(uint8_t pa_lid, uint8_t src_lid, uint8_t con_lid,
                                             const gap_per_adv_bdaddr_t* p_adv_addr)
{
    // Allocate the request indication event message
    bap_bc_scan_pa_synchronize_req_ind_t* p_req_ind = (bap_bc_scan_pa_synchronize_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id, TASK_GAF,
                                                                                            sizeof(bap_bc_scan_pa_synchronize_req_ind_t));

    if (p_req_ind != NULL)
    {
        p_req_ind->req_ind_code = BAP_BC_SCAN_PA_SYNCHRONIZE_RI;
        p_req_ind->pa_lid       = pa_lid;
        p_req_ind->src_lid      = src_lid;
        p_req_ind->con_lid      = con_lid;
        p_req_ind->addr         = *p_adv_addr;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Callback executed when scan delegator receives request to terminate a periodic advertising sync
 *        @see bap_bc_scan_pa_terminate_cfm must be called to accept or reject request
 *
 * @param[in]  pa_lid        Periodic Advertising local index
 * @param[in]  src_lid       Source local index
 * @param[in]  con_lid       Connection Local Identifier of requester
 *
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_cb_pa_terminate_req(uint8_t pa_lid, uint8_t src_lid, uint8_t con_lid)
{
    // Allocate the request indication event message
    bap_bc_scan_pa_terminate_req_ind_t* p_req_ind = (bap_bc_scan_pa_terminate_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id, TASK_GAF,
                                                                                                      sizeof(bap_bc_scan_pa_terminate_req_ind_t));

    if (p_req_ind != NULL)
    {
        p_req_ind->req_ind_code = BAP_BC_SCAN_PA_TERMINATE_RI;
        p_req_ind->pa_lid       = pa_lid;
        p_req_ind->src_lid      = src_lid;
        p_req_ind->con_lid      = con_lid;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Basic Audio Profile - Unicast Server
__STATIC const bap_bc_scan_cb_t bap_bc_scan_msg_cb = {
    .cb_cmp_evt          = bap_bc_scan_msg_cb_cmp_evt,
    .cb_timeout          = bap_bc_scan_msg_cb_timeout,
    .cb_found            = bap_bc_scan_msg_cb_found,
    .cb_pa_established   = bap_bc_scan_msg_cb_pa_established,
    .cb_pa_terminated    = bap_bc_scan_msg_cb_pa_terminated,
    .cb_pa_report        = bap_bc_scan_msg_cb_pa_report,
    .cb_big_info_report  = bap_bc_scan_msg_cb_big_info_report,
    .cb_group_report     = bap_bc_scan_msg_cb_group_report,
    .cb_subgroup_report  = bap_bc_scan_msg_cb_subgroup_report,
    .cb_stream_report    = bap_bc_scan_msg_cb_stream_report,
    .cb_pa_sync_req      = bap_bc_scan_msg_cb_pa_sync_req,
    .cb_pa_terminate_req = bap_bc_scan_msg_cb_pa_terminate_req
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SCAN_START) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_start_cmd_handler(const bap_bc_scan_start_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_scan_start(p_cmd->timeout_s);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_scan_msg_cb_cmp_evt(BAP_BC_SCAN_START, status, GAF_INVALID_LID);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SCAN_STOP) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_stop_cmd_handler(const bap_bc_scan_stop_cmd_t* p_cmd)
{
    // Status
    uint16_t status = bap_bc_scan_stop();

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_scan_msg_cb_cmp_evt(BAP_BC_SCAN_STOP, status, GAF_INVALID_LID);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SCAN_PA_SYNCHRONIZE) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_synchronize_cmd_handler(const bap_bc_scan_pa_synchronize_cmd_t* p_cmd)
{
    uint8_t pa_lid = GAF_INVALID_LID;
    // Status
    uint16_t status = bap_bc_scan_pa_synchronize(&(p_cmd->adv_addr), p_cmd->skip, p_cmd->report_filter_bf, p_cmd->sync_to,
                                          p_cmd->timeout_s, &pa_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_scan_msg_cb_cmp_evt(BAP_BC_SCAN_PA_SYNCHRONIZE, status, pa_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_BC_SCAN_PA_SYNCHRONIZE_CON) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_synchronize_con_cmd_handler(const bap_bc_scan_pa_synchronize_con_cmd_t* p_cmd)
{
    uint8_t pa_lid = GAF_INVALID_LID;
    // Status
    uint16_t status = bap_bc_scan_pa_synchronize_con(p_cmd->con_lid, p_cmd->skip, p_cmd->report_filter_bf, p_cmd->sync_to,
                                              &pa_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_bc_scan_msg_cb_cmp_evt(BAP_BC_SCAN_PA_SYNCHRONIZE_CON, status, pa_lid);
    }
}


/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_dflt_cmd_handler(const gaf_cmd_t* p_cmd)
{
    bap_bc_scan_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, GAF_INVALID_LID);
}


__STATIC void bap_bc_scan_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cmd->cmd_code)
        {
            case BAP_BC_SCAN_START:       { bap_bc_scan_start_cmd_handler((const bap_bc_scan_start_cmd_t*)p_cmd);             } break;
            case BAP_BC_SCAN_STOP:        { bap_bc_scan_stop_cmd_handler((const bap_bc_scan_stop_cmd_t*)p_cmd);               } break;
            case BAP_BC_SCAN_PA_SYNCHRONIZE:     { bap_bc_scan_pa_synchronize_cmd_handler((const bap_bc_scan_pa_synchronize_cmd_t*)p_cmd);         } break;
            case BAP_BC_SCAN_PA_SYNCHRONIZE_CON: { bap_bc_scan_pa_synchronize_con_cmd_handler((const bap_bc_scan_pa_synchronize_con_cmd_t*)p_cmd); } break;
            default:                      { bap_bc_scan_msg_dflt_cmd_handler(p_cmd);                                          } break;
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
 * @brief Handler for GAF_REQ(BAP_BC_SCAN_SET_PARAMS) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_set_params_req_handler(const bap_bc_scan_set_params_req_t* p_req)
{
    // Status
    uint16_t status = bap_bc_scan_set_params(&(p_req->scan_param));

    // Send the response
    bap_bc_scan_msg_rsp_send(BAP_BC_SCAN_SET_PARAMS, status, bap_msg_task_id);
}


/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_BC_SCAN_PA_TERMINATE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_terminate_req_handler(const bap_bc_scan_pa_terminate_req_t* p_req)
{
    // Status
    uint16_t status = bap_bc_scan_pa_terminate(p_req->pa_lid);

    // Send the response
    bap_bc_scan_msg_rsp_send(BAP_BC_SCAN_PA_TERMINATE, status, bap_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_BC_SCAN_PA_REPORT_CTRL) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_report_ctrl_req_handler(const bap_bc_scan_pa_report_ctrl_req_t* p_req)
{
    // Status
    uint16_t status = bap_bc_scan_pa_report_ctrl(p_req->pa_lid, p_req->report_filter_bf);

    // Send the response
    bap_bc_scan_msg_rsp_send(BAP_BC_SCAN_PA_REPORT_CTRL, status, bap_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Unicast Server role)
 *
 * @param[in] p_req             Pointer to request message parameters
 * @param[in] src_id            Request message scan identifier
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_msg_dflt_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Send the response
    bap_bc_scan_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, bap_msg_task_id);
}

__STATIC void bap_bc_scan_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_req->req_code)
        {
            case BAP_BC_SCAN_SET_PARAMS:     { bap_bc_scan_set_params_req_handler((const bap_bc_scan_set_params_req_t*)p_req);        } break;
            case BAP_BC_SCAN_PA_TERMINATE:   { bap_bc_scan_pa_terminate_req_handler((const bap_bc_scan_pa_terminate_req_t*)p_req);    } break;
            case BAP_BC_SCAN_PA_REPORT_CTRL: { bap_bc_scan_pa_report_ctrl_req_handler((const bap_bc_scan_pa_report_ctrl_req_t*)p_req);} break;
            default:                         { bap_bc_scan_msg_dflt_req_handler(p_req, src_id);                                       } break;
        }
    }
    else
    {
        bap_bc_scan_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, src_id);
    }
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_BC_SCAN_PA_SYNCHRONIZE_RI) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_synchronize_cfm_handler(const bap_bc_scan_pa_synchronize_cfm_t* p_cfm)
{
    bap_bc_scan_pa_synchronize_cfm(p_cfm->pa_lid, p_cfm->accept, p_cfm->skip, p_cfm->report_filter_bf, p_cfm->sync_to,
                            p_cfm->timeout_s);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_BC_SCAN_PA_TERMINATE_RI) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_terminate_cfm_handler(const bap_bc_scan_pa_terminate_cfm_t* p_cfm)
{
    bap_bc_scan_pa_terminate_cfm(p_cfm->pa_lid, p_cfm->accept);
}

__STATIC void bap_bc_scan_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            case BAP_BC_SCAN_PA_SYNCHRONIZE_RI:      { bap_bc_scan_pa_synchronize_cfm_handler((const bap_bc_scan_pa_synchronize_cfm_t*)p_cfm);           } break;
            case BAP_BC_SCAN_PA_TERMINATE_RI: { bap_bc_scan_pa_terminate_cfm_handler((const bap_bc_scan_pa_terminate_cfm_t*)p_cfm); } break;
            default:                          { /* ignore */                                                                        } break;
        }
    } // else ignore
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_bc_scan_msg_cbs =
{
    .cb_init            = NULL,
    .cb_req_msg_handler = bap_bc_scan_msg_req_handler,
    .cb_cmd_msg_handler = bap_bc_scan_msg_cmd_handler,
    .cb_cfm_msg_handler = bap_bc_scan_msg_cfm_handler,
};


/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_bc_scan_msg_itf_get(void)
{
    return &(bap_bc_scan_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Retrieve Message callback for Broadcast Scan
 *
 * @return Pointer to message callbacks
 ****************************************************************************************
 */
const bap_bc_scan_cb_t* bap_bc_scan_msg_cb_get(void)
{
    return (&bap_bc_scan_msg_cb);
}

#endif //(GAF_API_MSG && GAF_BAP_BC_SCAN)

/// @} BAP_BC_SCAN
