/**
 ****************************************************************************************
 *
 * @file iap_tm.c
 *
 * @brief Isochronous Access Profile - Test Mode Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_TM Isochronous Access Profile - Test Mode Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "hci.h"                // HCI Definitions
#include "iap_int.h"            // IAP Internal Definitions
#include "iap_intf.h"           // IAP Interface Manager Definitions
#include "iap_proc.h"           // IAP Procedure Manager Definitions
#include "iap_sm.h"             // IAP Stream Manager Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Test mode state values
enum iap_tm_state
{
    /// Idle
    IAP_TM_STATE_IDLE = 0,
    /// Starting
    IAP_TM_STATE_STARTING,
    /// Started
    IAP_TM_STATE_STARTED,
    /// Stopping
    IAP_TM_STATE_STOPPING,
};

/// Bit field meaning for status_bf value for management of test mode for a stream
enum iap_tm_status_bf
{
    /// State
    IAP_TM_STATUS_STATE_LSB = 0,
    IAP_TM_STATUS_STATE_MASK = 0x0F,

    /// Indicate traffic direction
    IAP_TM_STATUS_RECEIVE_POS = 4,
    IAP_TM_STATUS_RECEIVE_BIT = CO_BIT(IAP_TM_STATUS_RECEIVE_POS),

    /// Wait for test mode counters
    IAP_TM_STATUS_WAIT_CNT_POS = 5,
    IAP_TM_STATUS_WAIT_CNT_BIT = CO_BIT(IAP_TM_STATUS_WAIT_CNT_POS),

    /// Wait for complete event (start or stop test mode)
    IAP_TM_STATUS_WAIT_CMP_EVT_POS = 6,
    IAP_TM_STATUS_WAIT_CMP_EVT_BIT = CO_BIT(IAP_TM_STATUS_WAIT_CMP_EVT_POS),

    /// Indicate that test mode is being stopped as part of disable stream procedure
    IAP_TM_STATUS_DISABLING_POS = 7,
    IAP_TM_STATUS_DISABLING_BIT = CO_BIT(IAP_TM_STATUS_DISABLING_POS),
};

/*
 * HCI SEND FUNCTIONS
 ****************************************************************************************
 */

__STATIC void iap_tm_hci_transmit_test_send(iap_stream_info_t* p_stream_info, uint8_t payload_type)
{
    // Allocate HCI command message
    struct hci_le_iso_tx_test_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                              0, HCI_LE_ISO_TX_TEST_CMD_OPCODE,
                                                              hci_le_iso_tx_test_cmd);

    // Fill command parameters
    p_cmd->conhdl = p_stream_info->con_hdl;
    p_cmd->payload_type = payload_type;

    // Keep in mind that complete event is expected
    SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT, 1);

    // Send the HCI command
    hci_send_2_controller(p_cmd);
}

__STATIC void iap_tm_hci_receive_test_send(iap_stream_info_t* p_stream_info, uint8_t payload_type)
{
    // Allocate HCI command message
    struct hci_le_iso_rx_test_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                             0, HCI_LE_ISO_RX_TEST_CMD_OPCODE,
                                                             hci_le_iso_rx_test_cmd);

    // Fill command parameters
    p_cmd->conhdl = p_stream_info->con_hdl;
    p_cmd->payload_type = payload_type;

    // Keep in mind that complete event is expected
    SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT, 1);

    // Send the HCI command
    hci_send_2_controller(p_cmd);
}

__STATIC void iap_tm_hci_read_test_cnt_send(iap_stream_info_t* p_stream_info)
{
    // Allocate HCI command message
    struct hci_le_iso_read_test_counters_cmd* p_cmd
                                        = KE_MSG_ALLOC(HCI_COMMAND,
                                                       0, HCI_LE_ISO_READ_TEST_COUNTERS_CMD_OPCODE,
                                                       hci_le_iso_read_test_counters_cmd);

    // Fill command parameters
    p_cmd->conhdl = p_stream_info->con_hdl;

    // Keep in mind that test mode counters are expected
    SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CNT, 1);

    // Send the HCI command
    hci_send_2_controller(p_cmd);
}

__STATIC void iap_tm_hci_test_end_send(iap_stream_info_t* p_stream_info)
{
    // Allocate HCI command message
    struct hci_le_iso_test_end_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                         0, HCI_LE_ISO_TEST_END_CMD_OPCODE,
                                                         hci_le_iso_test_end_cmd);

    // Fill command parameters
    p_cmd->conhdl = p_stream_info->con_hdl;

    // Keep in mind that complete event is expected
    SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT, 1);

    // Send the HCI command
    hci_send_2_controller(p_cmd);
}

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

__STATIC void iap_tm_disable_continue(iap_stream_info_t* p_stream_info)
{
    // Test mode state
    uint8_t tm_state = GETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE);

    // Check that all pending procedure are finished
    if (tm_state == IAP_TM_STATE_IDLE)
    {
        // Finish Disable procedure
        SETB(p_stream_info->dp_info.status_bf, IAP_TM_STATUS_DISABLING, 0);
        iap_sm_stream_tm_disabled(p_stream_info);
    }
    else if (tm_state == IAP_TM_STATE_STARTED)
    {
        // Update state
        SETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE, IAP_TM_STATE_STOPPING);

        // Send HCL LE ISO Test End command
        iap_tm_hci_test_end_send(p_stream_info);
    }
    // else wait for end of current operation
}

/*
 * HCI HANDLERS
 ****************************************************************************************
 */

void iap_tm_hci_cmd_cmp_evt_handler(uint16_t opcode,
                                    struct hci_basic_conhdl_cmd_cmp_evt const* p_evt)
{
    do
    {
        // Group information structure
        iap_group_info_t* p_group_info;
        // Stream information structure
        iap_stream_info_t* p_stream_info = iap_sm_stream_seek_conhdl(p_evt->conhdl, &p_group_info);
        // Status
        uint16_t status = (p_evt->status == CO_ERROR_NO_ERROR) ? IAP_ERR_NO_ERROR : IAP_ERR_LL_ERROR;
        // Command code
        uint16_t cmd_code;

        if (p_stream_info == NULL)
        {
            break;
        }

        if ((opcode == HCI_LE_ISO_TX_TEST_CMD_OPCODE) || (opcode == HCI_LE_ISO_RX_TEST_CMD_OPCODE))
        {
            // Check if event is excepted
            if (!GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT)
                    || (GETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE) != IAP_TM_STATE_STARTING))
            {
                break;
            }

            // Complete event no more expected
            SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT, 0);

            if (status == IAP_ERR_NO_ERROR)
            {
                // Go to Started state
                SETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE, IAP_TM_STATE_STARTED);
            }
            else
            {
                // Test mode is no more used
                iap_sm_stream_tm_used(p_stream_info, false);

                // Go back to Idle state
                SETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE, IAP_TM_STATE_IDLE);
            }

            cmd_code = IAP_TM_START;
        }
        else
        {
            if (opcode == HCI_LE_ISO_TEST_END_CMD_OPCODE)
            {
                // Check if event is expected
                if (!GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT)
                       || (GETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE) != IAP_TM_STATE_STOPPING))
                {
                    break;
                }

                // Complete event no more expected
                SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT, 0);

                // Test mode is no more used
                iap_sm_stream_tm_used(p_stream_info, false);

                // Go back to Idle state
                SETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE, IAP_TM_STATE_IDLE);

                cmd_code = IAP_TM_STOP;
            }
            else // if (opcode == HCI_LE_ISO_READ_TEST_COUNTERS_CMD_OPCODE)
            {
                // Check if event is expected
                if (!GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CNT))
                {
                    break;
                }

                // Counters are not more expected
                SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CNT, 0);

                cmd_code = IAP_TM_CNT_GET;
            }

            if ((status == IAP_ERR_NO_ERROR)
                    && GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_RECEIVE))
            {
                // Get command complete event with counters
                struct hci_le_iso_read_test_counters_cmd_cmp_evt const* p_evt_cnt
                            = (struct hci_le_iso_read_test_counters_cmd_cmp_evt const*)p_evt;

                // Inform upper layer about received counters
                iap_intf_cb_tm_cnt(p_group_info->intf_lid, p_stream_info->stream_lid,
                                   p_evt_cnt->received_packet_count, p_evt_cnt->missed_packet_count,
                                   p_evt_cnt->failed_packet_count);
            }
        }

        if (GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_DISABLING))
        {
            iap_tm_disable_continue(p_stream_info);
        }
        else
        {
            // Inform upper layer about end of command handling
            iap_intf_cb_cmp_evt(p_group_info->intf_lid, cmd_code, status,
                                p_group_info->group_lid, p_stream_info->stream_lid);
        }
    } while (0);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_tm_init(uint8_t init_type)
{
    // Nothing to do
}

/*
 * API FUNCTIONS
 ****************************************************************************************
 */

uint16_t iap_tm_start(uint8_t stream_lid, uint8_t transmit, uint8_t payload_type)
{
    // Stream information
    iap_stream_info_t* p_stream_info;
    // Returned status
    uint16_t status = iap_sm_stream_get(stream_lid, &p_stream_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        if (iap_sm_stream_is_enabled(p_stream_info))
        {
            if ((GETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE) == IAP_TM_STATE_IDLE)
                    && !GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_DISABLING))
            {
                // Set receive bit
                SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_RECEIVE, !transmit);
                // Update state
                SETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE, IAP_TM_STATE_STARTING);

                // Inform stream manager that test mode is being used
                iap_sm_stream_tm_used(p_stream_info, true);

                if (transmit)
                {
                    // Send HCL LE ISO Transmit Test command
                    iap_tm_hci_transmit_test_send(p_stream_info, payload_type);
                }
                else
                {
                    // Send HCL LE ISO Receive Test command
                    iap_tm_hci_receive_test_send(p_stream_info, payload_type);
                }
            }
            else
            {
                status = IAP_ERR_COMMAND_DISALLOWED;
            }
        }
        else
        {
            status = IAP_ERR_STREAM_NOT_ENABLED;
        }
    }

    return (status);
}

uint16_t iap_tm_cnt_get(uint8_t stream_lid)
{
    // Stream information
    iap_stream_info_t* p_stream_info;
    // Returned status
    uint16_t status = iap_sm_stream_get(stream_lid, &p_stream_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        if ((GETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE) == IAP_TM_STATE_STARTED)
                && GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_RECEIVE)
                && !GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CNT)
                && !GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_DISABLING))
        {
            // Send HCL LE ISO Read Test Counters command
            iap_tm_hci_read_test_cnt_send(p_stream_info);
        }
        else
        {
            status = IAP_ERR_COMMAND_DISALLOWED;
        }
    }

    return (status);
}

uint16_t iap_tm_stop(uint8_t stream_lid)
{
    // Stream information
    iap_stream_info_t* p_stream_info;
    // Returned status
    uint16_t status = iap_sm_stream_get(stream_lid, &p_stream_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        if ((GETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE) == IAP_TM_STATE_STARTED)
                && !GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_DISABLING))
        {
            // Update state
            SETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE, IAP_TM_STATE_STOPPING);

            // Send HCL LE ISO Test End command
            iap_tm_hci_test_end_send(p_stream_info);
        }
        else
        {
            status = IAP_ERR_COMMAND_DISALLOWED;
        }
    }

    return (status);
}

/*
 * INTERNAL FUNCTIONS
 ****************************************************************************************
 */

void iap_tm_disable(iap_stream_info_t* p_stream_info, bool local)
{
    // Pointer to Group information
    iap_group_info_t* p_group_info;

    iap_sm_group_get(p_stream_info->group_lid, &p_group_info);

    // Cancel all started procedure
    if (GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT))
    {
        // Command code
        uint16_t cmd_code;

        if (GETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE) == IAP_TM_STATE_STARTING)
        {
            cmd_code = IAP_TM_START;
        }
        else
        {
            cmd_code = IAP_TM_STOP;
        }

        iap_intf_cb_cmp_evt(p_group_info->intf_lid, cmd_code, IAP_ERR_CANCELLED,
                            p_group_info->group_lid, p_stream_info->stream_lid);
    }

    if (GETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CNT))
    {
        iap_intf_cb_cmp_evt(p_group_info->intf_lid, IAP_TM_CNT_GET, IAP_ERR_CANCELLED,
                            p_group_info->group_lid, p_stream_info->stream_lid);

        SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_WAIT_CMP_EVT, 0);
    }

    if (!local)
    {
        // Consider test mode has been stopped
        SETF(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_STATE, IAP_TM_STATE_IDLE);
    }
    else
    {
        // Start Disable procedure
        SETB(p_stream_info->tm_info.status_bf, IAP_TM_STATUS_DISABLING, 1);
        iap_tm_disable_continue(p_stream_info);
    }
}

/// @} IAP_TM
