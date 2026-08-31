/**
 ****************************************************************************************
 * @file l2cap.c
 *
 * @brief  L2CAP Entry point for HCI and Native or Message API
 *
 * Copyright (C) RivieraWaves 2017-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup L2CAP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"         // IP configuration

#if BLE_HOST_PRESENT

#if (BLE_L2CAP)
#include "l2cap.h"               // Native API
#include "l2cap_int.h"           // Internals
#include "../inc/l2cap_sig.h"    //  SIG Protocol and API
#include "../inc/l2cap_hl_api.h" // Channel un-register

#include "ke_msg.h"              // Kernel message API
#include "ke_task.h"             // Kernel task API
#include "ke_mem.h"              // Memory allocation

#include "hci.h"                 // HCI Interface

#include "gap.h"                 // HL defines
#include "gapc.h"                // Conversion from connection handle to connection index

#include <string.h>              // For memset
#if(BLE_EMB_PRESENT)
#include "ble_util_buf.h"        // For LL Buffer management
#endif // (BLE_EMB_PRESENT)

#include "co_math.h"             // For CO_BIT usage

#include "dbg.h"


/*
 * MACROS
 ****************************************************************************************
 */

/*
 * DEFINES
 ****************************************************************************************
 */
/// Number of instance of L2CAP task
#define L2CAP_IDX_MAX           (1)


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */


/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */

/// L2CAP Environment

#if defined(CFG_ALLROLES)
l2cap_env_t l2cap_env;
#else
l2cap_env_t __attribute__((section("ke_heap1"))) l2cap_env;
#endif // defined(CFG_ALLROLES)


/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */



/*
 * BLE LINK Creation / Destruction
 ****************************************************************************************
 */
 void l2cap_create(uint8_t conidx)
{
    l2cap_con_env_t* p_con;
    ASSERT_ERR((conidx < BLE_CONNECTION_MAX) && (l2cap_env.p_con[conidx] == NULL));

    // allocate environment
    p_con = (l2cap_con_env_t*) ke_malloc(sizeof(l2cap_con_env_t), KE_MEM_ENV);
    memset(p_con, 0, sizeof(l2cap_con_env_t));

    p_con->nb_channel      = BLE_L2CAP_CHAN_PER_CON;
    p_con->rx_temp_exp_len = L2CAP_HEADER_LEN;
    p_con->tx_chan_lid     = L2CAP_INVALID_CHAN_LID;
    p_con->rx_chan_lid     = L2CAP_INVALID_CHAN_LID;

    // prepare L2CAP modules
    l2cap_env.p_con[conidx] = p_con;
#if (BLE_LECB)
    // initialize SIG
    l2cap_sig_create(conidx);
#endif // (BLE_LECB)
}

 void l2cap_cleanup(uint8_t conidx)
{
    l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];
    ASSERT_ERR((conidx < BLE_CONNECTION_MAX) && (l2cap_env.p_con[conidx] != NULL));
    l2cap_env.rx_flow_paused_bf &= ~CO_BIT(conidx);

    // clean-up L2CAP channels
    l2cap_chan_cleanup(conidx);

    // Clean-up messages from receive queue
    while(!co_list_is_empty(&(p_con->rx_queue)))
    {
        // Retrieve message to process
        l2cap_acl_rx_t* p_acl_rx = (l2cap_acl_rx_t*)  co_list_pop_front(&(p_con->rx_queue));

        // Free RX buffer.
        #if (BLE_EMB_PRESENT)
        ble_util_buf_rx_free(p_acl_rx->buf_ptr);
        #else// (!BLE_EMB_PRESENT)
        if(p_acl_rx->buf_ptr != 0)
        {
            ke_free((uint8_t*)p_acl_rx->buf_ptr);
        }
        #endif // (BLE_EMB_PRESENT)

        ke_free(p_acl_rx);
    }
    
    l2cap_env.ll_buf_nb_avail += p_con->nb_tx_pending;
    #if (BLE_HL_L2CAP_MSG_API)
    while(!co_list_is_empty(&(p_con->msg_api_sdu_queue)))
    {
        // Retrieve SDUs to release
        co_buf_t* p_sdu = (co_buf_t*) co_list_pop_front(&(p_con->msg_api_sdu_queue));
        co_buf_release(p_sdu);
    }
    #endif // (BLE_HL_L2CAP_MSG_API)
#if (BLE_LECB)
    // clean-up L2CAP modules
    l2cap_sig_cleanup(conidx);
#endif // (BLE_LECB)
    // free environment
    ke_free(l2cap_env.p_con[conidx]);
    l2cap_env.p_con[conidx] = NULL;
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

 uint16_t l2cap_rx_ctrl(uint8_t conidx, uint8_t enable)
{
    uint16_t status = GAP_ERR_NO_ERROR;
    l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];

    if(p_con == NULL)
    {
         status = GAP_ERR_COMMAND_DISALLOWED;
    }
    else if(GETB(p_con->state_bf, L2CAP_RX_FLOW_ENABLE) != enable)
    {
        SETB(p_con->state_bf, L2CAP_RX_FLOW_ENABLE, enable);

        // RX is now enabled, continue reception
        if(enable)
        {
            l2cap_chan_ll_rx_acl(conidx);
        }
    }

    return (status);
}

/*
 * Message Handlers
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handles number of completed packet events.
 * When the host sends an ACL packet to controller, if the packet is
 * acknowledged, the controller sends this event to the host to indicate
 * that peer link layer has received the packet
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] p_event     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_L2CAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
 int l2cap_hci_nb_cmp_pkts_evt_handler(ke_msg_id_t const msgid, struct hci_nb_cmp_pkts_evt const *p_event,
                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    DBG_FUNC_ENTER(l2cap_hci_nb_cmp_pkts_evt_handler);
    if(src_id == HCI_NB_CMP_PKTS_EVT_CODE)
    {
        uint8_t i;
        DBG_SWDIAG(HL, L2CAP_TX_DONE, 1);
        // this will update the number of buffers available per connection handle
        for (i = 0; i < p_event->nb_of_hdl; i++)
        {
            uint8_t conidx = gapc_get_conidx(p_event->conhdl[i]);

            if(conidx != GAP_INVALID_CONIDX)
            {
                l2cap_chan_ll_buf_release(conidx, p_event->nb_comp_pkt[i]);
            }
        }
        DBG_SWDIAG(HL, L2CAP_TX_DONE, 0);
    }
    DBG_FUNC_EXIT(l2cap_hci_nb_cmp_pkts_evt_handler);

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles data coming from Link Layer.
 * This handler receives the data from lower layer, and then send the data to respective
 * host block.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] p_event   Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_L2CAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
 __STATIC int l2cap_hci_acl_data_handler(ke_msg_id_t const msgid, struct hci_acl_data const *p_event,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    DBG_FUNC_ENTER(l2cap_hci_acl_data_handler);
    uint8_t conidx  = gapc_get_conidx(GETF(p_event->conhdl_pb_bc_flag, HCI_ACL_HDR_HDL));
    DBG_SWDIAG(HL, L2CAP_RX, 1);
    int msg_status = KE_MSG_CONSUMED;

    // Trace the RX packet received
    TRC_REQ_L2CAP_RX(GETF(p_event->conhdl_pb_bc_flag, HCI_ACL_HDR_HDL), p_event->length, p_event->buf_ptr);

    // check if connection exists
    if(conidx != GAP_INVALID_CONIDX)
    {
        l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];
        // transform received message to a L2CAP ACL RX information
        l2cap_acl_rx_t* p_acl_rx = (l2cap_acl_rx_t*) ke_param2msg(p_event);
        p_acl_rx->conidx  = conidx;
        p_acl_rx->pb_flag = GETF(p_event->conhdl_pb_bc_flag, HCI_ACL_HDR_PB_FLAG);
        p_acl_rx->length  = p_event->length;
        p_acl_rx->cursor  = 0;
        p_acl_rx->buf_ptr = p_event->buf_ptr;

        // put message in receive queue
        co_list_push_back(&(p_con->rx_queue), &(p_acl_rx->hdr));

        // handle message reception
        l2cap_chan_ll_rx_acl(conidx);

        msg_status = KE_MSG_NO_FREE;
    }
    else
    {
        // Free RX buffer.
        #if (BLE_EMB_PRESENT)
        ble_util_buf_rx_free(p_event->buf_ptr);
        #else // (!BLE_EMB_PRESENT)
        if(p_event->buf_ptr != 0)
        {
            ke_free((uint8_t*)p_event->buf_ptr);
        }
        #endif // (BLE_EMB_PRESENT)
    }

    DBG_SWDIAG(HL, L2CAP_RX, 0);
    DBG_FUNC_EXIT(l2cap_hci_acl_data_handler);

    return (msg_status);
}


#if (BLE_HL_L2CAP_MSG_API)
// functions present in l2cap_msg.c
extern int l2cap_default_msg_handler(ke_msg_id_t const msgid, void *p_param, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int l2cap_cmd_msg_handler(ke_msg_id_t const msgid, l2cap_cmd_t *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int l2cap_cfm_msg_handler(ke_msg_id_t const msgid, l2cap_cfm_t *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif // (BLE_HL_L2CAP_MSG_API)

/*
 * TASK DESCRIPTOR DEFINITIONS
 ****************************************************************************************
 */

/// Specifies the default message handlers
KE_MSG_HANDLER_TAB(l2cap)
{
    // Note: all messages must be sorted in ID ascending order

    #if (BLE_HL_L2CAP_MSG_API)
    { L2CAP_CMD,                        (ke_msg_func_t) l2cap_cmd_msg_handler               },
    { L2CAP_CFM,                        (ke_msg_func_t) l2cap_cfm_msg_handler               },
    #endif // (BLE_HL_L2CAP_MSG_API)

    { HCI_EVENT,                        (ke_msg_func_t) l2cap_hci_nb_cmp_pkts_evt_handler   },
    { HCI_ACL_DATA,                     (ke_msg_func_t) l2cap_hci_acl_data_handler          },

    #if (BLE_HL_L2CAP_MSG_API)
    { KE_MSG_DEFAULT_HANDLER,           (ke_msg_func_t) l2cap_default_msg_handler           },
    #endif // (BLE_HL_L2CAP_MSG_API)
};

/// Defines the place holder for the states of all the task instances.
ke_state_t l2cap_state[L2CAP_IDX_MAX];


/// L2CAP task descriptor
const struct ke_task_desc TASK_DESC_L2CAP = {l2cap_msg_handler_tab, l2cap_state, L2CAP_IDX_MAX, ARRAY_LEN(l2cap_msg_handler_tab)};


/*
 * STACK INITIALIZATION
 ****************************************************************************************
 */
 void l2cap_init(uint8_t init_type)
{
    switch(init_type)
    {
        case RWIP_INIT:
        {
            // Create L2CAP task
            ke_task_create(TASK_L2CAP, &TASK_DESC_L2CAP);
        } break;

        case RWIP_RST:
        {
            uint8_t cursor;

            ASSERT_WARN(BLE_L2CAP_CON_ENV_SIZE == (sizeof(l2cap_con_env_t)),
                        BLE_L2CAP_CON_ENV_SIZE, sizeof(l2cap_con_env_t));

            // clean list of registered SPSM
            while(!co_list_is_empty(&(l2cap_env.reg_spsm)))
            {
                ke_free(co_list_pop_front(&(l2cap_env.reg_spsm)));
            }

            // perform clean-up of connection environment
            for(cursor = 0 ; cursor < BLE_CONNECTION_MAX ; cursor++)
            {
                uint8_t chan_lid;
                l2cap_con_env_t* p_con = l2cap_env.p_con[cursor];

                if(p_con == NULL) { continue; }

                // clean SIG procedure queue
                while(!co_list_is_empty(&(p_con->sig.req_proc_queue)))
                {
                    ke_free(co_list_pop_front(&(p_con->sig.req_proc_queue)));
                }

                // clean SIG Request queue
                while(!co_list_is_empty(&(p_con->sig.rsp_proc_queue)))
                {
                    ke_free(co_list_pop_front(&(p_con->sig.rsp_proc_queue)));
                }

                // Clean-up messages from receive queue
                while(!co_list_is_empty(&(p_con->rx_queue)))
                {
                    // Retrieve message to process
                    l2cap_acl_rx_t* p_acl_rx = (l2cap_acl_rx_t*) co_list_pop_front(&(p_con->rx_queue));
                    // Free RX buffer.
                    #if (!BLE_EMB_PRESENT)
                    if(p_acl_rx->buf_ptr != 0)
                    {
                        ke_free((uint8_t*)p_acl_rx->buf_ptr);
                    }
                    #endif // (!BLE_EMB_PRESENT)
                    ke_free(p_acl_rx);
                }

                for(chan_lid = 0 ; chan_lid < p_con->nb_channel ; chan_lid++)
                {
                    if(p_con->p_chan[chan_lid] != NULL)
                    {
                        ke_free(p_con->p_chan[chan_lid]);
                    }
                }

                // clean-up memory
                ke_free(p_con);
            }
        }
        // no break

        case RWIP_1ST_RST:
        {
            memset(&l2cap_env, 0, sizeof(l2cap_env_t));
            l2cap_env.hl_buf_nb_avail = BLE_L2CAP_NB_RX_BUF_AVAIL;
            co_djob_prepare(&(l2cap_env.tx_bg_job), l2cap_chan_tx_handler, NULL);
            co_djob_prepare(&(l2cap_env.rx_bg_job), l2cap_chan_rx_handler, NULL);
        } break;

        default: { /* Nothing to do */ } break;
    }
}

#endif // (BLE_L2CAP)

#endif //BLE_HOST_PRESENT
/// @} L2CAP

