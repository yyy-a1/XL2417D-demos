/**
 ****************************************************************************************
 *
 * @file gaf_al_per_adv.c
 *
 * @brief Generic Audio Framework adaptation layer - Periodic Advertising activity control
 *
 * Copyright (C) RivieraWaves 2009-2020
 *
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @addtogroup GAF_AL
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "gaf_cfg.h"    // GAF configuration

#if(GAF_AL_PER_ADV)
#include "gaf_al_int.h" // GAF adaptation layer internals
#include "co_utils.h"   // Bit field usage
#include "gapm_msg.h"   // GAP Message API
#include "ke_mem.h"     // environment allocation
#include "ke_msg.h"     // Message API
#include "gapm.h"       // GAP Message Definitions
#include <string.h>     // memset/memcpy

/*
 * DEFINES
 ****************************************************************************************
 */

/// Activity state
enum gaf_al_per_adv_act_state
{
    /// Activity is in Idle state (nothing is transmitted)
    GAF_AL_PER_ADV_ACT_IDLE,
    /// Periodic ADV is started and active.
    GAF_AL_PER_ADV_ACT_STARTED,
};

/// Periodic advertising start procedure state
enum gaf_al_per_adv_start_proc_state
{
    /// Ask for creation of Periodic ADV activity at GAP level
    GAF_AL_PER_ADV_START_ACTIVITY_CREATE,
    /// Set Advertising data
    GAF_AL_PER_ADV_START_ADV_DATA_SET,
    /// Set Periodic Advertising data
    GAF_AL_PER_ADV_START_PER_DATA_SET,
    /// Enable Periodic advertising
    GAF_AL_PER_ADV_START_ENABLE,
    /// An error occurs, return in IDLE state
    GAF_AL_PER_ADV_START_ERROR,
};

/// Periodic advertising stop procedure state
enum gaf_al_per_adv_stop_proc_state
{
    /// Disable Periodic advertising
    GAF_AL_PER_ADV_STOP_DISABLE,
    /// Remove GAP activity
    GAF_AL_PER_ADV_STOP_REMOVE,
    /// An error occurs, return in IDLE state
    GAF_AL_PER_ADV_STOP_ERROR,
};

/*
 * MACROS
 ****************************************************************************************
 */

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Activity Header
typedef struct gaf_al_per_adv_act
{
    /// Activity Header
    gaf_al_act_hdr_t           hdr;
    /// Activity owner callback set
    const gaf_al_per_adv_cb_t* p_cb;
    /// Periodic advertising parameters
    gaf_al_per_adv_param_t     per_adv_params;
    /// List of advertising data buffers
    co_list_t                  data_queue;
    /// Dummy parameter returned in callbacks
    uint16_t                   dummy;
    /// If procedure fails, keep error status to return it to upper layer
    uint16_t                   err_status;
} gaf_al_per_adv_act_t;


/// Content of buffer metadata
typedef struct gaf_al_per_adv_buf_metadata
{
    /// True if Advetising data, else periodic adv data
    bool adv_data;
} gaf_al_per_adv_buf_metadata_t;

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send command to set advertising data
 *
 * @param[in] p_act           Pointer to Activity environment
 *
 * @return Function execution status (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t gaf_al_per_adv_set_adv_data_cmd_send(gaf_al_per_adv_act_t* p_act)
{
    uint16_t status = GAP_ERR_NO_ERROR;
    co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&(p_act->data_queue));
    uint16_t data_len = co_buf_data_len(p_buf);
    gaf_al_per_adv_buf_metadata_t* p_meta = (gaf_al_per_adv_buf_metadata_t*) co_buf_metadata(p_buf);

    // Prepare the GAPM_SET_ADV_DATA_CMD message
    struct gapm_set_adv_data_cmd *p_set_data_cmd = KE_MSG_ALLOC_DYN(GAPM_SET_ADV_DATA_CMD, TASK_GAPM, TASK_GAF,
            gapm_set_adv_data_cmd, data_len);

    if(p_set_data_cmd != NULL)
    {
        p_set_data_cmd->operation  = p_meta->adv_data  ? GAPM_SET_ADV_DATA : GAPM_SET_PERIOD_ADV_DATA;
        p_set_data_cmd->actv_idx   = p_act->hdr.actv_idx;
        p_set_data_cmd->length     = data_len;
        memcpy(p_set_data_cmd->data, co_buf_data(p_buf), data_len);
        // mark buffer released
        co_buf_release(p_buf);
        ke_msg_send(p_set_data_cmd);
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Callback executed to continue procedure execution according to an event transition
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] transition      Procedure Event transition type (@see enum gaf_al_transition_type)
 * @param[in] status          Status of the transition
 ****************************************************************************************
 */
__STATIC void gaf_al_per_adv_start_cb_continue(uint8_t act_lid, uint8_t transition, uint16_t status)
{
    bool finished = false;
    gaf_al_per_adv_act_t* p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);
    ASSERT_ERR(p_act != NULL);

    if(status != GAF_ERR_NO_ERROR)
    {
        if(p_act->hdr.actv_idx != GAP_INVALID_ACTV_IDX)
        {
            SETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_ADV_START_ERROR);
            p_act->err_status = status; // keep error for complete event

            // consider that in such case transition is always GAF_AL_TRANS_GAP_CMP_EVT - ask for new HCI command send
            status = gaf_al_act_proc_cmd_send(act_lid);
        }
    }
    else if(status == GAF_ERR_NO_ERROR)
    {
        switch(transition)
        {
            case GAF_AL_TRANS_PROC_START:
            {
                SETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_ADV_START_ACTIVITY_CREATE);
                // ask for transmission of an HCI command
                status = gaf_al_act_proc_cmd_send(act_lid);
            } break;
            case GAF_AL_TRANS_GAP_CMD_SEND:
            {
                switch(GETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_PER_ADV_START_ACTIVITY_CREATE:
                    {
                        // Prepare the GAPM_ACTIVITY_CREATE_CMD message
                        struct gapm_activity_create_adv_cmd *p_create_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_CREATE_CMD, TASK_GAPM,
                                                                                         TASK_GAF, gapm_activity_create_adv_cmd);
                        if(p_create_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }

                        p_create_cmd->operation                                  = GAPM_CREATE_ADV_ACTIVITY;
                        p_create_cmd->own_addr_type                              = p_act->per_adv_params.own_addr_type;
                        p_create_cmd->adv_param.type                             = GAPM_ADV_TYPE_PERIODIC;
                        p_create_cmd->adv_param.prop                             = GAPM_ADV_PROP_NON_CONN_NON_SCAN_MASK;
                        p_create_cmd->adv_param.filter_pol                       = ADV_ALLOW_SCAN_ANY_CON_ANY;
                        p_create_cmd->adv_param.max_tx_pwr                       = p_act->per_adv_params.max_tx_pwr;

                        p_create_cmd->adv_param.disc_mode                        = p_act->per_adv_params.disc_mode;
                        p_create_cmd->adv_param.prim_cfg.adv_intv_min            = p_act->per_adv_params.adv_intv_min_slot;
                        p_create_cmd->adv_param.prim_cfg.adv_intv_max            = p_act->per_adv_params.adv_intv_max_slot;
                        p_create_cmd->adv_param.prim_cfg.chnl_map                = p_act->per_adv_params.chnl_map;
                        p_create_cmd->adv_param.prim_cfg.phy                     = p_act->per_adv_params.phy_prim;


                        p_create_cmd->adv_param.second_cfg.max_skip              = p_act->per_adv_params.max_skip;
                        p_create_cmd->adv_param.second_cfg.phy                   = p_act->per_adv_params.phy_second;
                        p_create_cmd->adv_param.second_cfg.adv_sid               = p_act->per_adv_params.adv_sid;

                        p_create_cmd->adv_param.period_cfg.adv_intv_min          = p_act->per_adv_params.per_adv_intv_min_frame;
                        p_create_cmd->adv_param.period_cfg.adv_intv_max          = p_act->per_adv_params.per_adv_intv_max_frame;
                        p_create_cmd->adv_param.period_cfg.cte_count             = 0;
                        p_create_cmd->adv_param.period_cfg.cte_len               = 0;
                        p_create_cmd->adv_param.period_cfg.switching_pattern_len = 0;

                        ke_msg_send(p_create_cmd);
                    } break;

                    case GAF_AL_PER_ADV_START_ADV_DATA_SET:
                    case GAF_AL_PER_ADV_START_PER_DATA_SET:
                    {
                        // set Advertising data
                        status = gaf_al_per_adv_set_adv_data_cmd_send(p_act);
                    } break;

                    case GAF_AL_PER_ADV_START_ENABLE:
                    {
                        // Prepare the GAPM_ACTIVITY_START_CMD message
                        struct gapm_activity_start_cmd *p_start_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_START_CMD, TASK_GAPM, TASK_GAF,
                                                                                   gapm_activity_start_cmd);
                        if(p_start_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }
                        p_start_cmd->operation                         = GAPM_START_ACTIVITY;
                        p_start_cmd->actv_idx                          = p_act->hdr.actv_idx;
                        p_start_cmd->u_param.adv_add_param.duration    = 0;
                        p_start_cmd->u_param.adv_add_param.max_adv_evt = 0;
                        ke_msg_send(p_start_cmd);
                    } break;

                    case GAF_AL_PER_ADV_START_ERROR:
                    {
                        // Prepare the GAPM_ACTIVITY_DELETE_CMD message
                        struct gapm_activity_delete_cmd *p_delete_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_DELETE_CMD, TASK_GAPM, TASK_GAF,
                                                                                     gapm_activity_delete_cmd);
                        if(p_delete_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }
                        p_delete_cmd->operation  = GAPM_DELETE_ACTIVITY;
                        p_delete_cmd->actv_idx   = p_act->hdr.actv_idx;
                        ke_msg_send(p_delete_cmd);

                    } break;
                    // unexpected state
                    default: { ASSERT_ERR(0); } break;
                }

                ASSERT_WARN(status == GAF_ERR_NO_ERROR, act_lid, status);

                // then wait for command complete
            } break;
            case GAF_AL_TRANS_GAP_CMP_EVT:
            {
                uint8_t state = 0;
                // Change current procedure state
                switch(GETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_PER_ADV_START_ACTIVITY_CREATE: { state =  GAF_AL_PER_ADV_START_ADV_DATA_SET; } break;
                    case GAF_AL_PER_ADV_START_ADV_DATA_SET:    { state =  GAF_AL_PER_ADV_START_PER_DATA_SET; } break;
                    case GAF_AL_PER_ADV_START_PER_DATA_SET:    { state =  GAF_AL_PER_ADV_START_ENABLE;       } break;
                    case GAF_AL_PER_ADV_START_ENABLE:
                    case GAF_AL_PER_ADV_START_ERROR:           { finished = true;                            } break;
                    // unexpected state
                    default: { ASSERT_ERR(0); } break;
                }
                SETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, state);

                if(!finished)
                {
                    status = gaf_al_act_proc_cmd_send(act_lid);
                }
            } break;
            // unexpected state
            default: { ASSERT_ERR(0); } break;
        }
    }

    // check if procedure is over
    if((status != GAF_ERR_NO_ERROR) || finished)
    {
        // stop procedure
        gaf_al_act_proc_stop(act_lid);
        status = (p_act->err_status != GAF_ERR_NO_ERROR) ? p_act->err_status : status;

        // if procedure succeed
        if(status == GAF_ERR_NO_ERROR)
        {
            SETF(p_act->hdr.info_bf, GAF_AL_ACT_STATE, GAF_AL_PER_ADV_ACT_STARTED);
        }

        // release buffer if any present
        while(!co_list_is_empty(&(p_act->data_queue)))
        {
            co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&(p_act->data_queue));
            co_buf_release(p_buf);
        }

        // inform application about status of procedure execution
        p_act->p_cb->cb_start_cmp(act_lid, p_act->dummy, status);
    }
}

/**
 ****************************************************************************************
 * @brief Callback executed to continue procedure execution according to an event transition
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] transition      Procedure Event transition type (@see enum gaf_al_transition_type)
 * @param[in] status          Status of the transition
 ****************************************************************************************
 */
__STATIC void gaf_al_per_adv_stop_cb_continue(uint8_t act_lid, uint8_t transition, uint16_t status)
{
    bool finished = false;
    gaf_al_per_adv_act_t* p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);
    ASSERT_ERR(p_act != NULL);

    if(status != GAF_ERR_NO_ERROR)
    {
        if(p_act->hdr.actv_idx != GAP_INVALID_ACTV_IDX)
        {
            SETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_ADV_STOP_ERROR);
            p_act->err_status = status; // keep error for complete event

            // consider that in such case transition is always GAF_AL_TRANS_GAP_CMP_EVT - ask for new HCI command send
            status = gaf_al_act_proc_cmd_send(act_lid);
        }
    }
    else if(status == GAF_ERR_NO_ERROR)
    {
        switch(transition)
        {
            case GAF_AL_TRANS_PROC_START:
            {
                SETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE,
                        (p_act->err_status == GAF_ERR_NO_ERROR) ? GAF_AL_PER_ADV_STOP_DISABLE : GAF_AL_PER_ADV_STOP_REMOVE);
                // ask for transmission of an HCI command
                status = gaf_al_act_proc_cmd_send(act_lid);
            } break;
            case GAF_AL_TRANS_GAP_CMD_SEND:
            {
                switch(GETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_PER_ADV_STOP_DISABLE:
                    {
                        // Prepare the GAPM_ACTIVITY_STOP_CMD message
                        struct gapm_activity_stop_cmd *p_stop_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_STOP_CMD, TASK_GAPM, TASK_GAF,
                                                                                 gapm_activity_stop_cmd);
                        if(p_stop_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }
                        p_stop_cmd->operation  = GAPM_STOP_ACTIVITY;
                        p_stop_cmd->actv_idx   = p_act->hdr.actv_idx;
                        ke_msg_send(p_stop_cmd);
                    } break;
                    case GAF_AL_PER_ADV_STOP_REMOVE:
                    case GAF_AL_PER_ADV_STOP_ERROR:
                    {
                        // Prepare the GAPM_ACTIVITY_DELETE_CMD message
                        struct gapm_activity_delete_cmd *p_delete_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_DELETE_CMD, TASK_GAPM, TASK_GAF,
                                                                                     gapm_activity_delete_cmd);
                        if(p_delete_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }
                        p_delete_cmd->operation  = GAPM_DELETE_ACTIVITY;
                        p_delete_cmd->actv_idx   = p_act->hdr.actv_idx;
                        ke_msg_send(p_delete_cmd);

                    } break;
                    // unexpected state
                    default: { ASSERT_ERR(0); } break;
                }

                ASSERT_WARN(status == GAF_ERR_NO_ERROR, act_lid, status);

                // then wait for command complete
            } break;
            case GAF_AL_TRANS_GAP_CMP_EVT:
            {
                uint8_t state = 0;
                // Change current procedure state
                switch(GETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_PER_ADV_STOP_DISABLE: { state =  GAF_AL_PER_ADV_STOP_REMOVE; } break;
                    case GAF_AL_PER_ADV_STOP_REMOVE:
                    case GAF_AL_PER_ADV_STOP_ERROR:   { finished = true;                     } break;
                    // unexpected state
                    default: { ASSERT_ERR(0); } break;
                }
                SETF(p_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, state);

                if(!finished)
                {
                    status = gaf_al_act_proc_cmd_send(act_lid);
                }
            } break;
            // unexpected state
            default: { ASSERT_ERR(0); } break;
        }
    }

    // check if procedure is over
    if((status != GAF_ERR_NO_ERROR) || finished)
    {
        // stop procedure
        gaf_al_act_proc_stop(act_lid);
        status = (p_act->err_status != GAF_ERR_NO_ERROR) ? p_act->err_status : status;

        // if procedure succeed
        if(p_act->hdr.actv_idx == GAP_INVALID_ACTV_IDX)
        {
            SETF(p_act->hdr.info_bf, GAF_AL_ACT_STATE, GAF_AL_PER_ADV_ACT_IDLE);
        }

        // inform application about status of procedure execution
        p_act->p_cb->cb_stopped(act_lid, p_act->dummy,  status);
    }
}

/**
 ****************************************************************************************
 * @brief Callback executed to continue procedure execution according to an event transition
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] transition      Procedure Event transition type (@see enum gaf_al_transition_type)
 * @param[in] status          Status of the transition
 ****************************************************************************************
 */
__STATIC void gaf_al_per_adv_data_upd_cb_continue(uint8_t act_lid, uint8_t transition, uint16_t status)
{
    bool finished = false;
    gaf_al_per_adv_act_t* p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);
    ASSERT_ERR(p_act != NULL);

    if(status == GAF_ERR_NO_ERROR)
    {
        switch(transition)
        {
            case GAF_AL_TRANS_PROC_START:
            {
                // ask for transmission of an HCI command
                status = gaf_al_act_proc_cmd_send(act_lid);
            } break;
            case GAF_AL_TRANS_GAP_CMD_SEND:
            {
                // set Advertising data
                status = gaf_al_per_adv_set_adv_data_cmd_send(p_act);
                ASSERT_WARN(status == GAF_ERR_NO_ERROR, act_lid, status);

                // then wait for command complete
            } break;
            case GAF_AL_TRANS_GAP_CMP_EVT:
            {
                finished = true;
            } break;
            // unexpected state
            default: { ASSERT_ERR(0); } break;
        }
    }

    // check if procedure is over
    if((status != GAF_ERR_NO_ERROR) || finished)
    {
        // stop procedure
        gaf_al_act_proc_stop(act_lid);

        // release buffer if any present
        while(!co_list_is_empty(&(p_act->data_queue)))
        {
            co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&(p_act->data_queue));
            co_buf_release(p_buf);
        }

        // inform application about status of procedure execution
        p_act->p_cb->cb_data_upd_cmp(act_lid, p_act->dummy, status);

        // an activity stop has been detected, perform internally a stop activity
        if(p_act->err_status != GAF_ERR_NO_ERROR)
        {
            gaf_al_act_proc_start(act_lid, gaf_al_per_adv_stop_cb_continue);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Detection of activity stopped
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] reason          Reason of activity stop
 ****************************************************************************************
 */
void gaf_al_per_adv_stopped_ind_handler(uint8_t act_lid, uint16_t reason)
{
    // retrieve activity environment
    gaf_al_per_adv_act_t* p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);

    // check if a procedure is on-going
    if(GETB(p_act->hdr.info_bf, GAF_AL_ACT_PROC_BUSY))
    {
        // not in stop procedure
        if(p_act->hdr.cb_continue != gaf_al_per_adv_stop_cb_continue)
        {
            // store activity stop reason in error status
            p_act->err_status = reason;
        }
    }
    else
    {
        // Start Periodic ADV stop procedure to delete activity
        p_act->err_status = reason;
        gaf_al_act_proc_start(act_lid, gaf_al_per_adv_stop_cb_continue);
    }
}
/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */


uint16_t gaf_al_per_adv_create(uint16_t dummy, const gaf_al_per_adv_param_t* p_per_adv_params,
                               const gaf_al_per_adv_cb_t* p_cb, uint8_t* p_act_lid)
{
    uint16_t status;

    do
    {
        gaf_al_per_adv_act_t* p_act;
        uint8_t act_lid;

        // sanity check
        if(   (p_per_adv_params == NULL) || (p_cb == NULL) || (p_act_lid == NULL)
           || (p_cb->cb_data_upd_cmp == NULL) || (p_cb->cb_start_cmp == NULL) || (p_cb->cb_stopped == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // TODO check advertising parameters?

        // create activity
        status = gaf_al_act_create(GAF_AL_ACT_PER_ADV, sizeof(gaf_al_per_adv_act_t), &act_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);
        ASSERT_ERR(p_act != NULL);

        // initialize structure
        p_act->p_cb           = p_cb;
        p_act->per_adv_params = *p_per_adv_params;
        p_act->dummy          = dummy;

        *p_act_lid = act_lid;
    } while(0);

    return (status);
}

uint16_t gaf_al_per_adv_start(uint8_t act_lid, co_buf_t* p_adv_data, co_buf_t* p_per_adv_data)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        gaf_al_per_adv_buf_metadata_t* p_meta;
        // retrieve activity environment
        gaf_al_per_adv_act_t* p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);
        if(p_act == NULL) break;

        // check if a procedure is on-going
        if(GETB(p_act->hdr.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in idle mode
        if(GETF(p_act->hdr.info_bf, GAF_AL_ACT_STATE) != GAF_AL_PER_ADV_ACT_IDLE) break;

        // sanity check
        if((p_adv_data == NULL) || (p_per_adv_data == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // prepare advertising data buffers
        p_meta = (gaf_al_per_adv_buf_metadata_t*) co_buf_metadata(p_adv_data);
        p_meta->adv_data = true;
        co_list_push_back(&(p_act->data_queue), &(p_adv_data->hdr));
        co_buf_acquire(p_adv_data);

        p_meta = (gaf_al_per_adv_buf_metadata_t*)co_buf_metadata(p_per_adv_data);
        p_meta->adv_data = false;
        co_list_push_back(&(p_act->data_queue), &(p_per_adv_data->hdr));
        co_buf_acquire(p_per_adv_data);

        // Start Periodic ADV start procedure
        p_act->err_status = GAF_ERR_NO_ERROR;
        status = gaf_al_act_proc_start(act_lid, gaf_al_per_adv_start_cb_continue);
    } while(0);

    return (status);
}


uint16_t gaf_al_per_adv_data_upd(uint8_t act_lid, uint8_t data_type, co_buf_t* p_data)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        gaf_al_per_adv_buf_metadata_t* p_meta;
        // retrieve activity environment
        gaf_al_per_adv_act_t* p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);
        if(p_act == NULL) break;

        // check if a procedure is on-going
        if(GETB(p_act->hdr.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in active mode
        if(GETF(p_act->hdr.info_bf, GAF_AL_ACT_STATE) != GAF_AL_PER_ADV_ACT_STARTED) break;

        // sanity check
        if((data_type > GAF_AL_ADV_DATA_PER_ADV) || (p_data == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // prepare advertising data buffer
        p_meta = (gaf_al_per_adv_buf_metadata_t*) co_buf_metadata(p_data);
        p_meta->adv_data = (data_type == GAF_AL_ADV_DATA_ADV);
        co_list_push_back(&(p_act->data_queue), &(p_data->hdr));
        co_buf_acquire(p_data);

        // Start ADV data update procedure
        p_act->err_status = GAF_ERR_NO_ERROR;
        status = gaf_al_act_proc_start(act_lid, gaf_al_per_adv_data_upd_cb_continue);
    } while(0);

    return (status);

}

uint16_t gaf_al_per_adv_stop(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // retrieve activity environment
        gaf_al_per_adv_act_t* p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);
        if(p_act == NULL) break;

        // check if a procedure is on-going
        if(GETB(p_act->hdr.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in idle mode
        if(GETF(p_act->hdr.info_bf, GAF_AL_ACT_STATE) != GAF_AL_PER_ADV_ACT_STARTED) break;

        // Start Periodic ADV stop procedure
        p_act->err_status = GAF_ERR_NO_ERROR;
        status = gaf_al_act_proc_start(act_lid, gaf_al_per_adv_stop_cb_continue);
    } while(0);


    return (status);
}


uint16_t gaf_al_per_adv_remove(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // retrieve activity environment
        gaf_al_per_adv_act_t* p_act = (gaf_al_per_adv_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);
        if(p_act == NULL) break;

        // check if a procedure is on-going
        if(GETB(p_act->hdr.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in idle mode
        if(GETF(p_act->hdr.info_bf, GAF_AL_ACT_STATE) != GAF_AL_PER_ADV_ACT_IDLE) break;

        // remove activity
        status = gaf_al_act_remove(act_lid);
    } while(0);

    return (status);
}

uint16_t gaf_al_per_adv_get_addr(uint8_t act_lid, uint8_t** pp_addr, uint8_t* p_addr_type, uint8_t* p_adv_sid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // Pointer to Activity information structure
        gaf_al_per_adv_act_t* p_act_info = (gaf_al_per_adv_act_t*)gaf_al_act_get(act_lid, GAF_AL_ACT_PER_ADV);

        if (p_act_info == NULL)
        {
            break;
        }

        *p_addr_type = p_act_info->per_adv_params.own_addr_type;
        *p_adv_sid = p_act_info->per_adv_params.adv_sid;
        *pp_addr = (uint8_t*)gapm_adv_get_addr(act_lid);
        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

#endif // (GAF_AL_PER_ADV)

/// @} GAF_AL
