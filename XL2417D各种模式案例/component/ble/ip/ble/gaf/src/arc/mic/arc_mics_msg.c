/**
 ****************************************************************************************
 *
 * @file arc_mics_msg.c
 *
 * @brief Audio Rendering Control - Microphone Control Server - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_MICS_MSG Audio Rendering Control - Microphone Control Server - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ARC_MICS)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "arc_mics_msg.h"       // Audio Rendering Control Message Definitions (Microphone Control Server)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t arc_mics_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Microphone Control Service - Server role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void arc_mics_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t con_lid,
                                    ke_task_id_t src_id)
{
    // Allocate the response message
    arc_mics_rsp_t* p_rsp = (arc_mics_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                          TASK_GAF, sizeof(arc_mics_rsp_t));

    if (p_rsp != NULL)
    {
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
 * @brief Send a GAF_IND(ARC_MICS_MUTE) message
 *
 * @param[in] mute             Mute value
 ****************************************************************************************
 */
__STATIC void arc_mics_msg_cb_mute(uint8_t mute)
{
    // Allocate the indication message
    arc_mics_mute_ind_t* p_ind
                    = (arc_mics_mute_ind_t*)ke_msg_alloc(GAF_IND, arc_mics_msg_task_id,
                                                         TASK_GAF, sizeof(arc_mics_mute_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_MICS_MUTE;
        p_ind->mute = mute;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_MICS_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client characteristic configuration bit field
 ****************************************************************************************
 */
__STATIC void arc_mics_msg_cb_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf)
{
    // Allocate the indication message
    arc_mics_cfg_ind_t* p_ind
                    = (arc_mics_cfg_ind_t*)ke_msg_alloc(GAF_IND, arc_mics_msg_task_id,
                                                       TASK_GAF, sizeof(arc_mics_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_MICS_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Microphone Control Server
__STATIC const arc_mics_cb_t arc_mics_msg_cb = {
    .cb_mute = arc_mics_msg_cb_mute,
    .cb_bond_data = arc_mics_msg_cb_bond_data,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_MICS_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void arc_mics_msg_configure_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Status
    uint16_t status = arc_mics_configure(&arc_mics_msg_cb);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        arc_mics_msg_task_id = src_id;
    }

    // Send the response message
    arc_mics_msg_rsp_send(p_req->req_code, status, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_MICS_ENABLE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_mics_msg_enable_req_handler(arc_mics_enable_req_t const*p_req)
{
    uint16_t status = arc_mics_enable(p_req->nb_att_rsvd);

    // Send the response message
    arc_mics_msg_rsp_send(p_req->req_code, status, 0, arc_mics_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_MICS_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_mics_msg_restore_bond_data_req_handler(arc_mics_restore_bond_data_req_t const* p_req)
{
    uint16_t status = arc_mics_restore_bond_data(p_req->con_lid, p_req->cli_cfg_bf, p_req->evt_cfg_bf);

    // Send the response message
    arc_mics_msg_rsp_send(p_req->req_code, status, p_req->con_lid, arc_mics_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_MICS_SET_MUTE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_mics_msg_set_mute_req_handler(arc_mics_set_mute_req_t const* p_req)
{
    uint16_t status = arc_mics_set_mute(p_req->mute);

    // Send the response message
    arc_mics_msg_rsp_send(p_req->req_code, status, 0, arc_mics_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Microphone Control Server)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_mics_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    arc_mics_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, arc_mics_msg_task_id);
}
/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

__STATIC void arc_mics_msg_init(uint8_t init_type)
{
    arc_mics_msg_task_id = KE_TASK_INVALID;
}

__STATIC void arc_mics_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ARC_MICS_CONFIGURE)
    {
        arc_mics_msg_configure_req_handler(p_req, src_id);
    }
    else
    {
        if (arc_mics_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ARC_MICS_ENABLE):
                {
                    arc_mics_msg_enable_req_handler((arc_mics_enable_req_t const*)p_req);
                } break;

                case (ARC_MICS_RESTORE_BOND_DATA):
                {
                    arc_mics_msg_restore_bond_data_req_handler((arc_mics_restore_bond_data_req_t const*)p_req);
                } break;

                case (ARC_MICS_SET_MUTE):
                {
                    arc_mics_msg_set_mute_req_handler((arc_mics_set_mute_req_t const*)p_req);
                } break;

                default:
                {
                    arc_mics_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            arc_mics_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t arc_mics_msg_cbs =
{
    .cb_init           = arc_mics_msg_init,
    .cb_req_msg_handler = arc_mics_msg_req_handler,
    .cb_cmd_msg_handler = NULL,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* arc_mics_msg_itf_get(void)
{
    return &(arc_mics_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ARC_MICS)

/// @} ARC_MICS_MSG
