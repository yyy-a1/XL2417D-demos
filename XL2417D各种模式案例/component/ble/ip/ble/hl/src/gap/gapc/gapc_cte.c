/**
 ****************************************************************************************
 *
 * @file gapc_cte.c
 *
 * @brief Generic Access Profile - Constant Tone Extension implementation.
 *
 * Copyright (C) RivieraWaves 2009-2018
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC_CTE Generic Access Profile - Constant Tone Extension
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
#if (BLE_AOA | BLE_AOD)

#include "arch.h"

#include "gap.h"
#include "gapm.h"
#include "gapm_msg.h"
#include "gapc.h"
#include "gapc_msg.h"
#include "gapc_int.h"

#include "hci.h"

#include "co_math.h"

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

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

/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handles modification of CTE transmission parameters.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int gapc_cte_tx_cfg_cmd_handler(ke_msg_id_t const msgid, struct gapc_cte_tx_cfg_cmd *p_cmd,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_CTE_TX_CFG, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, p_cmd, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // Update controller parameters
        uint8_t cursor;
        struct hci_le_set_con_cte_tx_param_cmd *p_cte_param = KE_MSG_ALLOC(HCI_COMMAND, conidx,
                                                                           HCI_LE_SET_CON_CTE_TX_PARAM_CMD_OPCODE,
                                                                           hci_le_set_con_cte_tx_param_cmd);

        p_cte_param->conhdl                 = gapc_get_conhdl(conidx);
        p_cte_param->cte_types              = p_cmd->cte_types;
        p_cte_param->switching_pattern_len  = p_cmd->switching_pattern_len;

        for(cursor = 0 ; cursor < co_min(MAX_SWITCHING_PATTERN_LEN, p_cmd->switching_pattern_len) ; cursor ++)
        {
            p_cte_param->antenna_id[cursor] = p_cmd->antenna_id[cursor] ;
        }
        hci_send_2_controller(p_cte_param);
    }

    return (msg_status);
}

/**
 ****************************************************************************************
 * @brief Handles modification of CTE reception parameters.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int gapc_cte_rx_cfg_cmd_handler(ke_msg_id_t const msgid, struct gapc_cte_rx_cfg_cmd *p_cmd,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_CTE_RX_CFG, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, p_cmd, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // Update controller parameters
        uint8_t cursor;
        struct hci_le_set_con_cte_rx_param_cmd *p_cte_param = KE_MSG_ALLOC(HCI_COMMAND, conidx,
                                                                           HCI_LE_SET_CON_CTE_RX_PARAM_CMD_OPCODE,
                                                                           hci_le_set_con_cte_rx_param_cmd);

        p_cte_param->conhdl                  = gapc_get_conhdl(conidx);
        p_cte_param->sampl_en                = p_cmd->sample_en;
        p_cte_param->slot_dur                = p_cmd->slot_dur;
        p_cte_param->switching_pattern_len   = p_cmd->switching_pattern_len;

        for(cursor = 0 ; cursor < co_min(MAX_SWITCHING_PATTERN_LEN, p_cmd->switching_pattern_len) ; cursor ++)
        {
            p_cte_param->antenna_id[cursor]  = p_cmd->antenna_id[cursor] ;
        }
        hci_send_2_controller(p_cte_param);
    }

    return (msg_status);
}

/**
 ****************************************************************************************
 * @brief Handles control of CTE request control.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int gapc_cte_req_ctrl_cmd_handler(ke_msg_id_t const msgid, struct gapc_cte_req_ctrl_cmd *p_cmd,
                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_CTE_REQ_CTRL, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, p_cmd, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        struct hci_le_con_cte_req_en_cmd *p_cte_en = KE_MSG_ALLOC(HCI_COMMAND, conidx,
                                                                  HCI_LE_CON_CTE_REQ_EN_CMD_OPCODE,
                                                                  hci_le_con_cte_req_en_cmd);
        p_cte_en->conhdl       = gapc_get_conhdl(conidx);
        p_cte_en->en           = p_cmd->enable;
        p_cte_en->cte_req_intv = p_cmd->interval;
        p_cte_en->req_cte_len  = p_cmd->cte_len;
        p_cte_en->req_cte_type = p_cmd->cte_type;

        hci_send_2_controller(p_cte_en);
    }

    return (msg_status);
}

/**
 ****************************************************************************************
 * @brief Handles control of CTE response control.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int gapc_cte_rsp_ctrl_cmd_handler(ke_msg_id_t const msgid, struct gapc_cte_rsp_ctrl_cmd *p_cmd,
                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_CTE_RSP_CTRL, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, p_cmd, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        struct hci_le_con_cte_rsp_en_cmd *p_cte_en = KE_MSG_ALLOC(HCI_COMMAND, conidx,
                                                                  HCI_LE_CON_CTE_RSP_EN_CMD_OPCODE,
                                                                  hci_le_con_cte_rsp_en_cmd);
        p_cte_en->conhdl       = gapc_get_conhdl(conidx);
        p_cte_en->en           = p_cmd->enable;

        hci_send_2_controller(p_cte_en);
    }

    return (msg_status);
}


/**
 ****************************************************************************************
 * @brief Handles constant tone extension HCI Command complete events
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_cte_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *p_cmp_evt,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_cmp_evt->conhdl);
    // Current process state
    uint8_t state  = ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx));

    if(state != GAPC_FREE)
    {
        uint8_t status;

        // ensure that CTE operation on-going
        switch (gapc_get_operation(conidx, GAPC_OP_LINK_INFO))
        {
            case GAPC_CTE_TX_CFG:
            case GAPC_CTE_RX_CFG:
            case GAPC_CTE_REQ_CTRL:
            case GAPC_CTE_RSP_CTRL:
            {
                status = RW_ERR_HCI_TO_HL(p_cmp_evt->status);
            } break;
            default: { status = GAP_ERR_PROTOCOL_PROBLEM; } break;
        }

        // complete operation execution
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles reception of an IQ report event over a BLE connection
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_con_iq_report_evt_handler(ke_msg_id_t const msgid, struct hci_le_con_iq_report_evt const *p_evt,
                                     ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_evt->conhdl);
    // Current process state
    uint8_t state  = ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx));

    if(state != GAPC_FREE)
    {
        uint8_t cursor;
        // allocate a IQ report for application
        struct gapc_cte_iq_report_ind *p_ind = KE_MSG_ALLOC_DYN(GAPC_CTE_IQ_REPORT_IND, gapc_get_dest_task(conidx),
                                                                dest_id, gapc_cte_iq_report_ind,
                                                                p_evt->sample_cnt * sizeof(struct gap_iq_sample));
        // Fill the message
        p_ind->rx_phy               = p_evt->rx_phy;
        p_ind->data_channel_idx     = p_evt->data_channel_idx;
        p_ind->rssi                 = p_evt->rssi;
        p_ind->rssi_antenna_id      = p_evt->rssi_antenna_id;
        p_ind->cte_type             = p_evt->cte_type;
        p_ind->slot_dur             = p_evt->slot_dur;
        p_ind->pkt_status           = p_evt->pkt_status;
        p_ind->con_evt_cnt          = p_evt->con_evt_cnt;
        p_ind->nb_samples           = p_evt->sample_cnt;

        for (cursor = 0 ; cursor < p_evt->sample_cnt ; cursor++)
        {
            p_ind->sample[cursor].i = p_evt->iq_sample[cursor].i;
            p_ind->sample[cursor].q = p_evt->iq_sample[cursor].q;
        }

        ke_msg_send(p_ind);
    }

    return (KE_MSG_CONSUMED);
}

#endif // (BLE_AOA | BLE_AOD)
#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC_CTE
