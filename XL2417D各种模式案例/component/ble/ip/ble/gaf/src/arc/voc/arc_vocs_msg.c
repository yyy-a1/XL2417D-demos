/**
 ****************************************************************************************
 *
 * @file arc_vocs_msg.c
 *
 * @brief Audio Rendering Control - API Messages Handling (Volume Offset Control Server)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_VOCS_MSG Audio Rendering Control - API Messages Handling (Volume Offset Control Server)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ARC_VOCS)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "arc_vocs_msg.h"       // Audio Rendering Control Message Definitions (Volume Offset Control Server)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t arc_vocs_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Volume Offset Control Service - Server role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] output_lid        Output local index
 * @param[in] param             Additional parameter
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t output_lid,
                                    uint8_t param, ke_task_id_t src_id)
{
    // Allocate the response message
    arc_vocs_rsp_t* p_rsp = (arc_vocs_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                          TASK_GAF, sizeof(arc_vocs_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->output_lid = output_lid;
        p_rsp->u.value = param;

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
 * @brief Send a GAF_IND(ARC_VOCS_OFFSET) message
 *
 * @param[in] output_lid    Output local index
 * @param[in] offset        Offset value
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_cb_offset(uint8_t output_lid, int16_t offset)
{
    // Allocate the indication message
    arc_vocs_offset_ind_t* p_ind
                = (arc_vocs_offset_ind_t*)ke_msg_alloc(GAF_IND, arc_vocs_msg_task_id,
                                                      TASK_GAF, sizeof(arc_vocs_offset_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VOCS_OFFSET;
        p_ind->output_lid = output_lid;
        p_ind->offset = offset;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ARC_VOCS_SET_DESCRIPTION) message
 *
 * @param[in] output_lid    Output local index
 * @param[in] con_lid       Connection local index
 * @param[in] desc_len      Audio output description length
 * @param[in] p_desc        Pointer to audio output description value
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_cb_description(uint8_t output_lid, uint8_t con_lid,
                                          uint8_t desc_len, uint8_t* p_desc)
{
    // Size of message to allocated
    uint16_t size = sizeof(arc_vocs_set_description_req_ind_t) + desc_len;
    // Allocate the request indication message
    arc_vocs_set_description_req_ind_t* p_req_ind
            = (arc_vocs_set_description_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, arc_vocs_msg_task_id,
                                                                TASK_GAF, size);

    if (p_req_ind != NULL)
    {
        p_req_ind->req_ind_code = ARC_VOCS_SET_DESCRIPTION_RI;
        p_req_ind->output_lid = output_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->desc_len = desc_len;
        memcpy(&p_req_ind->desc[0], p_desc, desc_len);

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ARC_VOCS_SET_LOCATION) message
 *
 * @param[in] output_lid    Output local index
 * @param[in] con_lid       Connection local index
 * @param[in] location      Audio location
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_cb_location(uint8_t output_lid, uint8_t con_lid, uint8_t location)
{
    // Allocate the request indication message
    arc_vocs_set_location_req_ind_t* p_req_ind
            = (arc_vocs_set_location_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, arc_vocs_msg_task_id,
                                                             TASK_GAF,
                                                             sizeof(arc_vocs_set_location_req_ind_t));

    if (p_req_ind != NULL)
    {
        p_req_ind->req_ind_code = ARC_VOCS_SET_LOCATION;
        p_req_ind->output_lid = output_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->location = location;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_VOCS_BOND_DATA) message
 *
 * @param[in] output_lid    Output local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_cb_bond_data(uint8_t output_lid, uint8_t con_lid, uint8_t cli_cfg_bf)
{
    // Allocate the indication message
    arc_vocs_cfg_ind_t* p_ind
                    = (arc_vocs_cfg_ind_t*)ke_msg_alloc(GAF_IND, arc_vocs_msg_task_id,
                                                       TASK_GAF, sizeof(arc_vocs_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VOCS_BOND_DATA;
        p_ind->output_lid = output_lid;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * CALLBACK FUNCTIONS SET
 ****************************************************************************************
 */

/// Set of callback functions for Volume Offset Control Server
__STATIC const arc_vocs_cb_t arc_vocs_msg_cb = {
    .cb_bond_data = arc_vocs_msg_cb_bond_data,
    .cb_offset = arc_vocs_msg_cb_offset,
    .cb_description = arc_vocs_msg_cb_description,
    .cb_location = arc_vocs_msg_cb_location,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VOCS_ADD) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_add_req_handler(arc_vocs_add_req_t const* p_req)
{
    // Output local index
    uint8_t output_lid;
    // Status
    uint16_t status = arc_vocs_add(p_req->desc_max_len, p_req->cfg_bf, p_req->nb_att_rsvd, &output_lid);

    // Send a response message
    arc_vocs_msg_rsp_send(p_req->req_code, status, output_lid, 0, arc_vocs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VOCS_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_restore_bond_data_req_handler(arc_vocs_restore_bond_data_req_t const* p_req)
{
    uint16_t status = arc_vocs_restore_bond_data(p_req->output_lid, p_req->con_lid, p_req->cli_cfg_bf,
                                        p_req->evt_cfg_bf);

    // Send a response message
    arc_vocs_msg_rsp_send(p_req->req_code, status, p_req->output_lid, p_req->con_lid,
                          arc_vocs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VOCS_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Request source task identifier
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_configure_req_handler(arc_vocs_configure_req_t const* p_req,
                                                 ke_task_id_t const src_id)
{
    // Status
    uint16_t status = arc_vocs_configure(&arc_vocs_msg_cb, p_req->nb_outputs, p_req->pref_mtu);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        arc_vocs_msg_task_id = src_id;
    }

    // Send a response message
    arc_vocs_msg_rsp_send(p_req->req_code, status, 0, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VOCS_ENABLE) message
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_enable_req_handler(void)
{
    uint16_t status = arc_vocs_enable();

    // Send a response message
    arc_vocs_msg_rsp_send(ARC_VOCS_ENABLE, status, 0, 0, arc_vocs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VOCS_SET) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_set_req_handler(arc_vocs_set_req_t const* p_req)
{
    uint16_t status = arc_vocs_set(p_req->output_lid, p_req->set_type, p_req->u.val);

    // Send a response message
    arc_vocs_msg_rsp_send(p_req->req_code, status, p_req->output_lid, p_req->set_type,
                          arc_vocs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VOCS_SET_DESCRIPTION) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_set_description_req_handler(arc_vocs_set_description_req_t const* p_req)
{
    uint16_t status = arc_vocs_set_description(p_req->output_lid, p_req->desc_len,
                                               (uint8_t*)&p_req->desc[0]);

    // Send a response message
    arc_vocs_msg_rsp_send(p_req->req_code, status, p_req->output_lid, 0,
                          arc_vocs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Volume Offset Control Server)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send a response message
    arc_vocs_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0, arc_vocs_msg_task_id);
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ARC_VOCS_SET_DESCRIPTION) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_set_description_cfm_handler(arc_vocs_set_description_cfm_t const* p_cfm)
{
    arc_vocs_cfm_set_description(p_cfm->status, p_cfm->output_lid, p_cfm->desc_len, (uint8_t*)&p_cfm->desc[0]);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ARC_VOCS_SET_LOCATION) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_set_location_cfm_handler(arc_vocs_set_location_cfm_t const* p_cfm)
{
    arc_vocs_cfm_set_location(p_cfm->status, p_cfm->output_lid, p_cfm->location);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message (Volume Offset Control Server)
 *
 * @param[in] p_cfm         Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void arc_vocs_msg_dflt_cfm_handler(gaf_cfm_t const* p_cfm)
{
}

__STATIC void arc_vocs_msg_init(uint8_t init_type)
{
    arc_vocs_msg_task_id = KE_TASK_INVALID;
}

__STATIC void arc_vocs_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ARC_VOCS_CONFIGURE)
    {
        arc_vocs_msg_configure_req_handler((arc_vocs_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (arc_vocs_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ARC_VOCS_ADD):
                {
                    arc_vocs_msg_add_req_handler((arc_vocs_add_req_t const*)p_req);
                } break;

                case (ARC_VOCS_ENABLE):
                {
                    arc_vocs_msg_enable_req_handler();
                } break;

                case (ARC_VOCS_RESTORE_BOND_DATA):
                {
                    arc_vocs_msg_restore_bond_data_req_handler((arc_vocs_restore_bond_data_req_t const*)p_req);
                } break;

                case (ARC_VOCS_SET):
                {
                    arc_vocs_msg_set_req_handler((arc_vocs_set_req_t const*)p_req);
                } break;

                case (ARC_VOCS_SET_DESCRIPTION):
                {
                    arc_vocs_msg_set_description_req_handler((arc_vocs_set_description_req_t const*)p_req);
                } break;

                default:
                {
                    arc_vocs_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            arc_vocs_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, 0, src_id);
        }
    }
}

__STATIC void arc_vocs_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    switch (p_cfm->req_ind_code)
    {
        case (ARC_VOCS_SET_DESCRIPTION_RI):
        {
            arc_vocs_msg_set_description_cfm_handler((arc_vocs_set_description_cfm_t const*)p_cfm);
        } break;

        case (ARC_VOCS_SET_LOCATION):
        {
            arc_vocs_msg_set_location_cfm_handler((arc_vocs_set_location_cfm_t const*)p_cfm);
        } break;

        default:
        {
            arc_vocs_msg_dflt_cfm_handler(p_cfm);
        } break;
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t arc_vocs_msg_cbs =
{
    .cb_init           = arc_vocs_msg_init,
    .cb_req_msg_handler = arc_vocs_msg_req_handler,
    .cb_cmd_msg_handler = NULL,
    .cb_cfm_msg_handler = arc_vocs_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* arc_vocs_msg_itf_get(void)
{
    return &(arc_vocs_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ARC_VOCS)

/// @} ARC_VOCS_MSG
