/**
 ****************************************************************************************
 *
 * @file gapc_proc.c
 *
 * @brief GAPC Generic Access Profile Connection - Procedure manager
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAPC Generic Access Profile Connection - Procedure manager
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

#include "arch.h"

#include "gap.h"
#include "gapm.h"
#include "gapm_msg.h"
#include "gapc.h"
#include "gapc_msg.h"
#include "gapc_int.h"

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

 uint8_t gapc_get_operation(uint8_t conidx, uint8_t op_type)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // by default no operation
    uint8_t ret = GAPC_NO_OP;

    ASSERT_ERR(conidx < GAPC_IDX_MAX);
    ASSERT_ERR(op_type < GAPC_OP_MAX);

    // check if an operation is registered
    if(p_con->operation[op_type] != NULL)
    {
        // operation code if first by of an operation command
        ret = (*((uint8_t*) p_con->operation[op_type]));
    }

    return ret;
}

 void* gapc_get_operation_ptr(uint8_t conidx, uint8_t op_type)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    ASSERT_ERR(conidx  < GAPC_IDX_MAX);
    ASSERT_ERR(op_type < GAPC_OP_MAX);
    // return operation pointer
    return p_con->operation[op_type];
}

 void gapc_set_operation_ptr(uint8_t conidx, uint8_t op_type, void* op)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    ASSERT_ERR(conidx  < GAPC_IDX_MAX);
    ASSERT_ERR(op_type < GAPC_OP_MAX);
    // set operation pointer
    p_con->operation[op_type] = op;
}

 bool gapc_reschedule_operation(uint8_t conidx, uint8_t op_type)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    bool ret = false;

    ASSERT_ERR(conidx  < GAPC_IDX_MAX);
    ASSERT_ERR(op_type < GAPC_OP_MAX);
    // check if operation not null
    if(p_con->operation[op_type] != NULL)
    {
        ret = true;
        // request kernel to reschedule operation with operation source ID
        ke_msg_forward(p_con->operation[op_type],
                KE_BUILD_ID(TASK_GAPC, conidx), ke_msg_src_id_get(p_con->operation[op_type]));
    }

    return ret;
}


 ke_task_id_t gapc_get_requester(uint8_t conidx, uint8_t op_type)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    ke_task_id_t ret = 0;
    ASSERT_ERR(conidx  < GAPC_IDX_MAX);
    ASSERT_ERR(op_type < GAPC_OP_MAX);

    // check if an operation is registered
    if(p_con->operation[op_type] != NULL)
    {
        // retrieve operation requester.
        ret = ke_msg_src_id_get(p_con->operation[op_type]);
    }

    return ret;
}

 int gapc_process_op(uint8_t conidx, uint8_t op_type, void* op_msg, enum gapc_operation* supp_ops)
{
    ASSERT_ERR(op_type < GAPC_OP_MAX);
    // Returned message status
    int msg_status = KE_MSG_CONSUMED; // Reset State
    // Current process state
    uint8_t state = ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx));
    uint8_t operation = *((uint8_t*)op_msg);

    uint8_t status = GAP_ERR_COMMAND_DISALLOWED;

    /* no operation on going or requested operation is current on going operation. */
    // in a disconnect state, reject all commands
    if((state != GAPC_FREE) && (state != GAPC_DISC_BUSY))
    {
        if(gapc_get_operation_ptr(conidx, op_type) != op_msg)
        {
            status = GAP_ERR_NO_ERROR;

            // check what to do with command if an operation is ongoing.
            if((state & (1 << op_type)) != GAPC_READY)
            {
                // operation are queued by default
                // save it for later.
                msg_status = KE_MSG_SAVED;
            }
            else
            {
                // check if operation is supported
                while(*supp_ops != GAPC_NO_OP)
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
                if(*supp_ops == GAPC_NO_OP)
                {
                    status = GAP_ERR_INVALID_PARAM;
                }
                else
                {
                    // message memory will be managed by GAPM
                    msg_status = KE_MSG_NO_FREE;

                    // store operation
                    gapc_set_operation_ptr(conidx, op_type, op_msg);

                    // set state to busy
                    gapc_update_state(conidx, (1 << op_type), true);
                }
            }
        }
        else
        {
            // message memory managed by GAPC
            msg_status = KE_MSG_NO_FREE;
            status = GAP_ERR_NO_ERROR;
        }
    }

    // if an error detected, send command completed with error status
    if(status != GAP_ERR_NO_ERROR)
    {
        gapc_send_error_evt(conidx, operation, ke_msg_src_id_get(op_msg), status);
    }

    return msg_status;
}

 void gapc_send_complete_evt(uint8_t conidx, uint8_t op_type, uint8_t status)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    if(p_con->operation[op_type] != NULL)
    {
        // send command completed event
        struct gapc_cmp_evt *cmp_evt = KE_MSG_ALLOC(GAPC_CMP_EVT, gapc_get_requester(conidx, op_type),
                KE_BUILD_ID(TASK_GAPC, conidx), gapc_cmp_evt);

        /* fill up the parameters */
        cmp_evt->operation = *((uint8_t*) p_con->operation[op_type]);
        cmp_evt->status = status;

        /* send the complete event */
        ke_msg_send(cmp_evt);
    }

    // clean-up operation parameters
    gapc_operation_cleanup(conidx, op_type);

    // set state to ready
    gapc_update_state(conidx, (1 << op_type), false);
}


 void gapc_send_error_evt(uint8_t conidx, uint8_t operation, const ke_task_id_t requester, uint8_t status)
{
    // prepare command completed event with error status
    struct gapc_cmp_evt* cmp_evt = KE_MSG_ALLOC(GAPC_CMP_EVT,
            requester, KE_BUILD_ID(TASK_GAPC, conidx), gapc_cmp_evt);

    cmp_evt->operation = operation;
    cmp_evt->status = status;

    // send event
    ke_msg_send(cmp_evt);
}
 void gapc_update_state(uint8_t conidx, ke_state_t state, bool busy)
{
    // Get GAPC task ID
    ke_task_id_t task_id = KE_BUILD_ID(TASK_GAPC, conidx);

    // Change state only if there is no ongoing disconnect.
    if(ke_state_get(task_id) != GAPC_DISC_BUSY)
    {
        ke_state_t old_state  = ke_state_get(task_id);
        if(busy)
        {
            // set state to busy
            ke_state_set(task_id, old_state | state);
        }
        else
        {
            // set state to idle
            ke_state_set(task_id, old_state & ~(state));
        }
    }
}

 void gapc_operation_cleanup(uint8_t conidx, uint8_t op_type)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    #if (BLE_HOST_SUPPORT_SMP)
    if(op_type == GAPC_OP_SMP)
    {
        gapc_smp_op_cleanup(conidx);
    }
    #endif

    // clean-up operation pointer.
    if(p_con->operation[op_type] != NULL)
    {
        // protection to double free of operation if message already present in heap.
        if(!ke_msg_in_queue(p_con->operation[op_type]))
        {
            ke_msg_free(ke_param2msg(p_con->operation[op_type]));
        }
        p_con->operation[op_type] = NULL;
    }
}


#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC
