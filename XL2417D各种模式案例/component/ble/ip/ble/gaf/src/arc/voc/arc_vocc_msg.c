/**
 ****************************************************************************************
 *
 * @file arc_vocc_msg.c
 *
 * @brief Audio Rendering Control - API Messages Handling (Volume Offset Control Client)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_VOCC_MSG Audio Rendering Control - API Messages Handling (Volume Offset Control Client)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ARC_VOCC)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "arc_vocc_msg.h"       // Audio Rendering Control Message Definitions (Volume Offset Control Client)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t arc_vocc_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Volume Offset Control Service Client role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 * @param[in] src_id            Source ID
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t con_lid,
                                    ke_task_id_t src_id)
{
    // Allocate the response message
    arc_vocc_rsp_t* p_rsp = (arc_vocc_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                          TASK_GAF, sizeof(arc_vocc_rsp_t));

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
 * @param[in] output_lid    Output local index
 * @param[in] param         Additional parameter
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status,
                                      uint8_t con_lid, uint8_t output_lid, uint8_t param)
{
    // Allocate the command complete event message
    arc_vocc_cmp_evt_t* p_cmp_evt
                = (arc_vocc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, arc_vocc_msg_task_id,
                                                    TASK_GAF, sizeof(arc_vocc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->output_lid = output_lid;
        p_cmp_evt->u.value = param;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_VOCC_BOND_DATA) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] p_vocs_info   Pointer to service content description
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_cb_bond_data(uint8_t con_lid, uint8_t output_lid, arc_vocc_vocs_t* p_vocs_info)
{
    // Allocate the indication message
    arc_vocc_bond_data_ind_t* p_ind
                = (arc_vocc_bond_data_ind_t*)ke_msg_alloc(GAF_IND, arc_vocc_msg_task_id,
                                                     TASK_GAF, sizeof(arc_vocc_bond_data_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VOCC_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->output_lid = output_lid;
        memcpy(&p_ind->vocs_info, p_vocs_info, sizeof(arc_vocc_vocs_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_VOCC_DESCRIPTION) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] desc_len      Audio output description length
 * @param[in] p_desc        Pointer to audio output description value
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_cb_description(uint8_t con_lid, uint8_t output_lid,
                                          uint16_t desc_len, uint8_t* p_desc)
{
    // Allocate the indication message
    arc_vocc_description_ind_t* p_ind
                = (arc_vocc_description_ind_t*)ke_msg_alloc(GAF_IND, arc_vocc_msg_task_id,
                                                            TASK_GAF,
                                                            sizeof(arc_vocc_description_ind_t) + desc_len);

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VOCC_DESCRIPTION;
        p_ind->con_lid = con_lid;
        p_ind->output_lid = output_lid;
        p_ind->desc_len = desc_len;
        memcpy(&p_ind->desc[0], p_desc, desc_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_VOCC_VALUE) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] char_type     Characteristic type
 * @param[in] val           Value
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_cb_value(uint8_t con_lid, uint8_t output_lid, uint8_t char_type, uint16_t val)
{
    // Allocate the indication message
    arc_vocc_value_ind_t* p_ind
                    = (arc_vocc_value_ind_t*)ke_msg_alloc(GAF_IND, arc_vocc_msg_task_id,
                                                          TASK_GAF, sizeof(arc_vocc_value_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VOCC_VALUE;
        p_ind->con_lid = con_lid;
        p_ind->output_lid = output_lid;
        p_ind->char_type = char_type;
        p_ind->u.val = val;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_VOCC_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] output_lid        Output local index
 * @param[in] char_type     Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled for the indicated
 * characteristic
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_cb_cfg(uint8_t con_lid, uint8_t output_lid, uint8_t char_type, uint8_t enabled)
{
    // Allocate the indication message
    arc_vocc_cfg_ind_t* p_ind
                    = (arc_vocc_cfg_ind_t*)ke_msg_alloc(GAF_IND, arc_vocc_msg_task_id,
                                                       TASK_GAF, sizeof(arc_vocc_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VOCC_CFG;
        p_ind->con_lid = con_lid;
        p_ind->output_lid = output_lid;
        p_ind->char_type = char_type;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_VOCC_SVC_CHANGED) message
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    arc_vocc_svc_changed_ind_t* p_ind
                    = (arc_vocc_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, arc_vocc_msg_task_id,
                                                                TASK_GAF, sizeof(arc_vocc_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_VOCC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * CALLBACK FUNCTIONS SET
 ****************************************************************************************
 */

/// Set of callback functions for Volume Offset Control Client
__STATIC const arc_vocc_cb_t arc_vocc_msg_cb = {
    .cb_cmp_evt = arc_vocc_msg_cb_cmp_evt,
    .cb_description = arc_vocc_msg_cb_description,
    .cb_value = arc_vocc_msg_cb_value,
    .cb_cfg = arc_vocc_msg_cb_cfg,
    .cb_bond_data = arc_vocc_msg_cb_bond_data,
    .cb_svc_changed = arc_vocc_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_VOCC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_discover_cmd_handler(arc_vocc_discover_cmd_t const* p_cmd)
{
    uint16_t status = arc_vocc_discover(p_cmd->con_lid,
                                        p_cmd->nb_outputs, (prf_svc_t*)&p_cmd->svc_hdl[0]);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_vocc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_VOCC_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_get_cmd_handler(arc_vocc_get_cmd_t const* p_cmd)
{
    uint16_t status = arc_vocc_get(p_cmd->con_lid, p_cmd->output_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_vocc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->output_lid,
                                p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_VOCC_SET_DESCRIPTION) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_set_description_cmd_handler(arc_vocc_set_description_cmd_t const* p_cmd)
{
    uint16_t status = arc_vocc_set_description(p_cmd->con_lid, p_cmd->output_lid,
                                               p_cmd->desc_len, (uint8_t*)&p_cmd->desc[0]);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_vocc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->output_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_VOCC_SET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_set_cmd_handler(arc_vocc_set_cmd_t const* p_cmd)
{
    uint16_t status = arc_vocc_set(p_cmd->con_lid, p_cmd->output_lid,
                                   p_cmd->set_type, p_cmd->u.val);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_vocc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->output_lid,
                                p_cmd->set_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_VOCC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_get_cfg_cmd_handler(arc_vocc_get_cfg_cmd_t const* p_cmd)
{
    uint16_t status = arc_vocc_get_cfg(p_cmd->con_lid, p_cmd->output_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_vocc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->output_lid,
                                p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_VOCC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_set_cfg_cmd_handler(arc_vocc_set_cfg_cmd_t const* p_cmd)
{
    uint16_t status = arc_vocc_set_cfg(p_cmd->con_lid, p_cmd->output_lid,
                                       p_cmd->char_type, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_vocc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->output_lid,
                                p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Volume Offset Control Client)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    arc_vocc_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VOCC_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_configure_req_handler(arc_vocc_configure_req_t const* p_req,
                                                 ke_task_id_t const src_id)
{
    // Status
    uint16_t status = arc_vocc_configure(&arc_vocc_msg_cb, p_req->pref_mtu);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        arc_vocc_msg_task_id = src_id;
    }

    // Send the response message
    arc_vocc_msg_rsp_send(p_req->req_code, status, 0, arc_vocc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_VOCC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_restore_bond_data_req_handler(arc_vocc_restore_bond_data_req_t const* p_req)
{
    uint16_t status = arc_vocc_restore_bond_data(p_req->con_lid, p_req->nb_outputs,
                                        (arc_vocc_vocs_t*)&p_req->vocs_info[0]);

    // Send the response message
    arc_vocc_msg_rsp_send(p_req->req_code, status, p_req->con_lid, arc_vocc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Volume Offset Control Client)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_vocc_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    arc_vocc_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, arc_vocc_msg_task_id);
}


__STATIC void arc_vocc_msg_init(uint8_t init_type)
{
    arc_vocc_msg_task_id = KE_TASK_INVALID;
}

__STATIC void arc_vocc_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (arc_vocc_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ARC_VOCC_DISCOVER):
            {
                arc_vocc_msg_discover_cmd_handler((arc_vocc_discover_cmd_t const*)p_cmd);
            } break;

            case (ARC_VOCC_GET):
            {
                arc_vocc_msg_get_cmd_handler((arc_vocc_get_cmd_t const*)p_cmd);
            } break;

            case (ARC_VOCC_SET_DESCRIPTION):
            {
                arc_vocc_msg_set_description_cmd_handler((arc_vocc_set_description_cmd_t const*)p_cmd);
            } break;

            case (ARC_VOCC_SET):
            {
                arc_vocc_msg_set_cmd_handler((arc_vocc_set_cmd_t const*)p_cmd);
            } break;

            case (ARC_VOCC_GET_CFG):
            {
                arc_vocc_msg_get_cfg_cmd_handler((arc_vocc_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (ARC_VOCC_SET_CFG):
            {
                arc_vocc_msg_set_cfg_cmd_handler((arc_vocc_set_cfg_cmd_t const*)p_cmd);
            } break;

            default:
            {
                arc_vocc_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void arc_vocc_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ARC_VOCC_CONFIGURE)
    {
        arc_vocc_msg_configure_req_handler((arc_vocc_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (arc_vocc_msg_task_id != KE_TASK_INVALID)
        {
            if (p_req->req_code == ARC_VOCC_RESTORE_BOND_DATA)
            {
                arc_vocc_msg_restore_bond_data_req_handler((arc_vocc_restore_bond_data_req_t const*)p_req);
            }
            else
            {
                arc_vocc_msg_dflt_req_handler(p_req);
            }
        }
        else
        {
            arc_vocc_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t arc_vocc_msg_cbs =
{
    .cb_init           = arc_vocc_msg_init,
    .cb_req_msg_handler = arc_vocc_msg_req_handler,
    .cb_cmd_msg_handler = arc_vocc_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* arc_vocc_msg_itf_get(void)
{
    return &(arc_vocc_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ARC_VOCC)

/// @} ARC_VOCC_MSG
