/**
 ****************************************************************************************
 *
 * @file gapc_dle.c
 *
 * @brief GAPC Generic Access Profile Connection - Data Length Extension
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC Generic Access Profile Connection - Data Length Extension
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
#if (BLE_DL_UPD_PRESENT)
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


/**
 ****************************************************************************************
 * @brief Basic Command complete event
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_set_data_len_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *event,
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
 * @brief Handles the reception of GAPC_SET_LE_PKT_SIZE_CMD message
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_set_le_pkt_size_handler(ke_msg_id_t const msgid,
                                struct gapc_set_le_pkt_size_cmd *param,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_SET_LE_PKT_SIZE, GAPC_NO_OP};

    // Current connection index
    uint8_t idx = KE_IDX_GET(dest_id);

    // check if operation can be executed
    int msg_status = gapc_process_op(idx, GAPC_OP_LINK_INFO, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // send HCI command
        struct hci_le_set_data_len_cmd *set_data = KE_MSG_ALLOC(HCI_COMMAND, idx,
         HCI_LE_SET_DATA_LEN_CMD_OPCODE, hci_le_set_data_len_cmd);

        set_data->conhdl    = gapc_get_conhdl(idx);
        set_data->tx_octets = param->tx_octets;
        set_data->tx_time   = param->tx_time;

        /* send the message */
        hci_send_2_controller(set_data);
    }

    return msg_status;
}

/**
 ****************************************************************************************
 * @brief Set Data Length extension event.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_data_len_chg_evt_handler(ke_msg_id_t const msgid, struct hci_le_data_len_chg_evt const *event,
                                    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);

    if(state != GAPC_FREE)
    {
        struct gapc_le_pkt_size_ind *ind = KE_MSG_ALLOC(GAPC_LE_PKT_SIZE_IND, gapc_get_dest_task(KE_IDX_GET(dest_id)),
            dest_id, gapc_le_pkt_size_ind);

        /* fill up parameters */
        ind->max_rx_octets  = event->max_rx_octets;
        ind->max_rx_time    = event->max_rx_time;
        ind->max_tx_octets  = event->max_tx_octets;
        ind->max_tx_time    = event->max_tx_time;

        /* send message */
        ke_msg_send(ind);
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}
#endif // (BLE_DL_UPD_PRESENT)
#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC
