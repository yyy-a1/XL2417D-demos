/**
 ****************************************************************************************
 *
 * @file arc_vcs_msg.c
 *
 * @brief Audio Rendering Control - Volume Control Server - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_VCS_MSG Audio Rendering Control - Volume Control Server - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_vcs_msg.h"        // Message API Definitions for Volume Control Server

#if (GAF_API_MSG && GAF_ARC_VCS)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t arc_vcs_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Volume Control Service - Server role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] param             Additional parameter
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t param,
                                   ke_task_id_t src_id)
{
    // Allocate the response message
    arc_vcs_rsp_t* p_rsp = (arc_vcs_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                        TASK_GAF, sizeof(arc_vcs_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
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
 * @brief Send a GAF_IND(ARC_VCS_VOLUME) message
 *
 * @param[in] volume            Volume Setting
 * @param[in] mute              Mute
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_cb_volume(uint8_t volume, uint8_t mute)
{
    // Allocate the indication message
    arc_vcs_volume_ind_t* p_ind
                    = (arc_vcs_volume_ind_t*)ke_msg_alloc(GAF_IND, arc_vcs_msg_task_id,
                                                          TASK_GAF, sizeof(arc_vcs_volume_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VCS_VOLUME;
        p_ind->volume = volume;
        p_ind->mute = mute;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_VCS_FLAGS) message
 *
 * @param[in] flags         Volume Flags value
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_cb_flags(uint8_t flags)
{
    // Allocate the indication message
    arc_vcs_flags_ind_t* p_ind
                    = (arc_vcs_flags_ind_t*)ke_msg_alloc(GAF_IND, arc_vcs_msg_task_id,
                                                         TASK_GAF, sizeof(arc_vcs_flags_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VCS_FLAGS;
        p_ind->flags = flags;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_VCS_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client characteristic configuration bit field
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_cb_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf)
{
    // Allocate the indication message
    arc_vcs_cfg_ind_t* p_ind
                    = (arc_vcs_cfg_ind_t*)ke_msg_alloc(GAF_IND, arc_vcs_msg_task_id,
                                                       TASK_GAF, sizeof(arc_vcs_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VCS_BOND_DATA;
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

/// Set of callback functions for Volume Control Server
__STATIC const arc_vcs_cb_t arc_vcs_msg_cb = {
    .cb_volume = arc_vcs_msg_cb_volume,
    .cb_flags = arc_vcs_msg_cb_flags,
    .cb_bond_data = arc_vcs_msg_cb_bond_data,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VCS_CONFIGURE) message
 *
 * @param[in] p_req             Pointer to request parameters
 * @param[in] src_id            Message source task identifier
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_configure_req_handler(arc_vcs_configure_req_t const* p_req,
                                                ke_task_id_t const src_id)
{
    // Status
    uint16_t status = arc_vcs_configure(&arc_vcs_msg_cb, p_req->step_size, p_req->flags);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        arc_vcs_msg_task_id = src_id;
    }

    // Send the response message
    arc_vcs_msg_rsp_send(p_req->req_code, status, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VCS_ENABLE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_enable_req_handler(arc_vcs_enable_req_t const* p_req)
{
    uint16_t status = arc_vcs_enable();

    // Send the response message
    arc_vcs_msg_rsp_send(p_req->req_code, status, 0, arc_vcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VCS_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_restore_bond_data_req_handler(arc_vcs_restore_bond_data_req_t const* p_req)
{
    uint16_t status = arc_vcs_restore_bond_data(p_req->con_lid, p_req->cli_cfg_bf, p_req->evt_cfg_bf);

    // Send the response message
    arc_vcs_msg_rsp_send(p_req->req_code, status, p_req->con_lid, arc_vcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VCS_CONTROL) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_control_req_handler(arc_vcs_control_req_t const* p_req)
{
    uint16_t status = arc_vcs_control(p_req->opcode, p_req->volume);

    // Send the response message
    arc_vcs_msg_rsp_send(p_req->req_code, status, p_req->opcode, arc_vcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Volume Control Client)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vcs_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    arc_vcs_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, arc_vcs_msg_task_id);
}

__STATIC void arc_vcs_msg_init(uint8_t init_type)
{
    arc_vcs_msg_task_id = KE_TASK_INVALID;
}

__STATIC void arc_vcs_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ARC_VCS_CONFIGURE)
    {
        arc_vcs_msg_configure_req_handler((arc_vcs_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (arc_vcs_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ARC_VCS_ENABLE):
                {
                    arc_vcs_msg_enable_req_handler((arc_vcs_enable_req_t const*)p_req);
                } break;

                case (ARC_VCS_RESTORE_BOND_DATA):
                {
                    arc_vcs_msg_restore_bond_data_req_handler((arc_vcs_restore_bond_data_req_t const*)p_req);
                } break;

                case (ARC_VCS_CONTROL):
                {
                    arc_vcs_msg_control_req_handler((arc_vcs_control_req_t const*)p_req);
                } break;

                default:
                {
                    arc_vcs_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            arc_vcs_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t arc_vcs_msg_cbs =
{
    .cb_init           = arc_vcs_msg_init,
    .cb_req_msg_handler = arc_vcs_msg_req_handler,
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
const gaf_msg_cbs_t* arc_vcs_msg_itf_get(void)
{
    return &(arc_vcs_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ARC_VCS)

/// @} ARC_VCS_MSG
