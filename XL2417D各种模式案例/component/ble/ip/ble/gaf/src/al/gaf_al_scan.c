/**
 ****************************************************************************************
 *
 * @file gaf_al_scan.c
 *
 * @brief Generic Audio Framework Adaptation layer - Scan activity control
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
#include "gaf_cfg.h"      // GAF Configuration

#if (GAF_AL_SCAN)
#include "gaf_al_int.h" // GAF adaptation layer internals
#include "co_utils.h"   // Bit field usage
#include "co_djob.h"    // run function in background
#include "co_time.h"    // timer programation
#include "gapm_msg.h"   // GAP Message API
#include "ke_mem.h"     // environment allocation
#include "ke_msg.h"     // Message API

#include <string.h>     // memset/memcpy

/*
 * DEFINES
 ****************************************************************************************
 */

/// minimum interval or window duration in slots (2.5ms)
#define GAF_AL_SCAN_MIN_DUR         (4)
/// A minimum of 10 milliseconds is used to program timer
#define GAF_AL_SCAN_TIMEOUT_MS_MIN  (10)

/// Scan configuration bit field
enum gaf_al_scan_cfg_bf
{
    /// Scan type (@see enum gapm_scan_type)
    GAF_AL_SCAN_TYPE_MASK            = 0x0007,
    GAF_AL_SCAN_TYPE_LSB             = 0,
    /// Scan AD pattern size  (0 - disable, max GAF_AL_SCAN_PATTERN_SIZE_MAX)
    GAF_AL_SCAN_AD_PATTERN_SIZE_MASK = 0x0038,
    GAF_AL_SCAN_AD_PATTERN_SIZE_LSB  = 3,
    /// Does not trigger any report when receiving advertising data
    /// Useful for periodic ADV synchronization
    GAF_AL_SCAN_NO_REPORT_BIT        = 0x0040,
    GAF_AL_SCAN_NO_REPORT_POS        = 6,
    /// If possible enable duplicate pattern
    GAF_AL_SCAN_DUPLICATE_FILTER_BIT = 0x0080,
    GAF_AL_SCAN_DUPLICATE_FILTER_POS = 7,
    /// 1M scan parameter meaningful
    GAF_AL_SCAN_1M_PHY_ENABLE_BIT    = 0x0100,
    GAF_AL_SCAN_1M_PHY_ENABLE_POS    = 8,
    /// LE-Coded scan parameter meaningful
    GAF_AL_SCAN_LE_CODED_ENABLE_BIT  = 0x0200,
    GAF_AL_SCAN_LE_CODED_ENABLE_POS  = 9,
    /// Timeout enabled (if true expire_time parameter is meaningful)
    GAF_AL_SCAN_TIMEOUT_ENABLE_BIT   = 0x0400,
    GAF_AL_SCAN_TIMEOUT_ENABLE_POS   = 10,
};

/// Scan delay function program type
enum gaf_al_scan_delay_state
{
    /// Nothing programmed
    GAF_AL_SCAN_DELAY_NONE,
    /// Delayed Job programmed
    GAF_AL_SCAN_DELAY_JOB,
    /// Delayed Timer programmed
    GAF_AL_SCAN_DELAY_TIMER,
};

/// Activity state
enum gaf_al_scan_act_state
{
    /// Activity is in Idle state
    GAF_AL_SCAN_ACT_IDLE,
    /// Scan is started and active.
    GAF_AL_SCAN_ACT_STARTED,
};


/// Scan start procedure state
enum gaf_al_per_adv_start_proc_state
{
    /// Ask for creation of Scan activity at GAP level
    GAF_AL_SCAN_START_ACTIVITY_CREATE,
    /// Enable Scanning
    GAF_AL_SCAN_START_ENABLE,
    /// An error occurs, return in IDLE state
    GAF_AL_SCAN_START_ERROR,
};

/// Scan stop procedure state
enum gaf_al_scan_stop_proc_state
{
    /// Disable Scan
    GAF_AL_SCAN_STOP_DISABLE,
    /// Remove GAP activity
    GAF_AL_SCAN_STOP_REMOVE,
    /// An error occurs, return in IDLE state
    GAF_AL_SCAN_STOP_ERROR,
};


/*
 * MACROS
 ****************************************************************************************
 */

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Activity environment structure
typedef struct gaf_al_scan_act
{
    /// Activity Header
    gaf_al_scan_act_hdr_t      hdr;
//    /// Activity owner callback set
//    const gaf_al_scan_cb_t*    p_cb;
    /// Advertising Filter pattern
    uint8_t                    pattern[GAF_AL_SCAN_PATTERN_SIZE_MAX];
} gaf_al_scan_act_t;


/// Activity environment structure for scan manager
typedef struct gaf_al_scan_mgr_act
{
    /// Activity Header
    gaf_al_act_hdr_t           hdr;
    /// delay a function in background, immediately or after a certain time
    union gaf_al_scan_mgr_delay
    {
        /// Timer to stop Scan activities if timeout
        co_time_timer_t        timer;
        /// Delayed job for scan update in background
        co_djob_t              job;
    } delay;
    /// Bit field of scanning activities
    uint32_t                   act_lids_bf;
    /// Bit field of scanning activities which are started
    uint32_t                   started_act_lids_bf;
    /// Bit field of scanning activities waiting to be started (equivalent to busy state)
    uint32_t                   wait_start_act_lids_bf;
    /// If procedure fails, keep error status to return it to upper layer
    uint16_t                   err_status;
    /// Delayed function programmed (@see enum gaf_al_scan_delay_state)
    uint8_t                    delay_state;
} gaf_al_scan_mgr_act_t;

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

__STATIC void gaf_al_scan_djob_handler(gaf_al_scan_mgr_act_t* p_mgr_act);

/**
 ****************************************************************************************
 * @brief If scan activity not busy call the background task to check what to do next
 *
 * @param[in]  p_mgr_act       Pointer to scan manager activity environment
 ****************************************************************************************
 */
__STATIC void gaf_al_scan_djob_prog(gaf_al_scan_mgr_act_t* p_mgr_act)
{
    if(!GETB(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_BUSY))
    {
        switch(p_mgr_act->delay_state)
        {
            case GAF_AL_SCAN_DELAY_TIMER:
            {
                co_time_timer_stop(&(p_mgr_act->delay.timer));
            }
            // no break
            case GAF_AL_SCAN_DELAY_NONE:
            {
                co_djob_prepare(&(p_mgr_act->delay.job), (co_djob_cb)gaf_al_scan_djob_handler, p_mgr_act);
                p_mgr_act->delay_state = GAF_AL_SCAN_DELAY_JOB;
                co_djob_reg(&(p_mgr_act->delay.job));
            } break;
            default: { /* Nothing to do */ } break;
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when timer expires to stop some scan activities
 *
 * @param[in]  p_mgr_act       Pointer to scan manager activity environment
 ****************************************************************************************
 */
__STATIC void gaf_al_scan_timeout_handler(gaf_al_scan_mgr_act_t* p_mgr_act)
{
    p_mgr_act->delay_state = GAF_AL_SCAN_DELAY_NONE;

    uint32_t cur_time = co_time_get().ms_lsb;
    uint32_t act_lids_bf = p_mgr_act->started_act_lids_bf;
    while(act_lids_bf != 0)
    {
        gaf_al_scan_act_hdr_t* p_scan_act;
        uint8_t act_lid = co_ctz(act_lids_bf);
        uint32_t act_lid_bit = CO_BIT(act_lid);
        act_lids_bf &= ~act_lid_bit;
        p_scan_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);

        if(GETB(p_scan_act->cfg_bf, GAF_AL_SCAN_TIMEOUT_ENABLE))
        {
            int32_t delta_time = (int32_t) (p_scan_act->expire_time - cur_time);
            if(delta_time < GAF_AL_SCAN_TIMEOUT_MS_MIN)
            {
                // mark activity Idle
                p_mgr_act->started_act_lids_bf   &= ~act_lid_bit;
                // inform that scan is stopped
                p_scan_act->p_cb->cb_stopped(act_lid, p_scan_act->dummy, GAP_ERR_TIMEOUT);
            }
        }
    }

    // check what to do then
    gaf_al_scan_djob_prog(p_mgr_act);
}


/**
 ****************************************************************************************
 * @brief Compute scan duty cycle according to scan parameters
 *
 * @param[in] p_params   Pointer to scan parameters
 *
 * @return Duty cycle in (2^15 steps)
 ****************************************************************************************
 */
__STATIC uint32_t gaf_al_scan_duty_cycle_compute(gaf_al_scan_param_t* p_params)
{
    // multiply interval and window to have better duty cycle granularity
    uint32_t interval   = p_params->interval_slot;
    uint32_t window     = (p_params->window_slot << 15);
    uint32_t duty_cycle = window / interval;

    return (duty_cycle);
}

/**
 ****************************************************************************************
 * @brief Inform upper layer that scan procedure is over (either scan stop event or scan start completed)
 *
 * @param[in]  p_mgr_act       Pointer to scan manager activity environment
 * @param[in]  scan_start      True for a scan start, False for a scan stop
 * @param[in]  status          Status of procedure execution (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void gaf_al_scan_proc_cmp_send(gaf_al_scan_mgr_act_t* p_mgr_act, bool scan_start, uint16_t status)
{
    uint32_t act_lid_bf = p_mgr_act->act_lids_bf;

    // inform activities waiting that start or stop procedure is over
    while(act_lid_bf != 0)
    {
        gaf_al_scan_act_hdr_t* p_scan_act;
        uint8_t act_lid = co_ctz(act_lid_bf);
        uint32_t act_lid_bit = CO_BIT(act_lid);
        act_lid_bf &= ~act_lid_bit;
        p_scan_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);

        if(scan_start && ((p_mgr_act->wait_start_act_lids_bf & act_lid_bit) != 0))
        {
            if(status == GAF_ERR_NO_ERROR)
            {
                p_mgr_act->started_act_lids_bf |= act_lid_bit;
            }

            p_mgr_act->wait_start_act_lids_bf &= ~act_lid_bit;

            p_scan_act->p_cb->cb_start_cmp(act_lid, p_scan_act->dummy, status);
        }
        else if(   (!scan_start || (status == GAF_ERR_NO_ERROR))
                && ((p_mgr_act->started_act_lids_bf & act_lid_bit) != 0))
        {
            // mark activity Idle
            p_mgr_act->started_act_lids_bf   &= ~act_lid_bit;

            // inform that scan is stopped
            p_scan_act->p_cb->cb_stopped(act_lid, p_scan_act->dummy, status);
        }
    }

    // program a djob to check what to do
    gaf_al_scan_djob_prog(p_mgr_act);
}

/**
 ****************************************************************************************
 * @brief Function used to compute scan parameters according to activities which request scan to be executed
 *
 * @param[in]  p_mgr_act       Pointer to scan manager activity environment
 * @param[out] p_param_1m      Pointer to 1M PHY scan parameters computed that will be returned
 * @param[out] p_param_coded   Pointer to LE Coded scan parameters computed that will be returned
 ****************************************************************************************
 */
__STATIC void gaf_al_scan_param_compute(gaf_al_scan_mgr_act_t* p_mgr_act, gaf_al_scan_param_t* p_param_1m,
                                        gaf_al_scan_param_t* p_param_coded)
{
    gaf_al_scan_param_t param_1m    = {0 , 0};
    gaf_al_scan_param_t param_coded = {0 , 0};
    uint32_t duty_cycle_1m          = 0;
    uint32_t duty_cycle_coded       = 0;
    uint8_t  nb_support_1m          = 0;
    uint8_t  nb_support_coded       = 0;

    uint32_t scan_started_act_lid_bf = p_mgr_act->started_act_lids_bf | p_mgr_act->wait_start_act_lids_bf;

    // inform activities waiting for start that scan start succeed
    while(scan_started_act_lid_bf != 0)
    {
        gaf_al_scan_act_hdr_t* p_scan_act;
        uint8_t scan_act_lid = co_ctz(scan_started_act_lid_bf);
        scan_started_act_lid_bf &= ~CO_BIT(scan_act_lid);
        p_scan_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(scan_act_lid, GAF_AL_ACT_SCAN);

        if(GETB(p_scan_act->cfg_bf, GAF_AL_SCAN_1M_PHY_ENABLE))
        {
            uint32_t duty_cycle = gaf_al_scan_duty_cycle_compute(&(p_scan_act->param_1m));
            if(nb_support_1m == 0)
            {
                duty_cycle_1m = duty_cycle;
                param_1m      = p_scan_act->param_1m;
            }
            else
            {
                // try as much as possible to keep duty cycle
                if(duty_cycle > duty_cycle_1m)
                {
                    duty_cycle_1m = duty_cycle;
                }
                // keep shortest interval
                if(p_scan_act->param_1m.interval_slot < param_1m.interval_slot)
                {
                    param_1m = p_scan_act->param_1m;
                }
            }
            nb_support_1m++;
        }

        if(GETB(p_scan_act->cfg_bf, GAF_AL_SCAN_LE_CODED_ENABLE))
        {
            uint32_t duty_cycle = gaf_al_scan_duty_cycle_compute(&(p_scan_act->param_coded));
            if(nb_support_coded == 0)
            {
                duty_cycle_coded = duty_cycle;
                param_coded      = p_scan_act->param_coded;
            }
            else
            {
                // try as much as possible to keep duty cycle
                if(duty_cycle > duty_cycle_coded)
                {
                    duty_cycle_coded = duty_cycle;
                }
                // keep shortest interval
                if(p_scan_act->param_coded.interval_slot < param_coded.interval_slot)
                {
                    param_coded = p_scan_act->param_coded;
                }
            }
            nb_support_coded++;
        }
    }

    // update window if more than one activity present
    if(nb_support_1m > 1)
    {
        uint32_t window = param_1m.interval_slot * duty_cycle_1m;
        param_1m.window_slot = (uint16_t) (window >> 15);
    }

    // update window if more than one activity present
    if(nb_support_coded > 1)
    {
        uint32_t window = param_coded.interval_slot * duty_cycle_coded;
        param_coded.window_slot = (uint16_t) (window >> 15);
    }

    // return parameters
    *p_param_1m    = param_1m ;
    *p_param_coded = param_coded;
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
__STATIC void gaf_al_scan_start_cb_continue(uint8_t act_lid, uint8_t transition, uint16_t status)
{
    bool finished = false;
    gaf_al_scan_mgr_act_t* p_mgr_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN_MGR);
    ASSERT_ERR(p_mgr_act != NULL);

    if(status != GAF_ERR_NO_ERROR)
    {
        if(p_mgr_act->hdr.actv_idx != GAP_INVALID_ACTV_IDX)
        {
            SETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_SCAN_START_ERROR);
            p_mgr_act->err_status = status; // keep error for complete event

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
                SETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_SCAN_START_ACTIVITY_CREATE);
                // ask for transmission of an HCI command
                status = gaf_al_act_proc_cmd_send(act_lid);
            } break;
            case GAF_AL_TRANS_GAP_CMD_SEND:
            {
                switch(GETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_SCAN_START_ACTIVITY_CREATE:
                    {
                        // Prepare the GAPM_ACTIVITY_CREATE_CMD message
                        struct gapm_activity_create_cmd *p_create_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_CREATE_CMD, TASK_GAPM,
                                                                                     TASK_GAF, gapm_activity_create_cmd);
                        if(p_create_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }

                        p_create_cmd->operation          = GAPM_CREATE_SCAN_ACTIVITY;
                        p_create_cmd->own_addr_type      = GAPM_STATIC_ADDR; // TODO choose address type

                        ke_msg_send(p_create_cmd);
                    } break;

                    case GAF_AL_SCAN_START_ENABLE:
                    {
                        gaf_al_scan_param_t param_1m;
                        gaf_al_scan_param_t param_coded;

                        // Prepare the GAPM_ACTIVITY_START_CMD message
                        struct gapm_activity_start_cmd *p_start_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_START_CMD, TASK_GAPM, TASK_GAF,
                                                                                   gapm_activity_start_cmd);
                        if(p_start_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }

                        // compute scan paramteters
                        gaf_al_scan_param_compute(p_mgr_act, &(param_1m), &(param_coded));

                        p_start_cmd->operation                                      = GAPM_START_ACTIVITY;
                        p_start_cmd->actv_idx                                       = p_mgr_act->hdr.actv_idx;
                        p_start_cmd->u_param.scan_param.type                        = GAPM_SCAN_TYPE_OBSERVER; // TODO choose according to other scan parameters
                        p_start_cmd->u_param.scan_param.prop                        = 0;
                        p_start_cmd->u_param.scan_param.dup_filt_pol                = GAPM_DUP_FILT_EN;
                        p_start_cmd->u_param.scan_param.rsvd                        = 0;
                        p_start_cmd->u_param.scan_param.scan_param_1m.scan_intv     = param_1m.interval_slot;
                        p_start_cmd->u_param.scan_param.scan_param_1m.scan_wd       = param_1m.window_slot;
                        p_start_cmd->u_param.scan_param.scan_param_coded.scan_intv  = param_coded.interval_slot;
                        p_start_cmd->u_param.scan_param.scan_param_coded.scan_wd    = param_coded.window_slot;
                        p_start_cmd->u_param.scan_param.duration                    = 0; // timeout handled by GAF Adaptation layer
                        p_start_cmd->u_param.scan_param.period                      = 0; // TODO choose a period

                        SETB(p_start_cmd->u_param.scan_param.prop, GAPM_SCAN_PROP_PHY_1M,    (param_1m.interval_slot != 0));
                        SETB(p_start_cmd->u_param.scan_param.prop, GAPM_SCAN_PROP_PHY_CODED, (param_coded.interval_slot != 0));
                        // TODO Check for other properties

                        ke_msg_send(p_start_cmd);
                    } break;

                    case GAF_AL_SCAN_START_ERROR:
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
                        p_delete_cmd->actv_idx   = p_mgr_act->hdr.actv_idx;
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
                switch(GETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_SCAN_START_ACTIVITY_CREATE: { state =  GAF_AL_SCAN_START_ENABLE; } break;
                    case GAF_AL_SCAN_START_ENABLE:
                    case GAF_AL_SCAN_START_ERROR:           { finished = true;                   } break;
                    // unexpected state
                    default: { ASSERT_ERR(0); } break;
                }
                SETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, state);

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
        status = (p_mgr_act->err_status != GAF_ERR_NO_ERROR) ? p_mgr_act->err_status : status;

        // if procedure succeed
        if(status == GAF_ERR_NO_ERROR)
        {
            SETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_STATE, GAF_AL_SCAN_ACT_STARTED);
        }

        // inform scan activity of scan start procedure ended
        gaf_al_scan_proc_cmp_send(p_mgr_act, true, status);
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
__STATIC void gaf_al_scan_stop_cb_continue(uint8_t act_lid, uint8_t transition, uint16_t status)
{
    bool finished = false;
    gaf_al_scan_mgr_act_t* p_mgr_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN_MGR);
    ASSERT_ERR(p_mgr_act != NULL);


    if(status != GAF_ERR_NO_ERROR)
    {
        if(p_mgr_act->hdr.actv_idx != GAP_INVALID_ACTV_IDX)
        {
            SETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_SCAN_STOP_ERROR);
            p_mgr_act->err_status = status; // keep error for complete event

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
                SETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE,
                        (p_mgr_act->err_status == GAF_ERR_NO_ERROR) ? GAF_AL_SCAN_STOP_DISABLE : GAF_AL_SCAN_STOP_REMOVE);
                // ask for transmission of an HCI command
                status = gaf_al_act_proc_cmd_send(act_lid);
            } break;
            case GAF_AL_TRANS_GAP_CMD_SEND:
            {
                switch(GETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_SCAN_STOP_DISABLE:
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
                        p_stop_cmd->actv_idx   = p_mgr_act->hdr.actv_idx;
                        ke_msg_send(p_stop_cmd);
                    } break;
                    case GAF_AL_SCAN_STOP_REMOVE:
                    case GAF_AL_SCAN_STOP_ERROR:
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
                        p_delete_cmd->actv_idx   = p_mgr_act->hdr.actv_idx;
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
                switch(GETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_SCAN_STOP_DISABLE: { state =  GAF_AL_SCAN_STOP_REMOVE; } break;
                    case GAF_AL_SCAN_STOP_REMOVE:
                    case GAF_AL_SCAN_STOP_ERROR:   { finished = true;                  } break;
                    // unexpected state
                    default: { ASSERT_ERR(0); } break;
                }
                SETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_PROC_STATE, state);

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
        status = (p_mgr_act->err_status != GAF_ERR_NO_ERROR) ? p_mgr_act->err_status : status;

        // if procedure succeed
        if(p_mgr_act->hdr.actv_idx == GAP_INVALID_ACTV_IDX)
        {
            SETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_STATE, GAF_AL_SCAN_ACT_IDLE);
        }

        // inform scan activity of scan stop procedure ended
        gaf_al_scan_proc_cmp_send(p_mgr_act, false, status);
    }
}

/**
 ****************************************************************************************
 * @brief Job function to called into a background context
 *
 * @param[in]  p_mgr_act       Pointer to scan manager activity environment
 ****************************************************************************************
 */
__STATIC void gaf_al_scan_djob_handler(gaf_al_scan_mgr_act_t* p_mgr_act)
{
    p_mgr_act->delay_state = GAF_AL_SCAN_DELAY_NONE;

    do
    {
        uint32_t act_lids_bf;

        // check if activities wait scan to be started
        if(p_mgr_act->wait_start_act_lids_bf != 0)
        {
            // Scan is disabled, start it
            if(GETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_STATE) == GAF_AL_SCAN_ACT_IDLE)
            {
                // Start scan start procedure
                p_mgr_act->err_status = GAF_ERR_NO_ERROR;
                gaf_al_act_proc_start(GAF_AL_SCAN_MGR_ACT_LID, gaf_al_scan_start_cb_continue);
                break;
            }
            // Scan is enabled, inform upper layer that scan is properly started
            else
            {
                act_lids_bf = p_mgr_act->wait_start_act_lids_bf;
                while(act_lids_bf != 0)
                {
                    gaf_al_scan_act_hdr_t* p_scan_act;
                    uint8_t act_lid = co_ctz(act_lids_bf);
                    uint32_t act_lid_bit = CO_BIT(act_lid);
                    act_lids_bf &= ~act_lid_bit;
                    // Mark procedure completed
                    p_mgr_act->started_act_lids_bf    |=  act_lid_bit;
                    p_mgr_act->wait_start_act_lids_bf &= ~act_lid_bit;
                    p_scan_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);
                    p_scan_act->p_cb->cb_start_cmp(act_lid, p_scan_act->dummy, GAF_ERR_NO_ERROR);
                }
            }
        }

        // if scan is active
        if(GETF(p_mgr_act->hdr.info_bf, GAF_AL_ACT_STATE) == GAF_AL_SCAN_ACT_STARTED)
        {
            // Stop scan start procedure if no activity needs it
            if(p_mgr_act->started_act_lids_bf == 0)
            {
                p_mgr_act->err_status = GAF_ERR_NO_ERROR;
                gaf_al_act_proc_start(GAF_AL_SCAN_MGR_ACT_LID, gaf_al_scan_stop_cb_continue);
                break;
            }
            // Start timeout if required
            else
            {
                bool timeout = false;
                uint32_t cur_time = co_time_get().ms_lsb;
                int32_t  min_delta_time = 0x10000; // delta time cannot be greater than 2^16

                act_lids_bf = p_mgr_act->started_act_lids_bf;
                while(act_lids_bf != 0)
                {
                    gaf_al_scan_act_hdr_t* p_scan_act;
                    uint8_t act_lid = co_ctz(act_lids_bf);
                    uint32_t act_lid_bit = CO_BIT(act_lid);
                    act_lids_bf &= ~act_lid_bit;
                    p_scan_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);

                    if(GETB(p_scan_act->cfg_bf, GAF_AL_SCAN_TIMEOUT_ENABLE))
                    {
                        int32_t delta_time = (int32_t) (p_scan_act->expire_time - cur_time);
                        timeout = true;
                        if(delta_time < min_delta_time)
                        {
                            min_delta_time = delta_time;
                        }
                    }
                }

                // program timer
                if(timeout)
                {
                    if(min_delta_time < GAF_AL_SCAN_TIMEOUT_MS_MIN)
                    {
                        min_delta_time = GAF_AL_SCAN_TIMEOUT_MS_MIN;
                    }

                    p_mgr_act->delay_state = GAF_AL_SCAN_DELAY_TIMER;
                    co_time_timer_init(&(p_mgr_act->delay.timer), (co_time_timer_cb) gaf_al_scan_timeout_handler, p_mgr_act);
                    co_time_timer_set(&(p_mgr_act->delay.timer), min_delta_time);
                    break;
                }
            }
        }


        // check if scan manager activity can be removed
        if(p_mgr_act->act_lids_bf == 0)
        {
            gaf_al_act_remove(GAF_AL_SCAN_MGR_ACT_LID);
            break;
        }
    } while(0);
}


/**
 ****************************************************************************************
 * @brief Check if a pattern is present in advertising data
 *
 * @param[in]  p_report       Advertising report
 * @param[in]  pattern_size   Pattern size
 * @param[in]  p_pattern      Pointer to data pattern
 *
 * @return True if pattern is present in advertising report, false otherwise
 ****************************************************************************************
 */
bool gaf_al_scan_data_pattern_check(co_buf_t* p_report, uint8_t pattern_size, const uint8_t* p_pattern)
{
    bool match = true;
    if(pattern_size > 0)
    {
        uint8_t* p_data = co_buf_data(p_report);
        uint16_t remain_len = co_buf_data_len(p_report);

        match = false;

        // check if pattern is present in advertising report
        while(remain_len > 0)
        {
            uint8_t ad_len = p_data[0];
            p_data     += 1;
            remain_len -= 1;

            // error in report - exit
            if(ad_len > remain_len) break;

            // check if pattern is ok
            if((ad_len >= pattern_size) && (memcmp(p_pattern, p_data, pattern_size) == 0))
            {
                match = true;
                break;
            }

            // update cursor
            p_data     += ad_len;
            remain_len -= ad_len;
        }
    }

    return (match);
}

/*
 * INTERNAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */


/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

uint16_t gaf_al_scan_create(uint16_t dummy, uint8_t type, uint8_t pattern_size, const uint8_t* p_pattern,
                            const gaf_al_scan_param_t* p_1m_param, const gaf_al_scan_param_t* p_coded_param,
                            const gaf_al_scan_cb_t* p_cb, uint8_t* p_act_lid)
{
    return (gaf_al_scan_create_int(dummy, type, pattern_size,  p_pattern, p_1m_param, p_coded_param,
                                   p_cb, sizeof(gaf_al_scan_act_t), p_act_lid));
}

uint16_t gaf_al_scan_create_int(uint16_t dummy, uint8_t type, uint8_t pattern_size, const uint8_t* p_pattern,
                            const gaf_al_scan_param_t* p_1m_param, const gaf_al_scan_param_t* p_coded_param,
                            const gaf_al_scan_cb_t* p_cb, uint16_t env_size, uint8_t* p_act_lid)
{
    uint16_t status;

    do
    {
        gaf_al_scan_act_t* p_act;
        gaf_al_scan_mgr_act_t* p_mgr_act;
        uint8_t act_lid;

        // sanity check
        if(   ((p_1m_param == NULL) && (p_coded_param == NULL)) || (p_cb == NULL) || (p_act_lid == NULL)
           || (p_cb->cb_report == NULL) || (p_cb->cb_start_cmp == NULL) || (p_cb->cb_stopped == NULL)
           || (pattern_size > GAF_AL_SCAN_PATTERN_SIZE_MAX) || ((pattern_size > 0) && (p_pattern == NULL)))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Parameter sanity check
        if(p_1m_param  != NULL)
        {
            if(   (p_1m_param->window_slot > p_1m_param->interval_slot) ||  (p_1m_param->window_slot < GAF_AL_SCAN_MIN_DUR)
               ||  (p_1m_param->interval_slot < GAF_AL_SCAN_MIN_DUR))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }
        if(p_coded_param  != NULL)
        {
            if(   (p_coded_param->window_slot > p_coded_param->interval_slot) ||  (p_coded_param->window_slot < GAF_AL_SCAN_MIN_DUR)
               ||  (p_coded_param->interval_slot < GAF_AL_SCAN_MIN_DUR))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }

        // retrieve scan manager activity
        p_mgr_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(GAF_AL_SCAN_MGR_ACT_LID, GAF_AL_ACT_SCAN_MGR);
        if(p_mgr_act == NULL)
        {
            // Create manager activity structure
            status = gaf_al_act_create(GAF_AL_ACT_SCAN_MGR, sizeof(gaf_al_scan_mgr_act_t), &act_lid);
            if(status != GAF_ERR_NO_ERROR) break;
            ASSERT_ERR(act_lid == GAF_AL_SCAN_MGR_ACT_LID);
            p_mgr_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(GAF_AL_SCAN_MGR_ACT_LID, GAF_AL_ACT_SCAN_MGR);
            ASSERT_ERR(p_mgr_act != NULL);
        }

        // create activity
        status = gaf_al_act_create(GAF_AL_ACT_SCAN, env_size, &act_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        p_act = (gaf_al_scan_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);
        ASSERT_ERR(p_act != NULL);

        // initialize structure
        p_act->hdr.p_cb       = p_cb;
        p_act->hdr.dummy      = dummy;
        if(p_1m_param != NULL)
        {
            p_act->hdr.param_1m = *p_1m_param;
            SETB(p_act->hdr.cfg_bf, GAF_AL_SCAN_1M_PHY_ENABLE, 1);
        }

        if(p_coded_param != NULL)
        {
            p_act->hdr.param_coded = *p_coded_param;
            SETB(p_act->hdr.cfg_bf, GAF_AL_SCAN_LE_CODED_ENABLE, 1);
        }

        SETF(p_act->hdr.cfg_bf, GAF_AL_SCAN_TYPE, type);
        SETF(p_act->hdr.cfg_bf, GAF_AL_SCAN_AD_PATTERN_SIZE, pattern_size);

        memcpy(p_act->pattern, p_pattern, pattern_size);
        p_mgr_act->act_lids_bf |= CO_BIT(act_lid);

        *p_act_lid = act_lid;
    } while(0);

    return (status);
}

uint16_t gaf_al_scan_remove(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        uint32_t act_lid_bit = CO_BIT(act_lid);
        gaf_al_scan_mgr_act_t* p_mgr_act;
        // retrieve activity environment
        gaf_al_scan_act_t* p_act = (gaf_al_scan_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);
        if(p_act == NULL) break;
        p_mgr_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(GAF_AL_SCAN_MGR_ACT_LID, GAF_AL_ACT_SCAN_MGR);
        ASSERT_ERR(p_mgr_act != NULL);

        // check if a procedure is on-going
        if((p_mgr_act->wait_start_act_lids_bf & act_lid_bit) != 0)
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in idle mode
        if((p_mgr_act->started_act_lids_bf & act_lid_bit) != 0) break;

        // mark that activity is no more a scanning one
        p_mgr_act->act_lids_bf &= ~CO_BIT(act_lid);

        // remove activity
        status = gaf_al_act_remove(act_lid);

        // program delay job
        if(p_mgr_act->act_lids_bf == 0)
        {
            gaf_al_scan_djob_prog(p_mgr_act);
        }
    } while(0);

    return (status);
}


uint16_t gaf_al_scan_param_upd(uint8_t act_lid, const gaf_al_scan_param_t* p_1m_param,
                               const gaf_al_scan_param_t* p_coded_param)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // retrieve activity environment
        gaf_al_scan_act_hdr_t* p_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);
        if(p_act == NULL) break;

        // sanity check
        if((p_1m_param == NULL) && (p_coded_param == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Parameter sanity check
        if(p_1m_param  != NULL)
        {
            if(   (p_1m_param->window_slot > p_1m_param->interval_slot) ||  (p_1m_param->window_slot < GAF_AL_SCAN_MIN_DUR)
               ||  (p_1m_param->interval_slot < GAF_AL_SCAN_MIN_DUR))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }
        if(p_coded_param  != NULL)
        {
            if(   (p_coded_param->window_slot > p_coded_param->interval_slot) ||  (p_coded_param->window_slot < GAF_AL_SCAN_MIN_DUR)
               ||  (p_coded_param->interval_slot < GAF_AL_SCAN_MIN_DUR))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }

        // Apply new scan parameters
        if(p_1m_param != NULL)
        {
            p_act->param_1m = *p_1m_param;
            SETB(p_act->cfg_bf, GAF_AL_SCAN_1M_PHY_ENABLE, 1);
        }

        if(p_coded_param != NULL)
        {
            p_act->param_coded = *p_coded_param;
            SETB(p_act->cfg_bf, GAF_AL_SCAN_LE_CODED_ENABLE, 1);
        }

        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}


uint16_t gaf_al_scan_start(uint8_t act_lid, uint16_t timeout_s)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        uint32_t act_lid_bit = CO_BIT(act_lid);
        gaf_al_scan_mgr_act_t* p_mgr_act;
        // retrieve activity environment
        gaf_al_scan_act_hdr_t* p_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);
        if(p_act == NULL) break;
        p_mgr_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(GAF_AL_SCAN_MGR_ACT_LID, GAF_AL_ACT_SCAN_MGR);
        ASSERT_ERR(p_mgr_act != NULL);

        // check if a procedure is on-going
        if((p_mgr_act->wait_start_act_lids_bf & act_lid_bit) != 0)
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in idle mode
        if((p_mgr_act->started_act_lids_bf & act_lid_bit) != 0) break;

        // check if timeout is enabled
        SETB(p_act->cfg_bf, GAF_AL_SCAN_TIMEOUT_ENABLE, timeout_s != 0);
        p_act->expire_time = co_time_get().ms_lsb + ((uint32_t) timeout_s) * 1000;

        // mark that procedure is expected to be started
        p_mgr_act->wait_start_act_lids_bf |= act_lid_bit;

        // if main scan handler is ready to process request
        gaf_al_scan_djob_prog(p_mgr_act);

        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

uint16_t gaf_al_scan_stop(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        uint32_t act_lid_bit = CO_BIT(act_lid);
        gaf_al_scan_mgr_act_t* p_mgr_act;
        // retrieve activity environment
        gaf_al_scan_act_hdr_t* p_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);
        if(p_act == NULL) break;
        p_mgr_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(GAF_AL_SCAN_MGR_ACT_LID, GAF_AL_ACT_SCAN_MGR);
        ASSERT_ERR(p_mgr_act != NULL);

        // check if a procedure is on-going
        if((p_mgr_act->wait_start_act_lids_bf & act_lid_bit) != 0)
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in active mode
        if((p_mgr_act->started_act_lids_bf & act_lid_bit) == 0) break;

        // Mark Scan stopped for this activity
        p_mgr_act->started_act_lids_bf   &= ~act_lid_bit;
        // Inform that procedure succeed
        p_act->p_cb->cb_stopped(act_lid, p_act->dummy, GAF_ERR_NO_ERROR);

        // check what to do at scan manager level
        gaf_al_scan_djob_prog(p_mgr_act);

        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}


uint16_t gaf_al_scan_report_ctrl(uint8_t act_lid, bool enable)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // retrieve activity environment
        gaf_al_scan_act_hdr_t* p_act = (gaf_al_scan_act_hdr_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);
        if(p_act == NULL) break;

        // Mark if report are expected or not for current scan activity
        SETB(p_act->cfg_bf, GAF_AL_SCAN_NO_REPORT, enable == false);

        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

/*
 * GAPM MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Detection of activity stopped
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] reason          Reason of activity stop
 ****************************************************************************************
 */
void gaf_al_scan_stopped_ind_handler(uint8_t act_lid, uint16_t reason)
{
    // retrieve activity environment
    gaf_al_scan_mgr_act_t* p_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN_MGR);

    // check if a procedure is on-going
    if(GETB(p_act->hdr.info_bf, GAF_AL_ACT_PROC_BUSY))
    {
        // not in stop procedure
        if(p_act->hdr.cb_continue != gaf_al_scan_stop_cb_continue)
        {
            // store activity stop reason in error status
            p_act->err_status = reason;
        }
    }
    else
    {
        // Start Periodic ADV stop procedure to delete activity
        p_act->err_status = reason;
        gaf_al_act_proc_start(act_lid, gaf_al_scan_stop_cb_continue);
    }
}

/**
 ****************************************************************************************
 * @brief Reception of an advertising report
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] p_evt           GAPM message that contains the report
 ****************************************************************************************
 */
void gaf_al_scan_adv_report_ind_handler(uint8_t act_lid, const struct gapm_ext_adv_report_ind* p_evt)
{
    // retrieve activity environment
    gaf_al_scan_mgr_act_t* p_mgr_act = (gaf_al_scan_mgr_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN_MGR);
    ASSERT_ERR(p_mgr_act != NULL);

    uint32_t act_lids_bf = p_mgr_act->started_act_lids_bf;
    if(act_lids_bf != 0)
    {
        co_buf_t* p_buf;

        // use a buffer to provide report to upper layer
        if(co_buf_alloc(&p_buf, 0, p_evt->length , 0) == CO_BUF_ERR_NO_ERROR)
        {
            gaf_al_adv_report_metadata_t* p_meta = (gaf_al_adv_report_metadata_t*) co_buf_metadata(p_buf);

            // fill metadata
            p_meta->info            =  p_evt->info;
            p_meta->trans_addr      =  p_evt->trans_addr;
            p_meta->target_addr     =  p_evt->target_addr;
            p_meta->tx_pwr          =  p_evt->tx_pwr;
            p_meta->rssi            =  p_evt->rssi;
            p_meta->phy_prim        =  p_evt->phy_prim;
            p_meta->phy_second      =  p_evt->phy_second;
            p_meta->adv_sid         =  p_evt->adv_sid;
            p_meta->period_adv_intv =  p_evt->period_adv_intv;

            // copy buffer
            memcpy(co_buf_data(p_buf), p_evt->data, p_evt->length);

            while(act_lids_bf != 0)
            {
                gaf_al_scan_act_t* p_scan_act;
                uint8_t act_lid = co_ctz(act_lids_bf);
                uint32_t act_lid_bit = CO_BIT(act_lid);
                act_lids_bf &= ~act_lid_bit;
                p_scan_act = (gaf_al_scan_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_SCAN);

                // check if report can be send to activity
                if(   GETB(p_scan_act->hdr.cfg_bf, GAF_AL_SCAN_NO_REPORT)
                   || ((p_evt->phy_prim == PHY_1MBPS_VALUE) && !GETB(p_scan_act->hdr.cfg_bf, GAF_AL_SCAN_1M_PHY_ENABLE))
                   || ((p_evt->phy_prim == PHY_CODED_VALUE) && !GETB(p_scan_act->hdr.cfg_bf, GAF_AL_SCAN_LE_CODED_ENABLE)))
                {
                    continue;
                }

                // check if pattern pass or not
                if(!gaf_al_scan_data_pattern_check(p_buf, GETF(p_scan_act->hdr.cfg_bf, GAF_AL_SCAN_AD_PATTERN_SIZE),
                                                  p_scan_act->pattern))
                {
                    continue;
                }

                // all patterning rules are ok, send report to upper layer
                p_scan_act->hdr.p_cb->cb_report(act_lid, p_scan_act->hdr.dummy, p_buf);
            }

            co_buf_release(p_buf);
        }
    }
}
#endif // (GAF_AL_SCAN)

/// @} GAF_AL
