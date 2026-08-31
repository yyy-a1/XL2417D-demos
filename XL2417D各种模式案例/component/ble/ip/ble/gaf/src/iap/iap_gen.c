/**
 ****************************************************************************************
 *
 * @file iap_gen.c
 *
 * @brief Isochronous Access Profile - General Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_GEN Isochronous Access Profile - General Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "co_hci.h"             // Definition of HCI messages
#include "hci.h"                // HCI Definitions
#include "iap_int.h"            // IAP Internal Definitions
#include "iap_intf.h"           // Interface Manager Definitions
#include "iap_proc.h"           // Procedure Manager Definitions
#include "iap_sm.h"             // Stream Manager Definitions

/*
 * HCI SEND FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Prepare and send HCI Read ISO Link Quality command command
 *
 * @param[in] con_hdl           Connection handle
 * @param[in] p_group_info      Pointer to group information
 ****************************************************************************************
 */
__STATIC void iap_gen_hci_rd_iso_link_qual_send(iap_stream_info_t* p_stream_info,
                                                  iap_group_info_t* p_group_info)
{
    // Allocate HCI command message
    struct hci_le_rd_iso_link_quality_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                                  0, HCI_LE_RD_ISO_LINK_QUALITY_CMD_OPCODE,
                                                                  hci_le_rd_iso_link_quality_cmd);

    // Fill command parameters
    p_cmd->conhdl = p_stream_info->con_hdl;

    // Send the HCI command
    iap_proc_hci_cmd_send(p_group_info, HCI_LE_RD_ISO_LINK_QUALITY_CMD_OPCODE,
                          p_stream_info->stream_lid, p_cmd);
}

/*
 * HCI HANDLERS
 ****************************************************************************************
 */

void iap_gen_hci_rd_iso_link_qual_cmp_evt_handler(uint16_t opcode,
                                                    struct hci_le_rd_iso_link_quality_cmd_cmp_evt const* p_evt)
{
    // Group information structure
    iap_group_info_t* p_group_info;
    // Stream information structure
    iap_stream_info_t* p_stream_info = iap_sm_stream_seek_conhdl(p_evt->conhdl, &p_group_info);
    // Status
    uint16_t status = (p_evt->status == CO_ERROR_NO_ERROR) ? IAP_ERR_NO_ERROR : IAP_ERR_LL_ERROR;

    // End procedure
    iap_proc_end(p_group_info, status);

    // Send command complete event
    iap_intf_cb_quality_cmp_evt(p_group_info->intf_lid, status, p_stream_info->stream_lid,
                                p_evt->tx_unacked_packets,
                                p_evt->tx_flushed_packets, p_evt->tx_last_subevent_packets,
                                p_evt->retransmitted_packets, p_evt->crc_error_packets,
                                p_evt->rx_unreceived_packets, p_evt->duplicate_packets);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_gen_init(uint8_t init_type)
{
    // Nothing to do
}

/*
 * API FUNCTIONS
 ****************************************************************************************
 */

uint16_t iap_gen_get_quality(uint8_t stream_lid)
{
    // Group information
    iap_group_info_t* p_group_info;
    // Stream information
    iap_stream_info_t* p_stream_info;
    // Returned status
    uint16_t status = iap_sm_stream_group_get(stream_lid, &p_stream_info, &p_group_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        if (!iap_proc_is_busy(p_group_info))
        {
            // Check if strema is enabled
            if (iap_sm_stream_is_enabled(p_stream_info))
            {
                // Start a new procedure
                iap_proc_start(p_group_info, IAP_GET_QUALITY, p_stream_info->stream_lid);

                // Send HCI LE Read ISO Link Quality command
                iap_gen_hci_rd_iso_link_qual_send(p_stream_info, p_group_info);
            }
            else
            {
                status = IAP_ERR_STREAM_NOT_ENABLED;
            }
        }
        else
        {
            status = IAP_ERR_BUSY;
        }
    }

    return (status);
}

/// @} IAP_GEN
