/**
 ****************************************************************************************
 *
 * @file iap_hci.c
 *
 * @brief Isochronous Access Profile - HCI Kernel Messages Handling
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_HCI Isochronous Access Profile - HCI Kernel Messages Handling
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "ke_task.h"            // Kernel Task Definitions
#include "co_hci.h"             // Definition of HCI messages
#include "iap_msg.h"            // IAP Messages Definitions
#include "iap_cfg.h"            // IAP Configuration
#include "iap_proc.h"           // IAP Procedure Manager Definitions

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

typedef void (*iap_hci_cmd_cmp_evt_handler_func_t)(uint16_t opcode, void const* p_evt);
typedef void (*iap_hci_evt_handler_func_t)(uint16_t opcode, void const* p_evt);
typedef void (*iap_hci_cmd_evt_handler_func_t)(uint16_t opcode, uint8_t lid, void const* p_evt);

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Element of an command complete event handler table
typedef struct iap_hci_cmd_cmp_evt_handler
{
    /// Opcode
    uint16_t opcode;
    /// Pointer to the handler function for opcode above
    iap_hci_cmd_cmp_evt_handler_func_t func;
} iap_hci_cmd_cmp_evt_handler_t;

/// Element of an command event handler table
typedef struct iap_hci_cmd_evt_handler
{
    /// Opcode
    uint16_t opcode;
    /// Pointer to the handler function for opcode above
    iap_hci_cmd_evt_handler_func_t func;
} iap_hci_cmd_evt_handler_t;

/// Element of an event handler table
typedef struct iap_hci_evt_handler
{
    /// Opcode
    uint16_t opcode;
    /// Pointer to the handler function for opcode above
    iap_hci_evt_handler_func_t func;
} iap_hci_evt_handler_t;

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

// Handlers present in iap_gen.c
void iap_gen_hci_rd_iso_link_qual_cmp_evt_handler(uint16_t opcode,
                                                    struct hci_le_rd_iso_link_quality_cmd_cmp_evt const* p_evt);

// Handlers present in iap_dp.c
extern void iap_dp_hci_cmd_cmp_evt_handler(uint16_t opcode,
                                           struct hci_basic_conhdl_cmd_cmp_evt const* p_evt);

// Handlers present in iap_tm.c
extern void iap_tm_hci_cmd_cmp_evt_handler(uint16_t opcode,
                                           struct hci_basic_conhdl_cmd_cmp_evt const* p_evt);

#if (GAF_BROADCAST_SUPP)
// Handlers present in iap_bg.c
extern void iap_bg_hci_cmd_status_evt_handler(uint8_t group_lid, uint16_t opcode,
                                              struct hci_cmd_stat_event const* p_evt);
#if (GAF_BROADCAST_MST_SUPP)
extern void iap_bg_hci_create_cmp_evt_handler(uint16_t opcode,
                                              struct hci_le_create_big_cmp_evt const* p_evt);
extern void iap_bg_hci_terminate_cmp_evt_handler(uint16_t opcode,
                                                 struct hci_le_terminate_big_cmp_evt const* p_evt);
#endif //(GAF_BROADCAST_SLV_SUPP)
#if (GAF_BROADCAST_SLV_SUPP)
extern void iap_bg_hci_terminate_sync_cmp_evt_handler(uint16_t opcode,
                                                      struct hci_basic_cmd_cmp_evt const* p_evt);
extern void iap_bg_hci_sync_lost_evt_handler(uint16_t opcode, struct hci_le_big_sync_lost_evt const* p_evt);
extern void iap_bg_hci_sync_estab_evt_handler(uint16_t opcode, struct hci_le_big_sync_est_evt const* p_evt);
#endif //(GAF_BROADCAST_SLV_SUPP)
#endif //(GAF_BROADCAST_SUPP)

// Handlers present in iap_ug.c
#if (GAF_UNICAST_SUPP)
extern void iap_ug_hci_cmd_status_evt_handler(uint16_t opcode, uint8_t lid,
                                              struct hci_cmd_stat_event const* p_evt);
extern void iap_ug_hci_disc_status_evt_handler(uint16_t opcode, uint8_t lid,
                                               struct hci_cmd_stat_event const* p_evt);
extern void iap_ug_hci_set_cig_params_cmp_evt_handler(uint16_t opcode,
                                                      struct hci_le_set_cig_params_cmd_cmp_evt const* p_evt);
extern void iap_ug_hci_remove_cig_cmp_evt_handler(uint16_t opcode,
                                                  struct hci_le_remove_cig_cmd_cmp_evt const* p_evt);
extern void iap_ug_hci_reject_cis_cmp_evt_handler(struct hci_basic_conhdl_cmd_cmp_evt const* p_evt);
extern void iap_ug_hci_established_evt_handler(uint16_t opcode,
                                               struct hci_le_cis_established_evt const* p_evt);
extern void iap_ug_hci_request_evt_handler(uint16_t opcode,
                                           struct hci_le_cis_request_evt const* p_evt);
extern void iap_ug_hci_disc_cmp_evt_handler(struct hci_disc_cmp_evt const* p_evt);
#endif //(GAF_UNICAST_SUPP)

/*
 * HANDLER TABLES
 ****************************************************************************************
 */

/// Handler table for HCI command complete events
__STATIC const iap_hci_cmd_cmp_evt_handler_t iap_hci_cmd_cmp_evt_handler_tab[] =
{
    {HCI_LE_RD_ISO_LINK_QUALITY_CMD_OPCODE,
                            (iap_hci_cmd_cmp_evt_handler_func_t)iap_gen_hci_rd_iso_link_qual_cmp_evt_handler},

    #if (GAF_UNICAST_SUPP)
    {HCI_LE_SET_CIG_PARAMS_CMD_OPCODE,
                            (iap_hci_cmd_cmp_evt_handler_func_t)iap_ug_hci_set_cig_params_cmp_evt_handler},
    {HCI_LE_SET_CIG_PARAMS_TEST_CMD_OPCODE,
                            (iap_hci_cmd_cmp_evt_handler_func_t)iap_ug_hci_set_cig_params_cmp_evt_handler},
    {HCI_LE_REMOVE_CIG_CMD_OPCODE, (iap_hci_cmd_cmp_evt_handler_func_t)iap_ug_hci_remove_cig_cmp_evt_handler},
    #endif //(GAF_UNICAST_SUPP)

    #if (GAF_BROADCAST_SUPP)
    #if (GAF_BROADCAST_SLV_SUPP)
    {HCI_LE_BIG_TERMINATE_SYNC_CMD_OPCODE,
                            (iap_hci_cmd_cmp_evt_handler_func_t)iap_bg_hci_terminate_sync_cmp_evt_handler},
    #endif //(GAF_BROADCAST_SLV_SUPP)
    #endif //(GAF_BROADCAST_SUPP)

    {HCI_LE_SETUP_ISO_DATA_PATH_CMD_OPCODE, (iap_hci_cmd_cmp_evt_handler_func_t)iap_dp_hci_cmd_cmp_evt_handler},
    {HCI_LE_REMOVE_ISO_DATA_PATH_CMD_OPCODE, (iap_hci_cmd_cmp_evt_handler_func_t)iap_dp_hci_cmd_cmp_evt_handler},
    {HCI_VS_SET_ISO_DATA_PATH_TRIGGER_CMD_OPCODE, (iap_hci_cmd_cmp_evt_handler_func_t)iap_dp_hci_cmd_cmp_evt_handler},

    {HCI_LE_ISO_TX_TEST_CMD_OPCODE, (iap_hci_cmd_cmp_evt_handler_func_t)iap_tm_hci_cmd_cmp_evt_handler},
    {HCI_LE_ISO_RX_TEST_CMD_OPCODE, (iap_hci_cmd_cmp_evt_handler_func_t)iap_tm_hci_cmd_cmp_evt_handler},
    {HCI_LE_ISO_READ_TEST_COUNTERS_CMD_OPCODE, (iap_hci_cmd_cmp_evt_handler_func_t)iap_tm_hci_cmd_cmp_evt_handler},
    {HCI_LE_ISO_TEST_END_CMD_OPCODE, (iap_hci_cmd_cmp_evt_handler_func_t)iap_tm_hci_cmd_cmp_evt_handler},
};

/// Handler table for HCI command status events
__STATIC const iap_hci_cmd_evt_handler_t iap_hci_cmd_status_evt_handler_tab[] =
{
    #if (GAF_UNICAST_SUPP)
    {HCI_DISCONNECT_CMD_OPCODE, (iap_hci_cmd_evt_handler_func_t)iap_ug_hci_disc_status_evt_handler},
    {HCI_LE_CREATE_CIS_CMD_OPCODE, (iap_hci_cmd_evt_handler_func_t)iap_ug_hci_cmd_status_evt_handler},
    {HCI_LE_ACCEPT_CIS_REQ_CMD_OPCODE, (iap_hci_cmd_evt_handler_func_t)iap_ug_hci_cmd_status_evt_handler},
    #endif //(GAF_UNICAST_SUPP)

    #if (GAF_BROADCAST_SUPP)
    #if (GAF_BROADCAST_MST_SUPP)
    {HCI_LE_CREATE_BIG_CMD_OPCODE, (iap_hci_cmd_evt_handler_func_t)iap_bg_hci_cmd_status_evt_handler},
    {HCI_LE_CREATE_BIG_TEST_CMD_OPCODE, (iap_hci_cmd_evt_handler_func_t)iap_bg_hci_cmd_status_evt_handler},
    {HCI_LE_TERMINATE_BIG_CMD_OPCODE, (iap_hci_cmd_evt_handler_func_t)iap_bg_hci_cmd_status_evt_handler},
    #endif //(GAF_BROADCAST_MST_SUPP)
    #if (GAF_BROADCAST_SLV_SUPP)
    {HCI_LE_BIG_CREATE_SYNC_CMD_OPCODE, (iap_hci_cmd_evt_handler_func_t)iap_bg_hci_cmd_status_evt_handler},
    #endif //(GAF_BROADCAST_MST_SUPP)
    #endif //(GAF_BROADCAST_SUPP)
};

/// Handler table for HCI events
__STATIC const iap_hci_evt_handler_t iap_hci_evt_handler_tab[] =
{
    #if (GAF_UNICAST_SUPP)
    {HCI_DISCONNECT_CMD_OPCODE, (iap_hci_evt_handler_func_t)iap_ug_hci_disc_cmp_evt_handler},
    {HCI_LE_CIS_ESTABLISHED_EVT_SUBCODE, (iap_hci_evt_handler_func_t)iap_ug_hci_established_evt_handler},
    {HCI_LE_CIS_REQUEST_EVT_SUBCODE, (iap_hci_evt_handler_func_t)iap_ug_hci_request_evt_handler},
    #endif //(GAF_UNICAST_SUPP)

    #if (GAF_BROADCAST_SUPP)
    #if (GAF_BROADCAST_MST_SUPP)
    {HCI_LE_CREATE_BIG_CMP_EVT_SUBCODE, (iap_hci_evt_handler_func_t)iap_bg_hci_create_cmp_evt_handler},
    {HCI_LE_TERMINATE_BIG_CMP_EVT_SUBCODE, (iap_hci_evt_handler_func_t)iap_bg_hci_terminate_cmp_evt_handler},
    #endif //(GAF_BROADCAST_MST_SUPP)
    #if (GAF_BROADCAST_SLV_SUPP)
    {HCI_LE_BIG_SYNC_LOST_EVT_SUBCODE, (iap_hci_evt_handler_func_t)iap_bg_hci_sync_lost_evt_handler},
    {HCI_LE_BIG_SYNC_ESTABLISHED_EVT_SUBCODE, (iap_hci_evt_handler_func_t)iap_bg_hci_sync_estab_evt_handler},
    #endif //(GAF_BROADCAST_SLV_SUPP)
    #endif //(GAF_BROADCAST_SUPP)
};

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

int iap_hci_cmd_cmp_evt_handler(ke_msg_id_t const msg_id, void const* p_evt,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Opcode
    uint16_t opcode = (uint16_t)src_id;
    // Number of messages that can be parsed
    uint16_t msg_cnt = ARRAY_LEN(iap_hci_cmd_cmp_evt_handler_tab);
    // Counter
    uint8_t cnt;

    for (cnt = 0; cnt < msg_cnt; cnt++)
    {
        if (iap_hci_cmd_cmp_evt_handler_tab[cnt].opcode == opcode)
        {
            // Call handler function
            iap_hci_cmd_cmp_evt_handler_tab[cnt].func(opcode, p_evt);
            break;
        }
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

int iap_hci_cmd_status_evt_handler(ke_msg_id_t const msg_id, void const* p_evt,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Opcode
    uint16_t opcode = (uint16_t)src_id;
    // Local index
    uint8_t lid;

    if (iap_proc_hci_cmd_evt_rx(opcode, &lid) == IAP_ERR_NO_ERROR)
    {
        // Counter
        uint8_t cnt;
        // Number of messages that can be parsed
        uint16_t msg_cnt = ARRAY_LEN(iap_hci_cmd_status_evt_handler_tab);

        for (cnt = 0; cnt < msg_cnt; cnt++)
        {
            if (iap_hci_cmd_status_evt_handler_tab[cnt].opcode == opcode)
            {
                // Call handler function
                iap_hci_cmd_status_evt_handler_tab[cnt].func(opcode, lid, p_evt);
                break;
            }
        }
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

int iap_hci_le_evt_handler(ke_msg_id_t const msg_id, struct hci_le_basic_evt const* p_evt,
                           ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Number of messages that can be parsed
    uint16_t msg_cnt = ARRAY_LEN(iap_hci_evt_handler_tab);
    // Counter
    uint8_t cnt;

    for (cnt = 0; cnt < msg_cnt; cnt++)
    {
        if (iap_hci_evt_handler_tab[cnt].opcode == p_evt->subcode)
        {
            // Call handler function
            iap_hci_evt_handler_tab[cnt].func(p_evt->subcode, p_evt);
            break;
        }
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

int iap_hci_evt_handler(ke_msg_id_t const msg_id, struct hci_le_basic_evt const* p_evt,
                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if (src_id == HCI_DISC_CMP_EVT_CODE)
    {
        // Call handler function
        iap_ug_hci_disc_cmp_evt_handler((struct hci_disc_cmp_evt const*)p_evt);
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

int iap_hci_dbg_evt_handler(ke_msg_id_t const msg_id, struct hci_le_basic_evt const* p_evt,
                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/// @} IAP_HCI
