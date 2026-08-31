/**
 ****************************************************************************************
 *
 * @file bap_capa_cli_msg.c
 *
 * @brief Basic Audio Profile - API Messages Handling (Capabilities Client)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA_CLI_MSG Basic Audio Profile - API Messages Handling
 * (Capabilities Client)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"                 // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_BAP_CAPA_CLI)

#include "gaf_msg_int.h"             // Generic Audio Framework API Message Internal Definitions
#include "bap_capa_cli_msg.h"        // BAP Capabilities Client Message Definitions
#include "../codec/bap_codec.h"      // BAP Codec Definitions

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
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] src_id            Request source ID
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_rsp_send(uint16_t req_code, uint16_t status, ke_task_id_t src_id, uint8_t con_lid)
{
    // Allocate the response message
    bap_capa_cli_rsp_t* p_rsp = (bap_capa_cli_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                                  TASK_GAF, sizeof(bap_capa_cli_rsp_t));

    if (p_rsp != NULL)
    {
        // Fill the message
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->con_lid = con_lid;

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
 * @param[in] param_1       Direction
 *                              Meaningful only for BAP_CAPA_CLI_SET_LOCATION command
 *                          Characteristic type (@enum bap_capa_char_type)
 *                              Meaningless for BAP_CAPA_CLI_SET_LOCATION and BAP_CAPA_CLI_DISCOVER
 *                              commands
 * @param[in] pac_lid       PAC local index
 *                              Meaningless for BAP_CAPA_CLI_SET_LOCATION and BAP_CAPA_CLI_DISCOVER
 *                              commands
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid,
                                          uint8_t param_1, uint8_t pac_lid)
{
    // Allocation the complete event message
    bap_capa_cli_cmp_evt_t* p_cmp_evt
                            = (bap_capa_cli_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                    TASK_GAF, sizeof(bap_capa_cli_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->u.param = param_1;
        p_cmp_evt->pac_lid = pac_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_CAPA_CLI_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_pacs_info       Pointer to Published Audio Capabilities Service content description
 *                              structure
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_cb_bond_data(uint8_t con_lid, bap_capa_cli_pacs_t* p_pacs_info)
{
    // Size of characteristic information part
    uint16_t char_info_size = (p_pacs_info->nb_pacs_sink + p_pacs_info->nb_pacs_src
                                                         + BAP_CAPA_CHAR_TYPE_PAC) * sizeof(bap_capa_cli_pacs_char_t);
    // Size of message to allocate
    uint16_t size = sizeof(bap_capa_cli_bond_data_ind_t) + char_info_size;
    // Pointer to indication message
    bap_capa_cli_bond_data_ind_t* p_ind = (bap_capa_cli_bond_data_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                                      TASK_GAF, size);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = BAP_CAPA_CLI_BOND_DATA;
        p_ind->con_lid = con_lid;
        memcpy(&p_ind->pacs_info, p_pacs_info, sizeof(bap_capa_cli_pacs_t) + char_info_size);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_CAPA_CLI_RECORD) message
 *
 * @param[in] con_lid               Connection local index
 * @param[in] pac_lid               PAC local index
 * @param[in] record_lid            Record local index
 * @param[in] nb_records            Number of records
 * @param[in] p_codec_id            Pointer to Codec ID
 * @param[in] p_codec_capa          Pointer to Codec Specific Capabilities value
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_cb_record(uint8_t con_lid, uint8_t pac_lid,
                                         uint8_t record_lid, uint8_t nb_records,
                                         gaf_codec_id_t* p_codec_id, void* p_codec_capa)
{
    // Length of Codec Capabilities value
    uint16_t capa_len = 0;
    // Pointer to indication message
    bap_capa_cli_record_ind_t* p_ind;

    if (nb_records != 0)
    {
        if (bap_codec_is_lc3(p_codec_id))
        {
            // Pointer to Codec Capabilities structure for LC3
            bap_lc3_capa_ptr_t* p_capa = (bap_lc3_capa_ptr_t*)p_codec_capa;

            // Update size of message to allocate
            capa_len = CO_ALIGN2_HI(sizeof(bap_lc3_capa_t) + p_capa->capa_len + p_capa->metadata_len);
        }
        else
        {
            // Pointer to Codec Capabilities structure for Vendor Codec
            bap_vendor_codec_capa_ptr_t* p_capa = (bap_vendor_codec_capa_ptr_t*)p_codec_capa;

            // Update size of message to allocate
            capa_len = CO_ALIGN2_HI(sizeof(bap_vendor_codec_capa_t) + p_capa->capa_len + p_capa->metadata_len);
        }
    }

    // Allocate the indication message
    p_ind = (bap_capa_cli_record_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                     TASK_GAF, sizeof(bap_capa_cli_record_ind_t) + capa_len);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = BAP_CAPA_CLI_RECORD;
        p_ind->con_lid = con_lid;
        p_ind->pac_lid = pac_lid;
        p_ind->record_lid = record_lid;
        p_ind->nb_records = nb_records;

        if (nb_records != 0)
        {
            memcpy(&(p_ind->codec_id), p_codec_id, sizeof(gaf_codec_id_t));
            p_ind->capa_len = capa_len;
            p_ind->capa[capa_len - 1] = 0;

            if (bap_codec_is_lc3(p_codec_id))
            {
                // Pointer to Codec Capabilities structure for LC3
                bap_lc3_capa_ptr_t* p_capa = (bap_lc3_capa_ptr_t*)p_codec_capa;
                bap_lc3_capa_t* p_capa_ind = (bap_lc3_capa_t*)&(p_ind->capa[0]);

                p_capa_ind->chan_cnt = p_capa->chan_cnt;
                p_capa_ind->context_bf = p_capa->context_bf;
                p_capa_ind->frame_dur_bf = p_capa->frame_dur_bf;
                p_capa_ind->frame_octet_max = p_capa->frame_octet_max;
                p_capa_ind->frame_octet_min = p_capa->frame_octet_min;
                p_capa_ind->max_lc3_frame_sdu = p_capa->max_lc3_frame_sdu;
                p_capa_ind->sampling_freq_bf = p_capa->sampling_freq_bf;
                p_capa_ind->add_capa_len = p_capa->capa_len;
                p_capa_ind->add_metadata_len = p_capa->metadata_len;

                if (p_capa->capa_len != 0)
                {
                    memcpy(&(p_capa_ind->val[0]), p_capa->p_capa, p_capa->capa_len);
                }

                if (p_capa->metadata_len != 0)
                {
                    memcpy(&(p_capa_ind->val[p_capa->capa_len]), p_capa->p_metadata, p_capa->metadata_len);
                }
            }
            else
            {
                // Pointer to Codec Capabilities structure for Vendor Codec
                bap_vendor_codec_capa_ptr_t* p_capa = (bap_vendor_codec_capa_ptr_t*)p_codec_capa;
                bap_vendor_codec_capa_t* p_capa_ind = (bap_vendor_codec_capa_t*)&(p_ind->capa[0]);

                p_capa_ind->context_bf = p_capa->context_bf;
                p_capa_ind->add_capa_len = p_capa->capa_len;
                p_capa_ind->add_metadata_len = p_capa->metadata_len;

                if (p_capa->capa_len != 0)
                {
                    memcpy(&(p_capa_ind->val[0]), p_capa->p_capa, p_capa->capa_len);
                }

                if (p_capa->metadata_len != 0)
                {
                    memcpy(&(p_capa_ind->val[p_capa->capa_len]), p_capa->p_metadata, p_capa->metadata_len);
                }
            }
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_CAPA_CLI_CONTEXT) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] context_type      Context type (@see enum bap_capa_context_type)
 * @param[in] context_bf_sink   Context bit field for Sink direction
 * @param[in] context_bf_src    Context bit field for Source direction
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_cb_context(uint8_t con_lid, uint8_t context_type,
                                          uint16_t context_bf_sink, uint16_t context_bf_src)
{
    // Allocate the indication message
    bap_capa_cli_context_ind_t* p_ind
                = (bap_capa_cli_context_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                            TASK_GAF, sizeof(bap_capa_cli_context_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = BAP_CAPA_CLI_CONTEXT;
        p_ind->con_lid = con_lid;
        p_ind->context_type = context_type;
        p_ind->context_bf_sink = context_bf_sink;
        p_ind->context_bf_src = context_bf_src;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_CAPA_CLI_LOCATION) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] direction     Direction (@see enum gaf_direction)
 * @param[in] location_bf   Location bit field
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_cb_location(uint8_t con_lid, uint8_t direction, uint32_t location_bf)
{
    // Allocate the indication message
    bap_capa_cli_location_ind_t* p_ind
                = (bap_capa_cli_location_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                             TASK_GAF, sizeof(bap_capa_cli_location_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = BAP_CAPA_CLI_LOCATION;
        p_ind->con_lid = con_lid;
        p_ind->direction = direction;
        p_ind->location_bf = location_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_CAPA_CLI_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type (@see enum bap_capa_char_type)
 * @param[in] pac_lid           PAC local index for Sink/Source PAC characteristic
 * @param[in] enabled           Indicate if sending of event is enabled (!= 0) or not
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_cb_cfg(uint8_t con_lid, uint8_t char_type,
                                      uint8_t pac_lid, uint8_t enabled)
{
    // Allocate the indication message
    bap_capa_cli_cfg_ind_t* p_ind
                    = (bap_capa_cli_cfg_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                            TASK_GAF, sizeof(bap_capa_cli_cfg_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = BAP_CAPA_CLI_CFG;
        p_ind->con_lid = con_lid;
        p_ind->char_type = char_type;
        p_ind->pac_lid = pac_lid;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}
#endif //(GAF_DBG)

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_CAPA_CLI_SVC_CHANGED) message
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    bap_capa_cli_svc_changed_ind_t* p_ind
            = (bap_capa_cli_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                            TASK_GAF, sizeof(bap_capa_cli_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = BAP_CAPA_CLI_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for BAP Capabilities Client module
__STATIC const bap_capa_cli_cb_t bap_capa_cli_msg_cb = {
    .cb_cmp_evt = bap_capa_cli_msg_cb_cmp_evt,
    .cb_record = bap_capa_cli_msg_cb_record,
    .cb_context = bap_capa_cli_msg_cb_context,
    .cb_location = bap_capa_cli_msg_cb_location,
    #if (GAF_DBG)
    .cb_cfg = bap_capa_cli_msg_cb_cfg,
    #endif //(GAF_DBG)
    .cb_bond_data = bap_capa_cli_msg_cb_bond_data,
    .cb_svc_changed = bap_capa_cli_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_CAPA_CLI_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_discover_cmd_handler(bap_capa_cli_discover_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_capa_cli_discover(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_capa_cli_msg_cb_cmp_evt(BAP_CAPA_CLI_DISCOVER, status, p_cmd->con_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_CAPA_CLI_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_get_cmd_handler(bap_capa_cli_get_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_capa_cli_get(p_cmd->con_lid, p_cmd->char_type, p_cmd->pac_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_capa_cli_msg_cb_cmp_evt(BAP_CAPA_CLI_GET, status, p_cmd->con_lid, p_cmd->char_type, p_cmd->pac_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_CAPA_CLI_SET_LOCATION) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_set_location_cmd_handler(bap_capa_cli_set_location_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_capa_cli_set_location(p_cmd->con_lid, p_cmd->direction, p_cmd->location_bf);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_capa_cli_msg_cb_cmp_evt(BAP_CAPA_CLI_SET_LOCATION, status, p_cmd->con_lid, p_cmd->direction, 0);
    }
}

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_CAPA_CLI_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_get_cfg_cmd_handler(bap_capa_cli_get_cfg_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_capa_cli_get_cfg(p_cmd->con_lid, p_cmd->char_type, p_cmd->pac_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_capa_cli_msg_cb_cmp_evt(BAP_CAPA_CLI_GET_CFG, status, p_cmd->con_lid, p_cmd->char_type, p_cmd->pac_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_CAPA_CLI_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_set_cfg_cmd_handler(bap_capa_cli_set_cfg_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_capa_cli_set_cfg(p_cmd->con_lid, p_cmd->char_type,
                                           p_cmd->pac_lid, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_capa_cli_msg_cb_cmp_evt(BAP_CAPA_CLI_SET_CFG, status, p_cmd->con_lid, p_cmd->char_type, p_cmd->pac_lid);
    }
}
#endif //(GAF_DBG)

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    bap_capa_cli_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_CAPA_CLI_RESTORE_BOND_DATA) message
 *
 * @param[in] src_id            Message source task identifier
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_restore_bond_data_req_handler(bap_capa_cli_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = bap_capa_cli_restore_bond_data(p_req->con_lid, (bap_capa_cli_pacs_t*)&p_req->pacs_info);

    // Send the response
    bap_capa_cli_msg_rsp_send(BAP_CAPA_CLI_RESTORE_BOND_DATA, status, bap_msg_task_id, p_req->con_lid);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 *
 * @param[in] p_req         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response
    bap_capa_cli_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, bap_msg_task_id, 0);
}

/*
 * HANDLERS
 ****************************************************************************************
 */

__STATIC void bap_capa_cli_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (BAP_CAPA_CLI_DISCOVER):
            {
                bap_capa_cli_msg_discover_cmd_handler((bap_capa_cli_discover_cmd_t const*)p_cmd);
            } break;

            case (BAP_CAPA_CLI_GET):
            {
                bap_capa_cli_msg_get_cmd_handler((bap_capa_cli_get_cmd_t const*)p_cmd);
            } break;

            #if (GAF_DBG)
            case (BAP_CAPA_CLI_GET_CFG):
            {
                bap_capa_cli_msg_get_cfg_cmd_handler((bap_capa_cli_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (BAP_CAPA_CLI_SET_CFG):
            {
                bap_capa_cli_msg_set_cfg_cmd_handler((bap_capa_cli_set_cfg_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_DBG)

            case (BAP_CAPA_CLI_SET_LOCATION):
            {
                bap_capa_cli_msg_set_location_cmd_handler((bap_capa_cli_set_location_cmd_t const*)p_cmd);
            } break;

            default:
            {
                bap_capa_cli_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void bap_capa_cli_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_req->req_code)
        {
            case (BAP_CAPA_CLI_RESTORE_BOND_DATA):
            {
                bap_capa_cli_msg_restore_bond_data_req_handler((bap_capa_cli_restore_bond_data_req_t const*)p_req);
            } break;

            default:
            {
                bap_capa_cli_msg_dflt_req_handler(p_req);
            } break;
        }
    }
    else
    {
        gaf_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, GAF_RSP, src_id);
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_capa_cli_msg_cbs =
{
    .cb_init = NULL,
    .cb_req_msg_handler = bap_capa_cli_msg_req_handler,
    .cb_cmd_msg_handler = bap_capa_cli_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * @brief Get message interface for BAP Capabilities Client block
 *
 * @return Pointer to message interface structure
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_capa_cli_msg_get_itf(void)
{
    return (&bap_capa_cli_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Get set of callback functions for BAP Capabilities Client block
 *
 * @return Pointer to set of callback functions
 ****************************************************************************************
 */
const bap_capa_cli_cb_t* bap_capa_cli_msg_get_cb(void)
{
    return (&bap_capa_cli_msg_cb);
}

#endif //(GAF_API_MSG && GAF_BAP_CAPA_CLI)

/// @} BAP_CAPA_CLI_MSG
