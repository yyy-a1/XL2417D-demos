/**
 ****************************************************************************************
 *
 * @file gapc_le_ping.c
 *
 * @brief GAPC Generic Access Profile Connection - LE Ping
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC Generic Access Profile Connection - LE Ping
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
#if (BLE_LLC_PING_PRESENT)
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
 * @brief Handles the reception of GAPC_LE_PING_CMD message
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_set_le_ping_to_handler(ke_msg_id_t const msgid, struct gapc_set_le_ping_to_cmd *param,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{

    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_SET_LE_PING_TO, GAPC_NO_OP};

    // Current connection index
    uint8_t idx = KE_IDX_GET(dest_id);

    // check if operation can be executed
    int msg_status = gapc_process_op(idx, GAPC_OP_LINK_INFO, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // send HCI command
        /* allocate read version message */
        struct hci_wr_auth_payl_to_cmd *write_to = KE_MSG_ALLOC(HCI_COMMAND, idx, HCI_WR_AUTH_PAYL_TO_CMD_OPCODE,
                                                                hci_wr_auth_payl_to_cmd);

        write_to->conhdl       = gapc_get_conhdl(idx);
        write_to->auth_payl_to = param->timeout;

        /* send the message */
        hci_send_2_controller(write_to);
    }

    return msg_status;
}


/**
 ****************************************************************************************
 * @brief LE ping timeout expired
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_auth_payl_to_exp_evt_handler(ke_msg_id_t const msgid, struct hci_auth_payl_to_exp_evt const *event,
                                     ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);

    if(state != GAPC_FREE)
    {
        ke_msg_send_basic(GAPC_LE_PING_TO_IND, gapc_get_dest_task(KE_IDX_GET(dest_id)), dest_id);
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief LE ping set timeout value
  *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_wr_auth_payl_to_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_wr_auth_payl_to_cmd_cmp_evt const *event,
                                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, RW_ERR_HCI_TO_HL(event->status));
    }

    /* message is consumed */
    return (KE_MSG_CONSUMED);
}


#endif // (BLE_LLC_PING_PRESENT)
#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC
