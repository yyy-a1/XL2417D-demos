/**
 ****************************************************************************************
 *
 * @file gapc_con_up.c
 *
 * @brief Generic Access Profile Controller Connection update.
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @addtogroup GAPC_CON_UP GAP Connection update.
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"

#if BLE_HOST_PRESENT

#if (BLE_CENTRAL || BLE_PERIPHERAL)

#include "gapc_int.h"
#include "gapm.h"
#include "../../inc/l2cap_sig.h"
#include "../../inc/gatt_hl_api.h"

#include "co_math.h"

#include "ke_mem.h"
#include "ke_task.h"
#include "ke_timer.h"

#include "hci.h"

#if (BLE_PROFILES)
#include "../../inc/prf_hl_api.h"
#endif // (BLE_PROFILES)


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Structure used to retrieve information about COC Creation
typedef struct gapc_proc_con_up
{
    /// Procedure header - required for any signaling procedure
    l2cap_sig_proc_t    sig;
    /// Connection interval minimum
    uint16_t            intv_min;
    /// Connection interval maximum
    uint16_t            intv_max;
    /// Latency
    uint16_t            latency;
    /// Supervision timeout
    uint16_t            time_out;
} gapc_proc_con_up_t;

/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * MACROS
 ****************************************************************************************
 */


/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

#if (BLE_PERIPHERAL)
/**
 ****************************************************************************************
 * @brief Function called when Connection Update procedure state is updated
 *
 * @param[in] conidx     Connection index
 * @param[in] p_proc     Pointer to procedure to continue
 * @param[in] proc_state Procedure transition state (@see enum l2cap_sig_proc_state)
 * @param[in] status     Execution status
 ****************************************************************************************
 */
 #if (BLE_LECB)
 __STATIC void gapc_con_up_continue(uint8_t conidx, gapc_proc_con_up_t* p_proc, uint8_t proc_state, uint16_t status)
{
    bool op_finished = false;

    switch(proc_state)
    {
        case L2CAP_SIG_PROC_START:
        {
            l2cap_sig_conn_param_upd_req_t pdu_con_up_req =
            {
                .code     = L2CAP_SIG_CONN_PARAM_UPD_REQ_OPCODE,
                .intv_min = p_proc->intv_min,
                .intv_max = p_proc->intv_max,
                .latency  = p_proc->latency,
                .timeout  = p_proc->time_out,
            };

            // allocate a new packet identifier
            p_proc->sig.pkt_id = l2cap_sig_pkt_id_get(conidx);

            // send PDU
            status = l2cap_sig_pdu_send(conidx, 0, p_proc->sig.pkt_id, (l2cap_sig_pdu_t*) &pdu_con_up_req, 0, NULL);

             // An error occurs when sending PDU
            if(status == GAP_ERR_NO_ERROR)
            {
                l2cap_sig_trans_timer_start(conidx);
                op_finished = true;
                break;
            }
        }
        // no break

        case L2CAP_SIG_PROC_RSP_RECEIVED:
        {
            // just consider procedure finished
            op_finished = true;
        } break;
        case L2CAP_SIG_PROC_ERROR:
        {
            op_finished = true;

            if(status == GAP_ERR_TIMEOUT)
            {
                /// disconnect the link
                struct gapc_disconnect_cmd *discon_req = KE_MSG_ALLOC(GAPC_DISCONNECT_CMD, KE_BUILD_ID(TASK_GAPC, conidx),
                                                                      KE_BUILD_ID(TASK_GAPC, conidx), gapc_disconnect_cmd);

                discon_req->operation = GAPC_DISCONNECT;
                discon_req->reason = (uint8_t) CO_ERROR_UNACCEPTABLE_CONN_PARAM;

                ke_msg_send(discon_req);

                // inform that request has timeout
                gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, GAP_ERR_TIMEOUT);
            }
        } break;

        default: { ASSERT_ERR(0); } break;
    }

    if(op_finished)
    {
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, GAP_ERR_REJECTED);

        // remove procedure
        l2cap_sig_proc_pop(conidx, &(p_proc->sig));
    }
}
#endif // (BLE_LECB)
#endif // (BLE_PERIPHERAL)

#if (BLE_CENTRAL)
 #if (BLE_LECB)
/**
 ****************************************************************************************
 * @brief Sends parameter response
 *
 * @param[in] conidx        connection index
 * @param[in] result        response result
 * @param[in] pkt_id        Packet identifier
 ****************************************************************************************
 */
 __STATIC void gapc_con_up_send_param_resp(uint8_t conidx, uint8_t pkt_id, bool accept)
{
    l2cap_sig_conn_param_upd_rsp_t rsp_pdu =
    {
            .code = L2CAP_SIG_CONN_PARAM_UPD_RSP_OPCODE,
    };
    rsp_pdu.response = accept ? L2CAP_SIG_CON_PARAM_ACCEPT : L2CAP_SIG_CON_PARAM_REJECT;

    // Send connection response with error
    l2cap_sig_pdu_send(conidx, 0, pkt_id, (l2cap_sig_pdu_t*) &rsp_pdu, 0, NULL);
}
#endif // (BLE_LECB)
#endif // (BLE_CENTRAL)

/**
 ****************************************************************************************
 * @brief Checks connection parameters values
 *
 * @param[in] intv_max          maximum interval
 * @param[in] intv_min          minimum interval
 * @param[in] latency           latency
 * @param[in] timeout           timeout value
 *
 * @return true if OK, false if not OK
 ****************************************************************************************
 */
 __STATIC bool gapc_param_update_sanity(uint16_t intv_max, uint16_t intv_min, uint16_t latency, uint16_t timeout)
{
    /* check for the range validity of the values */
    #if(BLE_ISO_MODE_0_PROFILE)
    if ( (intv_max < CON_INTERVAL_MIN_AUDIO || intv_max > GAP_CNX_INTERVAL_MAX) ||
         (intv_min < CON_INTERVAL_MIN_AUDIO || intv_min > GAP_CNX_INTERVAL_MAX) ||
         (timeout  < GAP_CNX_SUP_TO_MIN     || timeout  > GAP_CNX_SUP_TO_MAX)   ||
         (latency  > GAP_CNX_LATENCY_MAX) )
    {
        return false;
    }
    #else // !(BLE_ISO_MODE_0_PROFILE)
    if ( (intv_max < GAP_CNX_INTERVAL_MIN || intv_max > GAP_CNX_INTERVAL_MAX) ||
         (intv_min < GAP_CNX_INTERVAL_MIN || intv_min > GAP_CNX_INTERVAL_MAX) ||
         (timeout  < GAP_CNX_SUP_TO_MIN   || timeout  > GAP_CNX_SUP_TO_MAX)   ||
         (latency  > GAP_CNX_LATENCY_MAX) )
    {
        return false;
    }
    #endif // (BLE_ISO_MODE_0_PROFILE)
    return true;
}

/*
 * L2CAP SIGNALING MESSAGE HANDLERS FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback used to handle CONNECTION PARAMETER UPDATE REQUEST L2CAP Signaling message
 *
 * @param[in] conidx         Connection Index
 * @param[in] pkt_id         Packet identifier
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 ****************************************************************************************
 */
#if (MIN_STACK) || (CONFIG_XMBOX_RC)
#if (BLE_LECB)
 void l2cap_sig_conn_param_upd_req_handler(uint8_t conidx, uint8_t pkt_id, l2cap_sig_conn_param_upd_req_t* p_pdu,
                                          co_buf_t* p_buf)
{
    #if (BLE_CENTRAL)
    /* perform a sanity check of connection parameters */
    if (gapc_param_update_sanity(p_pdu->intv_max, p_pdu->intv_min, p_pdu->latency, p_pdu->timeout))
    {
        // send a command to request update of connection parameters
        struct gapc_param_update_cmd* cmd = KE_MSG_ALLOC(GAPC_PARAM_UPDATE_CMD,
                KE_BUILD_ID(TASK_GAPC, conidx), KE_BUILD_ID(TASK_GAPC, conidx), gapc_param_update_cmd);

        /* fill up the parameters */
        cmd->operation  = GAPC_UPDATE_PARAMS;
        cmd->intv_max   = p_pdu->intv_max;
        cmd->intv_min   = p_pdu->intv_min;
        cmd->latency    = p_pdu->latency;
        cmd->time_out   = p_pdu->timeout;
        cmd->ce_len_min = 1;
        cmd->ce_len_max = 1;
        cmd->pkt_id     = pkt_id;
        /* send the message */
        ke_msg_send(cmd);

        // Clear parameter request feature in the environment because not supported by peer
        gapc_env.p_con[conidx]->peer_features[0] &= ~CO_BIT(GAP_LE_FEAT_CON_PARAM_REQ_PROC);
    }
    else
    {   /* construct and send immediately the parameter update response */
        gapc_con_up_send_param_resp(conidx, pkt_id, false);
    }
    #endif // (BLE_CENTRAL)
}
#endif // (BLE_LECB)
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Callback used to handle CONNECTION PARAMETER UPDATE RESPONSE L2CAP Signaling message
 *
 * @param[in] conidx         Connection Index
 * @param[in] pkt_id         Packet identifier
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 ****************************************************************************************
 */
#if (BLE_LECB)
 void l2cap_sig_conn_param_upd_resp_handler(uint8_t conidx, uint8_t pkt_id, l2cap_sig_conn_param_upd_rsp_t* p_pdu,
                                           co_buf_t* p_buf)
{
    #if (BLE_PERIPHERAL)
    gapc_proc_con_up_t* p_proc = (gapc_proc_con_up_t*) l2cap_sig_proc_pick(conidx, 0);

    if ((p_proc != NULL) && (p_proc->sig.proc_id == L2CAP_SIG_PROC_CON_PARAM_UPDATE) && (p_proc->sig.pkt_id == pkt_id))
    {
        ASSERT_ERR(gapc_get_operation(conidx, GAPC_OP_LINK_UPD) == GAPC_UPDATE_PARAMS);

        // stop transaction timer
        l2cap_sig_trans_timer_stop(conidx);

        uint8_t status = ((p_pdu->response != L2CAP_SIG_CON_PARAM_ACCEPT) ? GAP_ERR_REJECTED : GAP_ERR_NO_ERROR);

        // Continue procedure execution
        l2cap_sig_proc_continue(conidx, 0, L2CAP_SIG_PROC_RSP_RECEIVED, status);
    }
    #endif // (BLE_PERIPHERAL)
}
#endif // (BLE_LECB)

/*
 * GAP MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handles request to Update connection parameters.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
 int gapc_param_update_cmd_handler(ke_msg_id_t const msgid, struct  gapc_param_update_cmd *param,
                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_UPDATE_PARAMS, GAPC_NO_OP};

    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_UPD, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        /* perform a sanity check of connection parameters */
        if (!gapc_param_update_sanity(param->intv_max,
                param->intv_min,
                param->latency,
                param->time_out))
        {
            /* send command complete event with error */
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, GAP_ERR_INVALID_PARAM);
        }
        else
        {
            // check if parameter request feature is supported
            if(   gapc_is_le_feat_supported(conidx, GAP_LE_FEAT_CON_PARAM_REQ_PROC)
               || (GETB(p_con->fields, GAPC_ROLE) == ROLE_MASTER))
            {
                if(KE_TYPE_GET(src_id) == TASK_GAPC)
                {
                    struct gapc_param_update_req_ind *req_ind = KE_MSG_ALLOC(GAPC_PARAM_UPDATE_REQ_IND,
                                                                             gapc_get_dest_task(conidx), dest_id,
                                                                             gapc_param_update_req_ind);

                    /* fill up parameters */
                    req_ind->intv_max = param->intv_max;
                    req_ind->intv_min = param->intv_min;
                    req_ind->latency  = param->latency;
                    req_ind->time_out = param->time_out;

                    /* send the indication */
                    ke_msg_send(req_ind);
                }
                else
                {
                    struct hci_le_con_update_cmd* up_con_req =
                            KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_CON_UPDATE_CMD_OPCODE,
                                    hci_le_con_update_cmd);

                    /* fill up the parameters */
                    up_con_req->conhdl       = gapc_get_conhdl(conidx);
                    up_con_req->con_latency  = param->latency;
                    up_con_req->superv_to    = param->time_out;
                    up_con_req->con_intv_max = param->intv_max;
                    up_con_req->con_intv_min = param->intv_min;
                    up_con_req->ce_len_max   = param->ce_len_max;
                    up_con_req->ce_len_min   = param->ce_len_min;

                    /* send the message */
                    hci_send_2_controller(up_con_req);
                }
            }
			
            #if (BLE_PERIPHERAL)
 #if (BLE_LECB)
            else
            {
                gapc_proc_con_up_t* p_con_up_proc;
                uint8_t status = l2cap_sig_proc_create(conidx, L2CAP_SIG_PROC_REQ, L2CAP_SIG_PROC_CON_PARAM_UPDATE,
                                                     (l2cap_sig_proc_cb_t) gapc_con_up_continue,
                                                     sizeof(gapc_proc_con_up_t), (l2cap_sig_proc_t**) &(p_con_up_proc));

                if(status == GAP_ERR_NO_ERROR)
                {
                    // prepare operation parameters
                    p_con_up_proc->intv_max = param->intv_max;
                    p_con_up_proc->intv_min = param->intv_min;
                    p_con_up_proc->latency  = param->latency;
                    p_con_up_proc->time_out = param->time_out;

                    // push operation in execution queue
                    l2cap_sig_proc_push(conidx, &(p_con_up_proc->sig));
                }

                else
                {
                    gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, status);
                }
            }
#endif // (BLE_LECB)
            #endif // (BLE_PERIPHERAL)

        }
    }
    return msg_status;
}


/**
 ****************************************************************************************
 * @brief Confirmation or not of Slave connection parameters
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_param_update_cfm_handler(ke_msg_id_t const msgid, struct gapc_param_update_cfm const *cfm,
        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if (state != GAPC_FREE)
    {
        struct gapc_param_update_cmd* cmd = (struct gapc_param_update_cmd*) gapc_get_operation_ptr(conidx, GAPC_OP_LINK_UPD);

        // check if message can be proceed
        if(   (gapc_get_operation(conidx, GAPC_OP_LINK_UPD) == GAPC_UPDATE_PARAMS)
           && (gapc_is_le_feat_supported(conidx, GAP_LE_FEAT_CON_PARAM_REQ_PROC)))
        {
            // if parameters are accepted, update them.
            if(cfm->accept)
            {
                struct hci_le_rem_con_param_req_reply_cmd* con_upd_reply =
                        KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_REM_CON_PARAM_REQ_REPLY_CMD_OPCODE,
                                    hci_le_rem_con_param_req_reply_cmd);

                /* fill up the parameters */
                con_upd_reply->conhdl       = gapc_get_conhdl(conidx);
                con_upd_reply->interval_min = cmd->intv_min;
                con_upd_reply->interval_max = cmd->intv_max;
                con_upd_reply->latency      = cmd->latency;
                con_upd_reply->min_ce_len   = cmd->ce_len_min;
                con_upd_reply->max_ce_len   = cmd->ce_len_max;
                con_upd_reply->timeout      = cmd->time_out;
                /* send the message */
                hci_send_2_controller(con_upd_reply);
            }
            else
            {
                struct hci_le_rem_con_param_req_neg_reply_cmd* con_upd_reply;
                con_upd_reply = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_REM_CON_PARAM_REQ_NEG_REPLY_CMD_OPCODE,
                                             hci_le_rem_con_param_req_neg_reply_cmd);

                /* fill up the parameters */
                con_upd_reply->conhdl = gapc_get_conhdl(conidx);
                // transform HL error to HCI error code.
                con_upd_reply->reason = CO_ERROR_UNACCEPTABLE_CONN_PARAM;

                /* send the message */
                hci_send_2_controller(con_upd_reply);

                // command execution finished
                gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, GAP_ERR_REJECTED);
            }
        }

        else if(gapc_get_operation(conidx, GAPC_OP_LINK_UPD) == GAPC_UPDATE_PARAMS)
        {
            #if (BLE_CENTRAL)
			 #if (BLE_LECB)
            // send response to peer device
            gapc_con_up_send_param_resp(conidx, cmd->pkt_id, cfm->accept);

            // if parameters are accepted, update them.
            if(cfm->accept)
            {
                struct hci_le_con_update_cmd* up_con_req = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_CON_UPDATE_CMD_OPCODE,
                                                                        hci_le_con_update_cmd);

                /* fill up the parameters */
                up_con_req->conhdl       = gapc_get_conhdl(conidx);
                up_con_req->con_latency  = cmd->latency;
                up_con_req->superv_to    = cmd->time_out;
                up_con_req->con_intv_max = cmd->intv_max;
                up_con_req->con_intv_min = cmd->intv_min;
                up_con_req->ce_len_max   = cfm->ce_len_max;
                up_con_req->ce_len_min   = cfm->ce_len_min;

                /* send the message */
                hci_send_2_controller(up_con_req);
            }
            else
            {
                // command execution finished
                gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, GAP_ERR_REJECTED);
            }
			#endif // (BLE_LECB)
            #endif // (BLE_CENTRAL)
        }
    }

    return (KE_MSG_CONSUMED);
}

#if (MIN_STACK)
#if (BLE_PERIPHERAL)
/**
 ****************************************************************************************
 * @brief Handles the reception of GAPC_SET_PREF_SLAVE_LATENCY_CMD message
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */

 int gapc_set_pref_slave_latency_cmd_handler(ke_msg_id_t const msgid, struct gapc_set_pref_slave_latency_cmd *param,
                                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Returned message status
    int msg_status = KE_MSG_CONSUMED;

    // Current connection index
    uint8_t idx = KE_IDX_GET(dest_id);

    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_SET_PREF_SLAVE_LATENCY, GAPC_NO_OP};

    // check if operation can be executed
    msg_status = gapc_process_op(idx, GAPC_OP_LINK_INFO, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // send HCI command
        struct hci_vs_set_pref_slave_latency_cmd *set_latency = KE_MSG_ALLOC(HCI_COMMAND, idx,
         HCI_VS_SET_PREF_SLAVE_LATENCY_CMD_OPCODE, hci_vs_set_pref_slave_latency_cmd);
        set_latency->conhdl    = gapc_get_conhdl(idx);
        set_latency->latency   = param->latency;
        hci_send_2_controller(set_latency);
    }

    return msg_status;
}

/**
 ****************************************************************************************
 * @brief Handles the reception of GAPC_SET_PREF_SLAVE_EVT_DUR_CMD message
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_set_pref_slave_evt_dur_cmd_handler(ke_msg_id_t const msgid, struct gapc_set_pref_slave_evt_dur_cmd *param,
                                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Returned message status
    int msg_status = KE_MSG_CONSUMED;

    // Current connection index
    uint8_t idx = KE_IDX_GET(dest_id);

    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_SET_PREF_SLAVE_EVT_DUR, GAPC_NO_OP};

    // check if operation can be executed
    msg_status = gapc_process_op(idx, GAPC_OP_LINK_INFO, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // send HCI command
        struct hci_vs_set_pref_slave_evt_dur_cmd *set_evt_dur;

        set_evt_dur = KE_MSG_ALLOC(HCI_COMMAND, idx, HCI_VS_SET_PREF_SLAVE_EVT_DUR_CMD_OPCODE,
                                   hci_vs_set_pref_slave_evt_dur_cmd);

        set_evt_dur->conhdl    = gapc_get_conhdl(idx);
        set_evt_dur->duration   = param->duration;
        set_evt_dur->single_tx   = param->single_tx;
        hci_send_2_controller(set_evt_dur);
    }

    return msg_status;
}

#endif // (BLE_PERIPHERAL)

/**
 ****************************************************************************************
 * @brief Handles the reception of GAPC_SET_MAX_RX_SIZE_AND_TIME_CMD message
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_set_max_rx_size_and_time_cmd_handler(ke_msg_id_t const msgid, struct gapc_set_max_rx_size_and_time_cmd *p_param,
                                              ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Returned message status
    int msg_status = KE_MSG_CONSUMED;

    // Current connection index
    uint8_t idx = KE_IDX_GET(dest_id);

    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_SET_MAX_RX_SIZE_AND_TIME, GAPC_NO_OP};

    // check if operation can be executed
    msg_status = gapc_process_op(idx, GAPC_OP_LINK_INFO, p_param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // send HCI command
        struct hci_vs_set_max_rx_size_and_time_cmd* p_set_max_rx_time_size =
                KE_MSG_ALLOC(HCI_COMMAND, idx, HCI_VS_SET_MAX_RX_SIZE_AND_TIME_CMD_OPCODE,
                             hci_vs_set_max_rx_size_and_time_cmd);
        p_set_max_rx_time_size->conhdl    = gapc_get_conhdl(idx);
        p_set_max_rx_time_size->rx_octets = p_param->rx_octets;
        p_set_max_rx_time_size->rx_time   = p_param->rx_time;
        hci_send_2_controller(p_set_max_rx_time_size);
    }

    return msg_status;
}
#endif // (MIN_STACK)
/*
 * GAP HCI HANDLERS
 ****************************************************************************************
 */


#if (BLE_PERIPHERAL)
/**
 ****************************************************************************************
 * @brief Command complete event for HCI VS set preferred slave latency
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 #if (MIN_STACK)
 int hci_vs_set_pref_slave_latency_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *event,
                                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = gapc_get_conidx(event->conhdl);

    if(state != GAPC_FREE)
    {
        /* send command complete event with error code*/
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(event->status));
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Command complete event for HCI VS set preferred slave event duration
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_vs_set_pref_slave_evt_dur_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *event,
                                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = gapc_get_conidx(event->conhdl);

    if(state != GAPC_FREE)
    {
        /* send command complete event with error code*/
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(event->status));
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}
#endif // (MIN_STACK)
#endif // (BLE_PERIPHERAL)

/**
 ****************************************************************************************
 * @brief Command complete event for HCI VS set max rx size and time for the connection
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
#if (BLE_DL_UPD_PRESENT)
 int hci_vs_set_max_rx_size_and_time_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *event,
                                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = gapc_get_conidx(event->conhdl);

    if(state != GAPC_FREE)
    {
        /* send command complete event with error code*/
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(event->status));
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}
#endif


/**
 ****************************************************************************************
 * @brief Handles common status event for connection purpose.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAPM).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_con_update_cmd_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event,
                                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        // finish operation
        if((event->status != CO_ERROR_NO_ERROR) && (gapc_get_operation(conidx, GAPC_OP_LINK_UPD) == GAPC_UPDATE_PARAMS))
        {
            switch(event->status)
            {
                #if (BLE_PERIPHERAL)
                case RW_ERR_HL_TO_HCI(LL_ERR_UNKNOWN_HCI_COMMAND) :
                case RW_ERR_HL_TO_HCI(LL_ERR_COMMAND_DISALLOWED) :
                case RW_ERR_HL_TO_HCI(LL_ERR_UNSUPPORTED) :
                case RW_ERR_HL_TO_HCI(LL_ERR_UNKNOWN_LMP_PDU) :
                case RW_ERR_HL_TO_HCI(LL_ERR_UNSUPPORTED_REMOTE_FEATURE) :
                {
                    gapc_con_t* p_con = gapc_env.p_con[conidx];
                    if(GETB(p_con->fields, GAPC_ROLE) == ROLE_SLAVE)
                    {
                        // Clear parameter request feature in the environment because not supported by peer
                        p_con->peer_features[0] &= ~CO_BIT(GAP_LE_FEAT_CON_PARAM_REQ_PROC);

                        // Reschedule the operation to perform connection update by L2CAP
                        gapc_reschedule_operation(conidx, GAPC_OP_LINK_UPD);
                        break;
                    }
                }
                #endif // (BLE_PERIPHERAL)
                // no break

                default:
                {
                    gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, RW_ERR_HCI_TO_HL(event->status));
                }
                break;
            }
        }
    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Connection update parameter is done. Master role.
 * Slave application should handle the connection update parameter complete event!
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_con_update_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_con_update_cmp_evt const *event,
                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);


    if(state != GAPC_FREE)
    {
        switch(event->status)
        {
            #if (BLE_PERIPHERAL)
            case RW_ERR_HL_TO_HCI(LL_ERR_UNKNOWN_HCI_COMMAND) :
            case RW_ERR_HL_TO_HCI(LL_ERR_COMMAND_DISALLOWED) :
            case RW_ERR_HL_TO_HCI(LL_ERR_UNSUPPORTED) :
            case RW_ERR_HL_TO_HCI(LL_ERR_UNKNOWN_LMP_PDU) :
            case RW_ERR_HL_TO_HCI(LL_ERR_UNSUPPORTED_REMOTE_FEATURE) :
            {
                gapc_con_t* p_con = gapc_env.p_con[conidx];
                if(GETB(p_con->fields, GAPC_ROLE) == ROLE_SLAVE)
                {
                    // Clear parameter request feature in the environment because not supported by peer
                    p_con->peer_features[0] &= ~CO_BIT(GAP_LE_FEAT_CON_PARAM_REQ_PROC);

                    // Reschedule the operation to perform connection update by L2CAP
                    gapc_reschedule_operation(conidx, GAPC_OP_LINK_UPD);
                }
                else
                {
                    gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, RW_ERR_HCI_TO_HL(event->status));
                }
            }
            break;
            #endif // (BLE_PERIPHERAL)
            case GAP_ERR_NO_ERROR :
            {
                struct gapc_param_updated_ind *ind = KE_MSG_ALLOC(GAPC_PARAM_UPDATED_IND,
                                                                  gapc_get_dest_task(conidx), dest_id,
                                                                  gapc_param_updated_ind);
                /* fill up parameters */
                ind->con_interval = event->con_interval;
                ind->con_latency  = event->con_latency;
                ind->sup_to       = event->sup_to;

                /* send message */
                ke_msg_send(ind);

                #if (BLE_PROFILES)
                {
                    gap_con_param_t con_param =
                    {
                        .con_interval = event->con_interval,
                        .con_latency  = event->con_latency,
                        .sup_to       = event->sup_to,
                    };
                    // Inform profiles about new connection parameters
                    prf_con_param_upd(conidx, &con_param);
                }
                #endif /* (BLE_PROFILES) */

                // update connection information for EATT L2CAP collision mitigation
                gatt_con_info_set(conidx, event->con_interval, event->con_latency);
            }
            // no break
            default :
            {
                gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, RW_ERR_HCI_TO_HL(event->status));
            }
            break;
        }
    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}



/**
 ****************************************************************************************
 * @brief Connection update parameter request.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_rem_con_param_req_evt_handler(ke_msg_id_t const msgid, struct hci_le_rem_con_param_req_evt const *event,
                                         ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
     uint8_t state = ke_state_get(dest_id);

     if(state != GAPC_FREE)
     {
         gapc_con_t* p_con = gapc_env.p_con[KE_IDX_GET(dest_id)];
         // send a command to request update of connection parameters
         struct gapc_param_update_cmd* cmd = KE_MSG_ALLOC(GAPC_PARAM_UPDATE_CMD,
                 dest_id, dest_id, gapc_param_update_cmd);

         // Set parameter request feature in the environment because looks to be supported by peer
         p_con->peer_features[0] |= CO_BIT(GAP_LE_FEAT_CON_PARAM_REQ_PROC);

         /* fill up the parameters */
         cmd->operation = GAPC_UPDATE_PARAMS;
         cmd->intv_max = event->interval_max;
         cmd->intv_min = event->interval_min;
         cmd->latency  = event->latency;
         cmd->time_out = event->timeout;
         cmd->ce_len_min = 1;
         cmd->ce_len_max = 1;
         /* send the message */
         ke_msg_send(cmd);
     }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC_CON_UP
