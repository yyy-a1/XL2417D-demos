/**
 ****************************************************************************************
 *
 * @file gapm.c
 *
 * @brief Generic Access Profile Manager Implementation.
 *
 * Copyright (C) RivieraWaves 2009-2016
 *
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @addtogroup GAPM Generic Access Profile Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"  // Software configuration

#if BLE_HOST_PRESENT

#include "rwip.h"         // RW definitions

#include "gap.h"          // Generic access profile
#include "gapm.h"         // Generic access profile Manager
#include "gapc.h"         // Generic access profile Controller
#include "../gap_int.h" // Internal API required


#include "gapm_int.h"     // Generic access profile Manager Internal

#include "l2cap.h"        // L2CAP Module

#include "ke_mem.h"       // Kernel memory management
#include "ke_timer.h"     // Kernel timers

#include "co_math.h"      // Mathematic library
#include "co_utils.h"     // Utils

#include <string.h>

#if (BLE_PROFILES)
#include "prf.h"
#endif // (BLE_PROFILES)

#if (BLE_L2CAP)
#include "../../inc/l2cap_hl_api.h" // Internal API required
#endif // (BLE_L2CAP)

#if (BLE_GATT)
#include "../../inc/gatt_hl_api.h" // Internal API required
#endif // (BLE_GATT)
#if (BLE_PROFILES)
#include "../../inc/prf_hl_api.h"
#endif // (BLE_PROFILES)

#include <string.h>     // for memset / memcpy

#if (BLE_GAF_PRESENT)
#include "gaf_inc.h"
#endif //(BLE_GAF_PRESENT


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

/// environment structure
gapm_env_t KE_HEAP1 gapm_env;


/// GAP Manager task descriptor
extern const struct ke_task_desc TASK_DESC_GAPM;


/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Cleanup operation
 *
 * @param[in] op_type Operation type.
 ****************************************************************************************
 */
 __STATIC void gapm_operation_cleanup(uint8_t op_type)
{
    // check if operation is freed
    if(gapm_env.operation[op_type] != NULL)
    {
        // check if operation is in kernel queue
        if(!ke_msg_in_queue(gapm_env.operation[op_type]))
        {
            // free operation
            ke_msg_free(ke_param2msg(gapm_env.operation[op_type]));
            gapm_env.operation[op_type] = NULL;
        }
    }

     // set operation state to Idle
     gapm_update_state(op_type, false);
}

/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Initialize Generic Access Profile Manager Module.
 *
 * @param[in] init_type  Type of initialization (@see enum rwip_init_type)
 ****************************************************************************************
 */
 void gapm_init(uint8_t init_type)
{
    int i;

    // boot configuration
    switch (init_type)
    {
        case RWIP_INIT:
        {
            // Create GAP Manager task
            ke_task_create(TASK_GAPM, &TASK_DESC_GAPM);

            // by default set operations pointer to null
            memset(&(gapm_env.operation), 0, sizeof(gapm_env.operation));

            // use to force set device configuration to perform a SW reset
            gapm_env.role = GAP_ROLE_ALL;
        }
        break;

        case RWIP_RST:
        {
            #if (BLE_OBSERVER)
            ASSERT_WARN(BLE_GAPM_HEAP_ENV_SIZE == (sizeof(struct gapm_actv_scan_tag) + KE_HEAP_MEM_RESERVED),
                        BLE_GAPM_HEAP_ENV_SIZE, sizeof(struct gapm_actv_scan_tag));
            #elif (BLE_PERIPHERAL)
            ASSERT_WARN(BLE_GAPM_HEAP_ENV_SIZE == (sizeof(struct gapm_actv_adv_tag) + KE_HEAP_MEM_RESERVED),
                        BLE_GAPM_HEAP_ENV_SIZE, sizeof(struct gapm_actv_adv_tag));
            #else //(BLE_PERIPHERAL)
            #endif //(BLE_PERIPHERAL)
#if (MIN_STACK)
            // Reset address manager module
            gapm_addr_init();
#endif // (MIN_STACK)
            for (i = 0 ; i < GAPM_OP_MAX ; i++)
            {
                gapm_operation_cleanup(i);
            }
        }
        // No break

        case RWIP_1ST_RST:
        {
            // Reset activity module
            gapm_actv_reset(init_type);

            // clear current role
            gapm_env.role = GAP_ROLE_NONE;
            // all connections reset
            gapm_env.connections = 0;

            #if (BLE_CENTRAL || BLE_PERIPHERAL)
            gapm_env.past_estab_bf = 0;
            #endif // (BLE_CENTRAL || BLE_PERIPHERAL)

            #if (BLE_OBSERVER)
            gapm_env.per_sync_estab_actv_idx = GAP_INVALID_ACTV_IDX;
            #endif //(BLE_OBSERVER)

            gapm_env.test_report_task = KE_TASK_INVALID;

            #if (BLE_ISO_MODE_0)
            gapm_env.p_am0_cb = NULL;
            #endif // (BLE_ISO_MODE_0)
        }
        break;

        default:
        {
            // Do nothing
        }
        break;
    }

    /* Set the GAP state to GAP_DEV_SETUP
     * - First time GAP is used, a reset shall be performed to correctly initialize lower
     *   layers configuration. It can be performed automatically if receive a ready event
     *   from lower layers, but environment, since it's not mandatory to trigger this
     *   message, GAP must wait for a reset request before doing anything.
     */
    ke_state_set(TASK_GAPM, GAPM_DEVICE_SETUP);

    // Profile manager initialization
    #if (BLE_PROFILES)
    prf_init(init_type);
    #endif // (BLE_PROFILES)

    #if (BLE_CENTRAL || BLE_PERIPHERAL)
    // Initialize GAP controllers
    gapc_init(init_type);
    #endif //(BLE_CENTRAL || BLE_PERIPHERAL)
}

 int gapm_process_op(uint8_t op_type, void* op_msg, enum gapm_operation* supp_ops)
{
    ASSERT_ERR(op_type < GAPM_OP_MAX);
    // Returned message status
    int msg_status = KE_MSG_CONSUMED; // Reset State
    // Current process state
    uint8_t state = ke_state_get(TASK_GAPM);
    uint8_t operation = *((uint8_t*)op_msg);

    /* no operation on going or requested operation is current on going operation. */
    if(state != GAPM_DEVICE_SETUP)
    {
        if(gapm_get_operation_ptr(op_type) != op_msg)
        {
            uint8_t status = GAP_ERR_NO_ERROR;

            // check what to do with command if an operation is ongoing.
            if((state & (1 << op_type)) != GAPM_IDLE)
            {
                // operation are queued by default
                // save it for later.
                msg_status = KE_MSG_SAVED;
            }
            else
            {
                // check if operation is suported
                while(*supp_ops != GAPM_NO_OP)
                {
                    // operation supported by command
                    if(operation == *supp_ops)
                    {
                        break;
                    }
                    // check next operation
                    else
                    {
                        supp_ops++;
                    }
                }

                // operation not supported
                if(*supp_ops == GAPM_NO_OP)
                {
                    status = GAP_ERR_INVALID_PARAM;
                }
                else
                {
                    // message memory will be managed by GAPM
                    msg_status = KE_MSG_NO_FREE;

                    // store operation
                    gapm_set_operation_ptr(op_type, op_msg);
                    // set state to busy
                    gapm_update_state(op_type, true);
                }
            }

            // if an error detected, send command completed with error status
            if(status != GAP_ERR_NO_ERROR)
            {
                gapm_send_error_evt(operation, ke_msg_src_id_get(op_msg), status);
            }
        }
        else
        {
            // message memory managed by GAPM
            msg_status = KE_MSG_NO_FREE;
        }
    }

    return msg_status;
}


 uint8_t gapm_get_operation(uint8_t op_type)
{
    // by default no operation
    uint8_t ret = GAPM_NO_OP;

    ASSERT_ERR(op_type < GAPM_OP_MAX);

    // check if an operation is registered
    if(gapm_env.operation[op_type] != NULL)
    {
        // operation code if first by of an operation command
        ret = (*((uint8_t*) gapm_env.operation[op_type]));
    }

    return ret;
}


 ke_task_id_t gapm_get_requester(uint8_t op_type)
{
    ke_task_id_t ret = 0;
    ASSERT_ERR(op_type < GAPM_OP_MAX);

    // check if an operation is registered
    if(gapm_env.operation[op_type] != NULL)
    {
        // retrieve operation requester.
        ret = ke_msg_src_id_get(gapm_env.operation[op_type]);
    }

    return ret;
}


 void gapm_send_complete_evt(uint8_t op_type, uint8_t status)
{
    uint8_t* op_cmd = (uint8_t*) gapm_get_operation_ptr(op_type);

    // check that operation is valid
    if(op_cmd != NULL)
    {
        // prepare command completed event
        struct gapm_cmp_evt* cmp_evt = KE_MSG_ALLOC(GAPM_CMP_EVT, gapm_get_requester(op_type), TASK_GAPM, gapm_cmp_evt);
        cmp_evt->operation = *op_cmd;
        cmp_evt->status    = status;
        cmp_evt->actv_idx  = (op_type == GAPM_OP_AIR) ? gapm_env.actv_idx : GAPM_ACTV_INVALID_IDX;

        // send event
        ke_msg_send(cmp_evt);
    }

    if (op_type == GAPM_OP_AIR)
    {
        // Clear stored operation index
        gapm_env.actv_idx = GAPM_ACTV_INVALID_IDX;
    }

    // cleanup operation
    gapm_operation_cleanup(op_type);
}

 void gapm_send_error_evt(uint8_t operation, const ke_task_id_t requester, uint8_t status)
{
    // check that requester value is valid
    if(requester != 0)
    {
        // prepare command completed event with error status
        struct gapm_cmp_evt* cmp_evt = KE_MSG_ALLOC(GAPM_CMP_EVT,
                requester, TASK_GAPM, gapm_cmp_evt);

        cmp_evt->operation = operation;
        cmp_evt->status = status;

        // send event
        ke_msg_send(cmp_evt);
    }
}

#if (BLE_CENTRAL || BLE_PERIPHERAL)
 uint8_t gapm_con_create(ke_msg_id_t const msgid, struct hci_le_enh_con_cmp_evt const *con_params)
{
    // First create GAP controller task (that send indication message)
    uint8_t conidx;
    // Local Address
    gap_addr_t *p_loc_addr = &gapm_env.addr;
    // Local Address type
    uint8_t loc_addr_type = (GETB(gapm_env.priv_cfg, GAPM_PRIV_CFG_PRIV_ADDR) ? ADDR_RAND : ADDR_PUBLIC);
    // Task at which GAPM_CONNECTION_REQ_IND message is intended to be sent
    ke_task_id_t requester = APP_MAIN_TASK;

    #if (BLE_CENTRAL)
    if (con_params->role == GAPM_ROLE_MASTER)
    {
        // Look for started initiating activity
        struct gapm_actv_init_tag *p_actv_init
                    = (struct gapm_actv_init_tag *)gapm_env.actvs[gapm_env.init_actv_idx];

        // Sanity check
        ASSERT_ERR(p_actv_init);

        // If name discovery has been required, connection is handled by GAPM
        requester = (p_actv_init->common.subtype == GAPM_INIT_TYPE_NAME_DISC)
                                                        ? TASK_GAPM : p_actv_init->common.requester;

        if (p_actv_init->common.own_addr_type != GAPM_STATIC_ADDR)
        {
            p_loc_addr = &p_actv_init->common.addr;
            loc_addr_type = ADDR_RAND;
        }
    }
    #endif //(BLE_CENTRAL)

    // find an available connection index
    conidx = gapc_avail_conidx_find();

    // check if an error occurs.
    if(conidx != GAP_INVALID_CONIDX)
    {
        // Increment number of connections.
        gapm_env.connections++;

        #if(BLE_L2CAP)
        // First Inform L2CAP about new connection
        l2cap_create(conidx);
        #endif // (BLE_L2CAP)

        #if (BLE_GATT)
        // Inform GATT about new connection
        gatt_create(conidx);
        #endif // (BLE_GATT)

        // Create connection
        gapc_con_create(conidx, con_params, requester, p_loc_addr, loc_addr_type);

        /* ******** Inform other tasks that connection has been established. ******** */

        #if (BLE_PROFILES)
        {
            gap_con_param_t con_param =
            {
                .con_interval = con_params->con_interval,
                .con_latency  = con_params->con_latency,
                .sup_to       = con_params->sup_to,
            };
            // Inform profiles about new connection
            prf_con_create(conidx, &con_param);
        }
        #endif /* (BLE_PROFILES) */

        #if (BLE_GAF_PRESENT)
        gaf_connect(conidx);
        #endif //(BLE_GAF_PRESENT)
    }

    return conidx;
}


 void gapm_con_cleanup(uint8_t conidx, uint16_t conhdl, uint8_t reason)
{
    // check if an error occurs.
    if(conidx != GAP_INVALID_CONIDX)
    {
        // Decrement number of connections.
        gapm_env.connections--;

        // Inform GAPC Simple Timer and Defer about terminated connection
        gapc_sdt_cleanup(conidx);

        #if (BLE_GATT)
        // Inform GATT about terminated connection
        gatt_cleanup(conidx);
        #endif // (BLE_GATT)

        #if(BLE_L2CAP)
        // Inform L2CAP about terminated connection
        l2cap_cleanup(conidx);
        #endif // (BLE_L2CAP)

        /* ******** Inform other tasks that connection has been disconnected. ******** */

        // Inform GAPC about terminated connection
        gapc_con_cleanup(conidx);

        #if (BLE_PROFILES)
        // Inform profiles about terminated connection
        prf_con_cleanup(conidx, reason);
        #endif /* (BLE_PROFILES) */

        #if (BLE_GAF_PRESENT)
        gaf_disconnect(conidx);
        #endif //(BLE_GAF_PRESENT)
    }
}
#endif /* (BLE_CENTRAL || BLE_PERIPHERAL) */


 uint8_t gapm_dle_val_check(uint16_t sugg_oct, uint16_t sugg_time)
{
    uint8_t status = GAP_ERR_INVALID_PARAM;

    // Check suggested Data Length parameters
    if ((sugg_oct >= LE_MIN_OCTETS) &&
            (sugg_oct <= LE_MAX_OCTETS) &&
            (sugg_time >= LE_MIN_TIME) &&
            (sugg_time <= LE_MAX_TIME))
    {
        status = GAP_ERR_NO_ERROR;
    }

    return status;
}

 void gapm_update_state(uint8_t operation, bool busy)
{
    ke_state_t old_state  = ke_state_get(TASK_GAPM);
    if(old_state != GAPM_DEVICE_SETUP)
    {
        if(busy)
        {
            // set state to busy
            ke_state_set(TASK_GAPM, old_state | (1 << operation));
        }
        else
        {
            // set state to idle
            ke_state_set(TASK_GAPM, old_state & ~(1 << operation));
        }
    }
}

 bool gapm_is_legacy_pairing_supp(void)
{
    return ((gapm_env.pairing_mode & GAPM_PAIRING_LEGACY) !=0);
}


 bool gapm_is_sec_con_pairing_supp(void)
{
    return ((gapm_env.pairing_mode & GAPM_PAIRING_SEC_CON) !=0);
}

 uint8_t gapm_priv_cfg_get(void)
{
   return gapm_env.priv_cfg;
}

 struct gap_sec_key* gapm_get_irk(void)
{
    return &(gapm_env.irk);
}

 gap_addr_t* gapm_get_bdaddr(void)
{
    return &(gapm_env.addr);
}

 uint16_t gapm_token_id_get(void)
{
    gapm_env.token_id_cnt++;
    // ensure that token is never zero
    if(gapm_env.token_id_cnt == GAP_INVALID_TOKEN)
    {
        gapm_env.token_id_cnt++;
    }

    return gapm_env.token_id_cnt;
}

#if (BLE_OBSERVER)
 void gapm_adv_report_flow_ctrl(bool enable)
{
    gapm_env.adv_report_flow_off = !enable;
}
#endif //(BLE_OBSERVER)

#endif //BLE_HOST_PRESENT

/// @} GAPM
