/**
 ****************************************************************************************
 * @file co_djob.c
 *
 * @brief Common Delayed Job Module
 *
 * Copyright (C) RivieraWaves 2017-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CO_DJOB
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "co_djob.h"      // Delayed job definition
#include "arch.h"         // for defines
#include "ke_event.h"     // Kernel Event Definitions
#include "arch.h"         // architecture
#include "co_list.h"      // list usage
#include "rwip.h"         // reset state


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Delayed job environment structure
typedef struct djob_env_
{
    /// Job queue to execute
    struct co_list job_queue;
} djob_env_t;


/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */
/// Delayed job environment
 djob_env_t djob_env;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler of common event to immediately start a delayed job
 ****************************************************************************************
 */
  void co_djob_evt_handler(void)
{

    if(PATCH_FUN[CO_DJOB_EVT_HANDLER_ID]){
        ((void (*)(void))PATCH_FUN[CO_DJOB_EVT_HANDLER_ID])();
        return;
    }
    DBG_FUNC_ENTER(co_djob_evt_handler);
    co_djob_t *p_djob;
    
    // Add a critical section as list can be accessed under interrupt context
    GLOBAL_INT_DISABLE();
    p_djob = (co_djob_t *)co_list_pop_front(&(djob_env.job_queue));
    // Check if another job must be executed
    if (co_list_is_empty(&(djob_env.job_queue)))
    {
        // Clear event
        ke_event_clear(KE_EVENT_DJOB);
    }
    GLOBAL_INT_RESTORE();

    if (p_djob != NULL)
    {
        p_djob->hdr.next = NULL;
        p_djob->cb(p_djob->p_env);
    }

    DBG_FUNC_EXIT(co_djob_evt_handler);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

 void co_djob_init(uint8_t init_type)
{

    if(PATCH_FUN[CO_DJOB_INIT_ID]){
        ((void (*)(uint8_t init_type))PATCH_FUN[CO_DJOB_INIT_ID])( init_type);
        return;
    }
    switch (init_type)
    {
        case RWIP_INIT:
        {
            // Register BLE delayed job kernel event
            ke_event_callback_set(KE_EVENT_DJOB, &co_djob_evt_handler);
        }
        // no break;

        case RWIP_1ST_RST:
        case RWIP_RST:
        {
            // remove all delayed job pending
            co_list_init(&(djob_env.job_queue));
        } break;

        default: { /* Do nothing */ } break;
    }
}


 void co_djob_prepare(co_djob_t* p_djob, co_djob_cb cb, void* p_env)
{

//    if(PATCH_FUN[CO_DJOB_PREPARE_ID]){
//        ((void (*)(co_djob_t* p_djob, co_djob_cb cb, void* p_env))PATCH_FUN[CO_DJOB_PREPARE_ID])(co_djob_t* p_djob, co_djob_cb cb, * p_env);
//        return;
//    }
    p_djob->hdr.next = NULL;
    p_djob->cb       = cb;
    p_djob->p_env    = p_env;
}

 void co_djob_reg(co_djob_t* p_djob)
{

    if(PATCH_FUN[CO_DJOB_REG_ID]){
        ((void (*)(co_djob_t* p_djob))PATCH_FUN[CO_DJOB_REG_ID])( p_djob);
        return;
    }
    // check if job is not already present in the queue
    if(p_djob->hdr.next == NULL)
    {
        // Set event only if no job present in queue
        if (co_list_is_empty(&(djob_env.job_queue)))
        {
            ke_event_set(KE_EVENT_DJOB);
        }

        // Add a critical section as function can be called under interrupt context
        GLOBAL_INT_DISABLE();
        // Put element at end of the list
        co_list_push_back(&(djob_env.job_queue), &(p_djob->hdr));
        GLOBAL_INT_RESTORE();
    }
}


 void co_djob_unreg(co_djob_t* p_djob)
{

    if(PATCH_FUN[CO_DJOB_UNREG_ID]){
        ((void (*)(co_djob_t* p_djob))PATCH_FUN[CO_DJOB_UNREG_ID])( p_djob);
        return;
    }
    // check if job is present in the queue
    if(p_djob->hdr.next == NULL)
    {
        // Add a critical section as list can be accessed under interrupt context
        GLOBAL_INT_DISABLE();

        // extract element
        co_list_extract(&(djob_env.job_queue), &(p_djob->hdr));
        p_djob->hdr.next = NULL;

        // Check if another job must be executed
        if (co_list_is_empty(&(djob_env.job_queue)))
        {
            ke_event_clear(KE_EVENT_DJOB);
        }
        GLOBAL_INT_RESTORE();
    }
}

/// @} CO_DJOB

