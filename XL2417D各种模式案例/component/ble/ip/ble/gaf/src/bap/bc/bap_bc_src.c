/**
 ****************************************************************************************
 *
 * @file bap_bc_src.c
 *
 * @brief Basic Audio Profile - Broadcast Source
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SRC Basic Audio Profile - Broadcast Source
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_src.h"      // Basic Audio Profile - Broadcast Source Definitions

#if (GAF_BAP_BC_SRC)

#include "co_utils.h"        // Bit field manipulation
#include "co_endian.h"       // For packing/unpacking
#include "gaf_al.h"          // GAF adaptation layer API
#include "gapm_msg.h"        // GAP defines
#include "gatt.h"            // service definition

#include <string.h>          // memset/memcpy usage
#include "ke_mem.h"          // for memory allocation

#include "../codec/bap_codec.h" // Codec API


#if (GAF_API_MSG)
#include "ke_task.h"         // Task identifier
#endif // (GAF_API_MSG)

/*
 * EXTERNAL VARIABLES
 ****************************************************************************************
 */

#if (GAF_API_MSG)
/// Task ID used as destination for communication with upper layers
extern ke_task_id_t bap_msg_task_id;
#endif //(GAF_API_MSG)

/*
 * DEFINES
 ****************************************************************************************
 */


/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Broadcast source group state
enum bap_bc_src_state
{
    /// Broadcast group in idle state
    BAP_BC_SRC_STATE_IDLE,
    /// Broadcast group in configured state
    /// - Periodic ADV started
    BAP_BC_SRC_STATE_CONFIGURED,
    /// Broadcast group in stream state
    /// - broadcaster started
    BAP_BC_SRC_STATE_STREAMING,
};

/// Bit field that contains information about the group
enum bap_bc_src_info_bf
{
    /// Group state (@see enum bap_bc_src_state)
    BAP_BC_SRC_INFO_STATE_LSB  = 0,
    BAP_BC_SRC_INFO_STATE_MASK = 0x03,

    /// True if a procedure is on-going for the group, False else
    BAP_BC_SRC_INFO_IN_PROC_POS  = 2,
    BAP_BC_SRC_INFO_IN_PROC_BIT  = 0x04,
};


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Stream information
typedef struct bap_bc_src_stream
{
    /// IAP configuration
    iap_dp_config_t          iap_cfg;
    /// Pointer to level 3 Codec configuration value (in LTV format)
    const gaf_ltv_t*         p_codec_cfg;
    /// Subgroup local identifier
    uint8_t                  sgrp_lid;
    /// IAP Stream Local Identifier
    uint8_t                  iap_stream_lid;
} bap_bc_src_stream_t;

/// subgroup information
typedef struct bap_bc_src_subgrp
{
    /// Pointer to level 2 Metadata value
    const gaf_ltv_t*         p_metadata;
    /// Stream local identifier bit field of stream lid present in subgroup
    uint32_t                 stream_lid_bf;
//    /// Pointer to level 2 Codec configuration value (in LTV format)
//    const gaf_ltv_t*           p_codec_cfg;
//    /// Codec Identifier - octet 0 = 0xFE if does not redefined group codec
//    gaf_codec_id_t           codec_id;
} bap_bc_src_subgrp_t;

/// union that contains stream or subgroup information
typedef union bap_bc_src_subgrp_stream
{
    /// Subgroup data information
    bap_bc_src_subgrp_t subgrp;
    /// Stream data information
    bap_bc_src_stream_t stream;
} bap_bc_src_subgrp_stream_t;

/// Structure that contains group information
typedef struct bap_bc_src_grp
{
    /// Pointer to level 1 Codec configuration value (in LTV format) - memory life cycle handled by module
    gaf_ltv_t*                 p_codec_cfg;
    /// Pointer to level 1 Metadata value
    const gaf_ltv_t*           p_metadata;
    /// List of started stream (data-path enabled)
    uint32_t                   started_stream_lid_bf;
    /// List of streams present in stream control procedure (start/stop)
    uint32_t                   proc_stream_lid_bf;
    /// Audio output presentation delay in microseconds
    uint32_t                   pres_delay_us;
    /// Codec Identifier
    gaf_codec_id_t             codec_id;
    /// Size of Basic Audio Announcements data - used to speed-up advertising data creation
    uint16_t                   adv_data_len;
    /// Number of streams in the group
    uint8_t                    nb_streams;
    /// Number of Subgroups in the Broadcast Group
    uint8_t                    nb_subgroups;
    /// Information bit field about broadcast group (@see enum bap_bc_src_info_bf)
    uint8_t                    info_bf;
    /// Adaptation layer activity local identifier
    uint8_t                    al_act_lid;
    /// IAP group local identifier
    uint8_t                    iap_group_lid;
    /// Stream local identifier used for stream control procedure
    uint8_t                    proc_stream_lid;

    /// Stream/sbugroup content
    /// [0,nb_streams[ contains streams configuration
    /// [nb_streams, nb_streams+nb_subgroups[ contains subgroups configuration
    bap_bc_src_subgrp_stream_t cfg[__ARRAY_EMPTY];
} bap_bc_src_grp_t;

/// Content of Broadcast source environment
typedef struct bap_bc_src_env
{
    /// Pointers to group information
    bap_bc_src_grp_t*      p_grp[IAP_NB_STREAMS];
    /// Callback set configured by Broadcast source user
    const bap_bc_src_cb_t* p_cb;
    /// Bit field used to know if a group local index is available for group adding.
    uint32_t               grp_free_bf;
    /// IAP interface local identifier
    uint8_t                iap_intf_lid;
} bap_bc_src_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Variable that contains Broadcast source environment
__STATIC bap_bc_src_env_t* p_bap_bc_src_env = NULL;

/*
 * LOCAL FUNCTIONS DECLARATIONS
 ****************************************************************************************
 */

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Retrieve Broadcast group from given local group identifier
 *
 * @param[in] grp_lid  Group local Identifier
 *
 * @return Pointer to group structure or NULL if not found
 ****************************************************************************************
 */
__STATIC bap_bc_src_grp_t* bap_bc_src_grp_get(uint8_t grp_lid)
{
    bap_bc_src_grp_t* p_grp = NULL;
    if((p_bap_bc_src_env != NULL) && (grp_lid < IAP_NB_STREAMS))
    {
        p_grp = p_bap_bc_src_env->p_grp[grp_lid];
    }

    return (p_grp);
}


/**
 ****************************************************************************************
 * @brief Clean-up memory allocated for group
 *
 * @param[in] grp_lid  Group local Identifier
 ****************************************************************************************
 */
__STATIC void bap_bc_src_group_cleanup(uint8_t grp_lid)
{
    bap_bc_src_grp_t* p_grp = p_bap_bc_src_env->p_grp[grp_lid];

    if(p_grp != NULL)
    {
        if(p_grp->p_codec_cfg != NULL)
        {
            ke_free(p_grp->p_codec_cfg);
        }

        #if (GAF_API_MSG)
        // clean-up configuration and metadata allocated for group
        if(bap_msg_task_id != KE_TASK_INVALID)
        {
            uint8_t cursor;

            if(p_grp->p_metadata != NULL)
            {
                ke_free((void*)p_grp->p_metadata);
            }

            for(cursor = 0 ; cursor < p_grp->nb_streams ; cursor++)
            {
                bap_bc_src_stream_t* p_stream = &(p_grp->cfg[cursor].stream);
                if(p_stream->p_codec_cfg != NULL)
                {
                    ke_free((void*)p_stream->p_codec_cfg);
                }
            }

            for( ; cursor < (p_grp->nb_streams + p_grp->nb_subgroups) ; cursor++)
            {
                bap_bc_src_subgrp_t* p_subgrp = &(p_grp->cfg[cursor].subgrp);
                if(p_subgrp->p_metadata != NULL)
                {
                    ke_free((void*)p_subgrp->p_metadata);
                }
            }
        }
        #endif //(GAF_API_MSG)

        ke_free(p_grp);
        p_bap_bc_src_env->p_grp[grp_lid] = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief Control stream data-path state.
 *
 * @param[in] grp_lid  Group local Identifier
 * @param[in] enable   True to enable data-path, disable it otherwise
 * @param[in] status   Status of previous step
 ****************************************************************************************
 */
__STATIC void bap_bc_src_stream_ctrl_continue(uint8_t grp_lid, bool enable, uint16_t status)
{
    bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);
    uint32_t stream_lid_bf;

    if(enable)
    {   // list of disabled stream to start
        stream_lid_bf = p_grp->proc_stream_lid_bf & ~(p_grp->started_stream_lid_bf);
    }
    else
    {   // list of enabled stream to stop
        stream_lid_bf = p_grp->proc_stream_lid_bf & p_grp->started_stream_lid_bf;
    }

    if((status == GAF_ERR_NO_ERROR) && (stream_lid_bf != 0))
    {
        uint8_t stream_lid = co_ctz(stream_lid_bf);
        p_grp->proc_stream_lid = stream_lid;

        if(enable)
        {
            status = iap_dp_setup(stream_lid, IAP_DP_DIRECTION_INPUT);
        }
        else
        {
            status = iap_dp_remove(stream_lid, IAP_DP_DIRECTION_IN_BIT);
        }
    }

    if((status != GAF_ERR_NO_ERROR) || (stream_lid_bf == 0))
    {
        // mark procedure over
        SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, false);

        // inform user of procedure complete
        p_bap_bc_src_env->p_cb->cb_cmp_evt(enable ? BAP_BC_SRC_START_STREAMING : BAP_BC_SRC_STOP_STREAMING, status,
                                           grp_lid, p_grp->proc_stream_lid_bf);
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/*
 * ISO ACCESS PROFILE CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Return Group Local Identifier from IAP group local identifier
 *
 * @param[in] iap_group_lid  IAP group local identifier
 *
 * @return Group Local Identifier or GAF_INVALID_LID if not found
 ****************************************************************************************
 */
uint8_t bap_bc_src_grp_lid_get(uint8_t iap_group_lid)
{
    uint8_t ret_grp_lid = GAF_INVALID_LID;
    if(p_bap_bc_src_env != NULL)
    {
        bap_bc_src_grp_t* p_grp = NULL;
        uint8_t grp_lid;
        for(grp_lid = 0 ; grp_lid < IAP_NB_STREAMS; grp_lid++)
        {
            p_grp = p_bap_bc_src_env->p_grp[grp_lid];
            // IAP group found
            if((p_grp != NULL) && (p_grp->iap_group_lid == iap_group_lid))
            {
                ret_grp_lid = grp_lid;
            }
        }
    }

    return (ret_grp_lid);
}

/**
 ****************************************************************************************
 * @brief Callback function called when a command has been fully processed
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] group_lid     Group local index
 * @param[in] stream_lid    Stream local index
 ****************************************************************************************
 */
__STATIC void bap_bc_src_iap_cb_cmp_evt(uint8_t intf_lid, uint16_t cmd_code, uint16_t status,
                                        uint8_t group_lid, uint8_t stream_lid)
{
    uint8_t grp_lid = bap_bc_src_grp_lid_get(group_lid);
    bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);;

    if(p_grp != NULL)
    {
        switch(cmd_code)
        {
            case IAP_BG_ENABLE:
            {
                // If periodic ADV start succeed, change group state
                if(status == GAP_ERR_NO_ERROR)
                {
                    SETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE, BAP_BC_SRC_STATE_STREAMING);
                    p_grp->started_stream_lid_bf = 0; // mark all stream stopped
                }

                // mark procedure over
                SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, false);

                // inform user of procedure complete
                p_bap_bc_src_env->p_cb->cb_cmp_evt(BAP_BC_SRC_ENABLE, status, grp_lid, 0);
            } break;
            case IAP_BG_DISABLE:
            {
                // If periodic ADV start succeed, change group state
                if(status == GAP_ERR_NO_ERROR)
                {
                    SETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE, BAP_BC_SRC_STATE_CONFIGURED);
                }

                // mark procedure over
                SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, false);

                // inform user of procedure complete
                p_bap_bc_src_env->p_cb->cb_cmp_evt(BAP_BC_SRC_DISABLE, status, grp_lid, 0);
            } break;
            default: { /* Ignore */ } break;
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when an unicast stream has been enabled
 *
 * @param[in] stream_lid    Stream local index
 ****************************************************************************************
 */
__STATIC void bap_bc_src_iap_cb_us_enabled(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid,
                                           iap_ug_config_t* p_ug_cfg, iap_us_config_t* p_us_cfg)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Callback function called when an unicast stream has been disabled
 *
 * @param[in] stream_lid    Stream local index
 ****************************************************************************************
 */
__STATIC void bap_bc_src_iap_cb_us_disabled(uint8_t intf_lid, uint8_t stream_lid, uint8_t reason)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Callback function called when an broadcast group has been enabled
 *
 * @param[in] group_lid    Group local index
 ****************************************************************************************
 */
__STATIC void bap_bc_src_iap_cb_bg_enabled(uint8_t intf_lid, uint8_t group_lid, iap_bg_config_t* p_cfg)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Callback function called when an broadcast group has been disabled
 *
 * @param[in] group_lid    Group local index
 * @param[in] reason       Reason
 * @param[in] subreason    Received reason if group is not removed due to upper layer request.
 ****************************************************************************************
 */
__STATIC void bap_bc_src_iap_cb_bg_disabled(uint8_t intf_lid, uint8_t group_lid, uint8_t reason)
{
    // Nothing to do
}



/**
 ****************************************************************************************
 * @brief Callback function called when data path state for a stream has been updated
 *
 * @param[in] intf_lid        Interface local index
 * @param[in] iap_group_lid   IAP Group local index
 * @param[in] iap_stream_lid  IAP Stream local index
 * @param[in] dp_update       Data path update type
 * @param[in] direction       Direction for setup update, direction bit field for remove update
 * @param[in] status          Update status
 ****************************************************************************************
 */
__STATIC void bap_bc_src_iap_cb_dp_update(uint8_t intf_lid, uint8_t iap_group_lid, uint8_t iap_stream_lid, uint8_t dp_update,
                                          uint8_t direction, uint16_t status)
{
    uint8_t grp_lid = bap_bc_src_grp_lid_get(iap_group_lid);
    bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);;

    if(p_grp != NULL)
    {
        uint8_t stream_lid = p_grp->proc_stream_lid;

        ASSERT_WARN(iap_stream_lid == p_grp->cfg[stream_lid].stream.iap_stream_lid, iap_group_lid, iap_stream_lid);

        // update
        if(status == GAP_ERR_NO_ERROR)
        {
            switch(dp_update)
            {
                case IAP_DP_UPDATE_SETUP:  { p_grp->started_stream_lid_bf |=  CO_BIT(stream_lid); } break;
                case IAP_DP_UPDATE_REMOVE: { p_grp->started_stream_lid_bf &= ~CO_BIT(stream_lid); } break;
                default:                   { ASSERT_ERR(0);                                       } break;
            }
        }

        // continue stream control procedure
        bap_bc_src_stream_ctrl_continue(grp_lid, (dp_update == IAP_DP_UPDATE_SETUP), status);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when test mode counter have been received
 *
 * @param[in] stream_lid    Stream local index
 * @param[in] nb_rx         Number of received packets
 * @param[in] nb_missed     Number of missed packets
 * @param[in] nb_failed     Number of failed packets
 ****************************************************************************************
 */
__STATIC void bap_bc_src_iap_cb_tm_cnt(uint8_t intf_lid, uint8_t stream_lid, uint32_t nb_rx,
                                       uint32_t nb_missed, uint32_t nb_failed)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Callback function called when test mode counter have been received
 *
 * @param[in] stream_lid    Stream local index
 ****************************************************************************************
 */
__STATIC void bap_bc_src_iap_cb_quality_cmp_evt(uint8_t intf_lid, uint16_t status, uint8_t stream_lid,
                                                uint32_t tx_unacked_packets, uint32_t tx_flushed_packets,
                                                uint32_t tx_last_subevent_packets, uint32_t retransmitted_packets,
                                                uint32_t crc_error_packets, uint32_t rx_unreceived_packets,
                                                uint32_t duplicate_packets)
{
    // Nothing to do
}


/// ISO access profile callback
__STATIC const iap_cb_t bap_bc_src_iap_cb =
{
        .cb_cmp_evt         = bap_bc_src_iap_cb_cmp_evt,
        .cb_us_enabled      = bap_bc_src_iap_cb_us_enabled,
        .cb_us_disabled     = bap_bc_src_iap_cb_us_disabled,
        .cb_bg_enabled      = bap_bc_src_iap_cb_bg_enabled,
        .cb_bg_disabled     = bap_bc_src_iap_cb_bg_disabled,
        .cb_dp_update       = bap_bc_src_iap_cb_dp_update,
        .cb_tm_cnt          = bap_bc_src_iap_cb_tm_cnt,
        .cb_quality_cmp_evt = bap_bc_src_iap_cb_quality_cmp_evt,
};


/*
 * ADAPTATION LAYER CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_per_adv_start function.
 *
 * if succeed the periodic advertising is started.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] grp_lid       Group Local Identifier
 * @param[in] status        Start status code (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_src_al_cb_start_cmp(uint8_t act_lid, uint16_t grp_lid, uint16_t status)
{
    bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);
    ASSERT_ERR((p_grp != NULL));
    if(p_grp != NULL)
    {
        // If periodic ADV start succeed, change group state
        if(status == GAP_ERR_NO_ERROR)
        {
            SETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE, BAP_BC_SRC_STATE_CONFIGURED);
        }

        // mark procedure over
        SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, false);

        // inform user of procedure complete
        p_bap_bc_src_env->p_cb->cb_cmp_evt(BAP_BC_SRC_ENABLE_PA, status, grp_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_per_adv_stop function or if
 *        the periodic advertising is stopped due to an external event.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] grp_lid       Group Local Identifier
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_src_al_cb_stopped(uint8_t act_lid, uint16_t grp_lid, uint16_t reason)
{
    bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);
    ASSERT_ERR((p_grp != NULL));
    if(p_grp != NULL)
    {
        // return back to idle state
        SETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE, BAP_BC_SRC_STATE_IDLE);

        // TODO FIXME if unexpected, and if stream started state procedure is into an unknown state
        // TODO FIXME possible race condition of having this event during stream start/stop procedure
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, false);
            // inform user of procedure complete
            p_bap_bc_src_env->p_cb->cb_cmp_evt(BAP_BC_SRC_DISABLE_PA, reason, grp_lid, 0);
        }
        // else TODO FIXME there is no way to inform application of an unexpected Periodic ADV stop
    }
}

/**
 ****************************************************************************************
 * @brief  Callback function called as result of @see gaf_al_per_adv_data_upd function
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] grp_lid       Group Local Identifier
 * @param[in] status        Data update satus code (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_src_al_cb_data_upd_cmp(uint8_t act_lid, uint16_t grp_lid, uint16_t status)
{
    bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);
    ASSERT_ERR((p_grp != NULL));
    if(p_grp != NULL)
    {
        // TODO implement
    }
}

/// Periodic advertising activity callback
__STATIC const gaf_al_per_adv_cb_t bap_bc_src_al_per_adv_cb =
{
        .cb_start_cmp    = bap_bc_src_al_cb_start_cmp,
        .cb_stopped      = bap_bc_src_al_cb_stopped,
        .cb_data_upd_cmp = bap_bc_src_al_cb_data_upd_cmp,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure broadcast source module
 *
 * @param[in] p_cb      Pointer to callback structure
 *
 * @return status of function execution (@see gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_src_configure(const bap_bc_src_cb_t* p_cb)
{
    // Status
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    if (p_bap_bc_src_env == NULL)
    {
        // Check provided parameters
        if ((p_cb != NULL) && (p_cb->cb_cmp_evt != NULL))
        {
            // Allocate environment for Basic Audio Profile Broadcast Source
            p_bap_bc_src_env = (bap_bc_src_env_t*)ke_malloc(sizeof(bap_bc_src_env_t), KE_MEM_ENV);

            if (p_bap_bc_src_env != NULL)
            {
                // Initialize allocated structure
                memset(p_bap_bc_src_env, 0, sizeof(bap_bc_src_env_t));

                // Connect to IAP module
                status = iap_intf_register(&p_bap_bc_src_env->iap_intf_lid, &bap_bc_src_iap_cb);

                // Sanity check
                ASSERT_WARN(status == GAF_ERR_NO_ERROR, 0, 0);
                if(status != GAF_ERR_NO_ERROR)
                {
                    // free environment memory
                    ke_free(p_bap_bc_src_env);
                    p_bap_bc_src_env = NULL;
                }
                else
                {
                    // force all grp_lid bit in bit field to "available" state
                    p_bap_bc_src_env->grp_free_bf = (CO_BIT(IAP_NB_STREAMS) - 1);
                    p_bap_bc_src_env->p_cb        = p_cb;
                }
            }
            else
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Initialize the Broadcast source module
 *
 * @param[in] init_type  Type of initialization (@see enum rwip_init_type)
 ****************************************************************************************
 */
void bap_bc_src_init(uint8_t init_type)
{
    if (p_bap_bc_src_env != NULL)
    {
        uint8_t grp_lid;

        // free group memory
        for(grp_lid = 0 ; grp_lid < IAP_NB_STREAMS ; grp_lid++)
        {
            bap_bc_src_group_cleanup(grp_lid);
        }

        ke_free(p_bap_bc_src_env);
        p_bap_bc_src_env = NULL;
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t bap_bc_src_add_group(uint8_t nb_streams, uint8_t nb_subgroups, const bap_bc_grp_param_t* p_grp_param,
                              const bap_bc_adv_param_t* p_adv_param, const bap_bc_per_adv_param_t* p_per_adv_param,
                              uint8_t* p_grp_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    bap_bc_src_grp_t* p_grp = NULL;
    co_buf_t* p_buf = NULL;

    do
    {
        iap_bg_param_t big_params;
        gaf_al_per_adv_param_t per_adv_params;
        uint16_t alloc_size = sizeof(bap_bc_src_grp_t)
                            + ((nb_streams + nb_subgroups) * sizeof(bap_bc_src_subgrp_stream_t));
        uint8_t grp_lid;
        uint8_t stream_lid;

        // check if broadcast source is supported
        if (p_bap_bc_src_env == NULL) break;

        // sanity check
        if(   (nb_streams < 1) || (nb_subgroups < 1) || (nb_subgroups > nb_streams)
           || (p_grp_param == NULL) || (p_adv_param == NULL) || (p_per_adv_param == NULL) || (p_grp_lid == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // check if group can be created
        if(p_bap_bc_src_env->grp_free_bf == 0)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // allocate buffer of IAP stream local identifiers
        if(co_buf_alloc(&p_buf, 0, nb_streams, 0) != CO_BUF_ERR_NO_ERROR)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // get an available group
        grp_lid = co_ctz(p_bap_bc_src_env->grp_free_bf);

        // Allocate group environment
        p_grp = (bap_bc_src_grp_t*) ke_malloc(alloc_size, KE_MEM_ENV);

        if(p_grp == NULL)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Initialize structure
        memset(p_grp, 0, alloc_size);

        // connect module with adaptation layer api for periodic ADV usage
        per_adv_params.adv_intv_min_slot        = p_adv_param->adv_intv_min_slot;
        per_adv_params.adv_intv_max_slot        = p_adv_param->adv_intv_max_slot;
        per_adv_params.per_adv_intv_min_frame   = p_per_adv_param->adv_intv_min_frame;
        per_adv_params.per_adv_intv_max_frame   = p_per_adv_param->adv_intv_max_frame;
        per_adv_params.disc_mode                = GAPM_ADV_MODE_BEACON;
        per_adv_params.own_addr_type            = GAPM_STATIC_ADDR;
        per_adv_params.chnl_map                 = p_adv_param->chnl_map;
        per_adv_params.phy_prim                 = p_adv_param->phy_prim;
        per_adv_params.phy_second               = p_adv_param->phy_second;
        per_adv_params.max_skip                 = 0;
        per_adv_params.adv_sid                  = p_adv_param->adv_sid;
        per_adv_params.max_tx_pwr               = GAF_AL_ADV_TX_POWER_DEFAULT;

        status = gaf_al_per_adv_create(grp_lid, &per_adv_params, &bap_bc_src_al_per_adv_cb,  &(p_grp->al_act_lid));
        if(status != GAF_ERR_NO_ERROR)
        {
            break;
        }

        big_params.common_param.sdu_intv_us = p_grp_param->sdu_intv_us;
        big_params.common_param.max_sdu     = p_grp_param->max_sdu;
        big_params.common_param.packing     = p_grp_param->packing;
        big_params.common_param.framing     = p_grp_param->framing;
        big_params.common_param.phy_bf      = p_grp_param->phy_bf;
        big_params.max_tlatency_ms          = p_grp_param->max_tlatency;
        big_params.rtn                      = p_grp_param->rtn;

        // put stream_lid list in a buffer
        status = iap_bg_add(&big_params, grp_lid, nb_streams, p_bap_bc_src_env->iap_intf_lid,
                            &(p_grp->iap_group_lid), co_buf_data(p_buf));

        // if an error occurs, remove periodic advertising activity
        if(status != GAF_ERR_NO_ERROR)
        {
            gaf_al_per_adv_remove(p_grp->al_act_lid);
            break;
        }

        // Initialize memory
        p_grp->nb_streams           = nb_streams;
        p_grp->nb_subgroups         = nb_subgroups;
        p_grp->codec_id.codec_id[0] = GAF_CODEC_TYPE_VENDOR; // consider that codec is vendor specific until it's configured
        SETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE, BAP_BC_SRC_STATE_IDLE);

        p_grp->adv_data_len = GAF_ADV_SVC_DATA_HEAD_LENGTH + GAF_ADV_GRP_MIN_LEN
                            + (GAF_ADV_SUBGRP_MIN_LEN * nb_subgroups)
                            + (GAF_ADV_STREAM_MIN_LEN * nb_streams);

//        { // Codec Initialization - keep same as group codec
//            uint8_t cursor;
//            for(cursor = 0 ; cursor < nb_subgroups ; cursor++)
//            {
//                p_grp->cfg.subgrp.codec_id.codec_id[0] = BAP_BC_SRC_SAME_CODEC;
//            }
//        }

        // Assign IAP stream_lid to stream structure
        for(stream_lid = 0 ; stream_lid < nb_streams ; stream_lid++)
        {
            bap_bc_src_stream_t* p_stream = &(p_grp->cfg[stream_lid].stream);
            p_stream->iap_stream_lid = co_buf_data(p_buf)[stream_lid];
            p_stream->sgrp_lid       = GAF_INVALID_LID;
        }

        // mark group unavailable
        p_bap_bc_src_env->grp_free_bf &= ~CO_BIT(grp_lid);
        p_bap_bc_src_env->p_grp[grp_lid] = p_grp;

        *p_grp_lid = grp_lid;
    } while(0);

    if((status != GAF_ERR_NO_ERROR) && (p_grp != NULL))
    {
        ke_free(p_grp);
    }

    if(p_buf != NULL)
    {
        co_buf_release(p_buf);
    }

    return (status);
}

uint16_t bap_bc_src_remove_group(uint8_t grp_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_IDLE) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // remove IAP
        status = iap_bg_remove(p_grp->iap_group_lid);
        if(status != GAP_ERR_NO_ERROR) break;

        // remove periodic ADV activity
        gaf_al_per_adv_remove(p_grp->al_act_lid);

        // perform a memory clean of group
        bap_bc_src_group_cleanup(grp_lid);
    } while(0);

    return (status);
}



uint16_t bap_bc_src_set_group(uint8_t grp_lid, uint32_t pres_delay_us, const gaf_codec_id_t* p_codec_id,
                              const void* p_cfg, const gaf_ltv_t* p_metadata)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        gaf_ltv_t* p_codec_cfg;
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_IDLE) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // sanity check
        if((p_codec_id == NULL) || (p_cfg == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // convert codec configuration in LTV format
        status = bap_codec_pack_cfg_ltv(p_codec_id, p_cfg, &p_codec_cfg);
        if(status != GAF_ERR_NO_ERROR) break;

        // handle reconfiguration of metadata
        if(p_grp->p_metadata != NULL)
        {
            p_grp->adv_data_len -= p_grp->p_metadata->len;
            #if (GAF_API_MSG)
            if(bap_msg_task_id != KE_TASK_INVALID)
            {
                ke_free((void*)p_grp->p_metadata);
            }
            #endif //(GAF_API_MSG)
        }

        // handle reconfiguration of codec
        if(p_grp->p_codec_cfg != NULL)
        {
            p_grp->adv_data_len -= p_grp->p_codec_cfg->len;
            ke_free(p_grp->p_codec_cfg);
        }

        // store new group properties
        p_grp->pres_delay_us = pres_delay_us;
        p_grp->codec_id           = *p_codec_id;
        p_grp->p_codec_cfg        = p_codec_cfg;
        p_grp->p_metadata         = p_metadata;

        // add size of new codec config and metadata
        if(p_metadata != NULL)
        {
            p_grp->adv_data_len += p_metadata->len;
        }
        p_grp->adv_data_len += p_codec_cfg->len;
    } while(0);

    return (status);
}

uint16_t bap_bc_src_set_subgroup(uint8_t grp_lid, uint8_t sgrp_lid, const gaf_ltv_t* p_metadata)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);
        bap_bc_src_subgrp_t* p_subgrp;

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_IDLE) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // sanity check
        if((sgrp_lid >= p_grp->nb_subgroups))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        p_subgrp = &(p_grp->cfg[p_grp->nb_streams + sgrp_lid].subgrp);


        // handle reconfiguration of metadata
        if(p_subgrp->p_metadata != NULL)
        {
            p_grp->adv_data_len    -= p_subgrp->p_metadata->len;
            #if (GAF_API_MSG)
            if(bap_msg_task_id != KE_TASK_INVALID)
            {
                ke_free((void*)p_subgrp->p_metadata);
            }
            #endif //(GAF_API_MSG)
        }

        // store new subgroup properties
        p_subgrp->p_metadata    = p_metadata;

        // add size of new metadata
        if(p_metadata != NULL)
        {
            p_grp->adv_data_len += p_metadata->len;
        }

        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

uint16_t bap_bc_src_set_stream(uint8_t grp_lid, uint8_t stream_lid, uint8_t sgrp_lid, uint8_t dp_id,
                               uint32_t ctl_delay_us, const gaf_ltv_t* p_cfg)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    co_buf_t* p_buf = NULL; // Buffer used for datapath configuration

    do
    {
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);
        bap_bc_src_stream_t* p_stream;
        bap_bc_src_subgrp_t* p_subgrp;
        iap_dp_config_t*     p_iap_cfg;

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_IDLE) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // sanity check
        if(   (stream_lid >= p_grp->nb_streams)
           || (sgrp_lid >= p_grp->nb_subgroups) )
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        p_stream = &(p_grp->cfg[stream_lid].stream);
        p_iap_cfg = &(p_stream->iap_cfg);

        p_iap_cfg->ctl_delay_us    = ctl_delay_us;
        memcpy(p_iap_cfg->codec_id,  &(p_grp->codec_id), GAF_CODEC_ID_LEN);
        p_iap_cfg->dp_id           = dp_id;
        p_iap_cfg->cfg_len         = p_grp->p_codec_cfg->len;
        p_iap_cfg->p_cfg           = &(p_grp->p_codec_cfg->data[0]);

        if(p_cfg != NULL)
        {
            p_iap_cfg->add_cfg_len = p_cfg->len;
            p_iap_cfg->p_add_cfg   = &(p_cfg->data[0]);
        }
        else
        {
            p_iap_cfg->add_cfg_len = 0;
            p_iap_cfg->p_add_cfg   = NULL;
        }

        // configure datapath
        status = iap_dp_config(p_stream->iap_stream_lid, IAP_DP_DIRECTION_INPUT, p_iap_cfg);
        if(status != GAF_ERR_NO_ERROR) break;

        // remove stream from previous group and put it in new one
        if(p_stream->sgrp_lid != GAF_INVALID_LID)
        {
            p_subgrp = &(p_grp->cfg[p_grp->nb_streams + p_stream->sgrp_lid].subgrp);
            p_subgrp->stream_lid_bf &= ~CO_BIT(stream_lid);
        }
        p_subgrp = &(p_grp->cfg[p_grp->nb_streams + sgrp_lid].subgrp);
        p_subgrp->stream_lid_bf |=  CO_BIT(stream_lid);

        // handle reconfiguration of codec configuration
        if(p_stream->p_codec_cfg != NULL)
        {
            p_grp->adv_data_len -= p_stream->p_codec_cfg->len;
            #if (GAF_API_MSG)
            if(bap_msg_task_id != KE_TASK_INVALID)
            {
                ke_free((void*)p_stream->p_codec_cfg);
            }
            #endif //(GAF_API_MSG)
        }

        // remove size of previous codec configuration
        // store new subgroup properties
        p_stream->p_codec_cfg    = p_cfg;
        p_stream->sgrp_lid       = sgrp_lid;
        // add size of new codec configuration
        p_grp->adv_data_len     += p_cfg->len;
    } while(0);

    if(p_buf != NULL)
    {
        co_buf_release(p_buf);
    }

    return (status);
}

uint16_t bap_bc_src_enable_pa(uint8_t grp_lid, uint8_t adv_data_len, uint8_t per_adv_data_len,
                              const uint8_t* p_adv_data, const uint8_t* p_per_adv_data)
{
    uint16_t status = GAF_ERR_NO_ERROR;
    co_buf_t* p_adv_data_buf = NULL;
    co_buf_t* p_per_adv_data_buf = NULL;

    do
    {
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);
        bap_bc_src_subgrp_t* p_subgrp;
        bap_bc_src_stream_t* p_stream;
        uint8_t* p_data;
        uint8_t stream_lid;
        uint8_t subgrp_lid;

        // check if group found
        if(p_grp == NULL)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_IDLE) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // sanity check
        if(   ((adv_data_len > 0)     && (p_adv_data == NULL))
           || ((per_adv_data_len > 0) && (p_per_adv_data == NULL)))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Check if all stream have a subgroup configured
        for(stream_lid = 0 ; stream_lid < p_grp->nb_streams ; stream_lid++)
        {
            p_stream = &(p_grp->cfg[stream_lid].stream);
            if(p_stream->sgrp_lid == GAF_INVALID_LID)
            {
                status = GAF_ERR_FAILED; // TODO does a specific error would be added
                break;
            }
        }
        if(status != GAF_ERR_NO_ERROR) break;

        // Check if all subgroup have at least one stream configured
        for(subgrp_lid = 0 ; subgrp_lid < p_grp->nb_subgroups ; subgrp_lid++)
        {
            p_subgrp = &(p_grp->cfg[p_grp->nb_streams + subgrp_lid].subgrp);
            if(p_subgrp->stream_lid_bf == 0)
            {
                status = GAF_ERR_FAILED; // TODO does a specific error would be added
                break;
            }
        }
        if(status != GAF_ERR_NO_ERROR) break;

        // ---  Create Advertising data buffer and Periodic Advertising data buffer

        // allocate buffer for advertising data
        if(co_buf_alloc(&p_adv_data_buf, 0,
                        GAP_AD_TOTAL_LEN(GAF_ADV_SVC_DATA_HEAD_LENGTH) + adv_data_len, 0) != CO_BUF_ERR_NO_ERROR)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // allocate buffer for periodic advertising data
        if(co_buf_alloc(&p_per_adv_data_buf, 0,
                        GAP_AD_TOTAL_LEN(p_grp->adv_data_len) + per_adv_data_len, 0) != CO_BUF_ERR_NO_ERROR)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // ---- Initiate advertising data ----
        p_data = co_buf_data(p_adv_data_buf);

        // Broadcast audio announcement
        *p_data = GAF_ADV_SVC_DATA_HEAD_LENGTH;
        p_data += 1;
        *p_data = GAP_AD_TYPE_SERVICE_16_BIT_DATA;
        p_data += 1;
        co_write16p(p_data, co_btohs(GATT_SVC_BCAST_AUDIO_ANNOUNCEMENT));
        p_data += 2;

        // Advertising data in LTV format
        memcpy(p_data, p_adv_data, adv_data_len);


        // ---- Initiate periodic advertising data ----
        p_data = co_buf_data(p_per_adv_data_buf);

        // Basic audio announcement
        *p_data = GAF_ADV_SVC_DATA_HEAD_LENGTH + p_grp->adv_data_len;
        p_data += 1;
        *p_data = GAP_AD_TYPE_SERVICE_16_BIT_DATA;
        p_data += 1;
        co_write16p(p_data, co_btohs(GATT_SVC_BASIC_AUDIO_ANNOUNCEMENT));
        p_data += 2;

        // -----------------
        // ---- Level 1 ----
        // -----------------
        // presentation delay
        co_write24p(p_data, co_htob24(p_grp->pres_delay_us));
        p_data += 3;
        // Codec ID
        memcpy(p_data, &(p_grp->codec_id), 5);
        p_data += 5;
        // Codec configuration
        {
            *p_data = p_grp->p_codec_cfg->len;
            p_data += 1;
            memcpy(p_data, p_grp->p_codec_cfg->data, p_grp->p_codec_cfg->len);
            p_data += p_grp->p_codec_cfg->len;
        }

        // Metadata
        if(p_grp->p_metadata != NULL)
        {
            *p_data = p_grp->p_metadata->len;
            p_data += 1;
            memcpy(p_data, p_grp->p_metadata->data, p_grp->p_metadata->len);
            p_data += p_grp->p_metadata->len;
        }
        else
        {
            *p_data = 0;
            p_data += 1;
        }
        // Number of subgroup
        *p_data = p_grp->nb_subgroups;
        p_data += 1;


        // -----------------
        // ---- Level 2 ----
        // -----------------
        for(subgrp_lid = 0 ; subgrp_lid < p_grp->nb_subgroups ; subgrp_lid++)
        {
            uint32_t stream_lid_bf;
            p_subgrp = &(p_grp->cfg[p_grp->nb_streams + subgrp_lid].subgrp);

            // Codec ID (TODO same as group for the moment)
            *p_data = GAF_CODEC_TYPE_SAME;
            p_data += 1;
            // Codec configuration (TODO same as group for the moment)
            *p_data = 0;
            p_data += 1;
            // Metadata
            if(p_subgrp->p_metadata != NULL)
            {
                *p_data = p_subgrp->p_metadata->len;
                p_data += 1;
                memcpy(p_data, p_subgrp->p_metadata->data, p_subgrp->p_metadata->len);
                p_data += p_subgrp->p_metadata->len;
            }
            else
            {
                *p_data = 0;
                p_data += 1;
            }

            // number of streams
            *p_data = CO_BIT_CNT(p_subgrp->stream_lid_bf);
            p_data += 1;

            // fill list of stream index - don't know why it's needed
            stream_lid_bf = p_subgrp->stream_lid_bf;
            while(stream_lid_bf != 0)
            {
                stream_lid     = co_ctz(stream_lid_bf);
                stream_lid_bf &= ~CO_BIT(stream_lid);
                // BIS Indices
                *p_data = stream_lid+1; // BIS Index = stream_lid + 1
                p_data += 1;
            }
        }

        // -----------------
        // ---- Level 3 ----
        // -----------------
        for(stream_lid = 0 ; stream_lid < p_grp->nb_streams ; stream_lid++)
        {
            p_stream =  &(p_grp->cfg[stream_lid].stream);

            // BIS Index
            *p_data = stream_lid+1; // BIS Index = stream_lid + 1
            p_data += 1;
            // codec configuration
            if(p_stream->p_codec_cfg != NULL)
            {
                *p_data = p_stream->p_codec_cfg->len;
                p_data += 1;
                memcpy(p_data, p_stream->p_codec_cfg->data, p_stream->p_codec_cfg->len);
                p_data += p_stream->p_codec_cfg->len;
            }
            else
            {
                *p_data = 0;
                p_data += 1;
            }
        }

        // Periodic Advertising data in LTV format
        memcpy(p_data, p_per_adv_data, per_adv_data_len);

        // ask for periodic ADV start
        status = gaf_al_per_adv_start(p_grp->al_act_lid, p_adv_data_buf, p_per_adv_data_buf);

        if(status != GAF_ERR_NO_ERROR) break;

        // Mark procedure busy
        SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, true);
    } while(0);


    // Release allocated buffers
    if(p_adv_data_buf != NULL)
    {
        co_buf_release(p_adv_data_buf);
    }
    if(p_per_adv_data_buf != NULL)
    {
        co_buf_release(p_per_adv_data_buf);
    }

    return (status);
}

uint16_t bap_bc_src_disable_pa(uint8_t grp_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_CONFIGURED) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // ask for periodic ADV start
        status = gaf_al_per_adv_stop(p_grp->al_act_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // Mark procedure busy
        SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, true);
    } while(0);

    return (status);
}

uint16_t bap_bc_src_enable(uint8_t grp_lid, const gaf_bcast_code_t* p_bcast_code)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        uint8_t per_adv_actv_idx;
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_CONFIGURED) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // retrieve Periodic ADV activity index
        per_adv_actv_idx = gaf_al_actv_idx_get(p_grp->al_act_lid);

        // Enable Broadcast group
        status = iap_bg_enable(p_grp->iap_group_lid, per_adv_actv_idx, (uint8_t*) p_bcast_code);
        if(status != GAF_ERR_NO_ERROR) break;

        // Mark procedure busy
        SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, true);
    } while(0);

    return (status);
}

uint16_t bap_bc_src_disable(uint8_t grp_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_STREAMING) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // Disable Broadcast group
        status = iap_bg_disable(p_grp->iap_group_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // Mark procedure busy
        SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, true);
    } while(0);

    return (status);
}

uint16_t bap_bc_src_start_streaming(uint8_t grp_lid, uint32_t stream_lid_bf)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_STREAMING) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // get list of stream to start - remove stream that doesn't exist
        stream_lid_bf = stream_lid_bf & (CO_BIT(p_grp->nb_streams) -1);
        // remove started streams
        stream_lid_bf = stream_lid_bf & ~(p_grp->started_stream_lid_bf);

        if(stream_lid_bf == 0)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Mark procedure busy
        SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, true);
        p_grp->proc_stream_lid_bf = stream_lid_bf;

        // start procedure
        bap_bc_src_stream_ctrl_continue(grp_lid, true, GAF_ERR_NO_ERROR);
        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

uint16_t bap_bc_src_stop_streaming(uint8_t grp_lid, uint32_t stream_lid_bf)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_src_grp_t* p_grp = bap_bc_src_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;

        // check group state
        if(GETF(p_grp->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_STREAMING) break;
        if(GETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // get list of stream to start - remove stream that doesn't exist
        stream_lid_bf = stream_lid_bf & (CO_BIT(p_grp->nb_streams) -1);
        // remove streams in stopped state
        stream_lid_bf = stream_lid_bf & p_grp->started_stream_lid_bf;

        if(stream_lid_bf == 0)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Mark procedure busy
        SETB(p_grp->info_bf, BAP_BC_SRC_INFO_IN_PROC, true);
        p_grp->proc_stream_lid_bf = stream_lid_bf;

        // start procedure
        bap_bc_src_stream_ctrl_continue(grp_lid, false, GAF_ERR_NO_ERROR);
        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}

#if (GAF_BAP_BC_ASSIST)
bool bap_bc_src_is_local(gap_per_adv_bdaddr_t* p_src_addr, uint8_t* p_pa_lid)
{
    // Indicate if Group is local
    bool is_local = false;
    // Group local index
    uint8_t grp_lid;

    for (grp_lid = 0; grp_lid < IAP_NB_STREAMS; grp_lid++)
    {
        // Pointer to Group information structure
        bap_bc_src_grp_t* p_grp_info = bap_bc_src_grp_get(grp_lid);
        // Pointer to address
        uint8_t* p_addr;
        // Address type
        uint8_t addr_type;
        // Advertising SID
        uint8_t adv_sid;

        if (p_grp_info == NULL)
        {
            break;
        }

        // Check Group state
        if (GETF(p_grp_info->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_IDLE)
        {
            break;
        }

        gaf_al_per_adv_get_addr(p_grp_info->al_act_lid, &p_addr, &addr_type, &adv_sid);

        if ((adv_sid == p_src_addr->adv_sid)
                && (addr_type == p_src_addr->addr_type)
                && !memcmp(p_addr, &p_src_addr->addr, GAP_BD_ADDR_LEN))
        {
            is_local = true;
            break;
        }
    }

    return (is_local);
}

uint16_t bap_bc_src_get_grp_addr(uint8_t grp_lid, uint8_t** pp_addr, uint8_t* p_addr_type, uint8_t* p_adv_sid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        // Pointer to Group information structure
        bap_bc_src_grp_t* p_grp_info = bap_bc_src_grp_get(grp_lid);

        // Check if indicated Group has been found
        if (p_grp_info == NULL)
        {
            break;
        }

        // Check Group state
        if (GETF(p_grp_info->info_bf, BAP_BC_SRC_INFO_STATE) != BAP_BC_SRC_STATE_STREAMING)
        {
            break;
        }

        // Get required information
        status = gaf_al_per_adv_get_addr(p_grp_info->al_act_lid, pp_addr, p_addr_type, p_adv_sid);
    } while (0);

    return (status);
}
#endif //(GAF_BAP_BC_ASSIST)

#endif //(GAF_BAP_BC_SRC)

/// @} BAP_BC_SRC
