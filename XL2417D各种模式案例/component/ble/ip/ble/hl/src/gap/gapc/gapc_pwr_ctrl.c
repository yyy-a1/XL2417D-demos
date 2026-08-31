/**
 ****************************************************************************************
 *
 * @file gapc_pwr_ctrl.c
 *
 * @brief GAPC Generic Access Profile Connection - LE Power Control
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC Generic Access Profile Connection - LE Power Control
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
#if (BLE_PWR_CTRL)

#include "arch.h"

#include "gap.h"
#include "gapm.h"
#include "gapm_msg.h"
#include "gapc.h"
#include "gapc_msg.h"
#include "gapc_int.h"

#include "hci.h"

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

void gapc_pwr_ctrl_loc_tx_lvl_get(uint8_t conidx, uint8_t operation)
{
    struct hci_le_enh_rd_tx_pwr_lvl_cmd* p_rd_loc_tx_pwr_lvl =
            KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_ENH_RD_TX_PWR_LVL_CMD_OPCODE, hci_le_enh_rd_tx_pwr_lvl_cmd);

    if(p_rd_loc_tx_pwr_lvl != NULL)
    {
        p_rd_loc_tx_pwr_lvl->conhdl = gapc_get_conhdl(conidx);
        switch(operation)
        {
            case GAPC_GET_LOC_TX_PWR_LEVEL_1M:          { p_rd_loc_tx_pwr_lvl->phy = PHY_PWR_1MBPS_VALUE;    } break;
            case GAPC_GET_LOC_TX_PWR_LEVEL_2M:          { p_rd_loc_tx_pwr_lvl->phy = PHY_PWR_2MBPS_VALUE;    } break;
            case GAPC_GET_LOC_TX_PWR_LEVEL_LE_CODED_S8: { p_rd_loc_tx_pwr_lvl->phy = PHY_PWR_S8_CODED_VALUE; } break;
            case GAPC_GET_LOC_TX_PWR_LEVEL_LE_CODED_S2: { p_rd_loc_tx_pwr_lvl->phy = PHY_PWR_S2_CODED_VALUE; } break;
            default: { ASSERT_ERR(0); } break;
        }

        hci_send_2_controller(p_rd_loc_tx_pwr_lvl);
    }
    else
    {
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, GAP_ERR_INSUFF_RESOURCES);
    }
}

void gapc_pwr_ctrl_peer_tx_lvl_get(uint8_t conidx, uint8_t operation)
{
    struct hci_le_rd_remote_tx_pwr_lvl_cmd* p_rd_peer_tx_pwr_lvl =
            KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_RD_REMOTE_TX_PWR_LVL_CMD_OPCODE, hci_le_rd_remote_tx_pwr_lvl_cmd);

    if(p_rd_peer_tx_pwr_lvl != NULL)
    {
        p_rd_peer_tx_pwr_lvl->conhdl = gapc_get_conhdl(conidx);
        switch(operation)
        {
            case GAPC_GET_PEER_TX_PWR_LEVEL_1M:          { p_rd_peer_tx_pwr_lvl->phy = PHY_PWR_1MBPS_VALUE;    } break;
            case GAPC_GET_PEER_TX_PWR_LEVEL_2M:          { p_rd_peer_tx_pwr_lvl->phy = PHY_PWR_2MBPS_VALUE;    } break;
            case GAPC_GET_PEER_TX_PWR_LEVEL_LE_CODED_S8: { p_rd_peer_tx_pwr_lvl->phy = PHY_PWR_S8_CODED_VALUE; } break;
            case GAPC_GET_PEER_TX_PWR_LEVEL_LE_CODED_S2: { p_rd_peer_tx_pwr_lvl->phy = PHY_PWR_S2_CODED_VALUE; } break;
            default: { ASSERT_ERR(0); } break;
        }

        hci_send_2_controller(p_rd_peer_tx_pwr_lvl);
    }
    else
    {
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, GAP_ERR_INSUFF_RESOURCES);
    }
}

/*
 * Message handlers
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handles control of TX power changes reports
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int gapc_tx_pwr_report_ctrl_cmd_handler(ke_msg_id_t const msgid, gapc_tx_pwr_report_ctrl_cmd_t *p_cmd,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_TX_PWR_REPORT_CTRL, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, p_cmd, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        struct hci_le_set_tx_power_rep_en_cmd *p_en =
                KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_SET_TX_POWER_REP_EN_CMD_OPCODE,
                             hci_le_set_tx_power_rep_en_cmd);
        if(p_en != NULL)
        {
            p_en->conhdl       = gapc_get_conhdl(conidx);
            p_en->local_en     = p_cmd->local_en;
            p_en->remote_en    = p_cmd->remote_en;

            hci_send_2_controller(p_en);
        }
        else
        {
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, GAP_ERR_INSUFF_RESOURCES);
        }
    }

    return (msg_status);
}

/**
 ****************************************************************************************
 * @brief Handles control Path Loss Threshold
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int gapc_path_loss_ctrl_cmd_handler(ke_msg_id_t const msgid, gapc_path_loss_ctrl_cmd_t *p_cmd,
                                    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_PATH_LOSS_REPORT_CTRL, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, p_cmd, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        uint8_t status = GAP_ERR_NO_ERROR;

        if(p_cmd->enable) // set reporting parameters
        {
            struct hci_le_set_path_loss_rep_param_cmd *p_params =
                    KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_SET_PATH_LOSS_REP_PARAM_CMD_OPCODE,
                                 hci_le_set_path_loss_rep_param_cmd);
            if(p_params != NULL)
            {
                p_params->conhdl       = gapc_get_conhdl(conidx);
                p_params->hi_thr       = p_cmd->high_threshold;
                p_params->hi_hyst      = p_cmd->high_hysteresis;
                p_params->lo_thr       = p_cmd->low_threshold;
                p_params->lo_hyst      = p_cmd->low_hysteresis;
                p_params->min_time     = p_cmd->min_time;

                hci_send_2_controller(p_params);
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }
        }
        else // disable report
        {
            struct hci_le_set_path_loss_rep_en_cmd *p_dis =
                    KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_SET_PATH_LOSS_REP_EN_CMD_OPCODE,
                                 hci_le_set_path_loss_rep_en_cmd);
            if(p_dis != NULL)
            {
                p_dis->conhdl       = gapc_get_conhdl(conidx);
                p_dis->en           = false;

                hci_send_2_controller(p_dis);
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }
        }
        if(status != GAP_ERR_NO_ERROR)
        {
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);
        }
    }

    return (msg_status);
}

/*
 * HCI Function handlers
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Handles reception of local TX Power level
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_enh_rd_tx_pwr_lvl_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_enh_rd_tx_pwr_lvl_cmd_cmp_evt const *p_evt,
                                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_evt->conhdl);

    if(ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx)) != GAPC_FREE)
    {
        if(p_evt->status == CO_ERROR_NO_ERROR)
        {
            // Trigger Local power indication
            gapc_loc_tx_pwr_ind_t *p_tx_pwr_ind =
                    KE_MSG_ALLOC(GAPC_LOC_TX_PWR_IND, gapc_get_requester(conidx, GAPC_OP_LINK_INFO),
                                 dest_id, gapc_loc_tx_pwr_ind);
            if(p_tx_pwr_ind != NULL)
            {
                p_tx_pwr_ind->phy         = p_evt->phy;
                p_tx_pwr_ind->tx_pwr      = p_evt->curr_tx_pwr_lvl;
                p_tx_pwr_ind->max_tx_pwr  = p_evt->max_tx_pwr_lvl;

                ke_msg_send(p_tx_pwr_ind);
            }
        }

        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(p_evt->status));
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles Path loss param command complete event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_set_path_loss_param_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_set_path_loss_rep_param_cmd_cmp_evt const *p_evt,
                                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_evt->conhdl);

    if(ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx)) != GAPC_FREE)
    {
        // Enable path loss report if succeed
        if(p_evt->status == CO_ERROR_NO_ERROR)
        {
            struct hci_le_set_path_loss_rep_en_cmd *p_en =
                    KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_SET_PATH_LOSS_REP_EN_CMD_OPCODE,
                            hci_le_set_path_loss_rep_en_cmd);

            if(p_en != NULL)
            {
                p_en->conhdl       = gapc_get_conhdl(conidx);
                p_en->en           = true;
                hci_send_2_controller(p_en);
            }
            else
            {
                gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, GAP_ERR_INSUFF_RESOURCES);
            }
        }
        // else reject
        else
        {
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(p_evt->status));
        }

    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles Path loss enable command complete event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_set_path_loss_en_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_set_path_loss_rep_en_cmd_cmp_evt const *p_evt,
                                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_evt->conhdl);

    if(ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx)) != GAPC_FREE)
    {
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(p_evt->status));
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles Enable TX power reports command complete event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_set_tx_pwr_rep_en_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_set_tx_power_rep_en_cmd_cmp_evt const *p_evt,
                                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_evt->conhdl);

    if(ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx)) != GAPC_FREE)
    {
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(p_evt->status));
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles common command status events from HCI.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] event     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_SMP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_rd_remote_tx_pwr_lvl_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *p_evt,
                                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Connection Index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx)) != GAPC_FREE)
    {
        if(p_evt->status != CO_ERROR_NO_ERROR)
        {
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(p_evt->status));
        }
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of a TX power change event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_tx_power_rep_evt_handler(ke_msg_id_t const msgid, struct hci_le_tx_power_rep_evt const *p_evt,
                                    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_evt->conhdl);

    if(ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx)) != GAPC_FREE)
    {
        switch(p_evt->reason)
        {
            case BLE_PWR_HCI_REQ:
            {
                if(p_evt->status == CO_ERROR_NO_ERROR)
                {
                    // Trigger Remote power indication
                    gapc_peer_tx_pwr_ind_t *p_tx_pwr_ind =
                            KE_MSG_ALLOC(GAPC_PEER_TX_PWR_IND, gapc_get_requester(conidx, GAPC_OP_LINK_INFO),
                                         dest_id, gapc_peer_tx_pwr_ind);
                    if(p_tx_pwr_ind != NULL)
                    {
                        p_tx_pwr_ind->phy    = p_evt->phy;
                        p_tx_pwr_ind->tx_pwr = p_evt->tx_pwr;
                        p_tx_pwr_ind->flags  = p_evt->flags;

                        ke_msg_send(p_tx_pwr_ind);
                    }
                }

                gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(p_evt->status));
            } break;

            case BLE_PWR_LOC_TX_CHG:
            {
                // Trigger local power change indication
                gapc_loc_tx_pwr_report_ind_t *p_loc_tx_pwr_rep_ind =
                        KE_MSG_ALLOC(GAPC_LOC_TX_PWR_REPORT_IND, gapc_get_dest_task(conidx),
                                     dest_id, gapc_loc_tx_pwr_report_ind);
                if(p_loc_tx_pwr_rep_ind != NULL)
                {
                    p_loc_tx_pwr_rep_ind->phy    = p_evt->phy;
                    p_loc_tx_pwr_rep_ind->tx_pwr = p_evt->tx_pwr;
                    p_loc_tx_pwr_rep_ind->flags  = p_evt->flags;
                    p_loc_tx_pwr_rep_ind->delta  = p_evt->delta;

                    ke_msg_send(p_loc_tx_pwr_rep_ind);
                }
            } break;

            case BLE_PWR_REM_TX_CHG:
            {
                // Trigger remote power change indication
                gapc_peer_tx_pwr_report_ind_t *p_peer_tx_pwr_rep_ind =
                        KE_MSG_ALLOC(GAPC_PEER_TX_PWR_REPORT_IND, gapc_get_dest_task(conidx),
                                     dest_id, gapc_peer_tx_pwr_report_ind);
                if(p_peer_tx_pwr_rep_ind != NULL)
                {
                    p_peer_tx_pwr_rep_ind->phy    = p_evt->phy;
                    p_peer_tx_pwr_rep_ind->tx_pwr = p_evt->tx_pwr;
                    p_peer_tx_pwr_rep_ind->flags  = p_evt->flags;
                    p_peer_tx_pwr_rep_ind->delta  = p_evt->delta;

                    ke_msg_send(p_peer_tx_pwr_rep_ind);
                }
            } break;
            default: { /* Nothing to do */ } break;
        }
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of a patg kiss change event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_path_loss_threshold_evt_handler(ke_msg_id_t const msgid, struct hci_le_path_loss_threshold_evt const *p_evt,
                                           ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_evt->conhdl);

    if(ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx)) != GAPC_FREE)
    {
        // Trigger Path Loss Threshold Indication
        gapc_path_loss_threshold_ind_t *p_ind =
                KE_MSG_ALLOC(GAPC_PATH_LOSS_THRESHOLD_IND, gapc_get_dest_task(conidx),
                        dest_id, gapc_path_loss_threshold_ind);
        if(p_ind != NULL)
        {
            p_ind->curr_path_loss = p_evt->curr_path_loss;
            p_ind->zone_entered   = p_evt->zone_entered;

            ke_msg_send(p_ind);
        }
    }

    return (KE_MSG_CONSUMED);
}

#endif // (BLE_PWR_CTRL)
#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC
