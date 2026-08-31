/**
 ****************************************************************************************
 *
 * @file gaf_al_per_sync.c
 *
 * @brief Generic Audio Framework adaptation layer - Periodic Advertising synchronization activity control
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

#if(GAF_AL_PER_SYNC)

#include "gaf_al_int.h" // GAF adaptation layer internals
#include "co_utils.h"   // Bit field usage
#include "co_time.h"    // Timer for PAST
#include "gapm_msg.h"   // GAP Message API
#include "ke_mem.h"     // environment allocation
#include "ke_msg.h"     // Message API
#include <string.h>     // memset/memcpy

/*
 * MACROS
 ****************************************************************************************
 */

/// Activity state
enum gaf_al_per_sync_act_state
{
    /// Activity is in Idle state
    GAF_AL_PER_SYNC_ACT_IDLE,
    /// Periodic sync wait to be establish
    GAF_AL_PER_SYNC_ACT_WAIT_ESTAB,
    /// Periodic sync established
    GAF_AL_PER_SYNC_ACT_ESTAB,
};

/// Periodic sync start procedure state
enum gaf_al_per_adv_sync_proc_state
{
    /// Ask for creation of Periodic ADV activity at GAP level
    GAF_AL_PER_SYNC_START_ACTIVITY_CREATE,
    /// Enable Periodic sync
    GAF_AL_PER_SYNC_START_ENABLE,
    /// An error occurs, return in IDLE state
    GAF_AL_PER_SYNC_START_ERROR,
};

/// Periodic Sync Transfer procedure state
enum gaf_al_per_adv_sync_transfer_proc_state
{
    /// Wait for sending of GAP command
    GAF_AL_PER_SYNC_TRANSFER_WAIT_GAP_CMD,
    /// Wait for GAP complete event
    GAF_AL_PER_SYNC_TRANSFER_WAIT_GAP_CMP_EVT,
    /// An error occurs, return in IDLE state
    GAF_AL_PER_SYNC_TRANSFER_ERROR,
};

/// Periodic advertising stop procedure state
enum gaf_al_per_sync_stop_proc_state
{
    /// Disable Periodic sync
    GAF_AL_PER_SYNC_STOP_DISABLE,
    /// Remove GAP activity
    GAF_AL_PER_SYNC_STOP_REMOVE,
    /// An error occurs, return in IDLE state
    GAF_AL_PER_SYNC_STOP_ERROR,
};
/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Specific activity header to sync using PAST
typedef struct gaf_al_per_sync_past_act_hdr
{
    /// Activity Header
    gaf_al_act_hdr_t           hdr;
    /// Timer used to stop periodic sync establishment using PAST
    co_time_timer_t            timer;
} gaf_al_per_sync_past_act_hdr_t;


/// Specific activity header to sync using PAST or SCAN
typedef union gaf_al_per_sync_act_hdr
{
    /// Default Activity Header
    gaf_al_act_hdr_t               act;
    /// Scan Activity Header - Periodic Sync is a Scan activity
    gaf_al_scan_act_hdr_t          scan;
    /// PAST activity Header
    gaf_al_per_sync_past_act_hdr_t past;
} gaf_al_per_sync_act_hdr_t;


/// Activity environment structure
typedef struct gaf_al_per_sync_act
{
    /// Activity header union
    gaf_al_per_sync_act_hdr_t   hdr;
    /// Periodic sync callbacks
    const gaf_al_per_sync_cb_t* p_cb;
    /// Address of advertiser with which synchronization has to be established (used only if use_pal is false)
    gap_per_adv_bdaddr_t        adv_addr;
    /// Number of periodic advertising that can be skipped after a successful receive. Maximum authorized value is 499
    uint16_t                    skip;
    /// If procedure fails, keep error status to return it to upper layer
    uint16_t                    err_status;
    /// Synchronization timeout for the periodic advertising (in unit of 10ms between 100ms and 163.84s)
    uint16_t                    sync_to;
    /// Dummy parameter returned in callbacks
    uint16_t                    dummy;
    /// Periodic synchronization type (@see enum gapm_per_sync_type)
    uint8_t                     type;
    /// Advertising report reception enabled or not
    bool                        adv_report_en;
    /// BigInfo report reception enabled or not
    bool                        biginfo_report_en;
    /// Connection local identifier used for periodic sync info reception (only valid for GAPM_PER_SYNC_TYPE_PAST)
    uint8_t                     con_lid;
} gaf_al_per_sync_act_t;

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

#if (GAF_AL_PAST)
/**
 ****************************************************************************************
 * @brief Callback executed to continue procedure execution according to an event transition
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] transition      Procedure Event transition type (@see enum gaf_al_transition_type)
 * @param[in] status          Status of the transition
 ****************************************************************************************
 */
__STATIC void gaf_al_per_sync_transfer_cb_continue(uint8_t act_lid, uint8_t transition, uint16_t status)
{
    // Indicate if procedure is finished or not
    bool finished = false;
    // Pointer to Activity information structure
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*)gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);

    // Sanity check
    ASSERT_ERR(p_act != NULL);

    if (status != GAF_ERR_NO_ERROR)
    {
        if (p_act->hdr.act.actv_idx != GAP_INVALID_ACTV_IDX)
        {
            // Keep error for complete event
            SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_SYNC_TRANSFER_ERROR);
            p_act->err_status = status;

            // Consider that in such case transition is always GAF_AL_TRANS_GAP_CMP_EVT - ask for new HCI command send
            status = gaf_al_act_proc_cmd_send(act_lid);
        }
    }
    else
    {
        switch (transition)
        {
            case (GAF_AL_TRANS_PROC_START):
            {
                // Update procedure state
                SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_SYNC_TRANSFER_WAIT_GAP_CMD);

                // Ask for transmission of an HCI command
                status = gaf_al_act_proc_cmd_send(act_lid);
            } break;

            case (GAF_AL_TRANS_GAP_CMD_SEND):
            {
                // Prepare the GAPM_ACTIVITY_CREATE_CMD message
                struct gapc_per_adv_sync_trans_cmd *p_cmd = KE_MSG_ALLOC(GAPC_PER_ADV_SYNC_TRANS_CMD,
                                                                         KE_BUILD_ID(TASK_GAPC, p_act->con_lid),
                                                                         TASK_GAF, gapc_per_adv_sync_trans_cmd);
                if (p_cmd == NULL)
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }

                p_cmd->operation = GAPC_PER_ADV_SYNC_TRANS;
                p_cmd->actv_idx = p_act->hdr.act.actv_idx;
                p_cmd->service_data = 0;

                // Update procedure state
                SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_SYNC_TRANSFER_WAIT_GAP_CMP_EVT);

                // Send the message
                ke_msg_send(p_cmd);
            } break;

            case (GAF_AL_TRANS_GAP_CMP_EVT):
            {
                // Procedure is finished
                finished = true;
            } break;

            default:
            {
                // Unexpected transition
                ASSERT_ERR(0);
            } break;
        }
    }

    // Check if procedure is over
    if ((status != GAF_ERR_NO_ERROR)
            || finished)
    {
        // Pointer to set of callback functions for communication with upper layer
        const gaf_al_per_sync_cb_t* p_cb = p_act->p_cb;

        // Stop procedure for the activity
        gaf_al_act_proc_stop(act_lid);

        // Check if an error has been stored
        status = (p_act->err_status != GAF_ERR_NO_ERROR) ? p_act->err_status : status;

        // Inform application about status of procedure execution
        p_cb->cb_transfer_cmp(act_lid, p_act->dummy, status);
    }
}
#endif //(GAF_AL_PAST)

/**
 ****************************************************************************************
 * @brief Callback executed to continue procedure execution according to an event transition
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] transition      Procedure Event transition type (@see enum gaf_al_transition_type)
 * @param[in] status          Status of the transition
 ****************************************************************************************
 */
__STATIC void gaf_al_per_sync_start_cb_continue(uint8_t act_lid, uint8_t transition, uint16_t status)
{
    bool finished = false;
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
    ASSERT_ERR(p_act != NULL);

    if(status != GAF_ERR_NO_ERROR)
    {
        if(p_act->hdr.act.actv_idx != GAP_INVALID_ACTV_IDX)
        {
            SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_SYNC_START_ERROR);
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
                SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_SYNC_START_ACTIVITY_CREATE);
                // ask for transmission of an HCI command
                status = gaf_al_act_proc_cmd_send(act_lid);
            } break;
            case GAF_AL_TRANS_GAP_CMD_SEND:
            {
                switch(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_PER_SYNC_START_ACTIVITY_CREATE:
                    {
                        // Prepare the GAPM_ACTIVITY_CREATE_CMD message
                        struct gapm_activity_create_cmd *p_create_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_CREATE_CMD, TASK_GAPM,
                                                                                     TASK_GAF, gapm_activity_create_cmd);
                        if(p_create_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }

                        p_create_cmd->operation          = GAPM_CREATE_PERIOD_SYNC_ACTIVITY;
                        p_create_cmd->own_addr_type      = GAPM_STATIC_ADDR; // TODO choose address type

                        ke_msg_send(p_create_cmd);
                    } break;

                    case GAF_AL_PER_SYNC_START_ENABLE:
                    {
                        uint8_t report_en_bf = 0;


                        // Prepare the GAPM_ACTIVITY_START_CMD message
                        struct gapm_activity_start_cmd *p_start_cmd = KE_MSG_ALLOC(GAPM_ACTIVITY_START_CMD, TASK_GAPM, TASK_GAF,
                                                                                   gapm_activity_start_cmd);
                        if(p_start_cmd == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }
                        SETB(report_en_bf, GAPM_REPORT_ADV_EN,     p_act->adv_report_en);
                        SETB(report_en_bf, GAPM_REPORT_BIGINFO_EN, p_act->biginfo_report_en);

                        p_start_cmd->operation                              = GAPM_START_ACTIVITY;
                        p_start_cmd->actv_idx                               = p_act->hdr.act.actv_idx;
                        p_start_cmd->u_param.per_sync_param.skip            = p_act->skip;
                        p_start_cmd->u_param.per_sync_param.sync_to         = p_act->sync_to;
                        p_start_cmd->u_param.per_sync_param.type            = p_act->type;
                        p_start_cmd->u_param.per_sync_param.conidx          = p_act->con_lid;
                        p_start_cmd->u_param.per_sync_param.adv_addr        = p_act->adv_addr;
                        p_start_cmd->u_param.per_sync_param.report_en_bf    = report_en_bf;
                        p_start_cmd->u_param.per_sync_param.cte_type        = 0;

                        ke_msg_send(p_start_cmd);
                    } break;

                    case GAF_AL_PER_SYNC_START_ERROR:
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
                        p_delete_cmd->actv_idx   = p_act->hdr.act.actv_idx;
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
                switch(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_PER_SYNC_START_ACTIVITY_CREATE: { state =  GAF_AL_PER_SYNC_START_ENABLE; } break;
                    case GAF_AL_PER_SYNC_START_ENABLE:
                    case GAF_AL_PER_SYNC_START_ERROR:           { finished = true;                       } break;
                    // unexpected state
                    default: { ASSERT_ERR(0); } break;
                }
                SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE, state);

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
            SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE, GAF_AL_PER_SYNC_ACT_WAIT_ESTAB);
        }
        // Stop scanning
        else if(p_act->type != GAPM_PER_SYNC_TYPE_PAST)
        {
            gaf_al_scan_stop(act_lid);
        }
        // stop timer
        else
        {
            co_time_timer_stop(&(p_act->hdr.past.timer));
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
__STATIC void gaf_al_per_sync_stop_cb_continue(uint8_t act_lid, uint8_t transition, uint16_t status)
{
    bool finished = false;
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
    ASSERT_ERR(p_act != NULL);

    if(status != GAF_ERR_NO_ERROR)
    {
        if(p_act->hdr.act.actv_idx != GAP_INVALID_ACTV_IDX)
        {
            SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE, GAF_AL_PER_SYNC_STOP_ERROR);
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
                SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE,
                        (p_act->err_status == GAF_ERR_NO_ERROR) ? GAF_AL_PER_SYNC_STOP_DISABLE : GAF_AL_PER_SYNC_STOP_REMOVE);
                // ask for transmission of an HCI command
                status = gaf_al_act_proc_cmd_send(act_lid);
            } break;
            case GAF_AL_TRANS_GAP_CMD_SEND:
            {
                switch(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_PER_SYNC_STOP_DISABLE:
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
                        p_stop_cmd->actv_idx   = p_act->hdr.act.actv_idx;
                        ke_msg_send(p_stop_cmd);
                    } break;
                    case GAF_AL_PER_SYNC_STOP_REMOVE:
                    case GAF_AL_PER_SYNC_STOP_ERROR:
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
                        p_delete_cmd->actv_idx   = p_act->hdr.act.actv_idx;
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
                switch(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE))
                {
                    case GAF_AL_PER_SYNC_STOP_DISABLE: { state =  GAF_AL_PER_SYNC_STOP_REMOVE; } break;
                    case GAF_AL_PER_SYNC_STOP_REMOVE:
                    case GAF_AL_PER_SYNC_STOP_ERROR:   { finished = true;                     } break;
                    // unexpected state
                    default: { ASSERT_ERR(0); } break;
                }
                SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_STATE, state);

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
        if(p_act->hdr.act.actv_idx == GAP_INVALID_ACTV_IDX)
        {
            SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE, GAF_AL_PER_SYNC_ACT_IDLE);
        }

        // inform application about status of procedure execution
        p_act->p_cb->cb_stopped(act_lid, p_act->dummy,  status);
    }
}



/**
 ****************************************************************************************
 * @brief Periodic Sync Timer termination
 *
 * @param[in] act_lid         Activity local identifier
 ****************************************************************************************
 */
__STATIC void gaf_al_per_sync_cb_timer_expire(uint32_t act_lid)
{
    // retrieve activity environment
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);

    // check if a procedure is on-going
    if(GETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY))
    {
        // not in stop procedure
        if(p_act->hdr.act.cb_continue != gaf_al_per_sync_stop_cb_continue)
        {
            // store activity stop reason in error status
            p_act->err_status = GAP_ERR_TIMEOUT;
        }
    }
    else
    {
        // Start Periodic ADV stop procedure to delete activity
        p_act->err_status = GAP_ERR_TIMEOUT;
        gaf_al_act_proc_start(act_lid, gaf_al_per_sync_stop_cb_continue);
    }
}


/*
 * SCAN ADAPTATION LAYER CALLBACK FUNCTIONS
 ****************************************************************************************
 */
/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_scan_start function.
 *        If succeed the scan is started.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] status        Start status code (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void gaf_al_per_sync_cb_start_cmp(uint8_t act_lid, uint16_t dummy, uint16_t status)
{
    // retrieve activity environment
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
    if(p_act != NULL)
    {
        SETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY, false);

        if(status == GAF_ERR_NO_ERROR)
        {
            // Start Periodic Sync procedure
            p_act->err_status = GAF_ERR_NO_ERROR;
            gaf_al_act_proc_start(act_lid, gaf_al_per_sync_start_cb_continue);
        }
        else
        {
            p_act->p_cb->cb_start_cmp(act_lid, dummy, status);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_scan_stop function or if
 *        the scan is stopped due to an external event.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void gaf_al_per_sync_cb_stopped(uint8_t act_lid, uint16_t dummy, uint16_t reason)
{
    // retrieve activity environment
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
    if(p_act != NULL)
    {
        if(   !GETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY)
           && (GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE) == GAF_AL_PER_SYNC_ACT_WAIT_ESTAB))
        {
            // Stop Periodic Sync procedure - an error occurs
            p_act->err_status = reason;
            gaf_al_act_proc_start(act_lid, gaf_al_per_sync_stop_cb_continue);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when an advertising report is received that matches pattern (if present)
 *
 * @note Advertising report can be received by several scanner, buffer that contains report
 *       is not supposed to be altered or put in a list.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] p_adv_report  Pointer to advertising data report.
 *                          In metadata some information about advertising report can be found
 *                          (@see gaf_al_adv_report_metadata_t)
 ****************************************************************************************
 */
__STATIC void gaf_al_per_sync_cb_report(uint8_t act_lid, uint16_t dummy, co_buf_t* p_adv_report)
{
    // Nothing to do
}


/// Scan activity callback
__STATIC const gaf_al_scan_cb_t gaf_al_per_sync_scan_cb =
{
    .cb_start_cmp   = gaf_al_per_sync_cb_start_cmp,
    .cb_stopped     = gaf_al_per_sync_cb_stopped,
    .cb_report      = gaf_al_per_sync_cb_report,
};

/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */
uint16_t gaf_al_per_sync_create(uint16_t dummy, bool con_sync, const gaf_al_scan_param_t* p_1m_param,
                                const gaf_al_scan_param_t* p_coded_param, const gap_per_adv_bdaddr_t* p_adv_addr,
                                uint8_t con_lid, const gaf_al_per_sync_cb_t* p_cb, uint8_t* p_act_lid)
{
    uint16_t status;

    if(!con_sync && (p_adv_addr == NULL))
    {
        status = GAF_ERR_INVALID_PARAM;
    }
    else if(   (p_cb != NULL) && (p_cb->cb_start_cmp != NULL) && (p_cb->cb_stopped != NULL) && (p_cb->cb_estab != NULL)
       && (p_cb->cb_report != NULL) && (p_cb->cb_big_info != NULL))
    {
        if(!con_sync)
        {
            status = gaf_al_scan_create_int(dummy, GAPM_SCAN_TYPE_OBSERVER, 0, NULL, p_1m_param, p_coded_param,
                                            &gaf_al_per_sync_scan_cb, sizeof(gaf_al_per_sync_act_t), p_act_lid);
        }
        else
        {
            // create activity
            status = gaf_al_act_create(GAF_AL_ACT_PER_SYNC, sizeof(gaf_al_per_sync_act_t), p_act_lid);
        }
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }


    if(status == GAF_ERR_NO_ERROR)
    {
        // initialize parameters
        gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(*p_act_lid, GAF_AL_ACT_PER_SYNC);
        ASSERT_ERR(p_act != NULL);

        if(p_adv_addr != NULL)
        {
            p_act->adv_addr = *p_adv_addr;
        }

        p_act->type    = con_sync ? GAPM_PER_SYNC_TYPE_PAST : GAPM_PER_SYNC_TYPE_GENERAL;
        p_act->con_lid = con_lid;
        p_act->p_cb    = p_cb;
        p_act->dummy   = dummy;

        if(con_sync)
        {
            co_time_timer_init(&(p_act->hdr.past.timer),  (co_time_timer_cb) gaf_al_per_sync_cb_timer_expire,
                               (uint8_t*) ((uint32_t) p_act_lid));
        }
    }

    return (status);

}

uint16_t gaf_al_per_sync_remove(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // retrieve activity environment
        gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
        if(p_act == NULL) break;

        // check if a procedure is on-going
        if(GETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in idle mode
        if(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE) != GAF_AL_PER_SYNC_ACT_IDLE) break;

        // remove activity
        if(p_act->type == GAPM_PER_SYNC_TYPE_PAST)
        {
            status = gaf_al_act_remove(act_lid);
        }
        else
        {
            status = gaf_al_scan_remove(act_lid);
        }
    } while(0);

    return (status);
}

uint16_t gaf_al_per_sync_start(uint8_t act_lid, uint16_t sync_to, uint16_t skip, bool adv_report_en,
                                    bool biginfo_report_en, uint16_t timeout_s)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // retrieve activity environment
        gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
        if(p_act == NULL) break;

        // check if a procedure is on-going
        if(GETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is in idle mode
        if(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE) != GAF_AL_PER_SYNC_ACT_IDLE) break;

        // mark procedure busy
        SETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY, true);
        p_act->sync_to           = sync_to;
        p_act->skip              = skip;
        p_act->adv_report_en     = adv_report_en;
        p_act->biginfo_report_en = biginfo_report_en;

        p_act->err_status        = GAF_ERR_NO_ERROR;
        if(p_act->type == GAPM_PER_SYNC_TYPE_GENERAL)
        {
            // start scanning
            status = gaf_al_scan_start(act_lid, timeout_s);

            // if an error occurs, mark activity idle
            if(status != GAF_ERR_NO_ERROR)
            {
                SETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY, false);
            }
        }
        else
        {
            // start periodic sync using connection
            status = gaf_al_act_proc_start(act_lid, gaf_al_per_sync_start_cb_continue);

            if((status == GAF_ERR_NO_ERROR) && (timeout_s > 0))
            {
                // start timer
                co_time_timer_set(&(p_act->hdr.past.timer), ((uint32_t) timeout_s) * 1000);
            }
        }
    } while(0);

    return (status);

}

uint16_t gaf_al_per_sync_stop(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // retrieve activity environment
        gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
        if(p_act == NULL) break;

        // check if a procedure is on-going
        if(GETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // this action can be performed only if activity is not in idle mode
        if(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE) == GAF_AL_PER_SYNC_ACT_IDLE) break;

        if(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE) == GAF_AL_PER_SYNC_ACT_WAIT_ESTAB)
        {
            status = gaf_al_scan_stop(act_lid);
        }
        else
        {
            // Start Periodic Sync stop procedure
            p_act->err_status = GAF_ERR_NO_ERROR;
            status = gaf_al_act_proc_start(act_lid, gaf_al_per_sync_stop_cb_continue);
        }
    } while(0);

    return (status);
}


uint16_t gaf_al_per_sync_report_ctrl(uint8_t act_lid, bool adv_report_en, bool biginfo_report_en)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // retrieve activity environment
        gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
        if(p_act == NULL) break;

        // check if a procedure is on-going
        if(GETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        p_act->adv_report_en     = adv_report_en;
        p_act->biginfo_report_en = biginfo_report_en;

        status = GAF_ERR_NO_ERROR;

        if(GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE) == GAF_AL_PER_SYNC_ACT_ESTAB)
        {
            // Prepare the GAPM_PER_ADV_REPORT_CTRL_CMD message
            struct gapm_per_adv_report_ctrl_cmd *p_report_crtl_cmd = KE_MSG_ALLOC(GAPM_PER_ADV_REPORT_CTRL_CMD, TASK_GAPM,
                                                                                  TASK_GAF, gapm_per_adv_report_ctrl_cmd);
            if(p_report_crtl_cmd == NULL)
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
            }
            else
            {
                uint8_t report_en_bf = 0;
                SETB(report_en_bf, GAPM_REPORT_ADV_EN,     p_act->adv_report_en);
                SETB(report_en_bf, GAPM_REPORT_BIGINFO_EN, p_act->biginfo_report_en);

                p_report_crtl_cmd->operation    = GAPM_PER_ADV_REPORT_CTRL;
                p_report_crtl_cmd->actv_idx     = p_act->hdr.act.actv_idx;
                p_report_crtl_cmd->report_en_bf = report_en_bf;
                ke_msg_send(p_report_crtl_cmd);
            }
        }
    } while(0);

    return (status);
}

#if (GAF_AL_PAST)
bool gaf_al_per_sync_is_synced(const gap_per_adv_bdaddr_t* p_adv_addr, uint8_t* p_act_lid)
{
    // Indicate if synchronization has been established with the indicated PA
    bool is_synced = false;
    // Activity local index
    uint8_t act_lid;

    for (act_lid = 0; act_lid < GAF_AL_ACT_NB; act_lid++)
    {
        // Pointer to Activity information structure
        gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*)gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);

        if (p_act != NULL)
        {
            if (!memcmp(&(p_act->adv_addr), p_adv_addr, sizeof(gap_per_adv_bdaddr_t))
                    && (GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE) == GAF_AL_PER_SYNC_ACT_ESTAB))
            {
                // Synchronization with the indicated PA exists
                is_synced = true;
                *p_act_lid = act_lid;
                break;
            }
        }
    }

    return (is_synced);
}
#endif //(GAF_AL_PAST)

uint16_t gaf_al_per_sync_transfer(uint8_t act_lid, uint8_t con_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // Pointer to Activity information structure
        gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*)gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);

        if (p_act == NULL)
        {
            break;
        }

        // Check if a procedure is on-going for the activity
        if (GETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // This action can only be performed only if synchronization has been established
        if (GETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE) != GAF_AL_PER_SYNC_ACT_ESTAB)
        {
            break;
        }

        // Start Periodic Sync Transfer procedure
        p_act->err_status = GAF_ERR_NO_ERROR;
        p_act->con_lid = con_lid;
        status = gaf_al_act_proc_start(act_lid, gaf_al_per_sync_transfer_cb_continue);
    } while(0);

    return (status);
}

uint16_t gaf_al_per_sync_dummy_get(uint8_t act_lid, uint16_t* p_dummy)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    
    do
    {
        // retrieve activity environment
        gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
        if(p_act == NULL) break;

        if(p_dummy == NULL)
        {
            status = GAF_ERR_INVALID_PARAM;
        }

        *p_dummy = p_act->dummy;
        status   = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

/*
 * MESSAGE HANDLERS DEFINITIONS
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
void gaf_al_per_sync_stopped_ind_handler(uint8_t act_lid, uint16_t reason)
{
    // retrieve activity environment
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);

    if(p_act->type == GAPM_PER_SYNC_TYPE_PAST)
    {
        co_time_timer_stop(&(p_act->hdr.past.timer));
    }

    // check if a procedure is on-going
    if(GETB(p_act->hdr.act.info_bf, GAF_AL_ACT_PROC_BUSY))
    {
        // not in stop procedure
        if(p_act->hdr.act.cb_continue != gaf_al_per_sync_stop_cb_continue)
        {
            // store activity stop reason in error status
            p_act->err_status = reason;
        }
    }
    else
    {
        // Start Periodic ADV stop procedure to delete activity
        p_act->err_status = reason;
        gaf_al_act_proc_start(act_lid, gaf_al_per_sync_stop_cb_continue);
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
void gaf_al_per_sync_adv_report_ind_handler(uint8_t act_lid, const struct gapm_ext_adv_report_ind* p_evt)
{
    // retrieve activity environment
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
    ASSERT_ERR(p_act != NULL);

    if(p_act->adv_report_en)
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

            // inform upper layer application of received periodic adv report
            p_act->p_cb->cb_report(act_lid, p_act->dummy, p_buf);
            co_buf_release(p_buf);
        }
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
void gaf_al_per_sync_big_info_report_ind_handler(uint8_t act_lid, const struct gapm_big_info_adv_report_ind* p_evt)
{
    // retrieve activity environment
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
    ASSERT_ERR(p_act != NULL);

    if(p_act->biginfo_report_en)
    {
        // inform upper layer application of received BIG Info report
        p_act->p_cb->cb_big_info(act_lid, p_act->dummy, &(p_evt->report));
    }
}


/**
 ****************************************************************************************
 * @brief Called once a periodic sync is established
 *
 * @param[in] act_lid         Activity local identifier
 * @param[in] p_adv_addr    Pointer to periodic advertising address information
 * @param[in] serv_data     Only valid for a Periodic Advertising Sync Transfer, else ignore
 ****************************************************************************************
 */
void gaf_al_per_sync_established_handler(uint8_t act_lid, const gap_per_adv_bdaddr_t* p_adv_addr, uint16_t serv_data)
{
    // retrieve activity environment
    gaf_al_per_sync_act_t* p_act = (gaf_al_per_sync_act_t*) gaf_al_act_get(act_lid, GAF_AL_ACT_PER_SYNC);
    ASSERT_ERR(p_act != NULL);

    SETF(p_act->hdr.act.info_bf, GAF_AL_ACT_STATE,  GAF_AL_PER_SYNC_ACT_ESTAB);

    // inform upper layer application that periodic sync is established
    p_act->p_cb->cb_estab(act_lid, p_act->dummy, p_adv_addr, serv_data);

    // stop scan for periodic sync activity
    if(p_act->type != GAPM_PER_SYNC_TYPE_PAST)
    {
        gaf_al_scan_stop(act_lid);
    }
}
#endif // (GAF_AL_PER_SYNC)

/// @} GAF_AL
