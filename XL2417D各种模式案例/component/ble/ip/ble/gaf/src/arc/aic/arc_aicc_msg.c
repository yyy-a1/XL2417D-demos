/**
 ****************************************************************************************
 *
 * @file arc_aicc_msg.c
 *
 * @brief Audio Rendering Control - API Messages Handling (Audio Input Control Client)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_AICC_MSG Audio Rendering Control - API Messages Handling (Audio Input Control Client)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ARC_AICC)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "arc_aicc_msg.h"       // Audio Rendering Control Message Definitions (Audio Input Control Client)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t arc_aicc_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Audio Input Control Service Client role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 * @param[in] src_id            Source ID
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t con_lid, ke_task_id_t src_id)
{
    // Allocate the response message
    arc_aicc_rsp_t* p_rsp = (arc_aicc_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(arc_aicc_rsp_t));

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
 * @param[in] input_lid     Input local index
 * @param[in] param         Additional parameter
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t input_lid,
                                      uint8_t param)
{
    // Allocate the command complete event message
    arc_aicc_cmp_evt_t* p_cmp_evt
                = (arc_aicc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, arc_aicc_msg_task_id,
                                                    TASK_GAF, sizeof(arc_aicc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->input_lid = input_lid;
        p_cmp_evt->u.value = param;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_AICC_BOND_DATA) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] p_aics_info   Pointer to service content description
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_cb_bond_data(uint8_t con_lid, uint8_t input_lid, arc_aicc_aics_t* p_aics_info)
{
    // Allocate the indication message
    arc_aicc_bond_data_ind_t* p_ind
                = (arc_aicc_bond_data_ind_t*)ke_msg_alloc(GAF_IND, arc_aicc_msg_task_id,
                                                          TASK_GAF, sizeof(arc_aicc_bond_data_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICC_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->input_lid = input_lid;
        memcpy(&p_ind->aics_info, p_aics_info, sizeof(arc_aicc_aics_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_AICC_GAIN) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] gain          Gain
 * @param[in] mute          Mute
 * @param[in] mode          Gain Mode
 * @param[in] change_cnt    Change counter
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_cb_gain(uint8_t con_lid, uint8_t input_lid, int8_t gain, uint8_t mute, uint8_t mode)
{
    // Allocate the indication message
    arc_aicc_gain_ind_t* p_ind = (arc_aicc_gain_ind_t*)ke_msg_alloc(GAF_IND, arc_aicc_msg_task_id,
                                                                    TASK_GAF, sizeof(arc_aicc_gain_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICC_GAIN;
        p_ind->con_lid = con_lid;
        p_ind->input_lid = input_lid;
        p_ind->gain = gain;
        p_ind->mute = mute;
        p_ind->gain_mode = mode;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_AICC_GAIN_PROP) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] units         Gain Setting Units
 * @param[in] min           Gain Setting Minimum
 * @param[in] max           Gain Setting Maximum
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_cb_gain_prop(uint8_t con_lid, uint8_t input_lid, uint8_t units,
                                        int8_t min, int8_t max)
{
    // Allocate the indication message
    arc_aicc_gain_prop_ind_t* p_ind
                = (arc_aicc_gain_prop_ind_t*)ke_msg_alloc(GAF_IND, arc_aicc_msg_task_id,
                                                          TASK_GAF, sizeof(arc_aicc_gain_prop_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICC_GAIN_PROP;
        p_ind->con_lid = con_lid;
        p_ind->input_lid = input_lid;
        p_ind->units = units;
        p_ind->min = min;
        p_ind->max = max;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_AICC_DESCRIPTION) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] desc_len      Audio input description length
 * @param[in] p_desc        Pointer to Audio input description value
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_cb_description(uint8_t con_lid, uint8_t input_lid, uint16_t desc_len, uint8_t* p_desc)
{
    // Allocate the indication message
    arc_aicc_description_ind_t* p_ind
                = (arc_aicc_description_ind_t*)ke_msg_alloc(GAF_IND, arc_aicc_msg_task_id, TASK_GAF,
                                                            sizeof(arc_aicc_description_ind_t) + desc_len);

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICC_DESCRIPTION;
        p_ind->con_lid = con_lid;
        p_ind->input_lid = input_lid;
        p_ind->desc_len = desc_len;
        memcpy(&p_ind->desc[0], p_desc, desc_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_AICC_VALUE) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] char_type     Characteristic type
 * @param[in] val           Value
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_cb_value(uint8_t con_lid, uint8_t input_lid, uint8_t char_type, uint8_t value)
{
    // Allocate the indication message
    arc_aicc_value_ind_t* p_ind = (arc_aicc_value_ind_t*)ke_msg_alloc(GAF_IND, arc_aicc_msg_task_id,
                                                                      TASK_GAF, sizeof(arc_aicc_value_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICC_VALUE;
        p_ind->con_lid = con_lid;
        p_ind->input_lid = input_lid;
        p_ind->char_type = char_type;
        p_ind->val = value;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_AICC_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] input_lid         Input local index
 * @param[in] char_type         Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled for the indicated
 * characteristic
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_cb_cfg(uint8_t con_lid, uint8_t input_lid, uint8_t char_type, uint8_t enabled)
{
    // Allocate the indication message
    arc_aicc_cfg_ind_t* p_ind = (arc_aicc_cfg_ind_t*)ke_msg_alloc(GAF_IND, arc_aicc_msg_task_id,
                                                                  TASK_GAF, sizeof(arc_aicc_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICC_CFG;
        p_ind->con_lid = con_lid;
        p_ind->input_lid = input_lid;
        p_ind->char_type = char_type;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_AICC_SVC_CHANGED) message
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    arc_aicc_svc_changed_ind_t* p_ind
                    = (arc_aicc_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, arc_aicc_msg_task_id,
                                                                TASK_GAF, sizeof(arc_aicc_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * CALLBACK FUNCTIONS SET
 ****************************************************************************************
 */

/// Set of callback functions for Audio Input Control Client
__STATIC const arc_aicc_cb_t arc_aicc_msg_cb = {
    .cb_cmp_evt = arc_aicc_msg_cb_cmp_evt,
    .cb_gain = arc_aicc_msg_cb_gain,
    .cb_gain_prop = arc_aicc_msg_cb_gain_prop,
    .cb_description = arc_aicc_msg_cb_description,
    .cb_value = arc_aicc_msg_cb_value,
    .cb_cfg = arc_aicc_msg_cb_cfg,
    .cb_bond_data = arc_aicc_msg_cb_bond_data,
    .cb_svc_changed = arc_aicc_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_AICC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_discover_cmd_handler(arc_aicc_discover_cmd_t const* p_cmd)
{
    uint16_t status = arc_aicc_discover(p_cmd->con_lid, p_cmd->nb_inputs, (prf_svc_t*)&p_cmd->svc_hdl[0]);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_aicc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_AICC_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_get_cmd_handler(arc_aicc_get_cmd_t const* p_cmd)
{
    uint16_t status = arc_aicc_get(p_cmd->con_lid, p_cmd->input_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_aicc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->input_lid, p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_AICC_CONTROL) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_control_cmd_handler(arc_aicc_control_cmd_t const* p_cmd)
{
    uint16_t status = arc_aicc_control(p_cmd->con_lid, p_cmd->input_lid, p_cmd->opcode, p_cmd->gain);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_aicc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->input_lid, p_cmd->opcode);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_AICC_SET_DESCRIPTION) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_set_description_cmd_handler(arc_aicc_set_description_cmd_t const* p_cmd)
{
    uint16_t status = arc_aicc_set_description(p_cmd->con_lid, p_cmd->input_lid,
                                               p_cmd->desc_len, (uint8_t*)&p_cmd->desc[0]);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_aicc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->input_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_AICC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_get_cfg_cmd_handler(arc_aicc_get_cfg_cmd_t const* p_cmd)
{
    uint16_t status = arc_aicc_get_cfg(p_cmd->con_lid, p_cmd->input_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_aicc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->input_lid, p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ARC_AICC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_set_cfg_cmd_handler(arc_aicc_set_cfg_cmd_t const* p_cmd)
{
    uint16_t status = arc_aicc_set_cfg(p_cmd->con_lid, p_cmd->input_lid,
                                       p_cmd->char_type, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        arc_aicc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->input_lid, p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Audio Input Control Client)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    arc_aicc_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_AICC_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_configure_req_handler(arc_aicc_configure_req_t const* p_req, ke_task_id_t const src_id)
{
    // Status
    uint16_t status = arc_aicc_configure(&arc_aicc_msg_cb, p_req->pref_mtu);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        arc_aicc_msg_task_id = src_id;
    }

    // Send the response message
    arc_aicc_msg_rsp_send(p_req->req_code, status, 0, arc_aicc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_AICC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_restore_bond_data_req_handler(arc_aicc_restore_bond_data_req_t const* p_req)
{
    uint16_t status = arc_aicc_restore_bond_data(p_req->con_lid, p_req->nb_inputs,
                                                 (arc_aicc_aics_t*)&p_req->aics_info[0]);

    // Send the response message
    arc_aicc_msg_rsp_send(p_req->req_code, status, p_req->con_lid, arc_aicc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Audio Input Control Client)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_aicc_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    arc_aicc_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, arc_aicc_msg_task_id);
}

__STATIC void arc_aicc_msg_init(uint8_t init_type)
{
    arc_aicc_msg_task_id = KE_TASK_INVALID;
}

__STATIC void arc_aicc_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (arc_aicc_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ARC_AICC_DISCOVER):
            {
                arc_aicc_msg_discover_cmd_handler((arc_aicc_discover_cmd_t const*)p_cmd);
            } break;

            case (ARC_AICC_GET):
            {
                arc_aicc_msg_get_cmd_handler((arc_aicc_get_cmd_t const*)p_cmd);
            } break;

            case (ARC_AICC_CONTROL):
            {
                arc_aicc_msg_control_cmd_handler((arc_aicc_control_cmd_t const*)p_cmd);
            } break;

            case (ARC_AICC_SET_DESCRIPTION):
            {
                arc_aicc_msg_set_description_cmd_handler((arc_aicc_set_description_cmd_t const*)p_cmd);
            } break;

            case (ARC_AICC_GET_CFG):
            {
                arc_aicc_msg_get_cfg_cmd_handler((arc_aicc_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (ARC_AICC_SET_CFG):
            {
                arc_aicc_msg_set_cfg_cmd_handler((arc_aicc_set_cfg_cmd_t const*)p_cmd);
            } break;

            default:
            {
                arc_aicc_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void arc_aicc_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ARC_AICC_CONFIGURE)
    {
        arc_aicc_msg_configure_req_handler((arc_aicc_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (arc_aicc_msg_task_id != KE_TASK_INVALID)
        {
            if (p_req->req_code == ARC_AICC_RESTORE_BOND_DATA)
            {
                arc_aicc_msg_restore_bond_data_req_handler((arc_aicc_restore_bond_data_req_t const*)p_req);
            }
            else
            {
                arc_aicc_msg_dflt_req_handler(p_req);
            }
        }
        else
        {
            arc_aicc_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t arc_aicc_msg_cbs =
{
    .cb_init = arc_aicc_msg_init,
    .cb_req_msg_handler = arc_aicc_msg_req_handler,
    .cb_cmd_msg_handler = arc_aicc_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* arc_aicc_msg_itf_get(void)
{
    return &(arc_aicc_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ARC_AICC)

/// @} ARC_AICC_MSG
