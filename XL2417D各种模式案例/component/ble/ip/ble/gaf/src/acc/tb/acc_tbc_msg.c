/**
 ****************************************************************************************
 *
 * @file acc_tbc_msg.c
 *
 * @brief Audio Content Control - Telephone Bearer Client - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_TBC_MSG Audio Content Control - Telephone Bearer Client - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"           // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ACC_TBC)

#include "gaf_msg_int.h"       // Generic Audio Framework API Message Definitions
#include "acc_tbc_msg.h"       // Audio Content Control Message Definitions (Telephone Bearer Client)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t acc_tbc_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Telephone Bearer Service Client role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t con_lid,
                                   ke_task_id_t src_id)
{
    // Allocate the response message
    acc_tbc_rsp_t* p_rsp = (acc_tbc_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                        TASK_GAF, sizeof(acc_tbc_rsp_t));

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
 * @param[in] cmd_code         Command code
 * @param[in] status           Status
 * @param[in] con_lid          Connection local index
 * @param[in] bearer_lid       Bearer local index
 * @param[in] val              Characteristic type or notification-capable characteristic
 *                             type or call Index
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status,
                                     uint8_t con_lid, uint8_t bearer_lid, uint8_t param,
                                     uint8_t call_id, uint8_t result)
{
    // Allocate the indication message
    acc_tbc_cmp_evt_t* p_cmp_evt
                    = (acc_tbc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, acc_tbc_msg_task_id,
                                                       TASK_GAF, sizeof(acc_tbc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->bearer_lid = bearer_lid;
        p_cmp_evt->u.val = param;
        p_cmp_evt->call_id = call_id;
        p_cmp_evt->result = result;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_TBC_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] bearer_lid        Bearer local index
 * @param[in] char_type     Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled or not
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_cb_cfg(uint8_t con_lid, uint8_t bearer_lid,
                                 uint8_t char_type, uint8_t enabled)
{
    // Allocate the indication message
    acc_tbc_cfg_ind_t* p_ind
                    = (acc_tbc_cfg_ind_t*)ke_msg_alloc(GAF_IND, acc_tbc_msg_task_id,
                                                       TASK_GAF, sizeof(acc_tbc_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_TBC_CFG;
        p_ind->con_lid = con_lid;
        p_ind->bearer_lid = bearer_lid;
        p_ind->char_type = char_type;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_TBC_CALL_STATE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] bearer_lid        Bearer local index
 * @param[in] call_id           Call Index
 * @param[in] flags             Call Flags
 * @param[in] state             Call State
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_cb_call_state(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id,
                                        uint8_t flags, uint8_t state)
{
    // Allocate the indication message
    acc_tbc_call_state_ind_t* p_ind
            = (acc_tbc_call_state_ind_t*)ke_msg_alloc(GAF_IND, acc_tbc_msg_task_id,
                                                      TASK_GAF, sizeof(acc_tbc_call_state_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_TBC_CALL_STATE;
        p_ind->con_lid = con_lid;
        p_ind->bearer_lid = bearer_lid;
        p_ind->id = call_id;
        p_ind->flags = flags;
        p_ind->state = state;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_TBC_CALL_STATE_LONG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] bearer_lid        Bearer local index
 * @param[in] call_id           Call Index
 * @param[in] flags             Call Flags
 * @param[in] state             Call State
 * @param[in] uri_len           Length of Incoming or Outgoing Call URI value
 * @param[in] p_uri             Pointer to Incoming or Outgoing Call URI value
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_cb_call_state_long(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id,
                                             uint8_t flags, uint8_t state, uint8_t uri_len,
                                             uint8_t* p_uri)
{
    // Size of allocated message
    uint16_t size = sizeof(acc_tbc_call_state_long_ind_t) + uri_len;
    // Allocate the indication message
    acc_tbc_call_state_long_ind_t* p_ind
            = (acc_tbc_call_state_long_ind_t*)ke_msg_alloc(GAF_IND, acc_tbc_msg_task_id,
                                                           TASK_GAF, size);

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_TBC_CALL_STATE_LONG;
        p_ind->con_lid = con_lid;
        p_ind->bearer_lid = bearer_lid;
        p_ind->id = call_id;
        p_ind->flags = flags;
        p_ind->state = state;
        p_ind->uri_len = uri_len;
        memcpy(&p_ind->uri[0], p_uri, uri_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_TBC_VALUE_LONG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] bearer_lid        Bearer local index
 * @param[in] call_id           Call ID
 * @param[in] char_type         Characteristic type
 * @param[in] val_len           Length of value
 * @param[in] p_val             Pointer to value
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_cb_value_long(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id,
                                        uint8_t char_type, uint16_t val_len, uint8_t* p_val)
{
    // Allocate the indication message
    acc_tbc_value_long_ind_t* p_ind
            = (acc_tbc_value_long_ind_t*)ke_msg_alloc(GAF_IND, acc_tbc_msg_task_id,
                                                      TASK_GAF,
                                                      sizeof(acc_tbc_value_long_ind_t) + val_len);

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_TBC_VALUE_LONG;
        p_ind->con_lid = con_lid;
        p_ind->bearer_lid = bearer_lid;
        p_ind->call_id = call_id;
        p_ind->char_type = char_type;
        p_ind->val_len = val_len;
        memcpy(&p_ind->val[0], p_val, val_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_TBC_VALUE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] bearer_lid        Bearer local index
 * @param[in] call_id           Call index
 * @param[in] char_type         Characteristic type
 * @param[in] val               Value
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_cb_value(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id,
                                   uint8_t char_type, uint16_t val)
{
    // Allocate the indication message
    acc_tbc_value_ind_t* p_ind
                = (acc_tbc_value_ind_t*)ke_msg_alloc(GAF_IND, acc_tbc_msg_task_id,
                                                     TASK_GAF, sizeof(acc_tbc_value_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_TBC_VALUE;
        p_ind->con_lid = con_lid;
        p_ind->bearer_lid = bearer_lid;
        p_ind->call_id = call_id;
        p_ind->char_type = char_type;
        p_ind->val.val = val;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_TBC_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] bearer_lid        Bearer local index
 * @param[in] uuid              UUID
 * @param[in] p_tbs_info        Pointer to Content description structure
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_cb_bond_data(uint8_t con_lid, uint8_t bearer_lid, uint16_t uuid,
                                   acc_tbc_tbs_info_t* p_tbs_info)
{
    // Allocate the indication message
    acc_tbc_bond_data_ind_t* p_ind
                = (acc_tbc_bond_data_ind_t*)ke_msg_alloc(GAF_IND, acc_tbc_msg_task_id,
                                                     TASK_GAF, sizeof(acc_tbc_bond_data_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_TBC_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->bearer_lid = bearer_lid;
        p_ind->uuid = uuid;
        memcpy(&p_ind->tbs_info, p_tbs_info, sizeof(acc_tbc_tbs_info_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_TBC_SVC_CHANGED) message
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    acc_tbc_svc_changed_ind_t* p_ind
                = (acc_tbc_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, acc_tbc_msg_task_id,
                                                           TASK_GAF, sizeof(acc_tbc_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_TBC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Telephone Bearer Client
__STATIC const acc_tbc_cb_t acc_tbc_msg_cb = {
    .cb_cmp_evt = acc_tbc_msg_cb_cmp_evt,
    .cb_cfg = acc_tbc_msg_cb_cfg,
    .cb_call_state = acc_tbc_msg_cb_call_state,
    .cb_call_state_long = acc_tbc_msg_cb_call_state_long,
    .cb_value_long = acc_tbc_msg_cb_value_long,
    .cb_value = acc_tbc_msg_cb_value,
    .cb_bond_data = acc_tbc_msg_cb_bond_data,
    .cb_svc_changed = acc_tbc_msg_cb_svc_changed,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBC_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_configure_req_handler(acc_tbc_configure_req_t const* p_req,
                                                ke_task_id_t const src_id)
{
    // Status
    uint16_t status = acc_tbc_configure(&acc_tbc_msg_cb, p_req->pref_mtu);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        acc_tbc_msg_task_id = src_id;
    }

    // Send the response message
    acc_tbc_msg_rsp_send(ACC_TBC_CONFIGURE, status, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_restore_bond_data_req_handler(acc_tbc_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = acc_tbc_restore_bond_data(p_req->con_lid, p_req->nb_bearers,
                                       (acc_tbc_tbs_info_t*)&p_req->tbs_info);

    // Send the response message
    acc_tbc_msg_rsp_send(ACC_TBC_RESTORE_BOND_DATA, status, p_req->con_lid, acc_tbc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Telephone Bearer Client)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    acc_tbc_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, acc_tbc_msg_task_id);
}

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_TBC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_discover_cmd_handler(acc_tbc_discover_cmd_t const* p_cmd)
{
    uint16_t status = acc_tbc_discover(p_cmd->con_lid, p_cmd->nb_tbs_max);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_TBC_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_get_cmd_handler(acc_tbc_get_cmd_t const* p_cmd)
{
    uint16_t status = acc_tbc_get(p_cmd->con_lid, p_cmd->bearer_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->bearer_lid, p_cmd->char_type, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_TBC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_get_cfg_cmd_handler(acc_tbc_get_cfg_cmd_t const* p_cmd)
{
    uint16_t status = acc_tbc_get_cfg(p_cmd->con_lid, p_cmd->bearer_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->bearer_lid, p_cmd->char_type, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_TBC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_set_cfg_cmd_handler(acc_tbc_set_cfg_cmd_t const* p_cmd)
{
    uint16_t status = acc_tbc_set_cfg(p_cmd->con_lid, p_cmd->bearer_lid,
                                      p_cmd->char_type, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->bearer_lid, p_cmd->char_type, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_TBC_SET_REPORT_INTV) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_set_report_intv_cmd_handler(acc_tbc_set_report_intv_cmd_t const* p_cmd)
{
    uint16_t status = acc_tbc_set_report_intv(p_cmd->con_lid, p_cmd->bearer_lid,
                                              p_cmd->reliable, p_cmd->sign_strength_intv_s);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->bearer_lid, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_TBC_CALL_OUTGOING) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_call_outgoing_cmd_handler(acc_tbc_call_outgoing_cmd_t const* p_cmd)
{
    uint16_t status = acc_tbc_call_outgoing(p_cmd->con_lid, p_cmd->bearer_lid, p_cmd->reliable,
                                            p_cmd->uri_len, (uint8_t*)&p_cmd->uri[0]);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->bearer_lid, ACC_TB_OPCODE_ORIGINATE, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_TBC_CALL_ACTION) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_call_action_cmd_handler(acc_tbc_call_action_cmd_t const* p_cmd)
{
    uint16_t status = acc_tbc_call_action(p_cmd->con_lid, p_cmd->bearer_lid, p_cmd->reliable,
                                          p_cmd->call_id, p_cmd->opcode);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->bearer_lid, p_cmd->opcode, p_cmd->call_id, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_TBC_CALL_JOIN) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_call_join_cmd_handler(acc_tbc_call_join_cmd_t const* p_cmd)
{
    uint16_t status = acc_tbc_call_join(p_cmd->con_lid, p_cmd->bearer_lid, p_cmd->reliable,
                                        p_cmd->nb_calls, (uint8_t*)&p_cmd->call_ids[0]);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->bearer_lid, ACC_TB_OPCODE_JOIN,
                               (uint8_t)p_cmd->call_ids[0], 0);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Telephone Bearer Client)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_tbc_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    acc_tbc_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0, 0, 0, 0);
}

__STATIC void acc_tbc_msg_init(uint8_t init_type)
{
    acc_tbc_msg_task_id = KE_TASK_INVALID;
}

__STATIC void acc_tbc_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (acc_tbc_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ACC_TBC_DISCOVER):
            {
                acc_tbc_msg_discover_cmd_handler((acc_tbc_discover_cmd_t const*)p_cmd);
            } break;

            case (ACC_TBC_GET):
            {
                acc_tbc_msg_get_cmd_handler((acc_tbc_get_cmd_t const*)p_cmd);
            } break;

            case (ACC_TBC_SET_CFG):
            {
                acc_tbc_msg_set_cfg_cmd_handler((acc_tbc_set_cfg_cmd_t const*)p_cmd);
            } break;

            case (ACC_TBC_GET_CFG):
            {
                acc_tbc_msg_get_cfg_cmd_handler((acc_tbc_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (ACC_TBC_SET_REPORT_INTV):
            {
                acc_tbc_msg_set_report_intv_cmd_handler((acc_tbc_set_report_intv_cmd_t const*)p_cmd);
            } break;

            case (ACC_TBC_CALL_OUTGOING):
            {
                acc_tbc_msg_call_outgoing_cmd_handler((acc_tbc_call_outgoing_cmd_t const*)p_cmd);
            } break;

            case (ACC_TBC_CALL_ACTION):
            {
                acc_tbc_msg_call_action_cmd_handler((acc_tbc_call_action_cmd_t const*)p_cmd);
            } break;

            case (ACC_TBC_CALL_JOIN):
            {
                acc_tbc_msg_call_join_cmd_handler((acc_tbc_call_join_cmd_t const*)p_cmd);
            } break;

            default:
            {
                acc_tbc_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void acc_tbc_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ACC_TBC_CONFIGURE)
    {
        acc_tbc_msg_configure_req_handler((acc_tbc_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (acc_tbc_msg_task_id != KE_TASK_INVALID)
        {
            if (p_req->req_code == ACC_TBC_RESTORE_BOND_DATA)
            {
                acc_tbc_msg_restore_bond_data_req_handler((acc_tbc_restore_bond_data_req_t const*)p_req);
            }
            else
            {
                acc_tbc_msg_dflt_req_handler(p_req);
            }
        }
        else
        {
            acc_tbc_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t acc_tbc_msg_cbs =
{
    .cb_init           = acc_tbc_msg_init,
    .cb_req_msg_handler = acc_tbc_msg_req_handler,
    .cb_cmd_msg_handler = acc_tbc_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* acc_tbc_msg_itf_get(void)
{
    return &(acc_tbc_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ACC_TBC)

/// @} ACC_TBC_MSG
