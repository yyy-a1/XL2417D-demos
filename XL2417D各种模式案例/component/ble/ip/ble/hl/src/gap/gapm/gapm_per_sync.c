/**_
 ****************************************************************************************
 *
 * @file gapm_per_sync.c
 *
 * @brief Generic Access Profile Manager - Periodic synchronization manager module.
 *
 * Copyright (C) RivieraWaves 2009-2016
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPM_PER_SYNC Generic Access Profile Manager - Periodic synchronization manager module.
 * @ingroup GAPM
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

#if BLE_HOST_PRESENT

#if (BLE_OBSERVER)
#if (BLE_PER_ADV_SYNC_PRESENT)
#include <string.h>

#include "gap.h"
#include "gapm_msg.h"
#include "gapm_int.h"
#include "gapc.h"

#include "ke_mem.h"
#include "hci.h"
#include "co_utils.h"
#include "co_math.h"

/*
 * DEFINES
 ****************************************************************************************
 */

/// First invalid sync handle value
#define GAPM_PER_SYNC_INVALID_SYNC_HANDLE   (0x0EFF + 1)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Bit field bit positions for periodic synchronization activity info parameter
enum gapm_per_sync_info_bf
{
    /// Synchronization has been established for this activity
    GAPM_PER_SYNC_INFO_SYNC_POS               = 0,
    GAPM_PER_SYNC_INFO_SYNC_BIT               = CO_BIT(GAPM_PER_SYNC_INFO_SYNC_POS),

    /// Indicate that application accepts uploading of truncated reports
    GAPM_PER_SYNC_INFO_ACCEPT_TRUNCATED_POS   = 1,
    GAPM_PER_SYNC_INFO_ACCEPT_TRUNCATED_BIT   = CO_BIT(GAPM_PER_SYNC_INFO_ACCEPT_TRUNCATED_POS),

    /// Enable reception of BIG info reports
    GAPM_PER_SYNC_BIG_INFO_REPORT_EN_POS      = 2,
    GAPM_PER_SYNC_BIG_INFO_REPORT_EN_BIT      = CO_BIT(GAPM_PER_SYNC_BIG_INFO_REPORT_EN_POS),
};

/*
 * MACROS
 ****************************************************************************************
 */

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a LE Periodic Advertising Create Sync command over HCI.
 *
 * @param[in] p_actv_per_sync    Pointer to the activity structure
 * @param[in] p_per_sync_param   Pointer to the synchronization parameters
 ****************************************************************************************
 */
 __STATIC void gapm_per_sync_send_hci_le_per_adv_create_sync_cmd(struct gapm_actv_per_sync_tag *p_actv_per_sync,
                                                                struct gapm_per_sync_param *p_per_sync_param)
{
    // Allocate HCI command message
    struct hci_le_per_adv_create_sync_cmd *p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                                0, HCI_LE_PER_ADV_CREATE_SYNC_CMD_OPCODE,
                                                                hci_le_per_adv_create_sync_cmd);

    p_cmd->options = 0;

    // Fill the command
    if (p_actv_per_sync->common.subtype == GAPM_PER_SYNC_TYPE_GENERAL)
    {
        SETB(p_cmd->options, PER_SYNC_FILT_USE_PAL, false);

        // Fill advertiser identity
        memcpy(&p_cmd->adv_addr.addr[0], &p_per_sync_param->adv_addr.addr[0], GAP_BD_ADDR_LEN);
        p_cmd->adv_addr_type = p_per_sync_param->adv_addr.addr_type;
        p_cmd->adv_sid       = p_per_sync_param->adv_addr.adv_sid;
    }
    else
    {
        p_cmd->adv_sid       = 0;
        p_cmd->adv_addr_type = 0;
        memset(&p_cmd->adv_addr.addr[0], 0, GAP_BD_ADDR_LEN);
        SETB(p_cmd->options, PER_SYNC_FILT_USE_PAL, true);
    }

    // Check if periodic advertising reports must be disabled
    if(!GETB(p_per_sync_param->report_en_bf, GAPM_REPORT_ADV_EN))
    {
        SETB(p_cmd->options, PER_SYNC_REP_INIT_DIS, true);
    }

    p_cmd->skip          = p_per_sync_param->skip;
    p_cmd->sync_to       = p_per_sync_param->sync_to;
    p_cmd->sync_cte_type = p_per_sync_param->cte_type;

    // Send the command
    hci_send_2_controller(p_cmd);

    // Keep in mind which command status event has to be received
    p_actv_per_sync->common.next_exp_opcode = HCI_LE_PER_ADV_CREATE_SYNC_CMD_OPCODE;
}


#if (BLE_PERIPHERAL || BLE_CENTRAL)
/**
 ****************************************************************************************
 * @brief Set PAST sync parameters to controller
 *
 * @param[in] p_actv    On-going activity
 * @param[in] conhdl    targeted connection handle
 * @param[in] mode      Mode (@see enum per_adv_sync_info_rec_mode)
 * @param[in] skip      The number of periodic advertising packets that can be skipped after a successful receive
 * @param[in] sync_to   Sync timeout (Time=N*10ms)
 * @param[in] cte_type  CTE type (@see enum sync_cte_type)
 ****************************************************************************************
 */
 __STATIC void gapm_per_adv_sync_trans_param_send(gapm_actv_t *p_actv, uint16_t conhdl, uint8_t mode,
                                                 uint16_t skip, uint16_t sync_to, uint8_t cte_type)
{
    struct hci_le_set_per_adv_sync_transf_param_cmd *p_con_cmd;
    // Send the command
    p_con_cmd = KE_MSG_ALLOC(HCI_COMMAND, 0, HCI_LE_SET_PER_ADV_SYNC_TRANSF_PARAM_CMD_OPCODE,
                             hci_le_set_per_adv_sync_transf_param_cmd);
    p_con_cmd->conhdl   = conhdl;
    p_con_cmd->mode     = mode;
    p_con_cmd->skip     = skip;
    p_con_cmd->sync_to  = sync_to;
    p_con_cmd->cte_type = cte_type;
    hci_send_2_controller(p_con_cmd);

    p_actv->next_exp_opcode = HCI_LE_SET_PER_ADV_SYNC_TRANSF_PARAM_CMD_OPCODE;
}
#endif // (BLE_PERIPHERAL || BLE_CENTRAL)

/**
 ****************************************************************************************
 * @brief Send a LE Periodic Advertising Create Sync Cancel command over HCI.
 *
 * @param[in] p_actv_per_sync    Pointer to the activity structure
 ****************************************************************************************
 */
 __STATIC void gapm_per_sync_send_hci_le_per_adv_create_sync_cancel_cmd(struct gapm_actv_per_sync_tag *p_actv_per_sync)
{
    hci_basic_cmd_send_2_controller(HCI_LE_PER_ADV_CREATE_SYNC_CANCEL_CMD_OPCODE);

    // Keep in mind which command complete event has to be received
    p_actv_per_sync->common.next_exp_opcode = HCI_LE_PER_ADV_CREATE_SYNC_CANCEL_CMD_OPCODE;
}

/**
 ****************************************************************************************
 * @brief Send a LE Periodic Advertising Terminate Sync command over HCI.
 *
 * @param[in] p_actv_per_sync    Pointer to the activity structure
 ****************************************************************************************
 */
 __STATIC void gapm_per_sync_send_hci_le_per_adv_term_sync_cmd(struct gapm_actv_per_sync_tag *p_actv_per_sync)
{
    // Allocate HCI command message
    struct hci_le_per_adv_term_sync_cmd *p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                              0, HCI_LE_PER_ADV_TERM_SYNC_CMD_OPCODE,
                                                              hci_le_per_adv_term_sync_cmd);

    // Fill the command
    p_cmd->sync_handle = p_actv_per_sync->sync_hdl;

    // Send the command
    hci_send_2_controller(p_cmd);

    // Keep in mind which command complete event has to be received
    p_actv_per_sync->common.next_exp_opcode = HCI_LE_PER_ADV_TERM_SYNC_CMD_OPCODE;
}

/**
 ****************************************************************************************
 * @brief Concatenate all received fragment of a periodic advertising report.
 *
 * @param[in] p_actv_per_sync   Pointer to the periodic synchronization report
 * @param[in] p_data            Pointer to the data buffer in which the fragments have
 *                              to be copied.
 ****************************************************************************************
 */
 __STATIC void gapm_per_sync_copy_fragments(struct gapm_actv_per_sync_tag *p_actv_per_sync,
                                           uint8_t *p_data)
{
    // Loop over all stored stored report fragments
    while (co_list_pick(&p_actv_per_sync->report_list))
    {
        struct ke_msg *p_msg = (struct ke_msg *)co_list_pop_front(&p_actv_per_sync->report_list);

        if (p_data)
        {
            // Get message parameters
            struct hci_le_per_adv_report_evt *p_event = (struct hci_le_per_adv_report_evt *)ke_msg2param(p_msg);

            // Copy the data
            memcpy(p_data, &p_event->data[0], p_event->data_len);

            // Increase cursor
            p_data += p_event->data_len;
        }

        // Free the message
        ke_msg_free(p_msg);
    }

    // Reset stored data length
    p_actv_per_sync->length = 0;
}

/**
 ****************************************************************************************
 * @brief Send a GAPM_EXT_ADV_REPORT_IND message containing a received periodic advertising
 * report to the application.
 *
 * @param[in] p_actv_per_sync   Pointer to the periodic synchronization activity
 * @param[in] p_event           Pointer to the last received advertising report fragment
 * @param[in] complete          Indicate if periodic advertising report is complete
 ****************************************************************************************
 */
 __STATIC void gapm_per_sync_send_adv_report_ind(struct gapm_actv_per_sync_tag *p_actv_per_sync,
                                                struct hci_le_per_adv_report_evt const *p_event,
                                                bool complete)
{
    // Compute report length
    uint16_t report_length = p_actv_per_sync->length + p_event->data_len;

    // check if report can be allocated and then sent to application
    if(   !gapm_env.adv_report_flow_off
       && ke_check_malloc(sizeof(ke_msg_t) + sizeof(struct gapm_ext_adv_report_ind) + report_length, KE_MEM_KE_MSG))
    {
        // Allocate a GAPM_EXT_ADV_REPORT_IND message
        struct gapm_ext_adv_report_ind *p_ind = KE_MSG_ALLOC_DYN(GAPM_EXT_ADV_REPORT_IND,
                                                                 p_actv_per_sync->common.requester, TASK_GAPM,
                                                                 gapm_ext_adv_report_ind,
                                                                 report_length);

        // Fill the message
        p_ind->actv_idx = p_actv_per_sync->common.idx;
        p_ind->length   = report_length;
        p_ind->rssi     = p_event->rssi;
        p_ind->tx_pwr   = p_event->tx_power;
        p_ind->info     = GAPM_REPORT_TYPE_PER_ADV;

        p_ind->phy_prim        = 0;
        p_ind->phy_second      = 0;
        p_ind->adv_sid         = 0;
        p_ind->period_adv_intv = 0;
        memset(&(p_ind->trans_addr), 0, sizeof(gap_bdaddr_t));
        memset(&(p_ind->target_addr), 0, sizeof(gap_bdaddr_t));

        if (complete)
        {
            p_ind->info |= GAPM_REPORT_INFO_COMPLETE_BIT;
        }

        // Copy the last received fragment
        memcpy(&p_ind->data[p_actv_per_sync->length], &p_event->data[0], p_event->data_len);

        // Copy the stored fragment
        gapm_per_sync_copy_fragments(p_actv_per_sync, &p_ind->data[0]);

        // Send the message
        ke_msg_send(p_ind);
    }
    // considered it as sent and clean-up
    else
    {
        gapm_per_sync_clear_fragments(p_actv_per_sync);
    }
}

/**
 ****************************************************************************************
 * @brief Store a received periodic advertising report fragment
 *
 * @param p_actv_per_sync       Pointer to a periodic synchronization activity
 * @param p_event               Pointer to the received advertising report event.
 ****************************************************************************************
 */
 __STATIC void gapm_per_sync_store_fragment(struct gapm_actv_per_sync_tag *p_actv_per_sync,
                                           struct hci_le_per_adv_report_evt const *p_event)
{
    // Increase stored data length
    p_actv_per_sync->length += p_event->data_len;

    // Store the complete message
    co_list_push_back(&p_actv_per_sync->report_list, &(ke_param2msg(p_event)->hdr));
}

/**
 ****************************************************************************************
 * @brief Look for a periodic synchronization activity.
 *
 * @param[in] sync_handle   Synchronization handle if looking for an activity on which
 *                          synchronization has been established,
 *                          GAPM_PER_SYNC_INVALID_SYNC_HANDLE if looking for an activity
 *                          not yet synchronized.
*  @param[in] conidx        Linked connection index
 ****************************************************************************************
 */
 __STATIC struct gapm_actv_per_sync_tag *gapm_per_sync_get_activity(uint16_t sync_handle, uint8_t conidx)
{
    // Found activity
    struct gapm_actv_per_sync_tag *p_actv_per_sync = NULL;
    // Counter
    uint8_t i;

    // Loop over the activities
    for ( i = 0; i < GAPM_ACTV_NB; i++)
    {
        // Get activity
        struct gapm_actv_per_sync_tag *p_actv_loop = (struct gapm_actv_per_sync_tag *)gapm_env.actvs[i];

        // Check that activity exists, is started and is a periodic synchronization activity
        if (   (p_actv_loop != NULL)
            && (p_actv_loop->common.type == GAPM_ACTV_TYPE_PER_SYNC)
            && (p_actv_loop->common.state == GAPM_ACTV_STARTED))
        {
            if (sync_handle != GAPM_PER_SYNC_INVALID_SYNC_HANDLE)
            {
                // Look for a synchronized activity with the same sync handle
                if (!GETB(p_actv_loop->common.info, GAPM_PER_SYNC_INFO_SYNC)
                        || (p_actv_loop->sync_hdl != sync_handle))
                {
                    // Check next activity
                    continue;
                }
            }
            // If already synchronized
            else if(   GETB(p_actv_loop->common.info, GAPM_PER_SYNC_INFO_SYNC)
                       // or not a periodic sync transfer
                    || (p_actv_loop->common.subtype != GAPM_PER_SYNC_TYPE_PAST)
                    #if (BLE_CENTRAL || BLE_PERIPHERAL)
                       // or not linked to specified connection
                    || (p_actv_loop->conidx != conidx)
                    #endif //(BLE_CENTRAL || BLE_PERIPHERAL)
                    )
            {
                // Check next activity
                continue;
            }

            // If we are here, activity is the one we are looking for
            p_actv_per_sync = p_actv_loop;
            break;
        }
    }

    return (p_actv_per_sync);
}

/**
 ****************************************************************************************
 * @brief Start a periodic synchronization activity.
 *
 * @param[in] p_actv        Pointer to the activity structure
 * @param[in] p_param       GAPM_ACTIVITY_START_CMD message parameters
 ****************************************************************************************
 */
 __STATIC uint8_t gapm_per_sync_start(gapm_actv_t *p_actv, struct gapm_activity_start_cmd *p_param)
{
    // Cast the activity structure into a periodic synchronization activity structure
    struct gapm_actv_per_sync_tag *p_actv_per_sync = (struct gapm_actv_per_sync_tag *)p_actv;
    // Periodic synchronization Parameters
    struct gapm_per_sync_param *p_per_sync_param = (struct gapm_per_sync_param *)&p_param->u_param.per_sync_param;
    // Check new provided initiating parameters
    uint8_t status = GAP_ERR_NO_ERROR;

    // Check periodic synchronization type
    switch(p_per_sync_param->type)
    {
        case GAPM_PER_SYNC_TYPE_GENERAL:
        case GAPM_PER_SYNC_TYPE_SELECTIVE:
        {
            // Only one synchronization establishment can be started
            if (gapm_env.per_sync_estab_actv_idx != GAP_INVALID_ACTV_IDX)
            {
                // A periodic synchronization activity in synchronizing state has been found
                status = GAP_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Configure the activity
            p_actv_per_sync->common.subtype = p_per_sync_param->type;

            // Keep activity identifier in mind
            gapm_env.actv_idx                = p_actv_per_sync->common.idx;
            gapm_env.per_sync_estab_actv_idx = p_actv_per_sync->common.idx;

            // Send a LE Periodic Advertising Create Sync command to the controller
            gapm_per_sync_send_hci_le_per_adv_create_sync_cmd(p_actv_per_sync, p_per_sync_param);
        } break;

        case GAPM_PER_SYNC_TYPE_PAST:
        {
            #if (BLE_PERIPHERAL || BLE_CENTRAL)
            uint16_t conhdl = gapc_get_conhdl(p_per_sync_param->conidx);

            // connection does not exists or PAST sync busy
            if((conhdl == GAP_INVALID_CONHDL) || ((gapm_env.past_estab_bf & CO_BIT(p_per_sync_param->conidx)) != 0))
            {
                status = GAP_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Configure the activity
            p_actv_per_sync->common.subtype = p_per_sync_param->type;
            p_actv_per_sync->conidx         = p_per_sync_param->conidx;

            // Keep activity identifier in mind
            gapm_env.actv_idx               = p_actv_per_sync->common.idx;
            gapm_env.past_estab_bf         |= CO_BIT(p_per_sync_param->conidx);

            // send the HCI Command to create sync using Periodic ADV Sync transfer method
            gapm_per_adv_sync_trans_param_send(p_actv, conhdl,
                                               (GETB(p_per_sync_param->report_en_bf, GAPM_REPORT_ADV_EN) ? SYNC_REP_EN : SYNC_REP_DIS),
                                               p_per_sync_param->skip, p_per_sync_param->sync_to,
                                               p_per_sync_param->cte_type);

            #else // !(BLE_PERIPHERAL || BLE_CENTRAL)
            status = GAP_ERR_NOT_SUPPORTED;
            #endif //(BLE_PERIPHERAL || BLE_CENTRAL)
        } break;

        default: { status = GAP_ERR_INVALID_PARAM; } break;
    }

    if(status == GAP_ERR_NO_ERROR)
    {
        // update BIG Info report trigger
        SETB(p_actv_per_sync->common.info, GAPM_PER_SYNC_BIG_INFO_REPORT_EN,
             GETB(p_per_sync_param->report_en_bf, GAPM_REPORT_BIGINFO_EN));
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Stop one periodic synchronization activity. Activity state must have been set
 * to STOPPING state before calling this function
 *
 * @param[in] p_actv    Pointer to the activity structure to be stopped
 ****************************************************************************************
 */
 __STATIC void gapm_per_sync_stop(gapm_actv_t *p_actv)
{
    // Cast the activity structure in order to retrieve periodic synchronization parameters
    struct gapm_actv_per_sync_tag *p_actv_per_sync = (struct gapm_actv_per_sync_tag *)p_actv;

    // Keep activity identifier in mind
    gapm_env.actv_idx = p_actv_per_sync->common.idx;

    // Command to be sent to the controller depends on current synchronization state
    if (GETB(p_actv_per_sync->common.info, GAPM_PER_SYNC_INFO_SYNC))
    {
        // Keep in mind that the synchronization is over
        SETB(p_actv_per_sync->common.info, GAPM_PER_SYNC_INFO_SYNC, false);
        // Send a LE Periodic Advertising Terminate Sync command to the controller
        gapm_per_sync_send_hci_le_per_adv_term_sync_cmd(p_actv_per_sync);
    }
    #if (BLE_CENTRAL || BLE_PERIPHERAL)
    else if (p_actv->subtype == GAPM_PER_SYNC_TYPE_PAST)
    {
        // Send command to stop receive PAST from a specific connection
        gapm_per_adv_sync_trans_param_send(p_actv, gapc_get_conhdl(p_actv_per_sync->conidx), NO_SYNC, 0, SYNC_TIMEOUT_MIN, 0);
        gapm_env.past_estab_bf &= ~CO_BIT(p_actv_per_sync->conidx);
    }
    #endif //(BLE_CENTRAL || BLE_PERIPHERAL)
    else
    {
        // Send a LE Periodic Advertising Create Sync Cancel command to the controller
        gapm_per_sync_send_hci_le_per_adv_create_sync_cancel_cmd(p_actv_per_sync);
        gapm_env.per_sync_estab_actv_idx = GAP_INVALID_ACTV_IDX;
    }
}

/**
 ****************************************************************************************
 * @brief Delete provided periodic synchronization activity. It is considered here that
 * activity is in DELETING state.
 *
 * @param[in] p_actv    Pointer to the activity structure to be deleted.
 ****************************************************************************************
 */
 __STATIC void gapm_per_sync_delete(gapm_actv_t *p_actv)
{
    // Nothing special to be done
    gapm_actv_deleted(p_actv);
}

/*
 * EXTERNAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

 uint8_t gapm_per_sync_create(uint8_t actv_idx, struct gapm_activity_create_cmd *p_param)
{
    // Check provided scanning parameters
    uint8_t status = GAP_ERR_NO_ERROR;
    // Allocate an activity structure
    struct gapm_actv_per_sync_tag *p_actv_per_sync
            = (struct gapm_actv_per_sync_tag *)gapm_actv_alloc(actv_idx, sizeof(struct gapm_actv_per_sync_tag));

    // Check if enough memory has been found
    if (!p_actv_per_sync)
    {
        status = GAP_ERR_INSUFF_RESOURCES;
    }
    else
    {
        // Fill the activity structure
        p_actv_per_sync->common.type           = GAPM_ACTV_TYPE_PER_SYNC;
        p_actv_per_sync->common.requester      = gapm_get_requester(GAPM_OP_AIR);

        // Set callback functions
        p_actv_per_sync->common.cb_actv_start  = gapm_per_sync_start;
        p_actv_per_sync->common.cb_actv_stop   = gapm_per_sync_stop;
        p_actv_per_sync->common.cb_actv_delete = gapm_per_sync_delete;

        gapm_actv_created((gapm_actv_t *)p_actv_per_sync, GAP_ERR_NO_ERROR);
    }

    return (status);
}

 void gapm_per_sync_clear_fragments(struct gapm_actv_per_sync_tag *p_actv_per_sync)
{
    // Loop over all stored stored report fragments
    while (co_list_pick(&p_actv_per_sync->report_list))
    {
        struct ke_msg *p_msg = (struct ke_msg *)co_list_pop_front(&p_actv_per_sync->report_list);

        // Free the message
        ke_msg_free(p_msg);
    }

    // Reset stored data length
    p_actv_per_sync->length = 0;
}

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Handles control periodic advertising report
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapm_per_adv_report_ctrl_cmd_handler(ke_msg_id_t const msgid, struct gapm_per_adv_report_ctrl_cmd* p_cmd,
                                         ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // List of handler supported operations
    enum gapm_operation supp_ops[] = {GAPM_PER_ADV_REPORT_CTRL, GAPM_NO_OP};
    // Check if operation can be executed
    int msg_status = gapm_process_op(GAPM_OP_AIR, p_cmd, supp_ops);

    // Operation can be handled
    if (msg_status == KE_MSG_NO_FREE)
    {
        // Error code
        uint8_t status = GAP_ERR_NO_ERROR;
        // Get indicated activity
        struct gapm_actv_per_sync_tag* p_per_adv_sync;

        do
        {
            struct hci_le_set_per_adv_rec_en_cmd* p_rep_en;

            // Keep advertising identifier in the environment
            gapm_env.actv_idx = p_cmd->actv_idx;

            // Check provided activity index
            if (p_cmd->actv_idx >= GAPM_ACTV_NB)
            {
                status = GAP_ERR_INVALID_PARAM;
                break;
            }

            // Get activity
            p_per_adv_sync = (struct gapm_actv_per_sync_tag*) gapm_env.actvs[p_cmd->actv_idx];

            // Check if activity exists, is a periodic advertising and is in started and synchronized state
            if (   (p_per_adv_sync == NULL)
                || (p_per_adv_sync->common.type != GAPM_ACTV_TYPE_PER_SYNC)
                || (p_per_adv_sync->common.state != GAPM_ACTV_STARTED)
                || !GETB(p_per_adv_sync->common.info, GAPM_PER_SYNC_INFO_SYNC))
            {
                status = GAP_ERR_COMMAND_DISALLOWED;
                break;
            }

            // update BIG Info report trigger
            SETB(p_per_adv_sync->common.info, GAPM_PER_SYNC_BIG_INFO_REPORT_EN,
                 GETB(p_cmd->report_en_bf, GAPM_REPORT_BIGINFO_EN));

            // prepare hci command to control report reception
            p_rep_en = KE_MSG_ALLOC(HCI_COMMAND, 0, HCI_LE_SET_PER_ADV_REC_EN_CMD_OPCODE, hci_le_set_per_adv_rec_en_cmd);
            p_rep_en->sync_hdl = p_per_adv_sync->sync_hdl;
            p_rep_en->en       = GETB(p_cmd->report_en_bf, GAPM_REPORT_ADV_EN);
            hci_send_2_controller(p_rep_en);
        } while (0);

        // If an error has been raised, inform the application
        if (status != GAP_ERR_NO_ERROR)
        {
            // Send the GAPM_CMP_EVT message containing the status
            gapm_send_complete_evt(GAPM_OP_AIR, status);
        }
    }

    return (msg_status);
}

#if (BLE_AOD | BLE_AOA)
/**
 ****************************************************************************************
 * @brief Handles control of IQ sampling
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int gapm_per_sync_iq_sampling_ctrl_cmd_handler(ke_msg_id_t const msgid, struct gapm_per_sync_iq_sampling_ctrl_cmd* p_cmd,
                                               ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // List of handler supported operations
    enum gapm_operation supp_ops[] = {GAPM_PER_SYNC_IQ_SAMPLING_CTRL, GAPM_NO_OP};
    // Check if operation can be executed
    int msg_status = gapm_process_op(GAPM_OP_AIR, p_cmd, supp_ops);

    // Operation can be handled
    if (msg_status == KE_MSG_NO_FREE)
    {
        // Error code
        uint8_t status = GAP_ERR_NO_ERROR;
        // Get indicated activity
        struct gapm_actv_per_sync_tag* p_per_adv_sync;

        do
        {
            uint8_t cursor;
            struct hci_le_set_conless_iq_sampl_en_cmd* p_iq_sampl_en;

            // Keep advertising identifier in the environment
            gapm_env.actv_idx = p_cmd->actv_idx;

            // Check provided activity index
            if (p_cmd->actv_idx >= GAPM_ACTV_NB)
            {
                status = GAP_ERR_INVALID_PARAM;
                break;
            }

            // Get activity
            p_per_adv_sync = (struct gapm_actv_per_sync_tag*) gapm_env.actvs[p_cmd->actv_idx];

            // Check if activity exists, is a periodic advertising and is in started and synchronized state
            if (   (p_per_adv_sync == NULL)
                || (p_per_adv_sync->common.type != GAPM_ACTV_TYPE_PER_SYNC)
                || (p_per_adv_sync->common.state != GAPM_ACTV_STARTED)
                || !GETB(p_per_adv_sync->common.info, GAPM_PER_SYNC_INFO_SYNC))
            {
                status = GAP_ERR_COMMAND_DISALLOWED;
                break;
            }

            // prepare hci command to control iq sampling
            p_iq_sampl_en = KE_MSG_ALLOC(HCI_COMMAND, 0, HCI_LE_SET_CONLESS_IQ_SAMPL_EN_CMD_OPCODE, hci_le_set_conless_iq_sampl_en_cmd);
            p_iq_sampl_en->sync_hdl               = p_per_adv_sync->sync_hdl;
            p_iq_sampl_en->sampl_en               = p_cmd->enable;
            p_iq_sampl_en->slot_dur               = p_cmd->slot_dur;
            p_iq_sampl_en->max_sampl_cte          = p_cmd->max_sampl_cte;
            p_iq_sampl_en->switching_pattern_len  = p_cmd->switching_pattern_len;

            for(cursor = 0 ; cursor < co_min(p_cmd->switching_pattern_len, MAX_SWITCHING_PATTERN_LEN) ; cursor++)
            {
                p_iq_sampl_en->antenna_id[cursor] = p_cmd->antenna_id[cursor];
            }

            hci_send_2_controller(p_iq_sampl_en);

        } while (0);

        // If an error has been raised, inform the application
        if (status != GAP_ERR_NO_ERROR)
        {
            // Send the GAPM_CMP_EVT message containing the status
            gapm_send_complete_evt(GAPM_OP_AIR, status);
        }
    }

    return (msg_status);
}
#endif // (BLE_AOD | BLE_AOA)



/**
 ****************************************************************************************
 * @brief Common handler for following HCI command complete events or command status events:
 *    - LE Periodic Advertising Create Sync command (HCI_LE_PER_ADV_CREATE_SYNC_CMD_OPCODE)
 *    - LE Periodic Advertising Create Sync Cancel command (HCI_LE_PER_ADV_CREATE_SYNC_CANCEL_CMD_OPCODE)
 *    - LE Periodic Advertising Terminate Sync command (HCI_LE_PER_ADV_TERM_SYNC_CMD_OPCODE)
 *
 * @param[in] opcode    Operation code of received message
 * @param[in] param     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_cmd_cmp_evt_per_sync_handler(uint16_t opcode, struct hci_basic_cmd_cmp_evt const *p_event)
{
    // Periodic synchronization activity structure
    struct gapm_actv_per_sync_tag *p_actv_per_sync;

    do
    {
        // Find activity for which the command complete event has been received
        if (!gapm_actv_retrieve_cmd_cmp_evt((gapm_actv_t **)&p_actv_per_sync, opcode))
        {
            break;
        }

        // Call the proper handler based on current activity state
        switch (p_actv_per_sync->common.state)
        {
            case GAPM_ACTV_STARTING:
            {
                // Operation is over
                gapm_actv_started((gapm_actv_t *)p_actv_per_sync, RW_ERR_HCI_TO_HL(p_event->status));
            }
            break;

            case GAPM_ACTV_STOPPING:
            {
                // Operation is over
                gapm_actv_stopped((gapm_actv_t *)p_actv_per_sync, GAP_ERR_NO_ERROR);
            }
            break;

            default:
            {
                // Nothing to do
            }
            break;
        }
    } while (0);

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief handler for following HCI command complete events or command status events:
 *    - LE Periodic Advertising receive enable command (HCI_LE_SET_PER_ADV_REC_EN_CMD_OPCODE)
 *
 * @param[in] opcode    Operation code of received message
 * @param[in] param     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_set_per_adv_rec_en_cmp_evt_handler(uint16_t opcode, struct hci_basic_cmd_cmp_evt const *p_event)
{
    // sanity check of operation execution
    if (gapm_get_operation(GAPM_OP_AIR) == GAPM_PER_ADV_REPORT_CTRL)
    {
        // Send the GAPM_CMP_EVT message containing the status
        gapm_send_complete_evt(GAPM_OP_AIR, RW_ERR_HCI_TO_HL(p_event->status));
    }

    return (KE_MSG_CONSUMED);
}

#if (BLE_AOD | BLE_AOA)
/**
 ****************************************************************************************
 * @brief handler for following HCI command complete events or command status events:
 *    - LE Set Connectionless IQ Sampling Enable command (HCI_LE_SET_CONLESS_IQ_SAMPL_EN_CMD_OPCODE)
 *
 * @param[in] opcode    Operation code of received message
 * @param[in] param     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_set_conless_iq_sampl_en_cmd_cmp_evt_list_handler(uint16_t opcode, struct hci_basic_cmd_cmp_evt const *p_event)
{
    // sanity check of operation execution
    if (gapm_get_operation(GAPM_OP_AIR) == GAPM_PER_SYNC_IQ_SAMPLING_CTRL)
    {
        // Send the GAPM_CMP_EVT message containing the status
        gapm_send_complete_evt(GAPM_OP_AIR, RW_ERR_HCI_TO_HL(p_event->status));
    }

    return (KE_MSG_CONSUMED);
}
#endif // (BLE_AOD | BLE_AOA)

/**
 ****************************************************************************************
 * @brief Handle reception of HCI LE Periodic Advertising Sync Established event.
 *
 * @param[in] opcode      Operation code of received message
 * @param[in] p_event     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_per_adv_sync_est_evt_handler(uint16_t opcode, struct hci_le_per_adv_sync_est_evt const *p_event)
{
    // Get periodic synchronization activity for which synchronization establishment was in progress
    struct gapm_actv_per_sync_tag* p_actv_per_sync =
                (struct gapm_actv_per_sync_tag*) gapm_env.actvs[gapm_env.per_sync_estab_actv_idx];

    if ((gapm_env.per_sync_estab_actv_idx != GAP_INVALID_ACTV_IDX) && p_actv_per_sync)
    {
        // Next step depends on the provided status
        if (p_event->status == CO_ERROR_NO_ERROR)
        {
            struct gapm_sync_established_ind *p_ind;
            // Keep in mind the provided sync handle
            p_actv_per_sync->sync_hdl = p_event->sync_handle;

            // Keep in mind that synchronization has been established
            SETB(p_actv_per_sync->common.info, GAPM_PER_SYNC_INFO_SYNC, true);

            // Allocate a GAPM_SYNC_ESTABLISHED_IND message
            p_ind = KE_MSG_ALLOC(GAPM_SYNC_ESTABLISHED_IND, p_actv_per_sync->common.requester, TASK_GAPM,
                                 gapm_sync_established_ind);

            // Fill the message
            p_ind->actv_idx       = p_actv_per_sync->common.idx;
            p_ind->phy            = p_event->phy;
            p_ind->intv           = p_event->interval;
            p_ind->adv_sid        = p_event->adv_sid;
            p_ind->clk_acc        = p_event->adv_ca;
            p_ind->addr.addr_type = p_event->adv_addr_type;
            memcpy(&p_ind->addr.addr[0], &p_event->adv_addr.addr[0], GAP_BD_ADDR_LEN);
            p_ind->serv_data      = 0;

            // Send the message
            ke_msg_send(p_ind);
        }
        else
        {
            // Consider that the activity can be stopped
            gapm_actv_stopped((gapm_actv_t *)p_actv_per_sync, RW_ERR_HCI_TO_HL(p_event->status));
        }

        // release periodic sync establishement
        gapm_env.per_sync_estab_actv_idx = GAP_INVALID_ACTV_IDX;
    }

    return (KE_MSG_CONSUMED);
}

#if (BLE_CENTRAL || BLE_PERIPHERAL)
/**
 ****************************************************************************************
 * @brief Handle reception of HCI LE Periodic Advertising Sync Transfer received event.
 *
 * @param[in] opcode      Operation code of received message
 * @param[in] p_event     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_per_adv_sync_transf_rec_evt_handler(uint16_t opcode, struct hci_le_per_adv_sync_transf_rec_evt const *p_event)
{
    uint8_t conidx = gapc_get_conidx(p_event->conhdl);

    // Get periodic synchronization activity for which synchronization establishment was in progress,
    // only one should exist
    struct gapm_actv_per_sync_tag *p_actv_per_sync = gapm_per_sync_get_activity(GAPM_PER_SYNC_INVALID_SYNC_HANDLE, conidx);

    if (p_actv_per_sync && (conidx != GAP_INVALID_CONIDX))
    {
        // Next step depends on the provided status
        if (p_event->status == CO_ERROR_NO_ERROR)
        {
            // Keep in mind the provided sync handle
            p_actv_per_sync->sync_hdl = p_event->sync_hdl;

            // Keep in mind that synchronization has been established
            SETB(p_actv_per_sync->common.info, GAPM_PER_SYNC_INFO_SYNC, true);

            // Allocate a GAPM_SYNC_ESTABLISHED_IND message
            struct gapm_sync_established_ind *p_ind = KE_MSG_ALLOC(GAPM_SYNC_ESTABLISHED_IND,
                                                                   p_actv_per_sync->common.requester, TASK_GAPM,
                                                                   gapm_sync_established_ind);
            // Fill the message
            p_ind->actv_idx       = p_actv_per_sync->common.idx;
            p_ind->phy            = p_event->phy;
            p_ind->intv           = p_event->interval;
            p_ind->adv_sid        = p_event->adv_sid;
            p_ind->clk_acc        = p_event->adv_ca;
            p_ind->addr.addr_type = p_event->adv_addr_type;
            memcpy(&p_ind->addr.addr[0], &p_event->adv_addr.addr[0], GAP_BD_ADDR_LEN);
            p_ind->serv_data      = p_event->serv_data;

            // Send the message
            ke_msg_send(p_ind);
        }
        else
        {
            // Consider that the activity can be stopped
            gapm_actv_stopped((gapm_actv_t *)p_actv_per_sync, RW_ERR_HCI_TO_HL(p_event->status));
        }

        // Send command to stop receive PAST from a specific connection
        gapm_per_adv_sync_trans_param_send(&(p_actv_per_sync->common), p_event->conhdl, NO_SYNC, 0, SYNC_TIMEOUT_MIN, 0);
        gapm_env.past_estab_bf &= ~CO_BIT(conidx);
    }

    return (KE_MSG_CONSUMED);
}
#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

/**
 ****************************************************************************************
 * @brief Handle reception of HCI LE Periodic Advertising Report event.
 *
 * @param[in] opcode      Operation code of received message
 * @param[in] p_event     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_per_adv_report_evt_handler(uint16_t opcode, struct hci_le_per_adv_report_evt const *p_event)
{
    // Look for period synchronization activity with provided sync handle
    struct gapm_actv_per_sync_tag *p_actv_per_sync = gapm_per_sync_get_activity(p_event->sync_handle, GAP_INVALID_CONIDX);
    // Message status
    int msg_status = KE_MSG_CONSUMED;

    if (p_actv_per_sync)
    {
        switch (p_event->status)
        {
            case PER_ADV_EVT_DATA_STATUS_COMPLETE:
            {
                // Send the full report to the application
                gapm_per_sync_send_adv_report_ind(p_actv_per_sync, p_event, true);
            }
            break;

            case ADV_EVT_DATA_STATUS_INCOMPLETE:
            {
                // Store the receive report fragment
                gapm_per_sync_store_fragment(p_actv_per_sync, p_event);

                // Do not free the message
                msg_status = KE_MSG_NO_FREE;
            }
            break;

            case ADV_EVT_DATA_STATUS_TRUNCATED:
            {
                // Check if application has accepted forwarding of truncated data.
                if (GETB(p_actv_per_sync->common.info, GAPM_PER_SYNC_INFO_ACCEPT_TRUNCATED))
                {
                    // Send the truncated report to the application
                    gapm_per_sync_send_adv_report_ind(p_actv_per_sync, p_event, false);
                }
                else
                {
                    // Clear stored fragments
                    gapm_per_sync_clear_fragments(p_actv_per_sync);
                }
            }
            break;

            default:
            {
                // Drop the message
            } break;
        }
    }

    return (msg_status);
}


 int hci_le_big_info_adv_report_evt_handler(uint16_t opcode, struct hci_le_big_info_adv_report_evt const *p_event)
{
    // Look for period synchronization activity with provided sync handle
    struct gapm_actv_per_sync_tag *p_actv_per_sync = gapm_per_sync_get_activity(p_event->sync_hdl, GAP_INVALID_CONIDX);

    // check if report can be conveyed to an upper layer
    if ((p_actv_per_sync) && GETB(p_actv_per_sync->common.info, GAPM_PER_SYNC_BIG_INFO_REPORT_EN))
    {
        struct gapm_big_info_adv_report_ind* p_report =
                KE_MSG_ALLOC(GAPM_BIG_INFO_ADV_REPORT_IND, p_actv_per_sync->common.requester, TASK_GAPM,
                             gapm_big_info_adv_report_ind);

        if(p_report != NULL)
        {
            p_report->actv_idx            = p_actv_per_sync->common.idx;
            p_report->report.sdu_interval = co_read24p(p_event->sdu_interval);
            p_report->report.iso_interval = p_event->iso_interval;
            p_report->report.max_pdu      = p_event->max_pdu;
            p_report->report.max_sdu      = p_event->max_sdu;
            p_report->report.num_bis      = p_event->num_bis;
            p_report->report.nse          = p_event->nse;
            p_report->report.bn           = p_event->bn;
            p_report->report.pto          = p_event->pto;
            p_report->report.irc          = p_event->irc;
            p_report->report.phy          = p_event->phy;
            p_report->report.framing      = p_event->framing;
            p_report->report.encrypted    = p_event->encryption;

            ke_msg_send(p_report);
        }
    }

    return (KE_MSG_CONSUMED);
}


#if (BLE_AOD | BLE_AOA)
/**
 ****************************************************************************************
 * @brief Handle reception of IQ report.
 *
 * @param[in] opcode      Operation code of received message
 * @param[in] p_event     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int hci_le_conless_iq_report_evt_handler(uint16_t opcode, struct hci_le_conless_iq_report_evt const *p_event)
{
    // Look for period synchronization activity with provided sync handle
    uint8_t cursor;
    struct gapm_actv_per_sync_tag *p_actv_per_sync = gapm_per_sync_get_activity(p_event->sync_hdl, GAP_INVALID_CONIDX);

    if (p_actv_per_sync)
    {
        // allocate a IQ report for application
        struct gapm_per_adv_iq_report_ind *p_ind = KE_MSG_ALLOC_DYN(GAPM_PER_ADV_IQ_REPORT_IND,
                                                                   p_actv_per_sync->common.requester, TASK_GAPM,
                                                                   gapm_per_adv_iq_report_ind,
                                                                   p_event->sample_cnt * sizeof(struct gap_iq_sample));
        // Fill the message
        p_ind->actv_idx             = p_actv_per_sync->common.idx;
        p_ind->channel_idx          = p_event->channel_idx;
        p_ind->rssi                 = p_event->rssi;
        p_ind->rssi_antenna_id      = p_event->rssi_antenna_id;
        p_ind->cte_type             = p_event->cte_type;
        p_ind->slot_dur             = p_event->slot_dur;
        p_ind->pkt_status           = p_event->pkt_status;
        p_ind->pa_evt_cnt           = p_event->pa_evt_cnt;
        p_ind->nb_samples           = p_event->sample_cnt;

        for (cursor = 0 ; cursor < p_event->sample_cnt ; cursor++)
        {
            p_ind->sample[cursor].i = p_event->iq_sample[cursor].i;
            p_ind->sample[cursor].q = p_event->iq_sample[cursor].q;
        }

        ke_msg_send(p_ind);
    }
    else if(gapm_env.test_report_task != KE_TASK_INVALID)
    {
        // allocate a IQ report for application
        struct gapm_le_test_iq_report_ind *p_ind = KE_MSG_ALLOC_DYN(GAPM_LE_TEST_IQ_REPORT_IND,
                                                                    gapm_env.test_report_task , TASK_GAPM,
                                                                    gapm_le_test_iq_report_ind,
                                                                    p_event->sample_cnt * sizeof(struct gap_iq_sample));
        // Fill the message
        p_ind->channel_idx          = p_event->channel_idx;
        p_ind->rssi                 = p_event->rssi;
        p_ind->rssi_antenna_id      = p_event->rssi_antenna_id;
        p_ind->cte_type             = p_event->cte_type;
        p_ind->slot_dur             = p_event->slot_dur;
        p_ind->pkt_status           = p_event->pkt_status;
        p_ind->pa_evt_cnt           = p_event->pa_evt_cnt;
        p_ind->nb_samples           = p_event->sample_cnt;

        for (cursor = 0 ; cursor < p_event->sample_cnt ; cursor++)
        {
            p_ind->sample[cursor].i = p_event->iq_sample[cursor].i;
            p_ind->sample[cursor].q = p_event->iq_sample[cursor].q;
        }

        ke_msg_send(p_ind);
    }

    return (KE_MSG_CONSUMED);
}
#endif // (BLE_AOD | BLE_AOA)

/**
 ****************************************************************************************
 * @brief Handle reception of HCI LE Periodic Advertising Sync Lost event.
 *
 * @param[in] opcode      Operation code of received message
 * @param[in] p_event     Pointer to the parameters of the message.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_per_adv_sync_lost_evt_handler(uint16_t opcode, struct hci_le_per_adv_sync_lost_evt const *p_event)
{
    // Get periodic synchronization activity with the provided sync handle
    struct gapm_actv_per_sync_tag *p_actv_per_sync = gapm_per_sync_get_activity(p_event->sync_handle, GAP_INVALID_CONIDX);

    if (p_actv_per_sync)
    {
        // Keep in mind that the synchronization has been lost
        SETB(p_actv_per_sync->common.info, GAPM_PER_SYNC_INFO_SYNC, false);

        // Stop the activity and inform the application
        gapm_actv_stopped((gapm_actv_t *)p_actv_per_sync, GAP_ERR_DISCONNECTED);
    }

    return (KE_MSG_CONSUMED);
}

 uint16_t gapm_per_sync_hdl_get(uint8_t actv_idx)
{
    uint16_t per_sync_hdl = GAP_INVALID_CONHDL;
    if (actv_idx < GAPM_ACTV_NB)
    {
        struct gapm_actv_per_sync_tag *p_actv_per_sync = (struct gapm_actv_per_sync_tag *)gapm_env.actvs[actv_idx];

        // Check that activity is well an advertising activity
        if ((p_actv_per_sync != NULL) && (p_actv_per_sync->common.type == GAPM_ACTV_TYPE_PER_SYNC))
        {
            per_sync_hdl = p_actv_per_sync->sync_hdl;
        }
    }

    return (per_sync_hdl);
}
#endif //(BLE_PER_ADV_SYNC_PRESENT)
#endif //(BLE_OBSERVER)

#endif //BLE_HOST_PRESENT
/// @} GAPM_PER_SYNC
