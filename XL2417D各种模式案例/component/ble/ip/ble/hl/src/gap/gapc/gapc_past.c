/**
 ****************************************************************************************
 *
 * @file gapc_past.c
 *
 * @brief GGeneric Access Profile - Periodic Advertising Sync Transfer implementation.
 *
 * Copyright (C) RivieraWaves 2009-2018
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC_PAST Generic Access Profile - Periodic Advertising Sync Transfer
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
#if BLE_LLC_PAST_PRESENT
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
#if (BLE_PER_ADV_PRESENT)
 int gapc_per_adv_sync_trans_cmd_handler(ke_msg_id_t const msgid, struct gapc_per_adv_sync_trans_cmd *p_cmd,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_PER_ADV_SYNC_TRANS, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, p_cmd, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        uint8_t  act_type;
        uint8_t  act_sub_type;
        uint16_t act_handle;
        // retrieve information about non-connected activity
        uint8_t  status = gapm_actv_info_get(p_cmd->actv_idx, &act_type, &act_sub_type, &act_handle);

        if(status == GAP_ERR_NO_ERROR)
        {
            // Periodic advertising activity
            if((act_type == GAPM_ACTV_TYPE_ADV) && (act_sub_type == GAPM_ADV_TYPE_PERIODIC))
            {
                struct hci_le_per_adv_set_info_transf_cmd *p_set_info_trans =
                        KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_PER_ADV_SET_INFO_TRANSF_CMD_OPCODE,
                                     hci_le_per_adv_set_info_transf_cmd);

                p_set_info_trans->conhdl    = gapc_get_conhdl(conidx);
                p_set_info_trans->adv_hdl   = (uint8_t) act_handle;
                p_set_info_trans->serv_data = p_cmd->service_data;
                hci_send_2_controller(p_set_info_trans);
            }
            // Periodic sync activity
            else if(act_type == GAPM_ACTV_TYPE_PER_SYNC)
            {
                struct hci_le_per_adv_sync_transf_cmd* p_sync_trans =
                        KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_PER_ADV_SYNC_TRANSF_CMD_OPCODE,
                                     hci_le_per_adv_sync_transf_cmd);

                p_sync_trans->conhdl    = gapc_get_conhdl(conidx);
                p_sync_trans->sync_hdl  = act_handle;
                p_sync_trans->serv_data = p_cmd->service_data;
                hci_send_2_controller(p_sync_trans);
            }
            else
            {
                status = GAP_ERR_NOT_SUPPORTED;
            }
        }

        // an error occurs, terminate operation
        if(status != GAP_ERR_NO_ERROR)
        {
            gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);
        }
    }

    return (msg_status);
}
#endif

/**
 ****************************************************************************************
 * @brief Handles periodic sync transfer HCI Command complete events
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
#if (BLE_PER_ADV_PRESENT)
 int hci_past_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *p_cmp_evt,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current connection index
    uint8_t conidx = gapc_get_conidx(p_cmp_evt->conhdl);
    // Current process state
    uint8_t state  = ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx));

    if(state != GAPC_FREE)
    {
        uint8_t status = GAP_ERR_PROTOCOL_PROBLEM;

        // ensure that periodic adv sync transfer operation on-going
        if (gapc_get_operation(conidx, GAPC_OP_LINK_INFO) == GAPC_PER_ADV_SYNC_TRANS)
        {
            status = RW_ERR_HCI_TO_HL(p_cmp_evt->status);
        }

        // complete operation execution
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);
    }

    return (KE_MSG_CONSUMED);
}
#endif
#endif // (BLE_LLC_PAST_PRESENT)
#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC_PAST
