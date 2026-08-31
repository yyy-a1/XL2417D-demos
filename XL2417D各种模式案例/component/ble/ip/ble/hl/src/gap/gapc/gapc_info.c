/**
 ****************************************************************************************
 *
 * @file gapc_info.c
 *
 * @brief GAPC Generic Access Profile Connection - Connection information
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC Generic Access Profile Connection - Connection information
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

#include "arch.h"

#include "gap.h"
#include "gapm.h"
#include "gapm_msg.h"
#include "gapc.h"
#include "gapc_msg.h"
#include "gapc_int.h"
#include "gatt.h"
#include "co_endian.h"
#include "co_utils.h"
#include "co_math.h"
#include <string.h>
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

/**
 ****************************************************************************************
 * @brief Handles request to retrieve connection informations.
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
#if (MIN_STACK)
 int gapc_get_info_cmd_handler(ke_msg_id_t const msgid, struct gapc_get_info_cmd *param,
                              ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_GET_PEER_NAME, GAPC_GET_PEER_APPEARANCE,
            GAPC_GET_PEER_SLV_PREF_PARAMS, GAPC_GET_ADDR_RESOL_SUPP, GAPC_GET_PEER_VERSION,
            GAPC_GET_PEER_FEATURES, GAPC_GET_CON_RSSI, GAPC_GET_CON_CHANNEL_MAP,
            GAPC_GET_LE_PING_TO, GAPC_GET_PHY, GAPC_GET_CHAN_SEL_ALGO, GAPC_GET_PEER_DB_HASH,
            GAPC_GET_LOC_TX_PWR_LEVEL_1M, GAPC_GET_LOC_TX_PWR_LEVEL_2M, GAPC_GET_LOC_TX_PWR_LEVEL_LE_CODED_S8,
            GAPC_GET_LOC_TX_PWR_LEVEL_LE_CODED_S2, GAPC_GET_PEER_TX_PWR_LEVEL_1M, GAPC_GET_PEER_TX_PWR_LEVEL_2M,
            GAPC_GET_PEER_TX_PWR_LEVEL_LE_CODED_S8, GAPC_GET_PEER_TX_PWR_LEVEL_LE_CODED_S2,
            GAPC_GET_RSLV_PRIV_ADDR_ONLY, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        /// check operation
        switch(param->operation)
        {
            case GAPC_GET_PEER_NAME:
            case GAPC_GET_PEER_APPEARANCE:
            case GAPC_GET_PEER_SLV_PREF_PARAMS:
            case GAPC_GET_ADDR_RESOL_SUPP:
            case GAPC_GET_PEER_DB_HASH:
            case GAPC_GET_RSLV_PRIV_ADDR_ONLY:
            {
                uint16_t status;
                #if (BLE_GATT_CLI)
                status = gapc_cli_info_get(conidx, param->operation);
                #else
                status = GAP_ERR_NOT_SUPPORTED;
                #endif // (BLE_GATT_CLI)
                if(status != GAP_ERR_NO_ERROR)
                {
                    gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);
                }
            }
            break;

            case GAPC_GET_PEER_VERSION:
            {
                /* allocate read version message */
                struct hci_rd_rem_ver_info_cmd *read_ver = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_RD_REM_VER_INFO_CMD_OPCODE, hci_rd_rem_ver_info_cmd);

                read_ver->conhdl = gapc_get_conhdl(conidx);

                /* send the message */
                hci_send_2_controller(read_ver);
            }
            break;

            case GAPC_GET_PEER_FEATURES:
            {
                /* allocate read feature message */
                struct hci_le_rd_rem_feats_cmd *read_feat = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_RD_REM_FEATS_CMD_OPCODE, hci_le_rd_rem_feats_cmd);

                read_feat->conhdl = gapc_get_conhdl(conidx);

                /* send the message */
                hci_send_2_controller(read_feat);
            }
            break;

            case GAPC_GET_CON_RSSI:
            {
                /* allocate read rssi message */
                struct hci_basic_conhdl_cmd *rd_rssi = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_RD_RSSI_CMD_OPCODE, hci_basic_conhdl_cmd);

                rd_rssi->conhdl = gapc_get_conhdl(conidx);

                /* message send */
                hci_send_2_controller(rd_rssi);
            }
            break;
#if (MIN_STACK)
            // retrieve connection channel map
            case GAPC_GET_CON_CHANNEL_MAP:
            {
                /* allocate read rssi message */
                struct hci_basic_conhdl_cmd* rd_ch_map = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_RD_CHNL_MAP_CMD_OPCODE, hci_basic_conhdl_cmd);

                rd_ch_map->conhdl = gapc_get_conhdl(conidx);

                /* message send */
                hci_send_2_controller(rd_ch_map);
            }
            break;
            case GAPC_GET_LE_PING_TO:
            {
               /* allocate get timeout message */
               struct hci_rd_auth_payl_to_cmd* rd_ping_to = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_RD_AUTH_PAYL_TO_CMD_OPCODE, hci_rd_auth_payl_to_cmd);

               rd_ping_to->conhdl = gapc_get_conhdl(conidx);

               /* message send */
               hci_send_2_controller(rd_ping_to);
            }
            break;
            case GAPC_GET_PHY:
            {
                struct hci_le_rd_phy_cmd* rd_phy = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_RD_PHY_CMD_OPCODE, hci_le_rd_phy_cmd);
                rd_phy->conhdl = gapc_get_conhdl(conidx);
                hci_send_2_controller(rd_phy);
            } break;
            case GAPC_GET_CHAN_SEL_ALGO:
            {
                // Allocate GAPC_CHAN_SEL_ALGO_IND
                struct gapc_chan_sel_algo_ind *p_ind = KE_MSG_ALLOC(GAPC_CHAN_SEL_ALGO_IND,
                                                                    src_id, dest_id,
                                                                    gapc_chan_sel_algo_ind);

                // Fill up parameters
                p_ind->chan_sel_algo = gapc_get_chan_sel_algo(conidx);

                // Send the message
                ke_msg_send(p_ind);

                // Send the complete event message
                gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, GAP_ERR_NO_ERROR);
            } break;

            #if (BLE_PWR_CTRL)
            /// Retrieve Local PHY Power
            case GAPC_GET_LOC_TX_PWR_LEVEL_1M:
            case GAPC_GET_LOC_TX_PWR_LEVEL_2M:
            case GAPC_GET_LOC_TX_PWR_LEVEL_LE_CODED_S8:
            case GAPC_GET_LOC_TX_PWR_LEVEL_LE_CODED_S2:
            {
                gapc_pwr_ctrl_loc_tx_lvl_get(conidx, param->operation);
            } break;
            /// Retrieve Remote PHY Power
            case GAPC_GET_PEER_TX_PWR_LEVEL_1M:
            case GAPC_GET_PEER_TX_PWR_LEVEL_2M:
            case GAPC_GET_PEER_TX_PWR_LEVEL_LE_CODED_S8:
            case GAPC_GET_PEER_TX_PWR_LEVEL_LE_CODED_S2:
            {
                gapc_pwr_ctrl_peer_tx_lvl_get(conidx, param->operation);
            } break;
#endif // (MIN_STACK)
            #endif // (BLE_PWR_CTRL)
            default: { /*  Could not enter here  */ } break;
        };
    }

    return msg_status;
}
#endif // (MIN_STACK)

/**
 ****************************************************************************************
 * @brief Handles Read version command completed event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAPM).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_rd_rem_ver_info_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_rd_rem_ver_info_cmp_evt const *cmp_evt,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        uint8_t status = GAP_ERR_PROTOCOL_PROBLEM;

        if (gapc_get_operation(conidx, GAPC_OP_LINK_INFO) == GAPC_GET_PEER_VERSION)
        {
            if((cmp_evt->status == CO_ERROR_NO_ERROR))
            {
                status = GAP_ERR_NO_ERROR;
                // create version indication message.
                struct gapc_peer_version_ind * version_ind =
                        KE_MSG_ALLOC(GAPC_PEER_VERSION_IND, gapc_get_requester(conidx, GAPC_OP_LINK_INFO),
                                KE_BUILD_ID(TASK_GAPC, conidx),gapc_peer_version_ind);

                // LMP version
                version_ind->lmp_vers    = cmp_evt->vers;
                // LMP subversion
                version_ind->lmp_subvers = cmp_evt->subvers;
                // Manufacturer name
                version_ind->compid      = cmp_evt->compid;
                // send indication
                ke_msg_send(version_ind);

                // Slave Connection parameters request feature only supported by device version >= 4.1
                if(version_ind->lmp_vers <= BT40_VERSION)
                {
                    // Clear parameter request feature in the environment because not supported by peer
                    p_con->peer_features[0] &= ~CO_BIT(GAP_LE_FEAT_CON_PARAM_REQ_PROC);
                }
            }
            else
            {
                status = RW_ERR_HCI_TO_HL(cmp_evt->status);
            }
        }
        /* send command complete event */
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);

    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles Read version command completed event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAPM).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_rd_rem_feats_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_rd_rem_feats_cmd_cmp_evt const *cmp_evt,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        uint8_t status = GAP_ERR_PROTOCOL_PROBLEM;

        if (gapc_get_operation(conidx, GAPC_OP_LINK_INFO) == GAPC_GET_PEER_FEATURES)
        {
            if((cmp_evt->status == CO_ERROR_NO_ERROR))
            {
                status = GAP_ERR_NO_ERROR;
                // create feature indication message.
                struct gapc_peer_features_ind * features_ind =
                        KE_MSG_ALLOC(GAPC_PEER_FEATURES_IND, gapc_get_requester(conidx, GAPC_OP_LINK_INFO),
                                KE_BUILD_ID(TASK_GAPC, conidx), gapc_peer_features_ind);

                //save peer feature in the environment
                memcpy(p_con->peer_features, cmp_evt->le_feats.feats, LE_FEATS_LEN);

                // fill parameters
                memcpy(features_ind->features, cmp_evt->le_feats.feats, LE_FEATS_LEN);
                // send indication
                ke_msg_send(features_ind);
            }
            else
            {
                status = RW_ERR_HCI_TO_HL(cmp_evt->status);

                #if (BLE_PERIPHERAL)
                if(GETB(p_con->fields, GAPC_ROLE) == ROLE_SLAVE)
                {
                    switch(status)
                    {
                        case LL_ERR_UNKNOWN_HCI_COMMAND:
                        case LL_ERR_COMMAND_DISALLOWED:
                        case LL_ERR_UNSUPPORTED:
                        case LL_ERR_UNKNOWN_LMP_PDU:
                        case LL_ERR_UNSUPPORTED_REMOTE_FEATURE:
                        {
                            // Clear parameter request feature in the environment because not supported by peer
                            p_con->peer_features[0] &= ~CO_BIT(GAP_LE_FEAT_CON_PARAM_REQ_PROC);
                        }
                        break;
                        default: /* Nothing to do */ break;
                    }
                }
                #endif // (BLE_PERIPHERAL)
            }
        }
        /* send command complete event */
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);

    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles read RSSI command completed event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
#if (MIN_STACK)
 int hci_rd_rssi_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_rd_rssi_cmd_cmp_evt const *cmp_evt,
                                    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        uint8_t status = GAP_ERR_PROTOCOL_PROBLEM;
        if (gapc_get_operation(conidx, GAPC_OP_LINK_INFO) == GAPC_GET_CON_RSSI)
        {
            if((cmp_evt->status == CO_ERROR_NO_ERROR))
            {
                status = GAP_ERR_NO_ERROR;
                // create rssi indication message.
                struct gapc_con_rssi_ind * rssi_ind =
                        KE_MSG_ALLOC(GAPC_CON_RSSI_IND, gapc_get_requester(conidx, GAPC_OP_LINK_INFO),
                                KE_BUILD_ID(TASK_GAPC, conidx), gapc_con_rssi_ind);

                // fill parameters
                rssi_ind->rssi = cmp_evt->rssi;

                // send indication
                ke_msg_send(rssi_ind);
            }
            else
            {
                status = RW_ERR_HCI_TO_HL(cmp_evt->status);
            }
        }
        /* send command complete event */
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);

    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles read Channel Map command completed event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAPM).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_rd_chnl_map_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_rd_chnl_map_cmd_cmp_evt const *cmp_evt,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        uint8_t status = GAP_ERR_PROTOCOL_PROBLEM;
        if (gapc_get_operation(conidx, GAPC_OP_LINK_INFO) == GAPC_GET_CON_CHANNEL_MAP)
        {
            if((cmp_evt->status == CO_ERROR_NO_ERROR))
            {
                status = GAP_ERR_NO_ERROR;
               // create rssi indication message.
               struct gapc_con_channel_map_ind * ch_map_ind =
                       KE_MSG_ALLOC(GAPC_CON_CHANNEL_MAP_IND, gapc_get_requester(conidx, GAPC_OP_LINK_INFO),
                                KE_BUILD_ID(TASK_GAPC, conidx), gapc_con_channel_map_ind);

                // fill parameters
                memcpy(&(ch_map_ind->ch_map), &(cmp_evt->ch_map), sizeof(struct le_chnl_map));

                // send indication
                ke_msg_send(ch_map_ind);
            }
            else
            {
                status = RW_ERR_HCI_TO_HL(cmp_evt->status);
            }
        }
        /* send command complete event */
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);

    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Read LE PHY Command complete event
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_rd_phy_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_rd_phy_cmd_cmp_evt const *event,
                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = gapc_get_conidx(event->conhdl);

    if(state != GAPC_FREE)
    {
        if(event->status == CO_ERROR_NO_ERROR)
        {
            struct gapc_le_phy_ind* phy_ind = KE_MSG_ALLOC(GAPC_LE_PHY_IND, gapc_get_dest_task(conidx), dest_id, gapc_le_phy_ind);

            phy_ind->rx_phy = event->rx_phy;
            phy_ind->tx_phy = event->tx_phy;

            ke_msg_send(phy_ind);
        }

        /* send command complete event with error code*/
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(event->status));
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief LE ping read timeout value
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_rd_auth_payl_to_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_rd_auth_payl_to_cmd_cmp_evt const *event,
                                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        if(event->status == GAP_ERR_NO_ERROR)
        {
            struct gapc_le_ping_to_val_ind *ind = KE_MSG_ALLOC(GAPC_LE_PING_TO_VAL_IND, gapc_get_requester(conidx, GAPC_OP_LINK_INFO),
                         dest_id, gapc_le_ping_to_val_ind);

            /* fill up parameters */

            ind->timeout       = event->auth_payl_to;

            /* send message */
            ke_msg_send(ind);
        }

        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(event->status));
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}
#endif // (MIN_STACK)
#if (MIN_STACK)
 void gapc_info_send(uint8_t conidx, uint8_t operation, uint16_t hdl, uint16_t length, const uint8_t* p_val)
{
    uint16_t msg_data_len = 0;
    struct gapc_peer_att_info_ind * p_ind;
    uint16_t dest_task = gapc_get_requester(conidx, GAPC_OP_LINK_INFO);

    // Command initiated by GAPC, forward value to default task
    if(KE_TYPE_GET(dest_task) == TASK_GAPC)
    {
        dest_task = gapc_get_dest_task(conidx);
    }

    if(operation == GAPC_GET_PEER_NAME)
    {
        msg_data_len = length;
    }

    // create name information indication message.
    p_ind =  KE_MSG_ALLOC_DYN(GAPC_PEER_ATT_INFO_IND, dest_task, KE_BUILD_ID(TASK_GAPC, conidx),
                              gapc_peer_att_info_ind, msg_data_len);

    if(p_ind != NULL)
    {
        p_ind->handle             = hdl;

        // retrieve operation present in dummy
        switch(operation)
        {
            case GAPC_GET_PEER_NAME:
            {
                p_ind->req              = GAPC_DEV_NAME;

                p_ind->info.name.value_length = length;
                memcpy(p_ind->info.name.value, p_val, length);
            }
            break;

            case GAPC_GET_PEER_APPEARANCE:
            {
                p_ind->req             = GAPC_DEV_APPEARANCE;
                p_ind->info.appearance = co_btohs(co_read16p(p_val));
            }
            break;

            case GAPC_GET_PEER_SLV_PREF_PARAMS:
            {
                p_ind->req                                = GAPC_DEV_SLV_PREF_PARAMS;
                p_ind->info.slv_pref_params.con_intv_min  = co_btohs(co_read16p(&(p_val[0])));
                p_ind->info.slv_pref_params.con_intv_max  = co_btohs(co_read16p(&(p_val[2])));
                p_ind->info.slv_pref_params.slave_latency = co_btohs(co_read16p(&(p_val[4])));
                p_ind->info.slv_pref_params.conn_timeout  = co_btohs(co_read16p(&(p_val[6])));
            }
            break;

            case GAPC_GET_ADDR_RESOL_SUPP:
            {
                p_ind->req                 = GAPC_DEV_CTL_ADDR_RESOL;
                p_ind->info.ctl_addr_resol = p_val[0];
            }
            break;

            case GAPC_GET_RSLV_PRIV_ADDR_ONLY:
            {
                p_ind->req                 = GAPC_DEV_RSLV_PRIV_ADDR_ONLY;
                p_ind->info.ctl_addr_resol = p_val[0];
            }
            break;

            case GAPC_CLI_FEAT_EN:
            case GAPC_GET_PEER_DB_HASH:
            {
                p_ind->req = GAPC_DEV_DB_HASH;
                memcpy(p_ind->info.hash, p_val, GATT_DB_HASH_LEN);
            } break;

            default: /* Do Nothing */ break;
        }

        // send indication
        ke_msg_send(p_ind);
    }
}
#endif // (MIN_STACK)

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
 int hci_rem_info_cmd_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        if (event->status != CO_ERROR_NO_ERROR)
        {
            /* send command complete event with error */
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(event->status));
        }
    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handle reception of HCI LE Channel Selection Algorithm event.
 *
 * @param[in] opcode      Operation code of received message
 * @param[in] p_event     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
#if (MIN_STACK)
 int hci_le_ch_sel_algo_evt_handler(uint16_t opcode, struct hci_le_ch_sel_algo_evt const *p_evt)
{
    uint8_t conidx = gapc_get_conidx(p_evt->conhdl);

    if (conidx != GAP_INVALID_CONIDX)
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        p_con->chan_sel_algo = p_evt->ch_sel_algo;
    }

    return (KE_MSG_CONSUMED);
}

 uint8_t gapc_get_chan_sel_algo(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t ret =  ROLE_MASTER;

    if (p_con != NULL)
    {
        ret = p_con->chan_sel_algo;
    }

    return ret;
}
#endif // (MIN_STACK)
 bool gapc_is_le_feat_supported(uint8_t conidx, uint8_t feature)
{
    bool supported = false;
    if ((conidx < BLE_CONNECTION_MAX) && (feature < GAP_LE_FEAT_MAX))
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        if(p_con != NULL)
        {
            supported = ((p_con->peer_features[feature >> 3] & CO_BIT(feature & 0x7)) != 0);
        }
    }

    return (supported);
}


#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC
