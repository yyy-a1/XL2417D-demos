/**
 ****************************************************************************************
 *
 * @file iap_proc.c
 *
 * @brief Isochronous Access Profile - Procedure Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_PROC Isochronous Access Profile - Procedure Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "iap_proc.h"           // IAP Procedure Manager Definitions

#include "hci.h"                // HCI Definitions
#include "iap_int.h"            // IAP Internal Definitions
#include "iap_intf.h"           // IAP Interface Manager Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Bit field meaning for state_bf value for a procedure
/// +-----+------+
/// | 7 1 |   0  |
/// +-----+------+
/// | RFU | BUSY |
/// +-----+------+
enum iap_proc_state_bf
{
    /// Indicate if a procedure is currently is progress
    IAP_PROC_STATE_BUSY_POS = 0,
    IAP_PROC_STATE_BUSY_BIT = CO_BIT(IAP_PROC_STATE_BUSY_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// IAP Procedure Manager environment structure
typedef struct iap_proc_env
{
    /// List of procedures for which an HCI command must be sent
    co_list_t list_proc;
} iap_proc_env_t;

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// IAP Procedure Manager environment
__STATIC iap_proc_env_t proc_env;

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

__STATIC void iap_proc_cb_djob(void* p_env)
{
    // End procedure
    iap_proc_end((iap_group_info_t*)p_env, IAP_ERR_NO_ERROR);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_proc_init(uint8_t init_type)
{
    // Initialization environment content
    memset(&proc_env, 0, sizeof(iap_proc_env_t));
}

void iap_proc_start(iap_group_info_t* p_group_info, uint16_t cmd_code, uint8_t stream_lid)
{
    // Keep provided information
    p_group_info->proc.cmd_code = cmd_code;
    p_group_info->proc.lid = stream_lid;

    // Configure delayed job structure if needed
    if (!p_group_info->proc.djob.p_env)
    {
        p_group_info->proc.djob.p_env = p_group_info;
        p_group_info->proc.djob.cb = iap_proc_cb_djob;
    }

    // Set busy bit
    SETB(p_group_info->proc.state_bf, IAP_PROC_STATE_BUSY, 1);
}

void iap_proc_end(iap_group_info_t* p_group_info, uint16_t status)
{
    // Clear busy bit
    SETB(p_group_info->proc.state_bf, IAP_PROC_STATE_BUSY, 0);

    if (p_group_info->proc.cb)
    {
        iap_proc_cb cb = p_group_info->proc.cb;

        // Clear the callback function address
        p_group_info->proc.cb = NULL;

        // Call subprocedure callback
        cb(p_group_info, p_group_info->proc.lid, status);
    }
    else
    {
        if (p_group_info->proc.cmd_code != IAP_GET_QUALITY)
        {
            // Inform upper layer about end of procedure
            iap_intf_cb_cmp_evt(p_group_info->intf_lid, p_group_info->proc.cmd_code, status,
                                p_group_info->group_lid, p_group_info->proc.lid);
        }
    }
}

bool iap_proc_is_busy(iap_group_info_t* p_group_info)
{
    return (GETB(p_group_info->proc.state_bf, IAP_PROC_STATE_BUSY));
}

void iap_proc_end_delay(iap_group_info_t* p_group_info, iap_proc_cb cb)
{
    // Keep provided callback
    p_group_info->proc.cb = cb;

    // Register delayed job
    co_djob_reg(&p_group_info->proc.djob);
}

void iap_proc_hci_cmd_send(iap_group_info_t* p_group_info, uint16_t opcode, uint8_t lid, void* p_msg)
{
    // Fill procedure structure
    p_group_info->proc.opcode = opcode;
    p_group_info->proc.p_msg = p_msg;
    p_group_info->proc.lid = lid;

    // Add procedure in the list of procedure
    co_list_push_back(&proc_env.list_proc, &p_group_info->proc.hdr);

    // If first procedure is the list, can directly send the HCI command
    if ((void*)co_list_pick(&proc_env.list_proc) == &p_group_info->proc.hdr)
    {
        hci_send_2_controller(p_msg);
    }
}

uint16_t iap_proc_hci_cmd_evt_rx(uint16_t opcode, uint8_t* p_lid)
{
    // Returned status
    uint16_t status = IAP_ERR_UNEXPECTED_ERROR;
    // Get procedure for which last command has been sent
    iap_proc_t* p_proc = (iap_proc_t*)co_list_pick(&proc_env.list_proc);

    if (p_proc)
    {
        if (p_proc->opcode == opcode)
        {
            // Remove the procedure from the list
            co_list_pop_front(&proc_env.list_proc);

            // Return local index
            *p_lid = p_proc->lid;

            // Event can be processed
            status = IAP_ERR_NO_ERROR;

            // Check if another command must be sent
            if (!co_list_is_empty(&proc_env.list_proc))
            {
                p_proc = (iap_proc_t*)co_list_pick(&proc_env.list_proc);
                hci_send_2_controller(p_proc->p_msg);
            }
        }
    }

    return (status);
}

/// @} IAP_PROC
