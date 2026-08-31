/**
 ****************************************************************************************
 *
 * @file gapc_phy_up.c
 *
 * @brief GAPC Generic Access Profile Connection - PHY Update
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC Generic Access Profile Connection - PHY Update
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

#if (BLE_PHY_UP_PRESENT)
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
 * @brief Handles the reception of GAPC_SET_PHY_CMD message
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_set_phy_cmd_handler(ke_msg_id_t const msgid, struct gapc_set_phy_cmd *param,
                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_SET_PHY, GAPC_NO_OP};

    // Current connection index
    uint8_t idx = KE_IDX_GET(dest_id);

    // check if operation can be executed
    int msg_status = gapc_process_op(idx, GAPC_OP_LINK_UPD, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // send HCI command
        struct hci_le_set_phy_cmd *set_phy = KE_MSG_ALLOC(HCI_COMMAND, idx,
                HCI_LE_SET_PHY_CMD_OPCODE, hci_le_set_phy_cmd);

        set_phy->conhdl    = gapc_get_conhdl(idx);

        // Fill data
        set_phy->all_phys  = (param->tx_phy == GAP_PHY_ANY) ? ALL_PHYS_TX_NO_PREF : 0;
        set_phy->all_phys |= (param->rx_phy == GAP_PHY_ANY) ? ALL_PHYS_RX_NO_PREF : 0;

        set_phy->rx_phys  = param->rx_phy;
        set_phy->tx_phys  = param->tx_phy;

        set_phy->phy_opt = (uint16_t)param->phy_opt;

        /* send the message */
        hci_send_2_controller(set_phy);
    }

    return msg_status;
}


/**
 ****************************************************************************************
 * @brief LE PHY updated complete event
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_phy_upd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_phy_upd_cmp_evt const *event,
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

        if(gapc_get_operation(conidx, GAPC_OP_LINK_UPD) == GAPC_SET_PHY)
        {
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, RW_ERR_HCI_TO_HL(event->status));
        }
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}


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
 int hci_le_set_phy_cmd_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event,
                                          ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        // finish operation
        if((event->status != CO_ERROR_NO_ERROR) && (gapc_get_operation(conidx, GAPC_OP_LINK_UPD) == GAPC_SET_PHY))
        {
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_UPD, RW_ERR_HCI_TO_HL(event->status));
        }
    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}
#endif //(BLE_PHY_UP_PRESENT)

#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC
