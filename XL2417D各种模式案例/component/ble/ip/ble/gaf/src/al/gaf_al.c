/**
 ****************************************************************************************
 *
 * @file gaf_al.c
 *
 * @brief Generic Audio Framework Adaptation layer used to  interconnect with GAP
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

#if (GAF_AL)
#include "gaf_al_int.h"   // GAF shared parameters
#include "co_utils.h"     // Bit field usage
#include "ke_mem.h"       // environment allocation
#include "ke_task.h"      // task API

#include "gapm_msg.h"     // GAP Message API
#include <string.h>       // memset/memcpy

/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * MACROS
 ****************************************************************************************
 */

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */
/// GAF adaptation layer environment structure
typedef struct gaf_al_env
{
    /// Pointer to activities
    gaf_al_act_hdr_t* p_act[GAF_AL_ACT_NB];
    /// Bit field of available activities
    uint32_t          act_avail_bf;
    /// Bit field of activities waiting for GAP command grant
    uint32_t          gap_cmd_act_bf;
    /// Activity local identifier granted for GAP command send
    uint8_t           gap_cmd_act_lid;
} gaf_al_env_t;


/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */
/// Pointer to GAF adaptation layer environment
__STATIC gaf_al_env_t* p_gaf_al_env = NULL;

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

#if(GAF_AL_ADV)
// Handlers present in gaf_al_adv.c
extern void gaf_al_adv_stopped_ind_handler(uint8_t act_lid, uint16_t reason);
#endif //(GAF_AL_ADV)

#if(GAF_AL_PER_ADV)
// Handlers present in gaf_al_per_adv.c
extern void gaf_al_per_adv_stopped_ind_handler(uint8_t act_lid, uint16_t reason);
#endif //(GAF_AL_PER_ADV)

#if(GAF_AL_SCAN)
// Handlers present in gaf_al_scan.c
extern void gaf_al_scan_stopped_ind_handler(uint8_t act_lid, uint16_t reason);
extern void gaf_al_scan_adv_report_ind_handler(uint8_t act_lid, const struct gapm_ext_adv_report_ind* p_evt);
#endif //(GAF_AL_SCAN)

#if(GAF_AL_PER_SYNC)
// Handlers present in gaf_al_per_sync.c
extern void gaf_al_per_sync_stopped_ind_handler(uint8_t act_lid, uint16_t reason);
extern void gaf_al_per_sync_adv_report_ind_handler(uint8_t act_lid, const struct gapm_ext_adv_report_ind* p_evt);
extern void gaf_al_per_sync_big_info_report_ind_handler(uint8_t act_lid, const struct gapm_big_info_adv_report_ind* p_evt);
extern void gaf_al_per_sync_established_handler(uint8_t act_lid, const gap_per_adv_bdaddr_t* p_adv_addr, uint16_t serv_data);
#endif //(GAF_AL_PER_SYNC)

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Check if an activity can be granted for GAP command send
 ****************************************************************************************
 */
__STATIC void gaf_al_act_gap_cmd_grant(void)
{
    // Clean-up command into the process queue
    while((p_gaf_al_env->gap_cmd_act_lid == GAF_INVALID_LID) && (p_gaf_al_env->gap_cmd_act_bf != 0))
    {
        // INFO: A round robin can be added to remove priority according to act_lid assigned
        uint8_t act_lid = co_ctz(p_gaf_al_env->gap_cmd_act_bf);
        gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);

        // mark activity granted
        p_gaf_al_env->gap_cmd_act_bf &= ~CO_BIT(act_lid);

        // continue procedure if activity exists and procedure state machine callback is set
        ASSERT_ERR((p_act != NULL) && (p_act->cb_continue != NULL));
        if((p_act != NULL) && (p_act->cb_continue != NULL))
        {
            // inform activity that GAP command can be sent - keep which activity is sending command
            p_gaf_al_env->gap_cmd_act_lid = act_lid;
            p_act->cb_continue(act_lid, GAF_AL_TRANS_GAP_CMD_SEND, GAF_ERR_NO_ERROR);
        }
    }
}

/*
 * INTERNAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

uint16_t gaf_al_act_create(uint8_t act_type, uint16_t env_size, uint8_t* p_act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        gaf_al_act_hdr_t* p_act = NULL;
        uint8_t act_lid;

        // check if adaptation layer is supported
        if (p_gaf_al_env == NULL) break;

        #if(GAF_AL_SCAN)
        if(act_type == GAF_AL_ACT_SCAN_MGR)
        {
            act_lid = GAF_AL_SCAN_MGR_ACT_LID; // dedicated activity LID for scan manager
            ASSERT_ERR(p_gaf_al_env->p_act[act_lid] == NULL);
        }
        else
        #endif // (GAF_AL_SCAN)
        {

            // check if activity can be created
            if(p_gaf_al_env->act_avail_bf == 0)
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
                break;
            }

            // get an available group
            act_lid = co_ctz(p_gaf_al_env->act_avail_bf);
        }

        // Allocate group environment
        p_act = (gaf_al_act_hdr_t*) ke_malloc(env_size, KE_MEM_ENV);

        if(p_act == NULL)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Initialize structure
        memset(p_act, 0, env_size);
        p_act->act_type = act_type;
        p_act->actv_idx = GAP_INVALID_ACTV_IDX;
        p_gaf_al_env->p_act[act_lid] = p_act;
        p_gaf_al_env->act_avail_bf &= ~CO_BIT(act_lid);

        status = GAP_ERR_NO_ERROR;
        *p_act_lid = act_lid;
    } while(0);

    return (status);
}

uint16_t gaf_al_act_remove(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);
    if(p_act != NULL)
    {
        ke_free(p_act);

        // mark activity available
        p_gaf_al_env->p_act[act_lid] = NULL;
        #if(GAF_AL_SCAN)
        if(act_lid != GAF_AL_SCAN_MGR_ACT_LID)
        #endif // (GAF_AL_SCAN)
        {
            p_gaf_al_env->act_avail_bf |= CO_BIT(act_lid);
        }
        status = GAF_ERR_NO_ERROR;
    }
    return (status);
}

gaf_al_act_hdr_t* gaf_al_act_get(uint8_t act_lid, uint8_t act_type)
{
    gaf_al_act_hdr_t* p_act = NULL;
    if((p_gaf_al_env != NULL) && (act_lid < GAF_AL_ACT_NB))
    {
        p_act = p_gaf_al_env->p_act[act_lid];
        // check activity type
        if((p_act != NULL) && (act_type != GAF_AL_ACT_UNKNOWN)  &&  (p_act->act_type != act_type))
        {
            p_act = NULL;
        }
    }

    return (p_act);
}

uint16_t gaf_al_act_proc_start(uint8_t act_lid, gaf_al_proc_continue cb_continue)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);
    if(p_act != NULL)
    {
        p_act->cb_continue = cb_continue;
        SETB(p_act->info_bf, GAF_AL_ACT_PROC_BUSY, true);
        p_act->cb_continue(act_lid, GAF_AL_TRANS_PROC_START, GAF_ERR_NO_ERROR);
        status = GAF_ERR_NO_ERROR;
    }
    return (status);
}


uint16_t gaf_al_act_proc_stop(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);
    if(p_act != NULL)
    {
        p_act->cb_continue = NULL;
        SETB(p_act->info_bf, GAF_AL_ACT_PROC_BUSY, false);
        p_gaf_al_env->gap_cmd_act_bf &= ~CO_BIT(act_lid);

        // if activity is granted for GAP command reception - remove grant
        if(p_gaf_al_env->gap_cmd_act_lid == act_lid)
        {
            p_gaf_al_env->gap_cmd_act_lid = GAF_INVALID_LID;
        }

        status = GAF_ERR_NO_ERROR;
    }
    return (status);
}


uint16_t gaf_al_act_proc_cmd_send(uint8_t act_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);
    if(p_act != NULL)
    {
        p_gaf_al_env->gap_cmd_act_bf |= CO_BIT(act_lid);
        gaf_al_act_gap_cmd_grant();

        status = GAF_ERR_NO_ERROR;
    }
    return (status);
}


/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */


uint16_t gaf_al_configure(void)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    if (p_gaf_al_env == NULL)
    {
        // Allocate environment
        p_gaf_al_env = (gaf_al_env_t*) ke_malloc(sizeof(gaf_al_env_t), KE_MEM_ENV);

        if (p_gaf_al_env != NULL)
        {
            // Initialize allocated structure
            memset(p_gaf_al_env, 0, sizeof(gaf_al_env_t));
            // force all act_lid bit in bit field to "available" state
            p_gaf_al_env->act_avail_bf = (CO_BIT(GAF_AL_ACT_MAX) - 1);
            p_gaf_al_env->gap_cmd_act_lid  = GAF_INVALID_LID;
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }
    }

    return (status);
}

uint8_t gaf_al_actv_idx_get(uint8_t act_lid)
{
    uint8_t actv_idx = GAP_INVALID_ACTV_IDX;
    // inform activity that command complete has been received
    gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);
    if(p_act != NULL)
    {
        actv_idx = p_act->actv_idx;
    }

    return (actv_idx);
}

/**
 ****************************************************************************************
 * @brief Initialize the GAF Adaptation layer
 *
 * @param[in] init_type  Type of initialization (@see enum rwip_init_type)
 ****************************************************************************************
 */
void gaf_al_init(uint8_t init_type)
{
    if (p_gaf_al_env != NULL)
    {
        uint8_t act_lid;

        // free group memory
        for(act_lid = 0 ; act_lid < GAF_AL_ACT_NB ; act_lid++)
        {
            gaf_al_act_remove(act_lid);
        }

        ke_free(p_gaf_al_env);
        p_gaf_al_env = NULL;
    }
}

/*
 * GAPM MESSAGE HANDLERS
 ****************************************************************************************
 */

int gaf_al_gapm_cmp_evt_handler(ke_msg_id_t const msg_id, struct gapm_cmp_evt *p_evt,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if((p_gaf_al_env != NULL) && (p_evt->operation != GAPM_PER_ADV_REPORT_CTRL))
    {
        uint8_t act_lid = p_gaf_al_env->gap_cmd_act_lid;

        // inform activity that command complete has been received
        gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);
        p_gaf_al_env->gap_cmd_act_lid = GAF_INVALID_LID;

        if(p_act != NULL)
        {
            if((p_evt->operation == GAPM_DELETE_ACTIVITY) && (p_evt->status == GAF_ERR_NO_ERROR))
            {
                // mark that activity index doesn't exist anymore
                p_act->actv_idx = GAP_INVALID_ACTV_IDX;
            }

            p_act->cb_continue(act_lid, GAF_AL_TRANS_GAP_CMP_EVT, p_evt->status);
        }

        // check if another activity can be granted to send new GAPM command
        gaf_al_act_gap_cmd_grant();
    }

    return (KE_MSG_CONSUMED);
}

#if (GAF_AL_PAST)
int gaf_al_gapc_cmp_evt_handler(ke_msg_id_t const msg_id, struct gapc_cmp_evt *p_evt,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if ((p_gaf_al_env != NULL)
            && (p_evt->operation == GAPC_PER_ADV_SYNC_TRANS))
    {
        // Retrieve local index of activity for which the command has been sent
        uint8_t act_lid = p_gaf_al_env->gap_cmd_act_lid;
        // Pointer to Activity information structure
        gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);

        p_gaf_al_env->gap_cmd_act_lid = GAF_INVALID_LID;

        if (p_act != NULL)
        {
            p_act->cb_continue(act_lid, GAF_AL_TRANS_GAP_CMP_EVT, p_evt->status);
        }

        // Check if another activity can be granted to send new GAP command
        gaf_al_act_gap_cmd_grant();
    }

    return (KE_MSG_CONSUMED);
}
#endif //(GAF_AL_PAST)

int gaf_al_gapm_activity_created_ind_handler(ke_msg_id_t const msg_id, struct gapm_activity_created_ind *p_evt,
                                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if(p_gaf_al_env != NULL)
    {
        uint8_t act_lid = p_gaf_al_env->gap_cmd_act_lid;
        // inform activity that command complete has been received
        gaf_al_act_hdr_t* p_act = gaf_al_act_get(act_lid, GAF_AL_ACT_UNKNOWN);

        ASSERT_WARN((p_act != NULL), act_lid, p_evt->actv_idx);
        if(p_act != NULL)
        {
            // store activity index
            p_act->actv_idx = p_evt->actv_idx;
        }
    }

    return (KE_MSG_CONSUMED);
}

int gaf_al_gapm_activity_stopped_ind_handler(ke_msg_id_t const msg_id, struct gapm_activity_stopped_ind *p_evt,
                                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if((p_gaf_al_env != NULL) && (p_evt->actv_idx != GAP_INVALID_ACTV_IDX))
    {
        uint8_t act_lid;

        for(act_lid = 0 ; act_lid < GAF_AL_ACT_NB ; act_lid++)
        {
            gaf_al_act_hdr_t* p_act = p_gaf_al_env->p_act[act_lid];
            if((p_act != NULL) && (p_act->actv_idx == p_evt->actv_idx))
            {
                switch(p_act->act_type)
                {
                    #if (GAF_AL_ADV)
                    case GAF_AL_ACT_ADV:
                    {
                        gaf_al_adv_stopped_ind_handler(act_lid, p_evt->reason);
                    } break;
                    #endif // (GAF_AL_ADV)
                    #if (GAF_AL_PER_ADV)
                    case GAF_AL_ACT_PER_ADV:
                    {
                        gaf_al_per_adv_stopped_ind_handler(act_lid, p_evt->reason);
                    } break;
                    #endif // (GAF_AL_PER_ADV)
                    #if (GAF_AL_SCAN)
                    case GAF_AL_ACT_SCAN_MGR:
                    {
                        gaf_al_scan_stopped_ind_handler(act_lid, p_evt->reason);
                    } break;
                    #endif // (GAF_AL_SCAN)
                    #if (GAF_AL_PER_SYNC)
                    case GAF_AL_ACT_PER_SYNC:
                    {
                        gaf_al_per_sync_stopped_ind_handler(act_lid, p_evt->reason);
                    } break;
                    #endif // (GAF_AL_PER_SYNC)

                    default: { ASSERT_ERR(0); } break;
                }
            }
        }
    }

    return (KE_MSG_CONSUMED);
}

int gaf_al_gapm_ext_adv_report_ind_handler(ke_msg_id_t const msg_id, struct gapm_ext_adv_report_ind *p_evt,
                                           ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if((p_gaf_al_env != NULL) && (p_evt->actv_idx != GAP_INVALID_ACTV_IDX))
    {
        uint8_t act_lid;

        for(act_lid = 0 ; act_lid < GAF_AL_ACT_NB ; act_lid++)
        {
            gaf_al_act_hdr_t* p_act = p_gaf_al_env->p_act[act_lid];
            if((p_act != NULL) && (p_act->actv_idx == p_evt->actv_idx))
            {
                switch(p_act->act_type)
                {
                    #if (GAF_AL_SCAN)
                    case GAF_AL_ACT_SCAN_MGR:
                    {
                        gaf_al_scan_adv_report_ind_handler(act_lid, p_evt);
                    } break;
                    #endif // (GAF_AL_SCAN)
                    #if (GAF_AL_PER_SYNC)
                    case GAF_AL_ACT_PER_SYNC:
                    {
                        gaf_al_per_sync_adv_report_ind_handler(act_lid, p_evt);
                    } break;
                    #endif // (GAF_AL_PER_SYNC)

                    default: { ASSERT_ERR(0); } break;
                }
            }
        }
    }

    return (KE_MSG_CONSUMED);
}

int gaf_al_gapm_big_info_adv_report_ind_handler(ke_msg_id_t const msg_id, struct gapm_big_info_adv_report_ind *p_evt,
                                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if((p_gaf_al_env != NULL) && (p_evt->actv_idx != GAP_INVALID_ACTV_IDX))
    {
        uint8_t act_lid;

        for(act_lid = 0 ; act_lid < GAF_AL_ACT_NB ; act_lid++)
        {
            gaf_al_act_hdr_t* p_act = p_gaf_al_env->p_act[act_lid];
            if((p_act != NULL) && (p_act->actv_idx == p_evt->actv_idx))
            {
                switch(p_act->act_type)
                {
                    #if (GAF_AL_PER_SYNC)
                    case GAF_AL_ACT_PER_SYNC:
                    {
                        gaf_al_per_sync_big_info_report_ind_handler(act_lid, p_evt);
                    } break;
                    #endif // (GAF_AL_PER_SYNC)

                    default: { ASSERT_ERR(0); } break;
                }
            }
        }
    }

    return (KE_MSG_CONSUMED);
}

int gaf_al_gapm_sync_established_ind_handler(ke_msg_id_t const msg_id, struct gapm_sync_established_ind *p_evt,
                                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if((p_gaf_al_env != NULL) && (p_evt->actv_idx != GAP_INVALID_ACTV_IDX))
    {
        uint8_t act_lid;

        for(act_lid = 0 ; act_lid < GAF_AL_ACT_NB ; act_lid++)
        {
            gaf_al_act_hdr_t* p_act = p_gaf_al_env->p_act[act_lid];
            if((p_act != NULL) && (p_act->actv_idx == p_evt->actv_idx))
            {
                switch(p_act->act_type)
                {
                    #if (GAF_AL_PER_SYNC)
                    case GAF_AL_ACT_PER_SYNC:
                    {
                        gap_per_adv_bdaddr_t adv_addr;
                        adv_addr.addr_type = p_evt->addr.addr_type;
                        adv_addr.adv_sid = p_evt->adv_sid;
                        memcpy(adv_addr.addr, p_evt->addr.addr, GAP_BD_ADDR_LEN);
                        gaf_al_per_sync_established_handler(act_lid, &adv_addr, p_evt->serv_data);
                    } break;
                    #endif // (GAF_AL_PER_SYNC)

                    default: { ASSERT_ERR(0); } break;
                }
            }
        }
    }

    return (KE_MSG_CONSUMED);
}


#endif // (GAF_AL)

/// @} GAF_AL
