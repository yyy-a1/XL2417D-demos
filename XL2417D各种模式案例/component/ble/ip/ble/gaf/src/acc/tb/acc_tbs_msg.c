/**
 ****************************************************************************************
 *
 * @file acc_tbs_msg.c
 *
 * @brief Audio Content Control - Telephone Bearer Server - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_TBS_MSG Audio Content Control - Telephone Bearer Server - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ACC_TBS)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "acc_tbs_msg.h"        // Audio Content Control Message Definitions (Telephone Bearer Server)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t acc_tbs_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Telephone Bearer Service - Server role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] bearer_lid        Bearer local index
 * @param[in] val               Characteristic type for ACC_TBS_SET request
 *                              Status type for ACC_TBS_SET_STATUS request
 *                              Connection local index for ACC_TBS_RESTORE_BOND_DATA request
 *                              Allocated Call index
 * @param[in] action            Action
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t bearer_lid,
                                   uint8_t val, uint8_t action, ke_task_id_t src_id)
{
    // Allocate the response message
    acc_tbs_rsp_t* p_rsp = (acc_tbs_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                        TASK_GAF, sizeof(acc_tbs_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->bearer_lid = bearer_lid;
        p_rsp->u.val = val;
        p_rsp->action = action;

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
 * @brief Send a GAF_IND(ACC_TBS_REPORT_INTV) message
 *
 * @param[in] bearer_lid            Bearer local index
 * @param[in] con_lid               Connection local index
 * @param[in] sign_strength_intv_s  Signal Strength Reporting Interval in seconds
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_cb_report_intv(uint8_t bearer_lid, uint8_t con_lid, uint8_t sign_strength_intv_s)
{
    // Allocate the indication message
    acc_tbs_report_intv_ind_t* p_ind
                    = (acc_tbs_report_intv_ind_t*)ke_msg_alloc(GAF_IND, acc_tbs_msg_task_id,
                                                               TASK_GAF, sizeof(acc_tbs_report_intv_ind_t));

    if (p_ind)
    {
        p_ind->ind_code = ACC_TBS_REPORT_INTV;
        p_ind->bearer_lid = bearer_lid;
        p_ind->con_lid = con_lid;
        p_ind->sign_strength_intv_s = sign_strength_intv_s;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_TBS_BOND_DATA) message
 *
 * @param[in] bearer_lid    Bearer local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_cb_bond_data(uint8_t bearer_lid, uint8_t con_lid, uint16_t cli_cfg_bf)
{
    // Allocate the indication message
    acc_tbs_cfg_ind_t* p_ind
                    = (acc_tbs_cfg_ind_t*)ke_msg_alloc(GAF_IND, acc_tbs_msg_task_id,
                                                       TASK_GAF, sizeof(acc_tbs_cfg_ind_t));

    if (p_ind)
    {
        p_ind->ind_code = ACC_TBS_BOND_DATA;
        p_ind->bearer_lid = bearer_lid;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_TBS_GET) message
 *
 * @param[in] bearer_lid        Bearer local index
 * @param[in] call_id           Call index
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 * @param[in] token             Token
 * @param[in] offset            Offset
 * @param[in] length            Length
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_cb_get_req(uint8_t bearer_lid, uint8_t call_id, uint8_t con_lid,
                                     uint8_t char_type, uint16_t token, uint16_t offset,
                                     uint16_t length)
{
    // Allocate the indication message
    acc_tbs_get_req_ind_t* p_req_ind
                    = (acc_tbs_get_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_tbs_msg_task_id,
                                                           TASK_GAF, sizeof(acc_tbs_get_req_ind_t));

    if (p_req_ind)
    {
        p_req_ind->req_ind_code = ACC_TBS_GET;
        p_req_ind->bearer_lid = bearer_lid;
        p_req_ind->call_id = call_id;
        p_req_ind->con_lid = con_lid;
        p_req_ind->char_type = char_type;
        p_req_ind->token = token;
        p_req_ind->offset = offset;
        p_req_ind->length = length;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_TBS_CALL_OUTGOING) message
 *
 * @param[in] req_ind_code      Request Indication code
 * @param[in] bearer_lid        Bearer local index
 * @param[in] call_id           Call index
 * @param[in] con_lid           Connection local index
 * @param[in] uri_len           Outgoing URI length
 * @param[in] p_uri             Pointer to Outgoing URI
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_cb_call_req(uint8_t bearer_lid, uint8_t con_lid, uint8_t opcode,
                                      uint8_t call_id, uint8_t len, uint8_t* p_val)
{
    if (opcode == ACC_TB_OPCODE_ORIGINATE)
    {
        // Size of message to allocate
        uint16_t size = sizeof(acc_tbs_call_out_req_ind_t) + len;
        // Allocate the indication message
        acc_tbs_call_out_req_ind_t* p_req_ind
                = (acc_tbs_call_out_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_tbs_msg_task_id,
                                                            TASK_GAF, size);

        if (p_req_ind)
        {
            p_req_ind->req_ind_code = ACC_TBS_CALL_OUTGOING_RI;
            p_req_ind->bearer_lid = bearer_lid;
            p_req_ind->call_id = call_id;
            p_req_ind->con_lid = con_lid;
            p_req_ind->uri_len = len;
            memcpy(&p_req_ind->uri[0], p_val, len);

            // Send the message
            ke_msg_send(p_req_ind);
        }
    }
    else if (opcode == ACC_TB_OPCODE_JOIN)
    {
        // Size of message to allocate
        uint16_t size = sizeof(acc_tbs_call_join_req_ind_t) + len;
        // Allocate the indication message
        acc_tbs_call_join_req_ind_t* p_req_ind
                = (acc_tbs_call_join_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_tbs_msg_task_id,
                                                             TASK_GAF, size);

        if (p_req_ind)
        {
            p_req_ind->req_ind_code = ACC_TBS_CALL_JOIN_RI;
            p_req_ind->bearer_lid = bearer_lid;
            p_req_ind->con_lid = con_lid;
            p_req_ind->nb_calls = len;
            memcpy(&p_req_ind->call_ids[0], p_val, len);

            // Send the message
            ke_msg_send(p_req_ind);
        }
    }
    else
    {
        // Allocate the indication message
        acc_tbs_call_action_req_ind_t* p_req_ind
                = (acc_tbs_call_action_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_tbs_msg_task_id,
                                                               TASK_GAF, sizeof(acc_tbs_call_action_req_ind_t));

        if (p_req_ind)
        {
            p_req_ind->req_ind_code = ACC_TBS_CALL_ACTION_RI;
            p_req_ind->bearer_lid = bearer_lid;
            p_req_ind->con_lid = con_lid;
            p_req_ind->opcode = opcode;
            p_req_ind->call_id = call_id;

            // Send the message
            ke_msg_send(p_req_ind);
        }
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Telephone Bearer Server
__STATIC const acc_tbs_cb_t acc_tbs_msg_cb = {
    .cb_bond_data = acc_tbs_msg_cb_bond_data,
    .cb_report_intv = acc_tbs_msg_cb_report_intv,
    .cb_get_req = acc_tbs_msg_cb_get_req,
    .cb_call_req = acc_tbs_msg_cb_call_req,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_configure_req_handler(acc_tbs_configure_req_t const* p_req,
                                                ke_task_id_t const src_id)
{
    // Status
    uint16_t status = acc_tbs_configure(p_req->nb_tbs, p_req->call_pool_size, p_req->call_pool_uri_len,
                                        p_req->uri_len_max, &acc_tbs_msg_cb, p_req->pref_mtu);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        acc_tbs_msg_task_id = src_id;
    }

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, 0, 0, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_ADD) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_add_req_handler(acc_tbs_add_req_t const* p_req)
{
    // Bearer local index
    uint8_t bearer_lid;
    // Status
    uint16_t status = acc_tbs_add(p_req->cfg_bf, p_req->nb_att_rsvd, p_req->ccid, p_req->opt_opcodes_bf,
                                  p_req->bearer_uci_len, (uint8_t*)&p_req->val[0], &bearer_lid);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, bearer_lid, 0, 0, acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_ENABLE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_enable_req_handler(acc_tbs_enable_req_t const* p_req)
{
    uint16_t status = acc_tbs_enable();

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, 0, 0, 0, acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_restore_bond_data_req_handler(acc_tbs_restore_bond_data_req_t const* p_req)
{
    uint16_t status = acc_tbs_restore_bond_data(p_req->bearer_lid, p_req->con_lid,
                                       p_req->sign_strength_intv_s, p_req->cli_cfg_bf, p_req->evt_cfg_bf);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, p_req->bearer_lid, p_req->con_lid,
                         0, acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_SET) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_set_req_handler(acc_tbs_set_req_t const* p_req)
{
    uint16_t status = acc_tbs_set(p_req->bearer_lid, p_req->char_type, p_req->val.val);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, p_req->bearer_lid, p_req->char_type, 0,
                         acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_SET_STATUS) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_set_status_req_handler(acc_tbs_set_status_req_t const* p_req)
{
    uint16_t status = acc_tbs_set_status(p_req->bearer_lid, p_req->status_type, p_req->val);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, p_req->bearer_lid, p_req->status_type, 0,
                         acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_SET_LONG) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_set_long_req_handler(acc_tbs_set_long_req_t const* p_req)
{
    uint16_t status = acc_tbs_set_long(p_req->bearer_lid, p_req->char_type,
                                       p_req->len, (uint8_t*)&p_req->val[0]);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, p_req->bearer_lid,
                         p_req->char_type, 0, acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_CALL_INCOMING) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_call_incoming_req_handler(acc_tbs_call_incoming_req_t const* p_req)
{
    // Call index
    uint8_t call_id;
    // Status
    uint16_t status = acc_tbs_call_incoming(p_req->bearer_lid, p_req->uri_len, p_req->tgt_uri_len,
                                            p_req->friendly_name_len, (uint8_t*)&p_req->val[0],
                                            (uint8_t*)&p_req->val[p_req->uri_len],
                                            (uint8_t*)&p_req->val[p_req->uri_len + p_req->tgt_uri_len],
                                            &call_id);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, p_req->bearer_lid, call_id, 0,
                         acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_CALL_OUTGOING) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_call_outgoing_req_handler(acc_tbs_call_outgoing_req_t const* p_req)
{
    // Call index
    uint8_t call_id;
    // Status
    uint16_t status = acc_tbs_call_outgoing(p_req->bearer_lid, p_req->uri_len,
                                            p_req->friendly_name_len, (uint8_t*)&p_req->val[0],
                                            (uint8_t*)&p_req->val[p_req->uri_len], &call_id);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, p_req->bearer_lid, call_id, 0,
                         acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_CALL_ACTION) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_call_action_req_handler(acc_tbs_call_action_req_t const* p_req)
{
    // Status
    uint16_t status = acc_tbs_call_action(p_req->bearer_lid, p_req->call_id, p_req->action,
                                          p_req->reason);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, p_req->bearer_lid, p_req->call_id,
                         p_req->action, acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_TBS_CALL_JOIN) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_call_join_req_handler(acc_tbs_call_join_req_t const* p_req)
{
    // Status
    uint16_t status = acc_tbs_call_join(p_req->bearer_lid, p_req->nb_calls,
                                        (uint8_t*)&p_req->call_ids[0]);

    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, status, p_req->bearer_lid, 0, 0, acc_tbs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Telephone Bearer Server)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    acc_tbs_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0, 0, acc_tbs_msg_task_id);
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_TBS_GET) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_get_cfm_handler(acc_tbs_get_cfm_t const* p_cfm)
{
    acc_tbs_cfm_get(p_cfm->status, p_cfm->bearer_lid, p_cfm->call_id, p_cfm->con_lid,
                    p_cfm->char_type, p_cfm->token, p_cfm->offset, p_cfm->length, (uint8_t*)&p_cfm->val[0]);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_TBS_CALL_ACTION) or GAF_CFM(ACC_TBS_CALL_JOIN) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_call_cfm_handler(acc_tbs_call_cfm_t const* p_cfm)
{
    acc_tbs_cfm_call(p_cfm->status, p_cfm->bearer_lid, 0, NULL);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_TBS_CALL_OUTGOING) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_call_out_cfm_handler(acc_tbs_call_out_cfm_t const* p_cfm)
{
    acc_tbs_cfm_call(p_cfm->status, p_cfm->bearer_lid, p_cfm->friendly_name_len,
                     (uint8_t*)&p_cfm->friendly_name[0]);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message (Telephone Bearer Server)
 *
 * @param[in] p_cfm         Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void acc_tbs_msg_dflt_cfm_handler(gaf_cfm_t const* p_cfm)
{
}

__STATIC void acc_tbs_msg_init(uint8_t init_type)
{
    acc_tbs_msg_task_id = KE_TASK_INVALID;
}

__STATIC void acc_tbs_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ACC_TBS_CONFIGURE)
    {
        acc_tbs_msg_configure_req_handler((acc_tbs_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (acc_tbs_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ACC_TBS_ADD):
                {
                    acc_tbs_msg_add_req_handler((acc_tbs_add_req_t const*)p_req);
                } break;

                case (ACC_TBS_ENABLE):
                {
                    acc_tbs_msg_enable_req_handler((acc_tbs_enable_req_t const*)p_req);
                } break;

                case (ACC_TBS_RESTORE_BOND_DATA):
                {
                    acc_tbs_msg_restore_bond_data_req_handler((acc_tbs_restore_bond_data_req_t const*)p_req);
                } break;

                case (ACC_TBS_SET):
                {
                    acc_tbs_msg_set_req_handler((acc_tbs_set_req_t const*)p_req);
                } break;

                case (ACC_TBS_SET_STATUS):
                {
                    acc_tbs_msg_set_status_req_handler((acc_tbs_set_status_req_t const*)p_req);
                } break;

                case (ACC_TBS_SET_LONG):
                {
                    acc_tbs_msg_set_long_req_handler((acc_tbs_set_long_req_t const*)p_req);
                } break;

                case (ACC_TBS_CALL_INCOMING):
                {
                    acc_tbs_msg_call_incoming_req_handler((acc_tbs_call_incoming_req_t const*)p_req);
                } break;

                case (ACC_TBS_CALL_OUTGOING):
                {
                    acc_tbs_msg_call_outgoing_req_handler((acc_tbs_call_outgoing_req_t const*)p_req);
                } break;

                case (ACC_TBS_CALL_ACTION):
                {
                    acc_tbs_msg_call_action_req_handler((acc_tbs_call_action_req_t const*)p_req);
                } break;

                case (ACC_TBS_CALL_JOIN):
                {
                    acc_tbs_msg_call_join_req_handler((acc_tbs_call_join_req_t const*)p_req);
                } break;

                default:
                {
                    acc_tbs_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            acc_tbs_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, 0, 0, src_id);
        }
    }
}

__STATIC void acc_tbs_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (acc_tbs_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            case (ACC_TBS_GET):
            {
                acc_tbs_msg_get_cfm_handler((acc_tbs_get_cfm_t const*)p_cfm);
            } break;

            case (ACC_TBS_CALL_ACTION_RI):
            case (ACC_TBS_CALL_JOIN_RI):
            {
                acc_tbs_msg_call_cfm_handler((acc_tbs_call_cfm_t const*)p_cfm);
            } break;

            case (ACC_TBS_CALL_OUTGOING_RI):
            {
                acc_tbs_msg_call_out_cfm_handler((acc_tbs_call_out_cfm_t const*)p_cfm);
            } break;

            default:
            {
                acc_tbs_msg_dflt_cfm_handler(p_cfm);
            } break;
        }
    }
}


/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t acc_tbs_msg_cbs =
{
    .cb_init           = acc_tbs_msg_init,
    .cb_req_msg_handler = acc_tbs_msg_req_handler,
    .cb_cmd_msg_handler = NULL,
    .cb_cfm_msg_handler = acc_tbs_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* acc_tbs_msg_itf_get(void)
{
    return &(acc_tbs_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ACC_TBS)

/// @} ACC_TBS_MSG
