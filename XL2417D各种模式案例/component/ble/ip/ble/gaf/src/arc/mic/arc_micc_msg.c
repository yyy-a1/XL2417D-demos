/**
 ****************************************************************************************
 *
 * @file arc_micc_msg.c
 *
 * @brief Audio Rendering Control - API Messages Handling (Microphone Control Client)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_MICC_MSG Audio Rendering Control - API Messages Handling (Microphone Control Client)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ARC_MICC)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "arc_micc_msg.h"       // Audio Rendering Control Message Definitions (Microphone Control Client)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t arc_micc_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Microphone Control Service Client role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 * @param[in] src_id            Source ID
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t con_lid,
                                    ke_task_id_t src_id)
{
    // Allocate the response message
    arc_micc_rsp_t* p_rsp = (arc_micc_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                          TASK_GAF, sizeof(arc_micc_rsp_t));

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
 * @brief Send a GAF_CMP_EVT message
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid)
{
    // Allocate the command complete event message
    arc_micc_cmp_evt_t* p_cmp_evt
                = (arc_micc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, arc_micc_msg_task_id,
                                                    TASK_GAF, sizeof(arc_micc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_MICC_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_svc_info        Pointer to service description
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_cb_bond_data(uint8_t con_lid, arc_micc_mics_t* p_mics_info)
{
    // Allocate the indication message
    arc_micc_bond_data_ind_t* p_ind
                    = (arc_micc_bond_data_ind_t*)ke_msg_alloc(GAF_IND, arc_micc_msg_task_id,
                                                          TASK_GAF, sizeof(arc_micc_bond_data_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_MICC_BOND_DATA;
        p_ind->con_lid = con_lid;
        memcpy(&p_ind->mics_info, p_mics_info, sizeof(arc_micc_mics_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_MICC_MUTE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] mute              Mute value
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_cb_mute(uint8_t con_lid, uint8_t mute)
{
    // Allocate the indication message
    arc_micc_mute_ind_t* p_ind
                    = (arc_micc_mute_ind_t*)ke_msg_alloc(GAF_IND, arc_micc_msg_task_id,
                                                         TASK_GAF, sizeof(arc_micc_mute_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_MICC_MUTE;
        p_ind->con_lid = con_lid;
        p_ind->mute = mute;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_MICC_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] enabled           Indicate if sending of notifications is enabled for the indicated
 * characteristic
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_cb_cfg(uint8_t con_lid, uint8_t enabled)
{
    // Allocate the indication message
    arc_micc_cfg_ind_t* p_ind
                    = (arc_micc_cfg_ind_t*)ke_msg_alloc(GAF_IND, arc_micc_msg_task_id,
                                                        TASK_GAF, sizeof(arc_micc_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_MICC_CFG;
        p_ind->con_lid = con_lid;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

#if (GAF_ARC_AICC)
/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_MICC_INCLUDED_SVC) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] shdl              Start handle
 * @param[in] ehdl              End handle
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_cb_included_svc(uint8_t con_lid, uint16_t shdl, uint16_t ehdl)
{
    // Allocate the indication message
    arc_micc_included_svc_ind_t* p_ind
                    = (arc_micc_included_svc_ind_t*)ke_msg_alloc(GAF_IND, arc_micc_msg_task_id,
                                                              TASK_GAF, sizeof(arc_micc_included_svc_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_MICC_INCLUDED_SVC;
        p_ind->con_lid = con_lid;
        p_ind->shdl = shdl;
        p_ind->ehdl = ehdl;

        // Send the message
        ke_msg_send(p_ind);
    }
}
#endif //(GAF_ARC_AICC)

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_MICC_SVC_CHANGED) message
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    arc_micc_svc_changed_ind_t* p_ind
                    = (arc_micc_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, arc_micc_msg_task_id,
                                                                TASK_GAF, sizeof(arc_micc_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_MICC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Microphone Control Client
__STATIC const arc_micc_cb_t arc_micc_msg_cb = {
    .cb_cmp_evt = arc_micc_msg_cb_cmp_evt,
    .cb_mute = arc_micc_msg_cb_mute,
    .cb_cfg = arc_micc_msg_cb_cfg,
    .cb_bond_data = arc_micc_msg_cb_bond_data,
    #if (GAF_ARC_AICC)
    .cb_included_svc = arc_micc_msg_cb_included_svc,
    #else
    .cb_included_svc = NULL,
    #endif //(GAF_ARC_AICC)
    .cb_svc_changed = arc_micc_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_MICC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_discover_cmd_handler(arc_micc_discover_cmd_t const* p_cmd)
{
    uint16_t status = arc_micc_discover(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_micc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_MICC_SET_MUTE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_set_mute_cmd_handler(arc_micc_set_mute_cmd_t const* p_cmd)
{
    uint16_t status = arc_micc_set_mute(p_cmd->con_lid, p_cmd->mute);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_micc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_MICC_GET_MUTE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_get_mute_cmd_handler(arc_micc_get_mute_cmd_t const* p_cmd)
{
    uint16_t status = arc_micc_get_mute(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_micc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_MICC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_get_cfg_cmd_handler(arc_micc_get_cfg_cmd_t const* p_cmd)
{
    uint16_t status = arc_micc_get_cfg(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_micc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_MICC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_set_cfg_cmd_handler(arc_micc_set_cfg_cmd_t const* p_cmd)
{
    uint16_t status = arc_micc_set_cfg(p_cmd->con_lid, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_micc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Microphone Control Client)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    arc_micc_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VCC_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_configure_req_handler(arc_micc_configure_req_t const* p_req,
                                                 ke_task_id_t const src_id)
{
    // Status
    uint16_t status = arc_micc_configure(&arc_micc_msg_cb);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        arc_micc_msg_task_id = src_id;
    }

    // Send the response message
    arc_micc_msg_rsp_send(p_req->req_code, status, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_MICC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_restore_bond_data_req_handler(arc_micc_restore_bond_data_req_t const* p_req)
{
    uint16_t status = arc_micc_restore_bond_data(p_req->con_lid, (arc_micc_mics_t*)&p_req->mics_info);

    // Send the response message
    arc_micc_msg_rsp_send(p_req->req_code, status,
                          p_req->con_lid, arc_micc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Volume Control Client)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_micc_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    arc_micc_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, arc_micc_msg_task_id);
}

__STATIC void arc_micc_msg_init(uint8_t init_type)
{
    arc_micc_msg_task_id = KE_TASK_INVALID;
}

__STATIC void arc_micc_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (arc_micc_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ARC_MICC_DISCOVER):
            {
                arc_micc_msg_discover_cmd_handler((arc_micc_discover_cmd_t const*)p_cmd);
            } break;

            case (ARC_MICC_SET_MUTE):
            {
                arc_micc_msg_set_mute_cmd_handler((arc_micc_set_mute_cmd_t const*)p_cmd);
            } break;

            case (ARC_MICC_GET_MUTE):
            {
                arc_micc_msg_get_mute_cmd_handler((arc_micc_get_mute_cmd_t const*)p_cmd);
            } break;

            case (ARC_MICC_GET_CFG):
            {
                arc_micc_msg_get_cfg_cmd_handler((arc_micc_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (ARC_MICC_SET_CFG):
            {
                arc_micc_msg_set_cfg_cmd_handler((arc_micc_set_cfg_cmd_t const*)p_cmd);
            } break;

            default:
            {
                arc_micc_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void arc_micc_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ARC_MICC_CONFIGURE)
    {
        arc_micc_msg_configure_req_handler((arc_micc_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (arc_micc_msg_task_id != KE_TASK_INVALID)
        {
            if (p_req->req_code == ARC_MICC_RESTORE_BOND_DATA)
            {
                arc_micc_msg_restore_bond_data_req_handler((arc_micc_restore_bond_data_req_t const*)p_req);
            }
            else
            {
                arc_micc_msg_dflt_req_handler(p_req);
            }
        }
        else
        {
            arc_micc_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t arc_micc_msg_cbs =
{
    .cb_init           = arc_micc_msg_init,
    .cb_req_msg_handler = arc_micc_msg_req_handler,
    .cb_cmd_msg_handler = arc_micc_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* arc_micc_msg_itf_get(void)
{
    return &(arc_micc_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ARC_MICC)

/// @} ARC_MICC_MSG
