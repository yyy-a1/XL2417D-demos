/**
 ****************************************************************************************
 *
 * @file iap_bg.c
 *
 * @brief Isochronous Access Profile - Broadcast Group Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_BG Isochronous Access Profile - Broadcast Group Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "co_hci.h"             // Definition of HCI messages
#include "hci.h"                // HCI Definitions
#include "gapm.h"               // GAPM Definitions
#include "iap_int.h"            // IAP Internal Definitions
#include "iap_intf.h"           // Interface Manager Definitions
#include "iap_proc.h"           // Procedure Manager Definitions
#include "iap_sm.h"             // Stream Manager Definitions

#if (GAF_BROADCAST_SUPP)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Broadcast group state values
enum iap_bg_state
{
    /// ADDED
    IAP_BG_STATE_ADDED,
    /// CREATED
    IAP_BG_STATE_CREATED,
    /// ENABLED
    IAP_BG_STATE_ENABLED,
};

/// Bit field meaning for state_bf value for management of a broadcast group
/// +-----------+-----------+---------+-------+
/// |     7     |      6    |    5    | 3   0 |
/// +-----------+-----------+---------+-------+
/// |    RFU    | DISABLING | DISABLE | STATE |
/// +-----------+-----------+---------+-------+
enum iap_bg_state_bf
{
    /// Group state (@see enum iap_bg_state)
    IAP_BG_STATE_STATE_LSB = 0,
    IAP_BG_STATE_STATE_MASK = 0x0F,

    /// Indicate that disable/remove has been required by upper layer during enable/sync procedure
    IAP_BG_STATE_DISABLE_POS = 5,
    IAP_BG_STATE_DISABLE_BIT = CO_BIT(IAP_BG_STATE_DISABLE_POS),
    
    /// Indicate that terminate (sync) has been sent during enable/sync procedure
    IAP_BG_STATE_DISABLING_POS = 6,
    IAP_BG_STATE_DISABLING_BIT = CO_BIT(IAP_BG_STATE_DISABLING_POS),
};

/*
 * HCI SEND FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_BROADCAST_MST_SUPP)
/**
 ****************************************************************************************
 * @brief Prepare and send HCI LE Create BIG command
 *
 * @param[in] p_bg          Pointer to broadcast group information structure
 ****************************************************************************************
 */
__STATIC void iap_bg_hci_create_send(iap_bg_t* p_bg, uint16_t adv_hdl, uint8_t* p_broadcast_code)
{
    // Allocate HCI command message
    struct hci_le_create_big_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                       0, HCI_LE_CREATE_BIG_CMD_OPCODE,
                                                       hci_le_create_big_cmd);
    // Group parameters
    iap_bg_param_t* p_params = &p_bg->u.params;

    // Fill command parameters
    p_cmd->adv_hdl = adv_hdl;
    p_cmd->big_hdl = p_bg->common_info.id;
    p_cmd->encryption = (p_broadcast_code != NULL);
    p_cmd->framing = p_params->common_param.framing;
    p_cmd->packing = p_params->common_param.packing;
    p_cmd->max_sdu = p_params->common_param.max_sdu;
    p_cmd->num_bis = p_bg->common_info.nb_streams;
    p_cmd->phy = p_params->common_param.phy_bf;
    p_cmd->rtn = p_params->rtn;
    p_cmd->sdu_interval = p_params->common_param.sdu_intv_us;
    p_cmd->trans_latency = p_params->max_tlatency_ms;

    if (p_cmd->encryption)
    {
        memcpy(&p_cmd->broadcast_code[0], p_broadcast_code, IAP_BROADCAST_CODE_LEN);
    }

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_bg->common_info, HCI_LE_CREATE_BIG_CMD_OPCODE,
                          p_bg->common_info.group_lid, p_cmd);
}

/**
 ****************************************************************************************
 * @brief Prepare and send HCI LE Create BIG Test command
 *
 * @param[in] p_bg          Pointer to broadcast group information structure
 ****************************************************************************************
 */
__STATIC void iap_bg_hci_create_test_send(iap_bg_t* p_bg, uint16_t adv_hdl, uint8_t* p_broadcast_code)
{
    // Allocate HCI command message
    struct hci_le_create_big_test_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                            0, HCI_LE_CREATE_BIG_TEST_CMD_OPCODE,
                                                            hci_le_create_big_test_cmd);
    // Group parameters
    iap_bg_test_param_t* p_params = &p_bg->u.params_test;

    // Fill command parameters
    p_cmd->adv_hdl = adv_hdl;
    p_cmd->big_hdl = p_bg->common_info.id;
    p_cmd->encryption = (p_broadcast_code != NULL);
    p_cmd->framing = p_params->common_param.framing;
    p_cmd->packing = p_params->common_param.packing;
    p_cmd->max_sdu = p_params->common_param.max_sdu;
    p_cmd->num_bis = p_bg->common_info.nb_streams;
    p_cmd->phy = p_params->common_param.phy_bf;
    p_cmd->sdu_interval = p_params->common_param.sdu_intv_us;
    p_cmd->iso_interval = p_params->iso_intv_frame;
    p_cmd->nse = p_params->nse;
    p_cmd->max_pdu = p_params->max_pdu;
    p_cmd->bn = p_params->bn;
    p_cmd->irc = p_params->irc;
    p_cmd->pto = p_params->pto;

    if (p_cmd->encryption)
    {
        memcpy(&p_cmd->broadcast_code[0], p_broadcast_code, IAP_BROADCAST_CODE_LEN);
    }

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_bg->common_info, HCI_LE_CREATE_BIG_TEST_CMD_OPCODE,
                          p_bg->common_info.group_lid, p_cmd);
}

/**
 ****************************************************************************************
 * @brief Prepare and send HCI LE Terminate BIG command
 *
 * @param[in] p_bg          Pointer to broadcast group information structure
 ****************************************************************************************
 */
__STATIC void iap_bg_hci_terminate_send(iap_bg_t* p_bg)
{
    // Allocate HCI command message
    struct hci_le_terminate_big_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                          0, HCI_LE_TERMINATE_BIG_CMD_OPCODE,
                                                          hci_le_terminate_big_cmd);

    // Fill command parameters
    p_cmd->big_hdl = p_bg->common_info.id;
    p_cmd->reason  = CO_ERROR_REMOTE_USER_TERM_CON;

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_bg->common_info, HCI_LE_TERMINATE_BIG_CMD_OPCODE,
                          p_bg->common_info.group_lid, p_cmd);
}
#endif //(GAF_BROADCAST_MST_SUPP)

#if (GAF_BROADCAST_SLV_SUPP)
/**
 ****************************************************************************************
 * @brief Prepare and send HCI LE BIG Create Sync command
 *
 * @param[in] p_bg          Pointer to broadcast group information structure
 ****************************************************************************************
 */
__STATIC void iap_bg_hci_create_sync_send(iap_bg_t* p_bg, uint16_t sync_hdl,
                                          uint16_t sync_timeout, uint8_t mse, const uint8_t* p_broadcast_code)
{
    // Pointer to Stream information structure
    iap_stream_info_t* p_stream_info = (iap_stream_info_t*)co_list_pick(&p_bg->common_info.list_streams);
    // Counter
    uint8_t cnt = 0;
    // Allocate HCI command message
    struct hci_le_big_create_sync_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                               0, HCI_LE_BIG_CREATE_SYNC_CMD_OPCODE,
                                                               hci_le_big_create_sync_cmd);

    // Fill command parameters
    p_cmd->big_hdl = p_bg->common_info.id;
    p_cmd->big_sync_timeout = sync_timeout;
    p_cmd->mse = mse;
    p_cmd->sync_hdl = sync_hdl;
    p_cmd->num_bis = p_bg->common_info.nb_streams;
    p_cmd->encryption = (p_broadcast_code != NULL);

    if (p_cmd->encryption)
    {
        memcpy(&p_cmd->broadcast_code[0], p_broadcast_code, IAP_BROADCAST_CODE_LEN);
    }

    while (p_stream_info)
    {
        p_cmd->bis_id[cnt] = p_stream_info->id_pos;

        p_stream_info = (iap_stream_info_t*)p_stream_info->hdr.next;
        cnt++;
    }

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_bg->common_info, HCI_LE_BIG_CREATE_SYNC_CMD_OPCODE,
                          p_bg->common_info.group_lid, p_cmd);
}

/**
 ****************************************************************************************
 * @brief Prepare and send HCI LE BIG Terminate Sync command
 *
 * @param[in] p_bg          Pointer to broadcast group information structure
 ****************************************************************************************
 */
__STATIC void iap_bg_hci_terminate_sync_send(iap_bg_t* p_bg)
{
    // Allocate HCI command message
    struct hci_le_big_terminate_sync_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                               0, HCI_LE_BIG_TERMINATE_SYNC_CMD_OPCODE,
                                                               hci_le_big_terminate_sync_cmd);

    // Fill command parameters
    p_cmd->big_hdl = p_bg->common_info.id;

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_bg->common_info, HCI_LE_BIG_TERMINATE_SYNC_CMD_OPCODE,
                          p_bg->common_info.group_lid, p_cmd);
}
#endif //(GAF_BROADCAST_SLV_SUPP)

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

__STATIC void iap_bg_cb_disable(void* p_env)
{
    // Stream information
    iap_stream_info_t* p_stream_info = (iap_stream_info_t*)p_env;

    if (!iap_sm_stream_is_tm_used(p_stream_info))
    {
        // Broadcast group information
        iap_bg_t* p_bg;
        // Wait disable
        bool wait_disable = false;

        iap_sm_group_get(p_stream_info->group_lid, (iap_group_info_t**)&p_bg);

        while (p_bg->info.p_stream_info_subproc)
        {
            // Pointer to Stream information structure
            p_stream_info = p_bg->info.p_stream_info_subproc;

            p_bg->info.p_stream_info_subproc = (iap_stream_info_t*)p_stream_info->hdr.next;

            // Check if test mode can be disabled
            iap_sm_stream_tm_disable(p_stream_info, true);

            if (iap_sm_stream_is_tm_used(p_stream_info))
            {
                wait_disable = true;
                break;
            }
        }

        if (wait_disable == false)
        {
            // Group information
            iap_group_info_t* p_group_info;

            iap_sm_group_get(p_stream_info->group_lid, &p_group_info);

            #if (GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            if (iap_sm_group_role_get(p_group_info) == IAP_ROLE_MASTER)
            #endif //(GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            #if (GAF_BROADCAST_MST_SUPP)
            {
                // Send HCI LE Terminate BIG command
                iap_bg_hci_terminate_send(p_bg);
            }
            #endif //(GAF_BROADCAST_MST_SUPP)
            #if (GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            else
            #endif //(GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            #if (GAF_BROADCAST_SLV_SUPP)
            {
                // Send HCI LE BIG Terminate Sync command
                iap_bg_hci_terminate_sync_send(p_bg);
            }
            #endif //(GAF_BROADCAST_SLV_SUPP)
        }
    }
}

__STATIC void iap_bg_cb_remove(void* p_env, uint8_t lid, uint16_t status)
{
    // Group information
    iap_group_info_t* p_group_info = (iap_group_info_t*)p_env;
    // Interface local index
    uint8_t intf_lid = p_group_info->intf_lid;
    uint16_t cmd_code = p_group_info->proc.cmd_code;
    uint8_t group_lid = p_group_info->group_lid;

    // Remove the group
    iap_sm_group_remove(p_group_info);

    // Cannot end procedure anymore, inform upper layer about end of procedure
    iap_intf_cb_cmp_evt(intf_lid, cmd_code, IAP_ERR_NO_ERROR, group_lid, 0);
}

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */


#if (GAF_BROADCAST_MST_SUPP)
__STATIC uint16_t iap_bg_add_master(void* p_params, uint8_t big_handle, uint8_t nb_streams, uint8_t intf_lid,
                                    bool test, uint8_t* p_group_lid, uint8_t* p_stream_lids)
{
    // Returned status
    uint16_t status;

    // Check provided parameters
    if ((p_params != NULL)
            && (p_group_lid != NULL)
            && (p_stream_lids != NULL)
            && (nb_streams != 0))
    {
        // Check that a broadcast group with same handle does not already exist
        iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_BG, big_handle);

        // Check provided paramters
        if (p_group_info == NULL)
        {
            // Add a new group
            status = iap_sm_group_add(&p_group_info, big_handle,
                                      IAP_GROUP_TYPE_BG, IAP_ROLE_MASTER, test, intf_lid);

            if (status == IAP_ERR_NO_ERROR)
            {
                // Get broadcast group information
                iap_bg_t* p_bg = (iap_bg_t*)p_group_info;
                // Counter
                uint8_t cnt;

                // Fill group information
                SETF(p_bg->info.state_bf, IAP_BG_STATE_STATE, IAP_BG_STATE_ADDED);

                // Keep provided parameters
                if (!test)
                {
                    memcpy(&p_bg->u.params, p_params, sizeof(iap_bg_param_t));
                }
                else
                {
                    memcpy(&p_bg->u.params_test, p_params, sizeof(iap_bg_test_param_t));
                }

                // Return the group local index
                *p_group_lid = p_bg->common_info.group_lid;

                for (cnt = 0; cnt < nb_streams; cnt++)
                {
                    // Pointer to stream information structure
                    iap_stream_info_t* p_stream_info;

                    // Add a new stream
                    status = iap_sm_stream_add(p_group_info->group_lid, &p_stream_info, cnt,
                                               iap_bg_cb_disable);

                    if (status != IAP_ERR_NO_ERROR)
                    {
                        break;
                    }

                    // Return the stream local index
                    p_stream_lids[cnt] = p_stream_info->stream_lid;
                }

                if (status != IAP_ERR_NO_ERROR)
                {
                    // Remove the group
                    iap_sm_group_remove(p_group_info);
                }
            }
        }
        else
        {
            status = IAP_ERR_GROUP_ALREADY_EXISTS;
        }
    }
    else
    {
        status = IAP_ERR_INVALID_PARAM;
    }

    return (status);
}
#endif //(GAF_BROADCAST_MST_SUPP)

__STATIC uint16_t iap_bg_disable_remove(uint8_t group_lid, uint16_t cmd_code)
{
    // Pointer to group information structure
    iap_group_info_t* p_group_info;
    // Returned status
    uint16_t status = iap_sm_group_get(group_lid, &p_group_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check that group is well a broadcast group
        if (iap_sm_group_type_get(p_group_info) == IAP_GROUP_TYPE_BG)
        {
            do
            {
                // Get group information for a broadcast group
                iap_bg_t* p_bg = (iap_bg_t*)p_group_info;
                // Group current state
                uint8_t state = GETF(p_bg->info.state_bf, IAP_BG_STATE_STATE);
                // Wait disable
                bool wait_disable = false;

                // Check that a new procedure can be started
                if (!iap_proc_is_busy(p_group_info))
                {
                    // If no procedure is in progress, group is either in ADDED or in ENABLED
                    // state
                    if (state == IAP_BG_STATE_ADDED)
                    {
                        if (cmd_code == IAP_BG_REMOVE)
                        {
                            // Start procedure
                            iap_proc_start(p_group_info, cmd_code, 0);

                            // End procedure with delay and provide callback allowing to remove the group
                            iap_proc_end_delay(p_group_info, iap_bg_cb_remove);
                        }
                        else
                        {
                            status = IAP_ERR_COMMAND_DISALLOWED;
                        }

                        break;
                    }

                    // Start procedure
                    iap_proc_start(p_group_info, cmd_code, 0);
                }
                else
                {
                    if ((state < IAP_BG_STATE_ENABLED)
                            && !GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE))
                    {
                        // Keep in mind that disable has been request for the group whereas
                        // group was not enabled
                        SETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE, 1);

                        // Keep received command code
                        p_bg->info.cmd_code = cmd_code;
                        break;
                    }
                    else
                    {
                        status = IAP_ERR_BUSY;
                        break;
                    }
                }

                // Initialize subprocedure counter
                p_bg->info.p_stream_info_subproc
                            = (iap_stream_info_t*)co_list_pick(&p_group_info->list_streams);

                while (p_bg->info.p_stream_info_subproc)
                {
                    // Pointer to Stream information structure
                    iap_stream_info_t* p_stream_info = p_bg->info.p_stream_info_subproc;

                    p_bg->info.p_stream_info_subproc = (iap_stream_info_t*)p_stream_info->hdr.next;

                    // Check if test mode can be disabled
                    iap_sm_stream_tm_disable(p_stream_info, true);

                    if (iap_sm_stream_is_tm_used(p_stream_info))
                    {
                        wait_disable = true;
                        break;
                    }
                }

                if (wait_disable == false)
                {
                    #if (GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
                    if (iap_sm_group_role_get(p_group_info) == IAP_ROLE_MASTER)
                    #endif //(GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
                    #if (GAF_BROADCAST_MST_SUPP)
                    {
                        // Send HCI LE Terminate BIG command
                        iap_bg_hci_terminate_send(p_bg);
                    }
                    #endif //(GAF_BROADCAST_MST_SUPP)
                    #if (GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
                    else
                    #endif //(GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
                    #if (GAF_BROADCAST_SLV_SUPP)
                    {
                        // Send HCI LE BIG Terminate Sync command
                        iap_bg_hci_terminate_sync_send(p_bg);
                    }
                    #endif //(GAF_BROADCAST_SLV_SUPP)
                }
            } while (0);
        }
        else
        {
            status = IAP_ERR_COMMAND_DISALLOWED;
        }
    }

    return (status);
}

/*
 * HCI HANDLERS
 ****************************************************************************************
 */

#if (GAF_BROADCAST_MST_SUPP)
__STATIC void iap_bg_hci_terminate_status_evt_handler(iap_group_info_t* p_group_info,
                                                      struct hci_cmd_stat_event const* p_evt)
{
    // Check received status
    if (p_evt->status != CO_ERROR_NO_ERROR)
    {
        // End current procedure
        iap_proc_end(p_group_info, IAP_ERR_LL_ERROR);
    }
}
#endif //(GAF_BROADCAST_MST_SUPP)

__STATIC void iap_bg_hci_create_status_evt_handler(iap_group_info_t* p_group_info,
                                                   struct hci_cmd_stat_event const* p_evt)
{
    // Status
    uint16_t status = (p_evt->status == CO_ERROR_NO_ERROR) ? IAP_ERR_NO_ERROR : IAP_ERR_LL_ERROR;
    // Get broadcast group information
    iap_bg_t* p_bg = (iap_bg_t*)p_group_info;
    #if (GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
    // Get group role
    uint8_t role = iap_sm_group_role_get(p_group_info);
    #endif //(GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)

    // Check received status
    if (status == IAP_ERR_NO_ERROR)
    {
        // Update group state
        SETF(p_bg->info.state_bf, IAP_BG_STATE_STATE, IAP_BG_STATE_CREATED);

        if (GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE))
        {
            SETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE, 0);

            // Stop current procedure
            iap_proc_end(p_group_info, IAP_ERR_CANCELLED);

            // Start new procedure
            iap_proc_start(p_group_info, p_bg->info.cmd_code, 0);

            #if (GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            if (role == IAP_ROLE_MASTER)
            #endif //(GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            #if (GAF_BROADCAST_MST_SUPP)
            {
                // Send HCI LE Terminate BIG command
                iap_bg_hci_terminate_send(p_bg);
            }
            #endif //(GAF_BROADCAST_MST_SUPP)
            #if (GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            else
            #endif //(GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            #if (GAF_BROADCAST_SLV_SUPP)
            {
                // Send HCI LE BIG Terminate Sync command
                iap_bg_hci_terminate_sync_send(p_bg);
            }
            #endif //(GAF_BROADCAST_SLV_SUPP)
            
            SETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLING, 1);
        }
    }
    else
    {
        // Stop current procedure
        iap_proc_end(p_group_info, status);

        if (GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE))
        {
            // Start new procedure
            iap_proc_start(p_group_info, p_bg->info.cmd_code, 0);

            // Stop current procedure
            iap_proc_end(p_group_info, IAP_ERR_COMMAND_DISALLOWED);

            // Clear disable bit
            SETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE, 0);
        }

        #if (GAF_BROADCAST_SLV_SUPP)
        if (role == IAP_ROLE_SLAVE)
        {
            // Remove the group
            iap_sm_group_remove(p_group_info);
        }
        #endif //(GAF_BROADCAST_SLV_SUPP)
    }
}

void iap_bg_hci_cmd_status_evt_handler(uint16_t opcode, uint8_t group_lid,
                                       struct hci_cmd_stat_event const* p_evt)
{
    // Group information structure
    iap_group_info_t* p_group_info;

    // Get group information structure
    iap_sm_group_get(group_lid, &p_group_info);

    if (
        #if (GAF_BROADCAST_MST_SUPP)
        (opcode == HCI_LE_CREATE_BIG_CMD_OPCODE)
            || (opcode == HCI_LE_CREATE_BIG_TEST_CMD_OPCODE)
        #endif //(GAF_BROADCAST_MST_SUPP)
        #if (GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
            ||
        #endif //(GAF_BROADCAST_MST_SUPP && GAF_BROADCAST_SLV_SUPP)
        #if (GAF_BROADCAST_SLV_SUPP)
            (opcode == HCI_LE_BIG_CREATE_SYNC_CMD_OPCODE)
        #endif //(GAF_BROADCAST_SLV_SUPP)
            )
    {
        iap_bg_hci_create_status_evt_handler(p_group_info, p_evt);
    }
    #if (GAF_BROADCAST_MST_SUPP)
    else // (opcode == HCI_LE_TERMINATE_BIG_CMD_OPCODE)
    {
        iap_bg_hci_terminate_status_evt_handler(p_group_info, p_evt);
    }
    #endif //(GAF_BROADCAST_MST_SUPP)
}

#if (GAF_BROADCAST_MST_SUPP)
void iap_bg_hci_create_cmp_evt_handler(uint16_t opcode, struct hci_le_create_big_cmp_evt const* p_evt)
{
    // Retrieve group information used received BIG handle
    iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_BG, p_evt->big_hdl);
    // Get broadcast group information
    iap_bg_t* p_bg = (iap_bg_t*)p_group_info;

    // Check that group exists and that event reception was expected
    if (p_group_info
            && (iap_sm_group_role_get(p_group_info) == IAP_ROLE_MASTER)
            && iap_proc_is_busy(p_group_info)
            && (GETF(p_bg->info.state_bf, IAP_BG_STATE_STATE) == IAP_BG_STATE_CREATED))
    {
        if (GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE))
        {
            // Clear disable bit
            SETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE, 0);

            if (p_evt->status != CO_ERROR_NO_ERROR)
            {
                if (p_group_info->proc.cmd_code == IAP_BG_REMOVE)
                {
                    iap_bg_cb_remove(p_group_info, 0, IAP_ERR_NO_ERROR);
                }
                else
                {
                    // Update state
                    SETF(p_bg->info.state_bf, IAP_BG_STATE_STATE, IAP_BG_STATE_ADDED);

                    // End procedure
                    iap_proc_end(p_group_info, IAP_ERR_NO_ERROR);
                }
            }
        }
        else if (!GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLING))
        {
            uint16_t status = (p_evt->status == CO_ERROR_NO_ERROR) ? IAP_ERR_NO_ERROR : IAP_ERR_LL_ERROR;

            if (status == IAP_ERR_NO_ERROR)
            {
                // Check that received number of streams is correct
                if (p_evt->num_bis == p_group_info->nb_streams)
                {
                    // Counter
                    uint8_t cnt = 0;
                    // Pointer to Stream information structure
                    iap_stream_info_t* p_stream_info = (iap_stream_info_t*)co_list_pick(&p_group_info->list_streams);

                    // Store received parameters
                    p_bg->cfg.bn = p_evt->bn;
                    p_bg->cfg.irc = p_evt->irc;
                    p_bg->cfg.max_pdu = p_evt->max_pdu;
                    p_bg->cfg.nse = p_evt->nse;
                    p_bg->cfg.phy = p_evt->phy;
                    p_bg->cfg.pto = p_evt->pto;
                    p_bg->cfg.sync_delay_us = p_evt->big_sync_delay;
                    p_bg->cfg.tlatency_us = p_evt->big_trans_latency;

                    while (p_stream_info)
                    {
                        // Store received connection handle value
                        iap_sm_stream_conhdl_set(p_stream_info, p_evt->conhdl[cnt]);

                        // Stream can be considered as enabled
                        iap_sm_stream_enable(p_stream_info, true);

                        p_stream_info = (iap_stream_info_t*)p_stream_info->hdr.next;
                        cnt++;
                    }

                    // Update group state
                    SETF(p_bg->info.state_bf, IAP_BG_STATE_STATE, IAP_BG_STATE_ENABLED);

                    // End procedure
                    iap_proc_end(p_group_info, status);

                    // Inform upper layer about enabled group
                    iap_intf_cb_bg_enabled(p_group_info->intf_lid, p_group_info->group_lid,
                                           &p_bg->cfg);
                }
                else
                {
                    status = IAP_ERR_UNEXPECTED_ERROR;
                }
            }

            if (status != IAP_ERR_NO_ERROR)
            {
                // Stop procedure
                iap_proc_end(p_group_info, status);

                // Group can be removed
                iap_sm_group_remove(p_group_info);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Handler for HCI LE Terminate BIG Complete event. This event is sent when master
 * of a broadcast stream after transmission of an HCI LE Terminate BIG command
 * (@see iap_bg_hci_terminate_send).
 * It follows reception of a command status event (@see iap_bg_hci_terminate_status_evt_handler)
 * with no error.
 *
 * @param[in] opcode        Opcode
 * @param[in] p_evt         Pointer to event parameters
 ****************************************************************************************
 */
void iap_bg_hci_terminate_cmp_evt_handler(uint16_t opcode,
                                          struct hci_le_terminate_big_cmp_evt const* p_evt)
{
    // Retrieve group information used received BIG handle
    iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_BG, p_evt->big_hdl);
    // Get broadcast group information
    iap_bg_t* p_bg = (iap_bg_t*)p_group_info;

    // Check that group exists and that event reception was expected
    if (p_group_info
            && (iap_sm_group_role_get(p_group_info) == IAP_ROLE_MASTER)
            && iap_proc_is_busy(p_group_info))
    {
        // Get group state
        uint8_t state = GETF(p_bg->info.state_bf, IAP_BG_STATE_STATE);

        if ((state == IAP_BG_STATE_ENABLED)
                || (state == IAP_BG_STATE_CREATED))
        {
            if (p_group_info->proc.cmd_code == IAP_BG_REMOVE)
            {
                // Check if upper layer has been informed about stream established
                if (state == IAP_BG_STATE_ENABLED)
                {
                    // Inform upper layer about disabled group
                    iap_intf_cb_bg_disabled(p_group_info->intf_lid, p_group_info->group_lid, 0);
                }

                // Remove the group and end procedure
                iap_bg_cb_remove(p_group_info, 0, IAP_ERR_NO_ERROR);
            }
            else if (p_group_info->proc.cmd_code == IAP_BG_DISABLE)
            {
                // Pointer to Stream information structure
                iap_stream_info_t* p_stream_info = (iap_stream_info_t*)co_list_pick(&p_group_info->list_streams);

                // Check if upper layer has been informed about stream established
                if (state == IAP_BG_STATE_ENABLED)
                {
                    // Inform upper layer about disabled group
                    iap_intf_cb_bg_disabled(p_group_info->intf_lid, p_group_info->group_lid, 0);
                }
                else
                {
                    // Clear disable bit
                    SETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE, 0);
                }

                // Update group state
                SETF(p_bg->info.state_bf, IAP_BG_STATE_STATE, IAP_BG_STATE_ADDED);

                while (p_stream_info)
                {
                    // Stream no more considered as enabled
                    iap_sm_stream_enable(p_stream_info, false);

                    p_stream_info = (iap_stream_info_t*)p_stream_info->hdr.next;
                }

                // Stop the procedure
                iap_proc_end(p_group_info, IAP_ERR_NO_ERROR);
            }
        }
    }
}
#endif //(GAF_BROADCAST_MST_SUPP)

#if (GAF_BROADCAST_SLV_SUPP)
void iap_bg_hci_terminate_sync_cmp_evt_handler(uint16_t opcode,
                                               struct hci_le_big_terminate_sync_cmd_cmp_evt const* p_evt)
{
    // Retrieve group information used received BIG handle
    iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_BG, p_evt->big_hdl);

    if (p_group_info)
    {
        if (p_evt->status == CO_ERROR_NO_ERROR)
        {
            // Get broadcast group information
            iap_bg_t* p_bg = (iap_bg_t*)p_group_info;

            if (!GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE))
            {
                // Inform upper layer about disabled group
                iap_intf_cb_bg_disabled(p_group_info->intf_lid, p_group_info->group_lid, IAP_REASON_UPPER_REQUEST);
            }

            // Remove the group
            iap_bg_cb_remove(p_group_info, 0, IAP_ERR_NO_ERROR);
        }
        else
        {
            // Stop the procedure
            iap_proc_end(p_group_info, IAP_ERR_LL_ERROR);
        }
    }
}

void iap_bg_hci_sync_estab_evt_handler(uint16_t opcode, struct hci_le_big_sync_est_evt const* p_evt)
{
    // Retrieve group information used received BIG handle
    iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_BG, p_evt->big_hdl);
    // Get broadcast group information
    iap_bg_t* p_bg = (iap_bg_t*)p_group_info;

    // Check that group exists and that event reception was expected
    if (p_group_info
            && (iap_sm_group_role_get(p_group_info) == IAP_ROLE_SLAVE)
            && iap_proc_is_busy(p_group_info))
    {
        if (GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE))
        {
            // Stop current procedure
            iap_proc_end(p_group_info, IAP_ERR_CANCELLED);

            // Start new procedure
            iap_proc_start(p_group_info, p_bg->info.cmd_code, 0);
        }

        if (p_evt->status == CO_ERROR_NO_ERROR)
        {
            if (GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE))
            {
                // Send HCI LE BIG Terminate Sync command
                iap_bg_hci_terminate_sync_send(p_bg);
            }
            else
            {
                // Counter
                uint8_t cnt = 0;
                // Pointer to Stream information structure
                iap_stream_info_t* p_stream_info = (iap_stream_info_t*)co_list_pick(&p_group_info->list_streams);

                // Group is enabled
                SETF(p_bg->info.state_bf, IAP_BG_STATE_STATE, IAP_BG_STATE_ENABLED);

                // Store received parameters
                p_bg->cfg.bn = p_evt->bn;
                p_bg->cfg.irc = p_evt->irc;
                p_bg->cfg.max_pdu = p_evt->max_pdu;
                p_bg->cfg.nse = p_evt->nse;
                p_bg->cfg.pto = p_evt->pto;
                p_bg->cfg.tlatency_us = p_evt->big_trans_latency;

                while (p_stream_info)
                {
                    // Set received connection handle
                    iap_sm_stream_conhdl_set(p_stream_info, p_evt->conhdl[cnt]);

                    // Stream can be considered as enabled
                    iap_sm_stream_enable(p_stream_info, true);

                    cnt++;
                    p_stream_info = (iap_stream_info_t*)p_stream_info->hdr.next;
                }

                // Stop the procedure
                iap_proc_end(p_group_info, IAP_ERR_NO_ERROR);

                // Inform upper layer
                iap_intf_cb_bg_enabled(p_group_info->intf_lid, p_group_info->group_lid,
                                       &p_bg->cfg);
            }
        }
        else
        {
            // Status
            uint16_t status;

            if (GETB(p_bg->info.state_bf, IAP_BG_STATE_DISABLE))
            {
                // Cannot disable/remove the group as it has not really been created
                status = IAP_ERR_COMMAND_DISALLOWED;
            }
            else
            {
                if (p_evt->status == CO_ERROR_OPERATION_CANCELED_BY_HOST)
                {
                    // Synchronization stopped as expected
                    status = IAP_ERR_NO_ERROR;
                }
                else
                {
                    // Synchronization has failed
                    status = IAP_ERR_LL_ERROR;
                }
            }

            // Stop current procedure
            iap_proc_end(p_group_info, status);

            // Group can be removed
            iap_sm_group_remove(p_group_info);
        }
    }
}

void iap_bg_hci_sync_lost_evt_handler(uint16_t opcode, struct hci_le_big_sync_lost_evt const* p_evt)
{
    // Retrieve group information used received BIG handle
    iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_BG, p_evt->big_hdl);
    // Get broadcast group information
    iap_bg_t* p_bg = (iap_bg_t*)p_group_info;

    // Check that group exists and role is valid
    if (p_group_info
            && (iap_sm_group_role_get(p_group_info) == IAP_ROLE_SLAVE)
            && (GETF(p_bg->info.state_bf, IAP_BG_STATE_STATE) == IAP_BG_STATE_ENABLED))
    {
        uint8_t reason;
        // Pointer to Stream information structure
        iap_stream_info_t* p_stream_info = (iap_stream_info_t*)co_list_pick(&p_group_info->list_streams);

        while (p_stream_info)
        {
            // Check if test mode can be disabled
            iap_sm_stream_tm_disable(p_stream_info, false);

            // Stream can be considered as disabled
            iap_sm_stream_enable(p_stream_info, false);

            p_stream_info = (iap_stream_info_t*)p_stream_info->hdr.next;
        }

        switch(p_evt->reason)
        {
            case CO_ERROR_TERMINATED_MIC_FAILURE: { reason = IAP_REASON_MIC_ERROR; } break;
            case CO_ERROR_CON_TERM_BY_LOCAL_HOST: { reason = IAP_REASON_UPPER_REQUEST; } break;
            case CO_ERROR_REMOTE_USER_TERM_CON:   { reason = IAP_REASON_PEER_REQUEST; } break;
            default:                              { reason = IAP_REASON_SYNC_LOST; } break;
        }

        // Inform upper layer about disabled group
        iap_intf_cb_bg_disabled(p_group_info->intf_lid, p_group_info->group_lid, reason);

        // If a procedure is in progress, stop it
        if (iap_proc_is_busy(p_group_info))
        {
            iap_proc_end(p_group_info, IAP_ERR_SYNC_LOST);
        }

        // Group can be removed
        iap_sm_group_remove(p_group_info);
    }
}
#endif //(GAF_BROADCAST_SLV_SUPP)

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_bg_init(uint8_t init_type)
{
    // Nothing to do
}

/*
 * API FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_BROADCAST_MST_SUPP)
uint16_t iap_bg_add(iap_bg_param_t* p_params, uint8_t big_handle, uint8_t nb_streams,
                    uint8_t intf_lid, uint8_t* p_group_lid, uint8_t* p_stream_lids)
{
    return (iap_bg_add_master(p_params, big_handle, nb_streams, intf_lid, false, p_group_lid, p_stream_lids));
}


uint16_t iap_bg_test_add(iap_bg_test_param_t* p_params, uint8_t big_handle, uint8_t nb_streams,
                         uint8_t intf_lid, uint8_t* p_group_lid, uint8_t* p_stream_lids)
{
    return (iap_bg_add_master(p_params, big_handle, nb_streams, intf_lid, true, p_group_lid, p_stream_lids));
}

uint16_t iap_bg_enable(uint8_t group_lid, uint8_t adv_actv_lid, uint8_t* p_broadcast_code)
{
    // Pointer to group information structure
    iap_group_info_t* p_group_info;
    // Returned status
    uint16_t status = iap_sm_group_get(group_lid, &p_group_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check that group is well a broadcast group
        if (iap_sm_group_type_get(p_group_info) == IAP_GROUP_TYPE_BG)
        {
            // Check that a new procedure can be started
            if (!iap_proc_is_busy(p_group_info))
            {
                // Advertising handle
                uint16_t adv_hdl = gapm_adv_hdl_get(adv_actv_lid);

                if (adv_hdl != GAP_INVALID_CONIDX)
                {
                    // Get broadcast group information
                    iap_bg_t* p_bg = (iap_bg_t*)p_group_info;

                    // Check that the group is in the correct state
                    if (GETF(p_bg->info.state_bf, IAP_BG_STATE_STATE) == IAP_BG_STATE_ADDED)
                    {
                        // Start procedure
                        iap_proc_start(&p_bg->common_info, IAP_BG_ENABLE, 0);

                        if (iap_sm_group_test_get(p_group_info))
                        {
                            // Send HCI LE Create BIG Test command
                            iap_bg_hci_create_test_send(p_bg, adv_hdl, p_broadcast_code);
                        }
                        else
                        {
                            // Send HCI LE Create BIG command
                            iap_bg_hci_create_send(p_bg, adv_hdl, p_broadcast_code);
                        }
                    }
                    else
                    {
                        status = IAP_ERR_COMMAND_DISALLOWED;
                    }
                }
                else
                {
                    status = IAP_ERR_INVALID_PARAM;
                }
            }
            else
            {
                status = IAP_ERR_BUSY;
            }
        }
        else
        {
            status = IAP_ERR_COMMAND_DISALLOWED;
        }
    }

    return (status);
}
#endif //(GAF_BROADCAST_MST_SUPP)

#if (GAF_BROADCAST_SLV_SUPP)
uint16_t iap_bg_sync(const uint8_t* p_broadcast_code, uint32_t stream_pos_bf, uint16_t sync_timeout,
                     uint8_t big_handle, uint8_t sync_actv_lid, uint8_t mse,
                     uint8_t intf_lid, uint8_t* p_group_lid, uint8_t* p_stream_lids)
{
    uint8_t  nb_streams = CO_BIT_CNT(stream_pos_bf);
    uint16_t status = IAP_ERR_NO_ERROR;

    do
    {
        iap_group_info_t* p_group_info;
        uint16_t sync_hdl;
        iap_bg_t* p_bg;
        uint8_t cnt;

        if((nb_streams == 0) || (stream_pos_bf & CO_BIT(BLE_BIS_MAX_NB)))
        {
            status = IAP_ERR_INVALID_PARAM;
            break;
        }

        // Check that a broadcast group with same handle does not already exist
        p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_BG, big_handle);

        if (p_group_info != NULL)
        {
            status = IAP_ERR_GROUP_ALREADY_EXISTS;
            break;
        }

        // Get sync handle
        sync_hdl = gapm_per_sync_hdl_get(sync_actv_lid);

        if (sync_hdl == GAP_INVALID_CONHDL)
        {
            status = IAP_ERR_INVALID_PARAM;
            break;
        }

        // Add new group
        status = iap_sm_group_add(&p_group_info, big_handle,
                                  IAP_GROUP_TYPE_BG, IAP_ROLE_SLAVE, false, intf_lid);

        if(status != IAP_ERR_NO_ERROR) break;

        p_bg = (iap_bg_t*)p_group_info;

        // Return the group local index
        *p_group_lid = p_group_info->group_lid;

        // shift left to have stream_pos and corresponding index aligned
        // (bit 0 represent stream_pos = 1)
        stream_pos_bf = stream_pos_bf << 1;
        for (cnt = 0; cnt < nb_streams; cnt++)
        {
            // Pointer to stream information structure
            iap_stream_info_t* p_stream_info;
            uint8_t stream_pos = co_ctz(stream_pos_bf);
            stream_pos_bf &= ~CO_BIT(stream_pos);

            // Add a new stream
            status = iap_sm_stream_add(p_group_info->group_lid, &p_stream_info, stream_pos, iap_bg_cb_disable);

            if (status != IAP_ERR_NO_ERROR) break;

            // Return the stream local index
            p_stream_lids[cnt] = p_stream_info->stream_lid;
        }

        if(status == IAP_ERR_NO_ERROR)
        {
            // Initialize group state
            SETF(p_bg->info.state_bf, IAP_BG_STATE_STATE, IAP_BG_STATE_ADDED);

            // Start procedure
            iap_proc_start(p_group_info, IAP_BG_SYNC, 0);

            // Send HCI LE Create BIG command
            iap_bg_hci_create_sync_send(p_bg, sync_hdl, sync_timeout, mse, p_broadcast_code);
        }
        else
        {
            // Remove the group
            iap_sm_group_remove(p_group_info);
        }
    } while (0);

    return (status);
}
#endif //(GAF_BROADCAST_SLV_SUPP)

uint16_t iap_bg_disable(uint8_t group_lid)
{
    return (iap_bg_disable_remove(group_lid, IAP_BG_DISABLE));
}

uint16_t iap_bg_remove(uint8_t group_lid)
{
    return (iap_bg_disable_remove(group_lid, IAP_BG_REMOVE));
}

iap_bg_param_t* iap_bg_get_param(uint8_t group_lid)
{
    // Returned pointer
    iap_bg_param_t* p_params = NULL;
    // Pointer to group information structure
    iap_bg_t* p_bg;

    if (iap_sm_group_get(group_lid, (iap_group_info_t**)&p_bg) == IAP_ERR_NO_ERROR)
    {
        p_params = &p_bg->u.params;
    }

    return (p_params);
}

iap_bg_test_param_t* iap_bg_get_test_param(uint8_t group_lid)
{
    // Returned pointer
    iap_bg_test_param_t* p_params = NULL;
    // Pointer to group information structure
    iap_bg_t* p_bg;

    if (iap_sm_group_get(group_lid, (iap_group_info_t**)&p_bg) == IAP_ERR_NO_ERROR)
    {
        p_params = &p_bg->u.params_test;
    }

    return (p_params);
}

iap_bg_config_t* iap_bg_get_config(uint8_t group_lid)
{
    // Returned pointer
    iap_bg_config_t* p_config = NULL;
    // Pointer to group information structure
    iap_bg_t* p_bg;

    if (iap_sm_group_get(group_lid, (iap_group_info_t**)&p_bg) == IAP_ERR_NO_ERROR)
    {
        p_config = &p_bg->cfg;
    }

    return (p_config);
}

#endif //(GAF_BROADCAST_SUPP)

/// @} IAP_BG
