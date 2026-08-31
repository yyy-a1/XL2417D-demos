/**
 ****************************************************************************************
 *
 * @file bap_capa_srv_msg.c
 *
 * @brief Basic Audio Profile - API Messages Handling (Capabilities Server)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA_SRV_MSG Basic Audio Profile - API Messages Handling (Capabilities Server)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"                 // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_BAP_CAPA_SRV)

#include "gaf_msg_int.h"             // Generic Audio Framework API Message Internal Definitions
#include "bap_capa_srv_msg.h"        // BAP Capabilities Server Message Definitions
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
 * @param[in] param_1           First parameter
 * @param[in] param_2           Second parameter
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t param_1, uint8_t param_2)
{
    // Allocate the response message
    bap_capa_srv_rsp_t* p_rsp = (bap_capa_srv_rsp_t*)ke_msg_alloc(GAF_RSP, bap_msg_task_id,
                                                                  TASK_GAF, sizeof(bap_capa_srv_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->u1.param = param_1;
        p_rsp->u2.param = param_2;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Check length of received GAF_REQ(BAP_CAPA_SRV_SET_RECORD) message
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_msg_check_length(const gaf_codec_id_t* p_codec_id, uint16_t length, const void* p_capa)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    do
    {
        if (bap_codec_is_lc3(p_codec_id))
        {
            // Cast provided pointer
            bap_lc3_capa_t* p_lc3_capa = (bap_lc3_capa_t*)p_capa;

            if (length < (sizeof(bap_lc3_capa_t) + p_lc3_capa->add_capa_len + p_lc3_capa->add_metadata_len))
            {
                break;
            }
        }
        else
        {
            // Cast provided pointer
            bap_vendor_codec_capa_t* p_vendor_capa = (bap_vendor_codec_capa_t*)p_capa;

            if (length < (sizeof(bap_vendor_codec_capa_t) + p_vendor_capa->add_capa_len
                                                          + p_vendor_capa->add_metadata_len))
            {
                break;
            }
        }

        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_CAPA_SRV_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client configuration bit field
 * @param[in] pac_cli_cfg_bf    Client configuration bit field for Sink/Source PAC characteristics
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_cb_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint16_t pac_cli_cfg_bf)
{
    // Allocate the indication message
    bap_capa_srv_bond_data_ind_t* p_ind
                    = (bap_capa_srv_bond_data_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                  TASK_GAF, sizeof(bap_capa_srv_bond_data_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_CAPA_SRV_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;
        p_ind->pac_cli_cfg_bf = pac_cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_CAPA_SRV_LOCATION) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] direction         Direction (@see enum gaf_direction)
 * @param[in] location_bf       Location bit field
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_cb_location(uint8_t con_lid, uint8_t direction, uint32_t location_bf)
{
    // Allocate the indication message
    bap_capa_srv_location_ind_t* p_ind
                    = (bap_capa_srv_location_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                 TASK_GAF, sizeof(bap_capa_srv_location_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_CAPA_SRV_LOCATION;
        p_ind->con_lid = con_lid;
        p_ind->direction = direction;
        p_ind->location_bf = location_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for BAP Capabilities Server module
__STATIC const bap_capa_srv_cb_t bap_capa_srv_msg_cb = {
    .cb_bond_data = bap_capa_srv_msg_cb_bond_data,
    .cb_location = bap_capa_srv_msg_cb_location,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_CAPA_SRV_SET_RECORD) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_set_record_req_handler(bap_capa_srv_set_record_req_t const* p_req)
{
    // Pointer to Codec Capabilities structure
    void* p_codec_capa = NULL;
    // Status
    uint16_t status = bap_capa_srv_msg_check_length(&p_req->codec_id, p_req->capa_len, &p_req->capa[0]);

    if (status == GAF_ERR_NO_ERROR)
    {
        p_codec_capa = ke_malloc(CO_ALIGN4_HI(p_req->capa_len), KE_MEM_KE_MSG);

        if (p_codec_capa != NULL)
        {
            // Copy the provided information
            memcpy(p_codec_capa, &p_req->capa[0], p_req->capa_len);

            status = bap_capa_srv_set_record(p_req->pac_lid, p_req->record_id, (gaf_codec_id_t*)&p_req->codec_id,
                                             p_codec_capa);

            if (status != GAF_ERR_NO_ERROR)
            {
                ke_free(p_codec_capa);
            }
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }
    }

    // Send the response
    bap_capa_srv_msg_rsp_send(BAP_CAPA_SRV_SET_RECORD, status, p_req->record_id, p_req->pac_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_CAPA_SRV_REMOVE_RECORD) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_remove_record_req_handler(bap_capa_srv_remove_record_req_t const* p_req)
{
    // Status
    uint16_t status = bap_capa_srv_remove_record(p_req->record_id);

    // Send the response
    bap_capa_srv_msg_rsp_send(BAP_CAPA_SRV_REMOVE_RECORD, status, p_req->record_id, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_CAPA_SRV_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_restore_bond_data_req_handler(bap_capa_srv_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = bap_capa_srv_restore_bond_data(p_req->con_lid, p_req->cli_cfg_bf, p_req->pac_cli_cfg_bf,
                                                     p_req->evt_bf, p_req->pac_evt_bf, p_req->context_bf_sink,
                                                     p_req->context_bf_src);

    // Send the response
    bap_capa_srv_msg_rsp_send(BAP_CAPA_SRV_RESTORE_BOND_DATA, status, p_req->con_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_CAPA_SRV_SET_CONTEXT) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_set_context_req_handler(bap_capa_srv_set_context_req_t const* p_req)
{
    // Status
    uint16_t status = bap_capa_srv_set_context(p_req->context_type, p_req->con_lid,
                                               p_req->context_bf_sink, p_req->context_bf_src);

    // Send the response
    bap_capa_srv_msg_rsp_send(BAP_CAPA_SRV_SET_CONTEXT, status, p_req->con_lid, p_req->context_type);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_CAPA_SRV_SET_LOCATION) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_set_location_req_handler(bap_capa_srv_set_location_req_t const* p_req)
{
    // Status
    uint16_t status = bap_capa_srv_set_location(p_req->direction, p_req->location_bf);

    // Send the response
    bap_capa_srv_msg_rsp_send(BAP_CAPA_SRV_SET_LOCATION, status, p_req->direction, 0);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (BAP Capabilities Server)
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    bap_capa_srv_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0);
}

/*
 * HANDLERS
 ****************************************************************************************
 */

__STATIC void bap_capa_srv_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_req->req_code)
        {
            case (BAP_CAPA_SRV_SET_RECORD):
            {
                bap_capa_srv_msg_set_record_req_handler((bap_capa_srv_set_record_req_t const*)p_req);
            } break;

            case (BAP_CAPA_SRV_REMOVE_RECORD):
            {
                bap_capa_srv_msg_remove_record_req_handler((bap_capa_srv_remove_record_req_t const*)p_req);
            } break;

            case (BAP_CAPA_SRV_RESTORE_BOND_DATA):
            {
                bap_capa_srv_msg_restore_bond_data_req_handler((bap_capa_srv_restore_bond_data_req_t const*)p_req);
            } break;

            case (BAP_CAPA_SRV_SET_CONTEXT):
            {
                bap_capa_srv_msg_set_context_req_handler((bap_capa_srv_set_context_req_t const*)p_req);
            } break;

            case (BAP_CAPA_SRV_SET_LOCATION):
            {
                bap_capa_srv_msg_set_location_req_handler((bap_capa_srv_set_location_req_t const*)p_req);
            } break;

            default:
            {
                bap_capa_srv_msg_dflt_req_handler(p_req);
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
__STATIC const gaf_msg_cbs_t bap_capa_srv_msg_cbs =
{
    .cb_init = NULL,
    .cb_req_msg_handler = bap_capa_srv_msg_req_handler,
    .cb_cmd_msg_handler = NULL,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * @brief Get message interface for BAP Capabilities Server block
 *
 * @return Pointer to message interface structure
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_capa_srv_msg_get_itf(void)
{
    return (&bap_capa_srv_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Get set of callback functions for BAP Capabilities Server block
 *
 * @return Pointer to set of callback functions
 ****************************************************************************************
 */
const bap_capa_srv_cb_t* bap_capa_srv_msg_get_cb(void)
{
    return (&bap_capa_srv_msg_cb);
}

#endif //(GAF_API_MSG && GAF_BAP_CAPA_SRV)

/// @} BAP_CAPA_SRV_MSG
