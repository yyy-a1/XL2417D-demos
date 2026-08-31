/**
 ****************************************************************************************
 *
 * @file gapc_disconnect.c
 *
 * @brief GAPC Generic Access Profile Connection - Disconnect handling.
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC Generic Access Profile Connection - Disconnect handling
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
#include "../gap_int.h"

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
 * @brief Handles disconnection of BLE link request.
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
 int gapc_disconnect_cmd_handler(ke_msg_id_t const msgid, struct gapc_disconnect_cmd *param,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    // check operation
    switch(param->operation)
    {
        case GAPC_DISCONNECT:
        {
            gapc_con_t* p_con = gapc_env.p_con[conidx];
            // Current process state
            uint8_t state = ke_state_get(dest_id);

            // Operation can be handled - not an operation because shall be handled immediately
            if((state != GAPC_FREE) && (state != GAPC_DISC_BUSY))
            {
                struct hci_disconnect_cmd *p_cmd;
                // set state to busy
                ke_state_set(dest_id, GAPC_DISC_BUSY);

                p_con->disc_requester = (KE_TYPE_GET(src_id) != TASK_GAPC) ? src_id : TASK_NONE;

                /* allocate disconnect command message */
                p_cmd = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_DISCONNECT_CMD_OPCODE, hci_disconnect_cmd);
                p_cmd->conhdl = gapc_get_conhdl(conidx);
                p_cmd->reason = param->reason;
                /* send the request */
                hci_send_2_controller(p_cmd);
            }
            else
            {
                // Send an error to the application
                gapc_send_error_evt(conidx, param->operation, src_id, GAP_ERR_COMMAND_DISALLOWED);
            }
        }
        break;

        default:
        {
            // Invalid operation code, reject the request
            gapc_send_error_evt(conidx, param->operation, src_id, GAP_ERR_INVALID_PARAM);
        }
        break;
    }

    return (KE_MSG_CONSUMED);
}

 void gapc_send_disconect_ind(uint8_t conidx,  uint8_t reason, uint8_t conhdl,
                             ke_task_id_t dest_id)
{
    // send disconnection message.
    struct gapc_disconnect_ind * disconnect_ind = KE_MSG_ALLOC(GAPC_DISCONNECT_IND,
            dest_id, KE_BUILD_ID(TASK_GAPC, conidx), gapc_disconnect_ind);

    // fill parameters
    disconnect_ind->conhdl   = conhdl;
    disconnect_ind->reason   = reason;

    // send indication
    ke_msg_send(disconnect_ind);
}

/**
 ****************************************************************************************
 * @brief Handles Disconnect command completed event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAPM).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_con_disc_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_disc_cmp_evt const *cmp_evt,
                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];

        // send a disconnection message
        gapc_send_disconect_ind(conidx, cmp_evt->reason, cmp_evt->conhdl,
                                (p_con->disc_requester != TASK_NONE) ? p_con->disc_requester
                                                                                : gapc_get_dest_task(conidx));

        // send completed event only if it's a disconnect request
        if(p_con->disc_requester != TASK_NONE)
        {
            /* send disconnect command complete event */
            gapc_send_error_evt(conidx, GAPC_DISCONNECT, p_con->disc_requester,
                    RW_ERR_HCI_TO_HL(cmp_evt->status));
        }

        // cleanup Allocated connection resources
        gapm_con_cleanup(conidx, cmp_evt->conhdl, cmp_evt->reason);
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
 int hci_disconnect_cmd_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event,
                                          ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if(state != GAPC_FREE)
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];

        // send error event only if it's a requested disconnect
        if ((event->status != CO_ERROR_NO_ERROR) && (p_con->disc_requester != TASK_NONE))
        {
            /* send disconnect command complete event */
            gapc_send_error_evt(conidx, GAPC_DISCONNECT, p_con->disc_requester,
                    RW_ERR_HCI_TO_HL(event->status));

            if(p_con->operation == NULL)
            {
                // set state to ready
                ke_state_set(KE_BUILD_ID(TASK_GAPC, conidx), GAPC_READY);
            }
        }
    }
    /* message is consumed */
    return (KE_MSG_CONSUMED);
}
#endif // (BLE_CENTRAL || BLE_PERIPHERAL)
#endif //BLE_HOST_PRESENT
/// @} GAPC
