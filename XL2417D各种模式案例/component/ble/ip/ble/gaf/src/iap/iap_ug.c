/**
 ****************************************************************************************
 *
 * @file iap_ug.c
 *
 * @brief Isochronous Access Profile - Unicast Group Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_UG Isochronous Access Profile - Unicast Group Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "co_hci.h"             // Definition of HCI messages
#include "hci.h"                // HCI Definitions
#include "gapc.h"               // GAPC Definitions
#include "iap_int.h"            // IAP Internal Definitions
#include "iap_intf.h"           // Interface Manager Definitions
#include "iap_proc.h"           // Procedure Manager Definitions
#include "iap_sm.h"             // Stream Manager Definitions

#if (GAF_UNICAST_SUPP)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// State values for an unicast group
enum iap_ug_state
{
    /// ADDED
    IAP_UG_STATE_ADDED = 0,
    /// CREATED
    IAP_UG_STATE_CREATED,
};

/// State values for an unicast stream
enum iap_us_state
{
    /// ADDED
    IAP_US_STATE_ADDED = 0,
    /// CREATED
    IAP_US_STATE_CREATED,
    /// ENABLED
    IAP_US_STATE_ENABLED,
};

/// Bit field meaning for state_bf value for a group
enum iap_ug_state_bf
{
    /// Group state (@see enum iap_ug_state)
    IAP_UG_STATE_STATE_LSB = 0,
    IAP_UG_STATE_STATE_MASK = 0x7F,

    /// Indicate if an error has been reported during IAP_US_ENABLE procedure
    IAP_UG_STATE_ERROR_POS = 7,
    IAP_UG_STATE_ERROR_BIT = CO_BIT(IAP_UG_STATE_ERROR_POS),
};

/// Bit field meaning for state_bf value for a stream
/// +-------+-------+
/// |   7   | 6   0 |
/// +-------+-------+
/// | BOUND | STATE |
/// +-------+-------+
enum iap_us_state_bf
{
    /// Stream state (@see enum iap_us_state)
    IAP_US_STATE_STATE_LSB = 0,
    IAP_US_STATE_STATE_MASK = 0x7F,

    /// Bound
    IAP_US_STATE_BOUND_POS = 7,
    IAP_US_STATE_BOUND_BIT = CO_BIT(IAP_US_STATE_BOUND_POS),
};

/*
 * LOCAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

__STATIC void iap_ug_cb_disable(void* p_env);
__STATIC void iap_ug_cb_remove(void* p_env, uint8_t lid, uint16_t status);

/*
 * HCI SEND FUNCTIONS
 ****************************************************************************************
 */

__STATIC void iap_ug_hci_set_cig_params_send(iap_ug_t* p_ug)
{
    // Get group parameters
    iap_ug_param_t* p_params = &p_ug->u.params;
    // Allocate HCI command message
    struct hci_le_set_cig_params_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                           0, HCI_LE_SET_CIG_PARAMS_CMD_OPCODE,
                                                           hci_le_set_cig_params_cmd);
    // Number of CIS information filled in the command
    uint8_t nb_cis_filled = 0;
    // Pointer to Unicast Stream information structure
    iap_us_t* p_us = p_ug->info.p_us_first;

    // Sanity check
    ASSERT_INFO(p_us, 0, 0);

    // Fill the command
    p_cmd->cig_id = p_ug->common_info.id;
    p_cmd->sdu_interval_m2s = p_params->common.sdu_intv_m2s_us;
    p_cmd->sdu_interval_s2m = p_params->common.sdu_intv_s2m_us;
    p_cmd->sca = p_params->common.sca;
    p_cmd->packing = p_params->common.packing;
    p_cmd->framing = p_params->common.framing;
    p_cmd->max_trans_latency_m2s = p_params->tlatency_m2s_ms;
    p_cmd->max_trans_latency_s2m = p_params->tlatency_s2m_ms;

    while (p_us && (nb_cis_filled < 0x10))
    {
        // Current stream state
        uint8_t state = GETF(p_us->info.state_bf, IAP_US_STATE_STATE);

        if (state == IAP_US_STATE_ADDED)
        {
            // Get pointer to stream parameters in the HCI command
            struct hci_le_cis_param* p_cis_param = &p_cmd->params[nb_cis_filled];
            // Get stream parameters
            iap_us_param_t* p_params_us = &p_us->u.params;

            p_cis_param->cis_id = p_us->stream_info.id_pos;
            p_cis_param->max_sdu_m2s = p_params_us->common.max_sdu_m2s;
            p_cis_param->max_sdu_s2m = p_params_us->common.max_sdu_s2m;
            p_cis_param->phy_m2s = p_params_us->common.phy_m2s;
            p_cis_param->phy_s2m = p_params_us->common.phy_s2m;
            p_cis_param->rtn_m2s = p_params_us->rtn_m2s;
            p_cis_param->rtn_s2m = p_params_us->rtn_s2m;

            // Increase number of streams
            nb_cis_filled++;
        }

        p_ug->info.p_us_last = p_us;
        p_us = (iap_us_t*)p_us->stream_info.hdr.next;
    }

    p_cmd->cis_count = nb_cis_filled;

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_ug->common_info, HCI_LE_SET_CIG_PARAMS_CMD_OPCODE,
                          p_ug->common_info.group_lid, p_cmd);
}

__STATIC void iap_ug_hci_set_cig_params_test_send(iap_ug_t* p_ug)
{
    // Get group parameters
    iap_ug_test_param_t* p_params = &p_ug->u.params_test;
    // Allocate HCI command message
    struct hci_le_set_cig_params_test_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                                0, HCI_LE_SET_CIG_PARAMS_TEST_CMD_OPCODE,
                                                                hci_le_set_cig_params_test_cmd);
    // Number of CIS information filled in the command
    uint8_t nb_cis_filled = 0;
    // Pointer to Unicast Stream information structure
    iap_us_t* p_us = p_ug->info.p_us_first;

    // Fill the command
    p_cmd->cig_id = p_ug->common_info.id;
    p_cmd->sdu_interval_m2s = p_params->common.sdu_intv_m2s_us;
    p_cmd->sdu_interval_s2m = p_params->common.sdu_intv_s2m_us;
    p_cmd->sca = p_params->common.sca;
    p_cmd->packing = p_params->common.packing;
    p_cmd->framing = p_params->common.framing;
    p_cmd->ft_m2s = p_params->ft_m2s_ms;
    p_cmd->ft_s2m = p_params->ft_s2m_ms;
    p_cmd->iso_interval = p_params->iso_intv_ms;

    while (p_us && (nb_cis_filled < 0x10))
    {
        // Current stream state
        uint8_t state = GETF(p_us->info.state_bf, IAP_US_STATE_STATE);

        if (state == IAP_US_STATE_ADDED)
        {
            // Get pointer to stream parameters in the HCI command
            struct hci_le_cis_test_param* p_cis_param = &p_cmd->params[nb_cis_filled];
            // Get stream parameters
            iap_us_test_param_t* p_params_us = &p_us->u.params_test;

            p_cis_param->cis_id = p_us->stream_info.id_pos;
            p_cis_param->max_sdu_m2s = p_params_us->common.max_sdu_m2s;
            p_cis_param->max_sdu_s2m = p_params_us->common.max_sdu_s2m;
            p_cis_param->phy_m2s = p_params_us->common.phy_m2s;
            p_cis_param->phy_s2m = p_params_us->common.phy_s2m;
            p_cis_param->bn_m2s = p_params_us->bn_m2s;
            p_cis_param->bn_s2m = p_params_us->bn_s2m;
            p_cis_param->max_pdu_m2s = p_params_us->max_pdu_m2s;
            p_cis_param->max_pdu_s2m = p_params_us->max_pdu_s2m;
            p_cis_param->nse = p_params_us->nse;

            // Increase number of streams
            nb_cis_filled++;
        }

        p_ug->info.p_us_last = p_us;
        p_us = (iap_us_t*)p_us->stream_info.hdr.next;
    }

    p_cmd->cis_count = nb_cis_filled;

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_ug->common_info, HCI_LE_SET_CIG_PARAMS_TEST_CMD_OPCODE,
                          p_ug->common_info.group_lid, p_cmd);
}

__STATIC void iap_ug_hci_create_cis_send(iap_ug_t* p_ug)
{
    // Number of CIS information filled in the command
    uint8_t nb_cis_filled = 0;
    // Allocate HCI command message
    struct hci_le_create_cis_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                       0, HCI_LE_CREATE_CIS_CMD_OPCODE,
                                                       hci_le_create_cis_cmd);
    // Pointer to Unicast Stream information structure
    iap_us_t* p_us = p_ug->info.p_us_first;

    while (p_us)
    {
        // Check if stream is configured
        if ((GETF(p_us->info.state_bf, IAP_US_STATE_STATE) == IAP_US_STATE_CREATED)
                && GETB(p_us->info.state_bf, IAP_US_STATE_BOUND))
        {
            // Get pointer to stream parameters in the HCI command
            struct hci_le_cis_create_param* p_cis_param = &p_cmd->params[nb_cis_filled];

            p_cis_param->acl_conhdl = gapc_get_conhdl(p_us->info.con_lid);
            p_cis_param->cis_conhdl = p_us->stream_info.con_hdl;

            // Update stream state
            nb_cis_filled++;
        }

        p_us = (iap_us_t*)p_us->stream_info.hdr.next;
    }

    p_cmd->cis_count = nb_cis_filled;

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_ug->common_info, HCI_LE_CREATE_CIS_CMD_OPCODE,
                          p_ug->common_info.group_lid, p_cmd);
}

__STATIC void iap_ug_hci_remove_cig_send(iap_ug_t* p_ug)
{
    // Allocate HCI command message
    struct hci_le_remove_cig_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                       0, HCI_LE_REMOVE_CIG_CMD_OPCODE,
                                                       hci_le_remove_cig_cmd);

    // Fill the command
    p_cmd->cig_id = p_ug->common_info.id;

    // Send the HCI command
    iap_proc_hci_cmd_send(&p_ug->common_info, HCI_LE_REMOVE_CIG_CMD_OPCODE,
                          p_ug->common_info.group_lid, p_cmd);
}

__STATIC void iap_ug_hci_disconnect_send(iap_us_t* p_us, iap_group_info_t* p_group_info)
{
    // Allocate HCI command message
    struct hci_disconnect_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                    0, HCI_DISCONNECT_CMD_OPCODE,
                                                    hci_disconnect_cmd);

    // Fill the command
    p_cmd->conhdl = p_us->stream_info.con_hdl;
    p_cmd->reason = CO_ERROR_CON_TERM_BY_LOCAL_HOST;

    // Send the HCI command
    iap_proc_hci_cmd_send(p_group_info, HCI_DISCONNECT_CMD_OPCODE,
                          p_us->stream_info.stream_lid, p_cmd);
}

__STATIC void iap_ug_hci_accept_cis_send(iap_stream_info_t* p_stream_info)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Allocate HCI command message
    struct hci_le_accept_cis_req_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                           0, HCI_LE_ACCEPT_CIS_REQ_CMD_OPCODE,
                                                           hci_le_accept_cis_req_cmd);

    // Fill the command
    p_cmd->conhdl = p_stream_info->con_hdl;

    // Get group information structure
    iap_sm_group_get(p_stream_info->group_lid, &p_group_info);

    // Send the HCI command
    hci_send_2_controller(p_cmd);
}

__STATIC void iap_ug_hci_reject_cis_send(uint16_t conhdl_cis, uint8_t reason)
{
    // Allocate HCI command message
    struct hci_le_reject_cis_req_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                           0, HCI_LE_REJECT_CIS_REQ_CMD_OPCODE,
                                                           hci_le_reject_cis_req_cmd);

    // Fill the command
    p_cmd->conhdl = conhdl_cis;
    p_cmd->reason = reason;

    // Send the HCI command
    hci_send_2_controller(p_cmd);
}

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

__STATIC uint16_t iap_ug_group_get(uint8_t group_lid, iap_group_info_t** pp_group_info, uint8_t role)
{
    // Returned status
    uint16_t status;

    // Get group information
    status = iap_sm_group_get(group_lid, pp_group_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check that group type and group role are correct
        if ((iap_sm_group_type_get(*pp_group_info) != IAP_GROUP_TYPE_UG)
                || ((role != IAP_ROLE_MAX) && (iap_sm_group_role_get(*pp_group_info) != role)))
        {
            status = IAP_ERR_COMMAND_DISALLOWED;
        }
    }

    return (status);
}

__STATIC uint16_t iap_ug_stream_group_get(uint8_t stream_lid, iap_group_info_t** pp_group_info,
                                          iap_stream_info_t** pp_stream_info, uint8_t role)
{
    // Returned status
    uint16_t status;

    // Get stream information
    status = iap_sm_stream_get(stream_lid, pp_stream_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Get group information
        status = iap_ug_group_get((*pp_stream_info)->group_lid, pp_group_info, role);
    }

    return (status);
}

__STATIC uint16_t iap_ug_group_add(void* p_params, uint8_t cig_id, uint8_t intf_lid, bool test,
                                   uint8_t* p_group_lid)
{
    // Returned status
    uint16_t status;

    // Check provided parameters
    if ((p_group_lid != NULL)
            && (p_params != NULL)
            && (cig_id <= BLE_CIG_MAX_ID))
    {
        // Check that an unicast group with same handle does not already exist
        iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_UG, cig_id);

        if (!p_group_info)
        {
            do
            {
                // Pointer to Unicast Group information structure
                iap_ug_t* p_ug;

                // Check provided parameters if not test parameters
                if (!test)
                {
                    // Pointer to Unicast Group Parameters structure
                    iap_ug_param_t* p_ug_params = (iap_ug_param_t*)p_params;

                    if ((p_ug_params->common.packing >= ISO_PACKING_MAX)
                            || (p_ug_params->common.sdu_intv_m2s_us < BLE_ISO_MIN_SDU_INTERVAL)
                            || (p_ug_params->common.sdu_intv_m2s_us > BLE_ISO_MAX_SDU_INTERVAL)
                            || (p_ug_params->common.sdu_intv_s2m_us < BLE_ISO_MIN_SDU_INTERVAL)
                            || (p_ug_params->common.sdu_intv_s2m_us  > BLE_ISO_MAX_SDU_INTERVAL)
                            || (p_ug_params->tlatency_m2s_ms < BLE_ISO_MIN_TRANS_LATENCY)
                            || (p_ug_params->tlatency_m2s_ms > BLE_ISO_MAX_TRANS_LATENCY)
                            || (p_ug_params->tlatency_s2m_ms < BLE_ISO_MIN_TRANS_LATENCY)
                            || (p_ug_params->tlatency_s2m_ms > BLE_ISO_MAX_TRANS_LATENCY)
                            || (p_ug_params->common.framing >= ISO_FRAME_MODE_MAX))
                    {
                        status = IAP_ERR_INVALID_PARAM;
                        break;
                    }
                }

                // Returned status
                status = iap_sm_group_add(&p_group_info, cig_id, IAP_GROUP_TYPE_UG,
                                          IAP_ROLE_MASTER, test, intf_lid);

                if (status != IAP_ERR_NO_ERROR)
                {
                    break;
                }

                // Get unicast group information
                p_ug = (iap_ug_t*)p_group_info;

                // Initialize group state
                SETF(p_ug->info.state_bf, IAP_UG_STATE_STATE, IAP_UG_STATE_ADDED);

                // Keep provided parameters
                if (test)
                {
                    memcpy(&p_ug->u.params_test, p_params, sizeof(iap_ug_test_param_t));
                }
                else
                {
                    memcpy(&p_ug->u.params, p_params, sizeof(iap_ug_param_t));
                }

                // Return the allocated group index
                *p_group_lid = p_ug->common_info.group_lid;
            } while (0);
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

__STATIC uint16_t iap_ug_stream_config(uint8_t group_lid, void* p_us_info, uint8_t cis_id, bool test,
                                       uint8_t* p_stream_lid)
{
    // Returned status
    uint16_t status;

    // Check provided parameters
    if ((p_stream_lid != NULL)
            && (p_us_info != NULL)
            && (cis_id <= BLE_CIS_MAX_ID))
    {
        // Group information structure
        iap_group_info_t* p_group_info;

        status = iap_ug_group_get(group_lid, &p_group_info, IAP_ROLE_MASTER);

        if (status == IAP_ERR_NO_ERROR)
        {
            do
            {
                // Get Unicast group information
                iap_ug_t* p_ug = (iap_ug_t*)p_group_info;
                // Pointer to Unicast Stream information
                iap_us_t* p_us;

                // Check provided parameters if not test parameters
                if (!test)
                {
                    // Pointer to Unicast Stream Parameters structure
                    iap_us_param_t* p_us_param = (iap_us_param_t*)p_us_info;

                    if ((p_us_param->rtn_m2s > BLE_CIS_MAX_RTN)
                            || (p_us_param->rtn_s2m > BLE_CIS_MAX_RTN)
                            || (NB_ONE_BITS(p_us_param->common.phy_m2s) != 1)
                            || (NB_ONE_BITS(p_us_param->common.phy_s2m) != 1)
                            || ((p_us_param->common.phy_m2s & PHY_ALL) == 0)
                            || ((p_us_param->common.phy_s2m & PHY_ALL) == 0)
                            || (p_us_param->common.max_sdu_m2s > BLE_ISO_MAX_SDU_SIZE)
                            || (p_us_param->common.max_sdu_s2m > BLE_ISO_MAX_SDU_SIZE))
                    {
                        status = IAP_ERR_INVALID_PARAM;
                        break;
                    }
                }

                // Check that group is well an unicast group, that stream is in the correct state
                // and that no stream is enabled for the group
                if ((iap_sm_group_type_get(p_group_info) != IAP_GROUP_TYPE_UG)
                        || (test != iap_sm_group_test_get(p_group_info)))
                {
                    status = IAP_ERR_COMMAND_DISALLOWED;
                    break;
                }

                if (iap_proc_is_busy(p_group_info))
                {
                    status = IAP_ERR_BUSY;
                    break;
                }

                p_us = (iap_us_t*)co_list_pick(&p_ug->common_info.list_streams);

                // Check if a stream with same CIS_ID already exists in the group
                while (p_us)
                {
                    if (p_us->stream_info.id_pos == cis_id)
                    {
                        // Stream state
                        uint8_t state = GETF(p_us->info.state_bf, IAP_US_STATE_STATE);

                        // Check if the stream has been enabled
                        if (state == IAP_US_STATE_ENABLED)
                        {
                            status = IAP_ERR_COMMAND_DISALLOWED;
                        }
                        else if (state == IAP_US_STATE_CREATED)
                        {
                            // Go back to ADDED state
                            SETF(p_us->info.state_bf, IAP_US_STATE_STATE, IAP_US_STATE_ADDED);
                            p_ug->info.nb_streams_add++;
                        }

                        break;
                    }

                    // Get information about next stream
                    p_us = (iap_us_t*)p_us->stream_info.hdr.next;
                }

                if ((status == IAP_ERR_NO_ERROR)
                        && (p_us == NULL))
                {
                    // Pointer to Stream information structure
                    iap_stream_info_t* p_stream_info;

                    // Add a new stream
                    status = iap_sm_stream_add(p_group_info->group_lid, &p_stream_info,
                                               cis_id, iap_ug_cb_disable);

                    if (status == IAP_ERR_NO_ERROR)
                    {
                        p_us = (iap_us_t*)p_stream_info;
                        p_ug->info.nb_streams_add++;
                    }
                }

                if (status == IAP_ERR_NO_ERROR)
                {
                    // Update provided configuration
                    if (test)
                    {
                        memcpy(&p_us->u.params_test, p_us_info, sizeof(iap_us_test_param_t));
                    }
                    else
                    {
                        memcpy(&p_us->u.params, p_us_info, sizeof(iap_us_param_t));
                    }

                    *p_stream_lid = p_us->stream_info.stream_lid;
                }
            } while (0);
        }
    }
    else
    {
        status = IAP_ERR_INVALID_PARAM;
    }

    return (status);
}

__STATIC void iap_ug_disable_next(iap_ug_t* p_ug)
{
    // Unicast stream information structure
    iap_us_t* p_us = p_ug->info.p_us_first;

    while (p_us)
    {
        p_ug->info.p_us_first = (iap_us_t*)p_us->stream_info.hdr.next;

        if (GETF(p_us->info.state_bf, IAP_US_STATE_STATE) == IAP_US_STATE_ENABLED)
        {
            // Check if test mode can be disabled
            iap_sm_stream_tm_disable(&p_us->stream_info, true);

            if (!iap_sm_stream_is_tm_used(&p_us->stream_info))
            {
                // Send an HCI LE Disconnect command
                iap_ug_hci_disconnect_send(p_us, &p_ug->common_info);
            }
            break;
        }

        p_us = p_ug->info.p_us_first;
    }

    if (p_us == NULL)
    {
        if (iap_sm_group_role_get(&p_ug->common_info) == IAP_ROLE_MASTER)
        {
            // Send a HCI LE Remove CIG command
            iap_ug_hci_remove_cig_send(p_ug);
        }
        else
        {
            // Delay end of procedure
            iap_proc_end_delay(&p_ug->common_info, iap_ug_cb_remove);
        }
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

__STATIC void iap_ug_cb_disable(void* p_env)
{
    // Stream information
    iap_stream_info_t* p_stream_info = (iap_stream_info_t*)p_env;

    if (!iap_sm_stream_is_tm_used(p_stream_info))
    {
        // Group information
        iap_group_info_t* p_group_info;

        iap_sm_group_get(p_stream_info->group_lid, &p_group_info);

        // Send an HCI LE Disconnect command
        iap_ug_hci_disconnect_send((iap_us_t*)p_stream_info, p_group_info);
    }
}

__STATIC void iap_ug_cb_remove(void* p_env, uint8_t lid, uint16_t status)
{
    // Group information
    iap_group_info_t* p_group_info = (iap_group_info_t*)p_env;
    // Interface local index
    uint8_t intf_lid = p_group_info->intf_lid;
    uint8_t group_lid = p_group_info->group_lid;

    // Remove the group
    iap_sm_group_remove(p_group_info);

    // Cannot end procedure anymore, inform upper layer about end of procedure
    iap_intf_cb_cmp_evt(intf_lid, IAP_UG_REMOVE, IAP_ERR_NO_ERROR, group_lid, lid);
}

/*
 * HCI HANDLER FUNCTIONS
 ****************************************************************************************
 */

__STATIC void iap_ug_hci_create_cis_evt_handler(uint8_t group_lid, uint8_t status)
{
    if (status != CO_ERROR_NO_ERROR)
    {
        // Group information structure
        iap_group_info_t* p_group_info;

        iap_sm_group_get(group_lid, &p_group_info);

        // Stop the procedure
        iap_proc_end(p_group_info, IAP_ERR_LL_ERROR);
    }
}

__STATIC void iap_ug_hci_accept_cis_evt_handler(uint8_t stream_lid, uint8_t status)
{
    // Nothing to do
}

void iap_ug_hci_cmd_status_evt_handler(uint16_t opcode, uint8_t lid,
                                       struct hci_cmd_stat_event const* p_evt)
{
    if (opcode == HCI_LE_CREATE_CIS_CMD_OPCODE)
    {
        iap_ug_hci_create_cis_evt_handler(lid, p_evt->status);
    }
    else if (opcode == HCI_LE_ACCEPT_CIS_REQ_CMD_OPCODE)
    {
        iap_ug_hci_accept_cis_evt_handler(lid, p_evt->status);
    }
}

void iap_ug_hci_set_cig_params_cmp_evt_handler(uint16_t opcode,
                                               struct hci_le_set_cig_params_cmd_cmp_evt const* p_evt)
{
    // Group information structure
    iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_UG, p_evt->cig_id);

    if (p_group_info)
    {
        if (p_evt->status == CO_ERROR_NO_ERROR)
        {
            // Pointer to Unicast Group information structure
            iap_ug_t* p_ug = (iap_ug_t*)p_group_info;
            // Pointer to Unicast Stream information structure
            iap_us_t* p_us = p_ug->info.p_us_first;
            // CIS counter
            uint8_t cis_cnt = 0;

            while (p_us)
            {
                // Check if stream is configured
                uint8_t state = GETF(p_us->info.state_bf, IAP_US_STATE_STATE);

                if (state == IAP_US_STATE_ADDED)
                {
                    // Store received connection handle
                    p_us->stream_info.con_hdl = p_evt->conhdl[cis_cnt];
                    cis_cnt++;

                    // Update stream state
                    SETF(p_us->info.state_bf, IAP_US_STATE_STATE, IAP_US_STATE_CREATED);
                    p_ug->info.nb_streams_add--;
                }

                if (p_us == p_ug->info.p_us_last)
                {
                    break;
                }

                // Get next stream
                p_us = (iap_us_t*)p_us->stream_info.hdr.next;
            }

            // Check if another command needs to be sent
            if (p_ug->info.nb_streams_add)
            {
                iap_us_t* p_us_last = p_ug->info.p_us_last;

                p_ug->info.p_us_first = (iap_us_t*)p_us_last->stream_info.hdr.next;

                // Sanity check
                ASSERT_INFO(p_ug->info.p_us_first, 0, 0);

                if (iap_sm_group_test_get(p_group_info))
                {
                    // Send an HCI LE Set CIG Params Test command
                    iap_ug_hci_set_cig_params_test_send(p_ug);
                }
                else
                {
                    // Send an HCI LE Set CIG Params command
                    iap_ug_hci_set_cig_params_send(p_ug);
                }
            }
            else
            {
                // Group can be considered as created
                SETF(p_ug->info.state_bf, IAP_UG_STATE_STATE, IAP_UG_STATE_CREATED);

                // End current procedure
                iap_proc_end(p_group_info, IAP_ERR_NO_ERROR);
            }
        }
        else
        {
            // End current procedure
            iap_proc_end(p_group_info, IAP_ERR_LL_ERROR);
        }
    }
}

void iap_ug_hci_remove_cig_cmp_evt_handler(uint16_t opcode,
                                           struct hci_le_remove_cig_cmd_cmp_evt const* p_evt)
{
    // Group information structure
    iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_UG, p_evt->cig_id);

    if (p_group_info)
    {
        // Status
        uint16_t status = (p_evt->status == CO_ERROR_NO_ERROR) ? IAP_ERR_NO_ERROR : IAP_ERR_LL_ERROR;

        if (status == IAP_ERR_NO_ERROR)
        {
            if (p_group_info->proc.cmd_code == IAP_UG_UPDATE)
            {
                // Get unicast group information
                iap_ug_t* p_ug = (iap_ug_t*)p_group_info;

                // Come back to ADDED state
                SETF(p_ug->info.state_bf, IAP_UG_STATE_STATE, IAP_UG_STATE_ADDED);

                // Initialize stream index
                p_ug->info.p_us_first = NULL;
                p_ug->info.p_us_last = NULL;

                if (iap_sm_group_test_get(p_group_info))
                {
                    // Send an HCI LE Set CIG Params Test command
                    iap_ug_hci_set_cig_params_test_send(p_ug);
                }
                else
                {
                    // Send an HCI LE Set CIG Params command
                    iap_ug_hci_set_cig_params_send(p_ug);
                }
            }
            else
            {
                // Remove the group
                iap_ug_cb_remove(p_group_info, 0, status);
            }
        }
        else
        {
            // End current procedure
            iap_proc_end(p_group_info, status);
        }
    }
}

void iap_ug_hci_reject_cis_cmp_evt_handler(struct hci_basic_conhdl_cmd_cmp_evt const* p_evt)
{
    // Nothing to be done
}

void iap_ug_hci_established_evt_handler(uint16_t opcode, struct hci_le_cis_established_evt const* p_evt)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Seek for stream using received connection handle
    iap_stream_info_t* p_stream_info = iap_sm_stream_seek_conhdl(p_evt->conhdl, &p_group_info);
    // Get unicast stream information
    iap_us_t* p_us = (iap_us_t*)p_stream_info;

    // Check that stream exists and that event reception is expected
    if (p_stream_info
            && (iap_sm_group_type_get(p_group_info) == IAP_GROUP_TYPE_UG)
            && (GETF(p_us->info.state_bf, IAP_US_STATE_STATE) == IAP_US_STATE_CREATED))
    {
        // Get unicast group information
        iap_ug_t* p_ug = (iap_ug_t*)p_group_info;
        // Status
        uint16_t status = (p_evt->status == CO_ERROR_NO_ERROR) ? IAP_ERR_NO_ERROR : IAP_ERR_LL_ERROR;

        if (status == IAP_ERR_NO_ERROR)
        {
            // Update state
            SETF(p_us->info.state_bf, IAP_US_STATE_STATE, IAP_US_STATE_ENABLED);

            // Keep provided configuration
            p_ug->cfg.sync_delay_us = p_evt->cig_sync_delay;
            p_ug->cfg.tlatency_m2s_us = p_evt->trans_latency_m2s;
            p_ug->cfg.tlatency_s2m_us = p_evt->trans_latency_s2m;
            p_us->cfg.sync_delay_us = p_evt->cis_sync_delay;
            p_us->cfg.phy_m2s = p_evt->phy_m2s;
            p_us->cfg.phy_s2m = p_evt->phy_s2m;

            // Mark the stream as enabled
            iap_sm_stream_enable(p_stream_info, true);

            // Update counters
            p_ug->info.nb_streams_bnd--;
            p_ug->info.nb_streams_en++;

            // Inform the upper layer about stream establishment
            iap_intf_cb_us_enabled(p_group_info->intf_lid, p_group_info->group_lid,
                                   p_stream_info->stream_lid, &p_ug->cfg, &p_us->cfg);

            if (iap_sm_group_role_get(p_group_info) == IAP_ROLE_MASTER)
            {
                if (p_ug->info.nb_streams_bnd == 0)
                {
                    // End procedure
                    iap_proc_end(p_group_info, status);
                }
            }
            else
            {
                // Update state
                SETF(p_ug->info.state_bf, IAP_US_STATE_STATE, IAP_UG_STATE_CREATED);
            }
        }
        else
        {
            if (iap_sm_group_role_get(p_group_info) == IAP_ROLE_MASTER)
            {
                // Update counters and unbind the stream
                p_ug->info.nb_streams_bnd--;
                SETB(p_us->info.state_bf, IAP_US_STATE_BOUND, 0);

                if (p_ug->info.nb_streams_bnd == 0)
                {
                    if (GETB(p_ug->info.state_bf, IAP_UG_STATE_ERROR))
                    {
                        status = IAP_ERR_LL_ERROR;
                        SETB(p_ug->info.state_bf, IAP_UG_STATE_ERROR, 0);
                    }

                    // End procedure
                    iap_proc_end(p_group_info, status);
                }
                else
                {
                    // Keep in mind that an error has been detected
                    SETB(p_ug->info.state_bf, IAP_UG_STATE_ERROR, 1);
                }
            }
        }
    }
}

void iap_ug_hci_request_evt_handler(uint16_t opcode, struct hci_le_cis_request_evt const* p_evt)
{
    // Look for indicated stream
    iap_stream_info_t *p_stream_info = iap_sm_stream_seek_id(p_evt->cis_id, p_evt->cig_id);
    // Returned error
    uint8_t error = CO_ERROR_NO_ERROR;

    if (p_stream_info)
    {
        // Unicast stream information
        iap_us_t* p_us = (iap_us_t*)p_stream_info;

        // Check provided ACL connection handle and stream state
        if ((gapc_get_conhdl(p_us->info.con_lid) == p_evt->acl_conhdl)
                && (GETF(p_us->info.state_bf, IAP_US_STATE_STATE) == IAP_US_STATE_ADDED))
        {
            // Keep received connection handle
            p_stream_info->con_hdl = p_evt->cis_conhdl;
        }
        else
        {
            error = CO_ERROR_INVALID_HCI_PARAM;
        }
    }
    else
    {
        error = CO_ERROR_UNSPECIFIED_ERROR;
    }

    // Send the appropriate command
    if (error == CO_ERROR_NO_ERROR)
    {
        // Unicast stream information
        iap_us_t* p_us = (iap_us_t*)p_stream_info;

        iap_ug_hci_accept_cis_send(p_stream_info);

        // Update state
        SETF(p_us->info.state_bf, IAP_US_STATE_STATE, IAP_US_STATE_CREATED);
    }
    else
    {
        iap_ug_hci_reject_cis_send(p_evt->cis_conhdl, error);
    }
}

void iap_ug_hci_disc_status_evt_handler(uint16_t opcode, uint8_t stream_lid, struct hci_cmd_stat_event* p_evt)
{
    // Stream information structure
    iap_stream_info_t* p_stream_info;
    // Group information structure
    iap_group_info_t* p_group_info;

    // Get stream information
    iap_sm_stream_group_get(stream_lid, &p_stream_info, &p_group_info);

    if (p_evt->status != CO_ERROR_NO_ERROR)
    {
        // Check that group is well an unicast group
        if (iap_sm_group_type_get(p_group_info) == IAP_GROUP_TYPE_UG)
        {
            // End procedure
            iap_proc_end(p_group_info, IAP_ERR_LL_ERROR);
        }
    }
}

void iap_ug_hci_disc_cmp_evt_handler(struct hci_disc_cmp_evt const* p_evt)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Stream information structure
    iap_stream_info_t* p_stream_info = iap_sm_stream_seek_conhdl(p_evt->conhdl, &p_group_info);

    if (p_stream_info)
    {
        // Get unicast stream information
        iap_us_t* p_us = (iap_us_t*)p_stream_info;

        // Check received connection handle and check stream state
        if ((p_evt->conhdl == p_stream_info->con_hdl)
                && (GETF(p_us->info.state_bf, IAP_US_STATE_STATE) == IAP_US_STATE_ENABLED))
        {
            // Status
            uint16_t status = (p_evt->status == CO_ERROR_NO_ERROR) ? IAP_ERR_NO_ERROR : IAP_ERR_LL_ERROR;
            // Get unicast group information
            iap_ug_t* p_ug = (iap_ug_t*)p_group_info;
            // Role
            uint8_t role = iap_sm_group_role_get(p_group_info);
            // Keep Stream local index
            uint8_t stream_lid = p_stream_info->stream_lid;

            // Update state
            SETF(p_us->info.state_bf, IAP_US_STATE_STATE, IAP_US_STATE_CREATED);

            // Mark the stream as disabled
            iap_sm_stream_enable(p_stream_info, false);

            // Update counters
            p_ug->info.nb_streams_en--;
            p_ug->info.nb_streams_bnd++;

            // Inform test mode manager
            iap_tm_disable(p_stream_info, false);

            if (role == IAP_ROLE_SLAVE)
            {
                // Remove the stream
                iap_sm_stream_remove(p_stream_info);
            }

            // Inform upper layers
            iap_intf_cb_us_disabled(p_group_info->intf_lid, stream_lid, p_evt->reason);

            do
            {
                // Stop procedure if needed
                if (iap_proc_is_busy(p_group_info)
                        && (p_group_info->proc.lid == p_stream_info->stream_lid))
                {
                    if (p_group_info->proc.cmd_code == IAP_US_DISABLE)
                    {
                        iap_proc_end(p_group_info, status);
                    }
                    else if (p_group_info->proc.cmd_code == IAP_UG_REMOVE)
                    {
                        iap_ug_disable_next(p_ug);
                        break;
                    }
                }

                if ((role == IAP_ROLE_SLAVE)
                        && (p_ug->common_info.nb_streams == 0))
                {
                    // Remove the group
                    iap_sm_group_remove(p_group_info);
                }
            } while (0);
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_ug_init(uint8_t init_type)
{
    // Nothing to do
}

void iap_ug_disconnect(uint8_t con_lid)
{
    // Stream local index
    uint8_t stream_lid;

    for (stream_lid = 0; stream_lid < IAP_NB_STREAMS; stream_lid++)
    {
        // Pointer to Group information structure
        iap_group_info_t* p_group_info;
        // Pointer to Stream information structure
        iap_stream_info_t* p_stream_info;

        if (iap_ug_stream_group_get(stream_lid, &p_group_info,
                                    &p_stream_info, IAP_ROLE_MAX) == IAP_ERR_NO_ERROR)
        {
            // Pointer to Unicast stream information
            iap_us_t* p_us = (iap_us_t*)p_stream_info;
            // Pointer to Unicast group information
            iap_ug_t* p_ug = (iap_ug_t*)p_group_info;

            // Remove the stream if it is bound and not enabled (else it will be removed upon
            // reception of disconnection event for the stream)
            if (GETB(p_us->info.state_bf, IAP_US_STATE_BOUND)
                    && (GETF(p_us->info.state_bf, IAP_US_STATE_STATE) < IAP_US_STATE_ENABLED))
            {
                // Decrease number of bound stream for the group
                p_ug->info.nb_streams_bnd--;

                // Stream is no more bound
                SETB(p_us->info.state_bf, IAP_US_STATE_BOUND, 0);

                if (iap_sm_group_role_get(p_group_info) == IAP_ROLE_SLAVE)
                {
                    // Remove the stream
                    iap_sm_stream_remove(p_stream_info);

                    if (p_group_info->nb_streams == 0)
                    {
                        // Remove the group
                        iap_sm_group_remove(p_group_info);
                    }
                }
            }
        }
    }
}

/*
 * API FUNCTIONS
 ****************************************************************************************
 */

uint16_t iap_ug_add(iap_ug_param_t* p_params, uint8_t cig_id, uint8_t intf_lid, uint8_t *p_group_lid)
{
    return (iap_ug_group_add(p_params, cig_id, intf_lid, false, p_group_lid));
}

uint16_t iap_us_config(uint8_t group_lid, iap_us_param_t* p_us_info, uint8_t cis_id, uint8_t *p_stream_lid)
{
    return (iap_ug_stream_config(group_lid, p_us_info, cis_id, false, p_stream_lid));
}

uint16_t iap_us_prepare(uint8_t cig_id, uint8_t cis_id, uint8_t con_lid,
                        uint8_t intf_lid, uint8_t* p_group_lid, uint8_t* p_stream_lid)
{
    // Returned status
    uint16_t status = IAP_ERR_COMMAND_DISALLOWED;

    // Check provided parameters, connection must exists
    if ((p_group_lid != NULL)
            && (p_stream_lid != NULL)
            && (gapc_get_conhdl(con_lid) != GAP_INVALID_CONHDL))
    {
        do
        {
            // Check if an unicast group with same handle does already exist
            iap_group_info_t* p_group_info = iap_sm_group_seek_id(IAP_GROUP_TYPE_UG, cig_id);
            // Stream information
            iap_stream_info_t* p_stream_info;

            if (p_group_info)
            {
                // Check that role is correct
                if (iap_sm_group_role_get(p_group_info) != IAP_ROLE_SLAVE)
                {
                    break;
                }

                // Check if indicated stream already exists
                p_stream_info = iap_sm_stream_seek_id(cis_id, cig_id);

                if (p_stream_info != NULL)
                {
                    // Stream is already known
                    break;
                }

                status = IAP_ERR_NO_ERROR;
            }
            else
            {
                status = iap_sm_group_add(&p_group_info, cig_id, IAP_GROUP_TYPE_UG,
                                          IAP_ROLE_SLAVE, false, intf_lid);
            }

            if (status == IAP_ERR_NO_ERROR)
            {
                // Unicast group information structure
                iap_ug_t* p_ug = (iap_ug_t*)p_group_info;

                // Add a new stream
                status = iap_sm_stream_add(p_group_info->group_lid, &p_stream_info,
                                           cis_id, iap_ug_cb_disable);

                if (status == IAP_ERR_NO_ERROR)
                {
                    // Unicast stream information structure
                    iap_us_t* p_us = (iap_us_t*)p_stream_info;

                    SETF(p_us->info.state_bf, IAP_US_STATE_STATE, IAP_US_STATE_ADDED);
                    SETB(p_us->info.state_bf, IAP_US_STATE_BOUND, 1);
                    p_ug->info.nb_streams_bnd++;
                    p_us->info.con_lid = con_lid;

                    // Return local index
                    *p_group_lid = p_ug->common_info.group_lid;
                    *p_stream_lid = p_us->stream_info.stream_lid;
                }
                else
                {
                    // Remove the group
                    iap_sm_group_remove(p_group_info);
                }
            }
        } while (0);
    }
    else
    {
        status = IAP_ERR_INVALID_PARAM;
    }

    return (status);
}

uint16_t iap_us_bind(uint8_t stream_lid, uint8_t con_lid)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Stream information structure
    iap_stream_info_t* p_stream_info;
    // Returned status
    uint16_t status = iap_ug_stream_group_get(stream_lid, &p_group_info,
                                              &p_stream_info, IAP_ROLE_MASTER);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check if command can be processed now
        if (!iap_proc_is_busy(p_group_info))
        {
            // Get unicast stream information
            iap_us_t* p_us = (iap_us_t*)p_stream_info;

            // Check that stream is in the correct state
            if (GETF(p_us->info.state_bf, IAP_US_STATE_STATE) != IAP_US_STATE_ENABLED)
            {
                // Get unicast group information
                iap_ug_t* p_ug = (iap_ug_t*)p_group_info;

                if (con_lid != GAP_INVALID_CONIDX)
                {
                    // Check that connection exists
                    if (gapc_get_conhdl(con_lid) != GAP_INVALID_CONHDL)
                    {
                        // Keep connection local index
                        p_us->info.con_lid = con_lid;

                        // Update bound state if needed
                        if (!GETB(p_us->info.state_bf, IAP_US_STATE_BOUND))
                        {
                            SETB(p_us->info.state_bf, IAP_US_STATE_BOUND, 1);
                            p_ug->info.nb_streams_bnd++;
                        }
                    }
                    else
                    {
                        status = IAP_ERR_INVALID_PARAM;
                    }
                }
                else
                {
                    if (GETB(p_us->info.state_bf, IAP_US_STATE_BOUND))
                    {
                        // Update state
                        SETB(p_us->info.state_bf, IAP_US_STATE_BOUND, 0);
                        p_ug->info.nb_streams_bnd--;
                    }
                    else
                    {
                        status = IAP_ERR_COMMAND_DISALLOWED;
                    }
                }
            }
            else
            {
                status = IAP_ERR_COMMAND_DISALLOWED;
            }
        }
        else
        {
            status = IAP_ERR_BUSY;
        }
    }

    return (status);
}

uint16_t iap_ug_update(uint8_t group_lid)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Returned status
    uint16_t status = iap_ug_group_get(group_lid, &p_group_info, IAP_ROLE_MASTER);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check if command can be processed now
        if (!iap_proc_is_busy(p_group_info))
        {
            // Get unicast group information
            iap_ug_t* p_ug = (iap_ug_t*)p_group_info;

            // Check if some streams must be configured
            if (p_ug->info.nb_streams_add)
            {
                // Start a new procedure
                iap_proc_start(p_group_info, IAP_UG_UPDATE, 0);

                // Initialize stream index
                p_ug->info.p_us_first = (iap_us_t*)co_list_pick(&p_ug->common_info.list_streams);

                if (iap_sm_group_test_get(p_group_info))
                {
                    // Send an HCI LE Set CIG Params Test command
                    iap_ug_hci_set_cig_params_test_send(p_ug);
                }
                else
                {
                    // Send an HCI LE Set CIG Params command
                    iap_ug_hci_set_cig_params_send(p_ug);
                }
            }
            else
            {
                status = IAP_ERR_COMMAND_DISALLOWED;
            }
        }
        else
        {
            status = IAP_ERR_BUSY;
        }
    }

    return (status);
}

uint16_t iap_us_enable(uint8_t group_lid)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Returned status
    uint16_t status = iap_ug_group_get(group_lid, &p_group_info, IAP_ROLE_MASTER);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check if command can be processed now
        if (!iap_proc_is_busy(p_group_info))
        {
            // Get unicast group information
            iap_ug_t* p_ug = (iap_ug_t*)p_group_info;

            // Check if streams must be enabled
            if (p_ug->info.nb_streams_bnd)
            {
                // Start a new procedure
                iap_proc_start(p_group_info, IAP_US_ENABLE, 0);

                // Initialize stream index
                p_ug->info.p_us_first = (iap_us_t*)co_list_pick(&p_ug->common_info.list_streams);

                // Send an HCI LE Create CIS command
                iap_ug_hci_create_cis_send(p_ug);
            }
            else
            {
                status = IAP_ERR_COMMAND_DISALLOWED;
            }
        }
        else
        {
            status = IAP_ERR_BUSY;
        }
    }

    return (status);
}

uint16_t iap_us_disable(uint8_t stream_lid)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Stream information structure
    iap_stream_info_t* p_stream_info;
    // Returned status
    uint16_t status = iap_ug_stream_group_get(stream_lid, &p_group_info,
                                              &p_stream_info, IAP_ROLE_MAX);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check if command can be processed now
        if (!iap_proc_is_busy(p_group_info))
        {
            // Get unicast stream information
            iap_us_t* p_us = (iap_us_t*)p_stream_info;

            // Check that stream is in the correct state
            if (GETF(p_us->info.state_bf, IAP_US_STATE_STATE) == IAP_US_STATE_ENABLED)
            {
                // Start a new procedure
                iap_proc_start(p_group_info, IAP_US_DISABLE, stream_lid);

                // Check if test mode can be disabled
                iap_sm_stream_tm_disable(p_stream_info, true);

                if (!iap_sm_stream_is_tm_used(p_stream_info))
                {
                    // Send an HCI LE Disconnect command
                    iap_ug_hci_disconnect_send((iap_us_t*)p_stream_info, p_group_info);
                }
            }
            else
            {
                status = IAP_ERR_COMMAND_DISALLOWED;
            }
        }
        else
        {
            status = IAP_ERR_BUSY;
        }
    }

    return (status);
}

uint16_t iap_us_release(uint8_t stream_lid)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Stream information structure
    iap_stream_info_t* p_stream_info;
    // Returned status
    uint16_t status = iap_ug_stream_group_get(stream_lid, &p_group_info,
                                              &p_stream_info, IAP_ROLE_MAX);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check if command can be processed now
        if (!iap_proc_is_busy(p_group_info))
        {
            // Get unicast stream information
            iap_us_t* p_us = (iap_us_t*)p_stream_info;
            // Get stream state
            uint8_t state = GETF(p_us->info.state_bf, IAP_US_STATE_STATE);

            // Check that stream is in the correct state
            if (state == IAP_US_STATE_ADDED)
            {
                // Release the stream
                iap_sm_stream_remove(p_stream_info);

                if (iap_sm_group_role_get(p_group_info) == IAP_ROLE_SLAVE)
                {
                    if (p_group_info->nb_streams == 0)
                    {
                        // Remove the group
                        iap_sm_group_remove(p_group_info);
                    }
                }
            }
            else
            {
                status = IAP_ERR_COMMAND_DISALLOWED;
            }
        }
        else
        {
            status = IAP_ERR_BUSY;
        }
    }

    return (status);
}

uint16_t iap_ug_remove(uint8_t group_lid)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Returned status
    uint16_t status = iap_ug_group_get(group_lid, &p_group_info, IAP_ROLE_MAX);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check if command can be processed now
        if (!iap_proc_is_busy(p_group_info))
        {
            // Get unicast group information
            iap_ug_t* p_ug = (iap_ug_t*)p_group_info;

            // Start a new procedure
            iap_proc_start(p_group_info, IAP_UG_REMOVE, 0);

            // Check that no stream is enabled
            if (!p_ug->info.nb_streams_en)
            {
                // Check current group state
                if (GETF(p_ug->info.state_bf, IAP_UG_STATE_STATE) == IAP_UG_STATE_CREATED)
                {
                    // Send a HCI LE Remove CIG command
                    iap_ug_hci_remove_cig_send(p_ug);
                }
                else
                {
                    // Delay end of procedure
                    iap_proc_end_delay(p_group_info, iap_ug_cb_remove);
                }
            }
            else
            {
                // Disable first stream
                p_ug->info.p_us_first = (iap_us_t*)co_list_pick(&p_ug->common_info.list_streams);
                iap_ug_disable_next(p_ug);
            }
        }
        else
        {
            status = IAP_ERR_BUSY;
        }
    }

    return (status);
}

uint16_t iap_ug_test_add(iap_ug_test_param_t *p_params, uint8_t cig_id,
                         uint8_t intf_lid, uint8_t* p_group_lid)
{
    return (iap_ug_group_add(p_params, cig_id, intf_lid, true, p_group_lid));
}

uint16_t iap_us_test_config(uint8_t group_lid, iap_us_test_param_t* p_us_info,
                            uint8_t cis_id, uint8_t* p_stream_lid)
{
    return (iap_ug_stream_config(group_lid, p_us_info, cis_id, true, p_stream_lid));
}

iap_ug_param_t* iap_ug_get_param(uint8_t group_lid)
{
    // Group information structure
    iap_ug_t* p_ug;
    // Returned pointer
    iap_ug_param_t *p_ug_param = NULL;

    if (iap_sm_group_get(group_lid, (iap_group_info_t**)&p_ug) == IAP_ERR_NO_ERROR)
    {
        p_ug_param = &p_ug->u.params;
    }

    return (p_ug_param);
}

iap_ug_test_param_t* iap_ug_get_test_param(uint8_t group_lid)
{
    // Group information structure
    iap_ug_t* p_ug;
    // Returned pointer
    iap_ug_test_param_t *p_ug_param = NULL;

    if (iap_sm_group_get(group_lid, (iap_group_info_t**)&p_ug) == IAP_ERR_NO_ERROR)
    {
        p_ug_param = &p_ug->u.params_test;
    }

    return (p_ug_param);
}

iap_ug_config_t* iap_ug_get_config(uint8_t group_lid)
{
    // Group information structure
    iap_ug_t* p_ug;
    // Returned pointer
    iap_ug_config_t *p_ug_config = NULL;

    if (iap_sm_group_get(group_lid, (iap_group_info_t**)&p_ug) == IAP_ERR_NO_ERROR)
    {
        p_ug_config = &p_ug->cfg;
    }

    return (p_ug_config);
}

iap_us_param_t* iap_us_get_param(uint8_t stream_lid)
{
    // Stream information structure
    iap_us_t* p_us;
    // Returned pointer
    iap_us_param_t *p_us_param = NULL;

    if (iap_sm_stream_get(stream_lid, (iap_stream_info_t**)&p_us) == IAP_ERR_NO_ERROR)
    {
        p_us_param = &p_us->u.params;
    }

    return (p_us_param);
}

iap_us_test_param_t* iap_us_get_test_param(uint8_t stream_lid)
{
    // Stream information structure
    iap_us_t* p_us;
    // Returned pointer
    iap_us_test_param_t *p_us_param = NULL;

    if (iap_sm_stream_get(stream_lid, (iap_stream_info_t**)&p_us) == IAP_ERR_NO_ERROR)
    {
        p_us_param = &p_us->u.params_test;
    }

    return (p_us_param);
}

iap_us_config_t* iap_us_get_config(uint8_t stream_lid)
{
    // Stream information structure
    iap_us_t* p_us;
    // Returned pointer
    iap_us_config_t *p_us_config = NULL;

    if (iap_sm_stream_get(stream_lid, (iap_stream_info_t**)&p_us) == IAP_ERR_NO_ERROR)
    {
        p_us_config = &p_us->cfg;
    }

    return (p_us_config);
}

#endif //(GAF_UNICAST_SUPP)

/// @} IAP_UG
