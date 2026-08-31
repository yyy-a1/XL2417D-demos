/**
 ****************************************************************************************
 *
 * @file bap_bc_sink.c
 *
 * @brief Basic Audio Profile - Broadcast Sink
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SINK Basic Audio Profile - Broadcast Sink
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_sink.h"      // Basic Audio Profile - Broadcast Source Definitions

#if (GAF_BAP_BC_SINK)

#include "bap_bc_int.h"      // Basic Audio Profile - Broadcast internal API
#include "co_utils.h"        // Bit field manipulation
#include "co_endian.h"       // For packing/unpacking
#include "gaf_al.h"          // GAF adaptation layer API
#include "gapm_msg.h"        // GAP defines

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

/*
 * EXTERNAL VARIABLES
 ****************************************************************************************
 */

/*
 * DEFINES
 ****************************************************************************************
 */


/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Bit field that contains information about the group
enum bap_bc_sink_info_bf
{
    /// True if a procedure is on-going for the group, False else
    BAP_BC_SINK_INFO_IN_PROC_POS     = 0,
    BAP_BC_SINK_INFO_IN_PROC_BIT     = 0x01,
    /// True if Broadcast sync has been established
    BAP_BC_SINK_INFO_ESTABLISHED_POS = 1,
    BAP_BC_SINK_INFO_ESTABLISHED_BIT = 0x02,
    #if (GAF_BAP_BC_DELEG)
    /// True if BIG sink establishment has been requested
    BAP_BC_SINK_INFO_ESTAB_REQ_POS   = 2,
    BAP_BC_SINK_INFO_ESTAB_REQ_BIT   = 0x04,
    /// True if BIG sink disable has been requested
    BAP_BC_SINK_INFO_DISABLE_REQ_POS = 3,
    BAP_BC_SINK_INFO_DISABLE_REQ_BIT = 0x08,
    #endif // (GAF_BAP_BC_DELEG)
};

/// User that requests BIG Sink establishment
enum bap_bc_sink_user
{
    /// Upper layer software or application
    BAP_BC_SINK_USER_APPLI,
    #if (GAF_BAP_BC_DELEG)
    /// initiated by delegator
    BAP_BC_SINK_USER_DELEG,
    #endif // (GAF_BAP_BC_DELEG)
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */


/// Stream information
typedef struct bap_bc_sink_stream
{
    /// IAP configuration
    iap_dp_config_t         iap_cfg;
    /// Codec configuration in LTV format
    gaf_ltv_t*              p_ltv_cfg; // TODO can be removed if iap_cfg uses this structure.
    /// IAP Stream Local Identifier
    uint8_t                 iap_stream_lid;
} bap_bc_sink_stream_t;

/// Structure that contains group information
typedef struct bap_bc_sink_grp
{
    /// Bit field that contains position of stream in group which are synchronized
    uint32_t                stream_pos_bf;
    /// Bit field of started streams
    uint32_t                started_stream_pos_bf;
    /// Bit field of busy streams
    uint32_t                busy_stream_pos_bf;
    /// IAP group local identifier
    uint8_t                 iap_group_lid;
    /// Information bit field about broadcast group (@see enum bap_bc_src_info_bf)
    uint8_t                 info_bf;
    /// User that requests BIG Sink establishment (@see enum bap_bc_sink_user)
    uint8_t                 user;
    #if (GAF_BAP_BC_DELEG)
    /// Delegator source local identifier
    uint8_t                 src_lid;
    #endif // (GAF_BAP_BC_DELEG)
    /// Stream information
    bap_bc_sink_stream_t    streams[__ARRAY_EMPTY];
} bap_bc_sink_grp_t;

/// Content of Broadcast sink environment
typedef struct bap_bc_sink_env
{
    /// Pointers to group information
    bap_bc_sink_grp_t*      p_grp[IAP_NB_STREAMS];
    /// Callback set configured by Broadcast sink user
    const bap_bc_sink_cb_t* p_cb;
    /// Bit field used to know if a group local index is available for group adding.
    uint32_t                grp_free_bf;
    /// IAP interface local identifier
    uint8_t                 iap_intf_lid;
} bap_bc_sink_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Variable that contains Broadcast sink environment
__STATIC bap_bc_sink_env_t* p_bap_bc_sink_env = NULL;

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
__STATIC bap_bc_sink_grp_t* bap_bc_sink_grp_get(uint8_t grp_lid)
{
    bap_bc_sink_grp_t* p_grp = NULL;
    if((p_bap_bc_sink_env != NULL) && (grp_lid < IAP_NB_STREAMS))
    {
        p_grp = p_bap_bc_sink_env->p_grp[grp_lid];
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
__STATIC void bap_bc_sink_group_cleanup(uint8_t grp_lid)
{
    bap_bc_sink_grp_t* p_grp = p_bap_bc_sink_env->p_grp[grp_lid];

    if(p_grp != NULL)
    {
        uint8_t stream_lid;
        uint8_t nb_stream = CO_BIT_CNT(p_grp->stream_pos_bf);

        // Clean-up codec configuration
        for(stream_lid = 0 ; stream_lid < nb_stream ; stream_lid++)
        {
            bap_bc_sink_stream_t* p_stream = &(p_grp->streams[stream_lid]);

            if(p_stream->p_ltv_cfg != NULL)
            {
                ke_free((void*) p_stream->p_ltv_cfg);
            }
        }

        ke_free(p_grp);
        p_bap_bc_sink_env->p_grp[grp_lid] = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief Allocate structure for a new BIG Sink Group
 *
 * @param[in]  stream_pos_bf     Stream position bit field indicating streams to synchronize with.
 * @param[out] p_grp_lid         Pointer at which allocated Group local index is returned
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_sink_grp_add(uint32_t stream_pos_bf, uint8_t* p_grp_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;
    bap_bc_sink_grp_t* p_grp = NULL;

    do
    {
        uint8_t nb_streams = CO_BIT_CNT(stream_pos_bf);
        uint16_t alloc_size = sizeof(bap_bc_sink_grp_t) + ((nb_streams) * sizeof(bap_bc_sink_stream_t));
        uint8_t grp_lid;

        // check if broadcast source is supported
        if (p_bap_bc_sink_env == NULL) break;

        // sanity check
        if(nb_streams < 1)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // check if group can be created
        if(p_bap_bc_sink_env->grp_free_bf == 0)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // get an available group
        grp_lid = co_ctz(p_bap_bc_sink_env->grp_free_bf);

        // Allocate group environment
        p_grp = (bap_bc_sink_grp_t*) ke_malloc(alloc_size, KE_MEM_ENV);

        if(p_grp == NULL)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Initialize structure
        memset(p_grp, 0, alloc_size);
        p_grp->stream_pos_bf = stream_pos_bf;
        p_grp->user          = BAP_BC_SINK_USER_APPLI;

        // mark group unavailable
        p_bap_bc_sink_env->grp_free_bf &= ~CO_BIT(grp_lid);
        p_bap_bc_sink_env->p_grp[grp_lid] = p_grp;

        // mark procedure on-going
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC, true);

        *p_grp_lid = grp_lid;
        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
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
uint8_t bap_bc_sink_grp_lid_get(uint8_t iap_group_lid)
{
    uint8_t ret_grp_lid = GAF_INVALID_LID;
    if(p_bap_bc_sink_env != NULL)
    {
        bap_bc_sink_grp_t* p_grp = NULL;
        uint8_t grp_lid;
        for(grp_lid = 0 ; grp_lid < IAP_NB_STREAMS; grp_lid++)
        {
            p_grp = p_bap_bc_sink_env->p_grp[grp_lid];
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
__STATIC void bap_bc_sink_iap_cb_cmp_evt(uint8_t intf_lid, uint16_t cmd_code, uint16_t status,
                                        uint8_t group_lid, uint8_t stream_lid)
{
    uint8_t grp_lid = bap_bc_sink_grp_lid_get(group_lid);
    bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(grp_lid);

    if(p_grp != NULL)
    {
        switch(cmd_code)
        {
            case IAP_BG_SYNC:
            {
                // remove procedure lock
                SETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC, false);

                // If Broadcast sink failed, inform application, else wait for cb_bg_enabled
                if(status != GAP_ERR_NO_ERROR)
                {
                    uint8_t sync_state;

                    switch(status)
                    {
                        case IAP_ERR_CANCELLED: { sync_state = BAP_BC_SINK_CANCELLED; } break;
                        default:                { sync_state = BAP_BC_SINK_FAILED;    } break;
                    }

                    #if(GAF_BAP_BC_DELEG)
                    if(p_grp->user == BAP_BC_SINK_USER_DELEG)
                    {
                        // Update status for delegator
                        const bap_bc_sink_int_cb_t* p_cb = bap_bc_deleg_sink_itf_get();
                        p_cb->cb_status(grp_lid, p_grp->src_lid, sync_state, 0);
                    }
                    #endif //(GAF_BAP_BC_DELEG)

                    // group can be cleaned-up
                    bap_bc_sink_group_cleanup(grp_lid);

                    // inform user of procedure complete
                    p_bap_bc_sink_env->p_cb->cb_status(grp_lid, sync_state, 0, NULL);
                }
            } break;
            case IAP_BG_DISABLE:
            {
                // ignore - cb_bg_disabled is sufficient
            } break;
            default: { /* Ignore */ } break;
        }

        #if(GAF_BAP_BC_DELEG)
        if(p_grp->user == BAP_BC_SINK_USER_DELEG)
        {
            const bap_bc_sink_int_cb_t* p_cb = bap_bc_deleg_sink_itf_get();
            p_cb->cb_cmp_evt(grp_lid,  p_grp->src_lid, cmd_code == IAP_BG_SYNC ? BAP_BC_SINK_ENABLE : BAP_BC_SINK_DISABLE, status);
        }
        #endif //(GAF_BAP_BC_DELEG)
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when an unicast stream has been enabled
 *
 * @param[in] stream_lid    Stream local index
 ****************************************************************************************
 */
__STATIC void bap_bc_sink_iap_cb_us_enabled(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid,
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
__STATIC void bap_bc_sink_iap_cb_us_disabled(uint8_t intf_lid, uint8_t stream_lid, uint8_t reason)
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
__STATIC void bap_bc_sink_iap_cb_bg_enabled(uint8_t intf_lid, uint8_t group_lid, iap_bg_config_t* p_cfg)
{
    uint8_t grp_lid = bap_bc_sink_grp_lid_get(group_lid);
    bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(grp_lid);

    if(p_grp != NULL)
    {
        // Mark broadcast sink established
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_ESTABLISHED, true);

        #if(GAF_BAP_BC_DELEG)
        if(p_grp->user == BAP_BC_SINK_USER_DELEG)
        {
            // Update status for delegator
            const bap_bc_sink_int_cb_t* p_cb = bap_bc_deleg_sink_itf_get();
            p_cb->cb_status(grp_lid, p_grp->src_lid, BAP_BC_SINK_ESTABLISHED, p_grp->stream_pos_bf);
        }
        #endif //(GAF_BAP_BC_DELEG)

        // inform user of procedure complete
        p_bap_bc_sink_env->p_cb->cb_status(grp_lid, BAP_BC_SINK_ESTABLISHED, p_grp->stream_pos_bf, p_cfg);
    }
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
__STATIC void bap_bc_sink_iap_cb_bg_disabled(uint8_t intf_lid, uint8_t group_lid, uint8_t reason)
{
    uint8_t grp_lid = bap_bc_sink_grp_lid_get(group_lid);
    bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(grp_lid);

    if(p_grp != NULL)
    {
        uint8_t state;
        uint32_t stream_pos_bf = p_grp->stream_pos_bf;
        // Mark broadcast sink established
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_ESTABLISHED, true);

        switch(reason)
        {
            case IAP_REASON_UPPER_REQUEST: { state = BAP_BC_SINK_UPPER_TERMINATE; } break;
            case IAP_REASON_PEER_REQUEST:  { state = BAP_BC_SINK_PEER_TERMINATE;  } break;
            case IAP_REASON_MIC_ERROR:     { state = BAP_BC_SINK_MIC_FAILURE;     } break;
            case IAP_REASON_SYNC_LOST:
            default:                       { state = BAP_BC_SINK_LOST;            } break;
        }

        #if(GAF_BAP_BC_DELEG)
        if(p_grp->user == BAP_BC_SINK_USER_DELEG)
        {
            // Update status for delegator
            const bap_bc_sink_int_cb_t* p_cb = bap_bc_deleg_sink_itf_get();
            p_cb->cb_status(grp_lid, p_grp->src_lid, state, stream_pos_bf);
        }
        #endif //(GAF_BAP_BC_DELEG)

        // group can be cleaned-up
        bap_bc_sink_group_cleanup(grp_lid);

        // inform user of procedure complete
        p_bap_bc_sink_env->p_cb->cb_status(grp_lid, state, stream_pos_bf, NULL);
    }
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
__STATIC void bap_bc_sink_iap_cb_dp_update(uint8_t intf_lid, uint8_t iap_group_lid, uint8_t iap_stream_lid, uint8_t dp_update,
                                           uint8_t direction, uint16_t status)
{
    uint8_t grp_lid = bap_bc_sink_grp_lid_get(iap_group_lid);
    bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(grp_lid);

    if(p_grp != NULL)
    {
        bap_bc_sink_stream_t* p_stream;
        uint8_t nb_stream = CO_BIT_CNT(p_grp->stream_pos_bf);
        uint8_t stream_lid;
        uint16_t cmd_code = (dp_update == IAP_DP_UPDATE_SETUP) ? BAP_BC_SINK_START_STREAMING : BAP_BC_SINK_STOP_STREAMING;
        uint32_t stream_pos_bf = p_grp->stream_pos_bf;
        uint8_t stream_pos = 0;

        for(stream_lid = 0 ; stream_lid < nb_stream ; stream_lid++)
        {
            // retrieve stream positin
            stream_pos     = co_ctz(stream_pos_bf);
            stream_pos_bf &= ~CO_BIT(stream_pos);
            stream_pos    +=1; //  stream pos bit 0 represents stream pos = 1
            // and stream local index
            p_stream  = &(p_grp->streams[stream_lid]);
            if(p_stream->iap_stream_lid == iap_stream_lid) break;
        }

        ASSERT_WARN(stream_lid < nb_stream, iap_group_lid, iap_stream_lid);

        // update
        if(status == GAP_ERR_NO_ERROR)
        {
            switch(dp_update)
            {
                case IAP_DP_UPDATE_SETUP:  { p_grp->started_stream_pos_bf |=  CO_BIT(stream_lid); } break;
                case IAP_DP_UPDATE_REMOVE: { p_grp->started_stream_pos_bf &= ~CO_BIT(stream_lid); } break;
                default:                   { ASSERT_ERR(0);                                       } break;
            }
        }

        // mark stream modification available
        p_grp->busy_stream_pos_bf &= ~CO_BIT(stream_lid);

        // inform upper layer that stream procedure is over
        p_bap_bc_sink_env->p_cb->cb_cmp_evt(cmd_code, status, grp_lid, stream_pos);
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
__STATIC void bap_bc_sink_iap_cb_tm_cnt(uint8_t intf_lid, uint8_t stream_lid, uint32_t nb_rx,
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
__STATIC void bap_bc_sink_iap_cb_quality_cmp_evt(uint8_t intf_lid, uint16_t status, uint8_t stream_lid,
                                                uint32_t tx_unacked_packets, uint32_t tx_flushed_packets,
                                                uint32_t tx_last_subevent_packets, uint32_t retransmitted_packets,
                                                uint32_t crc_error_packets, uint32_t rx_unreceived_packets,
                                                uint32_t duplicate_packets)
{
    // Nothing to do
}


/// ISO access profile callback
__STATIC const iap_cb_t bap_bc_sink_iap_cb =
{
        .cb_cmp_evt         = bap_bc_sink_iap_cb_cmp_evt,
        .cb_us_enabled      = bap_bc_sink_iap_cb_us_enabled,
        .cb_us_disabled     = bap_bc_sink_iap_cb_us_disabled,
        .cb_bg_enabled      = bap_bc_sink_iap_cb_bg_enabled,
        .cb_bg_disabled     = bap_bc_sink_iap_cb_bg_disabled,
        .cb_dp_update       = bap_bc_sink_iap_cb_dp_update,
        .cb_tm_cnt          = bap_bc_sink_iap_cb_tm_cnt,
        .cb_quality_cmp_evt = bap_bc_sink_iap_cb_quality_cmp_evt,
};


/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure broadcast source module
 *
 * @param[in] role_bf   BAP requested role bit field (@see enum bap_role_bf)
 * @param[in] p_cb      Pointer to callback structure
 *
 * @return status of function execution (@see gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_configure(uint32_t role_bf, const bap_bc_sink_cb_t* p_cb)
{
    // Status
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    if (p_bap_bc_sink_env == NULL)
    {
        // Check provided parameters
        if ((p_cb != NULL) && (p_cb->cb_cmp_evt != NULL) && (p_cb->cb_status != NULL))
        {
            // Allocate environment for Basic Audio Profile Broadcast Source
            p_bap_bc_sink_env = (bap_bc_sink_env_t*)ke_malloc(sizeof(bap_bc_sink_env_t), KE_MEM_ENV);

            if (p_bap_bc_sink_env != NULL)
            {
                // Initialize allocated structure
                memset(p_bap_bc_sink_env, 0, sizeof(bap_bc_sink_env_t));

                // Connect to IAP module
                status = iap_intf_register(&p_bap_bc_sink_env->iap_intf_lid, &bap_bc_sink_iap_cb);

                // Sanity check
                ASSERT_WARN(status == GAF_ERR_NO_ERROR, 0, 0);
                if(status != GAF_ERR_NO_ERROR)
                {
                    // free environment memory
                    ke_free(p_bap_bc_sink_env);
                    p_bap_bc_sink_env = NULL;
                }
                else
                {
                    // force all grp_lid bit in bit field to "available" state
                    p_bap_bc_sink_env->grp_free_bf = (CO_BIT(IAP_NB_STREAMS) - 1);
                    p_bap_bc_sink_env->p_cb        = p_cb;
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
void bap_bc_sink_init(uint8_t init_type)
{
    if (p_bap_bc_sink_env != NULL)
    {
        uint8_t grp_lid;

        // free group memory
        for(grp_lid = 0 ; grp_lid < IAP_NB_STREAMS ; grp_lid++)
        {
            bap_bc_sink_group_cleanup(grp_lid);
        }

        ke_free(p_bap_bc_sink_env);
        p_bap_bc_sink_env = NULL;
    }
}

#if (GAF_BAP_BC_DELEG)
uint16_t bap_bc_sink_enable_from_deleg(uint8_t pa_lid, uint8_t src_lid, uint32_t stream_pos_bf,
                                       const gaf_bcast_code_t* p_bcast_code, uint8_t mse, uint16_t timeout,
                                       uint8_t* p_grp_lid)
{
    uint16_t status = bap_bc_sink_enable(pa_lid, stream_pos_bf, p_bcast_code, mse, timeout, p_grp_lid);

    // if succeed, overwrite user and source local identifier
    if(status == GAF_ERR_NO_ERROR)
    {
        bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(*p_grp_lid);
        ASSERT_ERR(p_grp != NULL);

        p_grp->src_lid = src_lid;
        p_grp->user    = BAP_BC_SINK_USER_DELEG;
    }

    return (status);
}


uint16_t bap_bc_sink_enable_req_from_deleg(uint8_t src_lid, uint8_t con_lid, uint32_t stream_pos_bf, uint8_t* p_grp_lid)
{
    uint16_t status = bap_bc_sink_grp_add(stream_pos_bf, p_grp_lid);

    // if succeed, overwrite user and source local identifier
    if(status == GAF_ERR_NO_ERROR)
    {
        bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(*p_grp_lid);
        ASSERT_ERR(p_grp != NULL);

        p_grp->src_lid = src_lid;
        p_grp->user    = BAP_BC_SINK_USER_DELEG;

        // mark procedure on-going
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC,   true);
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_ESTAB_REQ, true);

        p_bap_bc_sink_env->p_cb->cb_enable_req(*p_grp_lid, src_lid, con_lid, stream_pos_bf);
    }

    return (status);
}


uint16_t bap_bc_sink_disable_req_from_deleg(uint8_t grp_lid, uint8_t src_lid, uint8_t con_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;
        // ensure that BIG is handled by delegator
        if(p_grp->user != BAP_BC_SINK_USER_DELEG) break;

        // check group state
        if(GETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // mark procedure on-going
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC,     true);
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_DISABLE_REQ, true);

        p_bap_bc_sink_env->p_cb->cb_disable_req(grp_lid, src_lid, con_lid);
        status = GAF_ERR_NO_ERROR;
    } while(0);

    return (status);
}
#endif // (GAF_BAP_BC_DELEG)

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */
uint16_t bap_bc_sink_enable(uint8_t pa_lid, uint32_t stream_pos_bf, const gaf_bcast_code_t* p_bcast_code,
                            uint8_t mse, uint16_t timeout, uint8_t* p_grp_lid)
{
    uint16_t status;
    bap_bc_sink_grp_t* p_grp = NULL;
    uint8_t grp_lid;

    do
    {
        uint8_t nb_streams = CO_BIT_CNT(stream_pos_bf);
        uint8_t stream_lid;
        uint8_t sync_actv_lid = gaf_al_actv_idx_get(pa_lid);
        uint8_t stream_lids[IAP_NB_STREAMS];

        // create group
        status = bap_bc_sink_grp_add(stream_pos_bf, &grp_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // retrieve environment
        p_grp = bap_bc_sink_grp_get(grp_lid);

        // put stream_lid list in a buffer
        status = iap_bg_sync(p_bcast_code->bcast_code,  stream_pos_bf, timeout, grp_lid, sync_actv_lid, mse,
                             p_bap_bc_sink_env->iap_intf_lid,  &(p_grp->iap_group_lid),  stream_lids);
        if(status != GAF_ERR_NO_ERROR) break;

        // Assign IAP stream_lid to stream structure
        for(stream_lid = 0 ; stream_lid < nb_streams ; stream_lid++)
        {
            bap_bc_sink_stream_t* p_stream = &(p_grp->streams[stream_lid]);
            p_stream->iap_stream_lid = stream_lids[stream_lid];
        }

        // mark procedure on-going
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC, true);

        *p_grp_lid = grp_lid;
    } while(0);

    if((status != GAF_ERR_NO_ERROR) && (p_grp != NULL))
    {
        p_bap_bc_sink_env->grp_free_bf |= CO_BIT(grp_lid);
        p_bap_bc_sink_env->p_grp[grp_lid] = NULL;
        ke_free(p_grp);
    }

    return (status);
}

uint16_t bap_bc_sink_disable(uint8_t grp_lid)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(grp_lid);

        // check if group found
        if(p_grp == NULL) break;


        // check group state
        if(GETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // disable group
        status = iap_bg_disable(p_grp->iap_group_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // mark procedure on-going
        SETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC, true);
    } while(0);

    return (status);
}

uint16_t bap_bc_sink_start_streaming(uint8_t grp_lid, uint8_t stream_pos, const gaf_codec_id_t* p_codec_id, uint8_t dp_id,
                                     uint32_t ctl_delay_us, const void* p_cfg)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(grp_lid);
        bap_bc_sink_stream_t* p_stream;
        iap_dp_config_t* p_iap_cfg;
        uint8_t  stream_lid;
        uint32_t stream_bit;
        uint32_t stream_pos_bf;

        if((stream_pos == 0) || (stream_pos > BLE_BIS_MAX_NB) || (p_codec_id == NULL) || (p_cfg == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
        }

        // check if group found
        if(p_grp == NULL) break;

        stream_bit = CO_BIT(stream_pos-1);

        // check group state
        if(   GETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC)
           || ((p_grp->busy_stream_pos_bf & stream_bit) != 0))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // Check if stream is established and check if stream not already started
        if(   !GETB(p_grp->info_bf, BAP_BC_SINK_INFO_ESTABLISHED)
           && (p_grp->started_stream_pos_bf & stream_bit) != 0)
        {
            break;
        }

        // check if stream is synchronized
        if((stream_bit & p_grp->stream_pos_bf) == 0) break;

        // retrieve stream_lid (count number of bit before current stream_bit)
        stream_pos_bf = p_grp->stream_pos_bf & (stream_bit-1);
        stream_lid    = CO_BIT_CNT(stream_pos_bf);

        // Retrieve stream information
        p_stream = &(p_grp->streams[stream_lid]);
        p_iap_cfg = &(p_stream->iap_cfg);

        p_iap_cfg->ctl_delay_us    = ctl_delay_us;
        p_iap_cfg->dp_id           = dp_id;
        memcpy(p_iap_cfg->codec_id, p_codec_id, GAF_CODEC_ID_LEN);

        // reconfigure
        if(p_stream->p_ltv_cfg != NULL)
        {
            ke_free((void*) p_stream->p_ltv_cfg);
            p_stream->p_ltv_cfg = NULL;
        }

        // convert codec configuration in LTV format
        status = bap_codec_pack_cfg_ltv(p_codec_id, p_cfg, &p_stream->p_ltv_cfg);
        if(status != GAF_ERR_NO_ERROR) break;

        p_iap_cfg->cfg_len = p_stream->p_ltv_cfg->len;
        p_iap_cfg->p_cfg   = &(p_stream->p_ltv_cfg->data[0]);

        // Configure datapath
        status = iap_dp_config(p_stream->iap_stream_lid, IAP_DP_DIRECTION_OUTPUT, p_iap_cfg);
        if(status != GAF_ERR_NO_ERROR) break;

        // Start stream
        status = iap_dp_setup(p_stream->iap_stream_lid, IAP_DP_DIRECTION_OUTPUT);
        if(status != GAF_ERR_NO_ERROR) break;

        // mark stream busy
        p_grp->busy_stream_pos_bf |= stream_bit;
    } while(0);

    return (status);
}

uint16_t bap_bc_sink_stop_streaming(uint8_t grp_lid, uint8_t stream_pos)
{
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        bap_bc_sink_grp_t* p_grp = bap_bc_sink_grp_get(grp_lid);
        bap_bc_sink_stream_t* p_stream;
        uint8_t  stream_lid;
        uint32_t stream_bit;
        uint32_t stream_pos_bf;

        if(stream_pos == 0 || stream_pos > BLE_BIS_MAX_NB)
        {
            status = GAF_ERR_INVALID_PARAM;
        }

        // check if group found
        if(p_grp == NULL) break;

        stream_bit = CO_BIT(stream_pos-1);

        // check group state
        if(   GETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC)
           && ((p_grp->busy_stream_pos_bf & stream_bit) != 0))
        {
            status = GAF_ERR_BUSY;
            break;
        }

        // if stream not start ==> reject
        if((p_grp->started_stream_pos_bf & stream_bit) == 0)
        {
            break;
        }

        // retrieve stream_lid (count number of bit before current stream_bit)
        stream_pos_bf = p_grp->stream_pos_bf & (stream_bit-1);
        stream_lid    = CO_BIT_CNT(stream_pos_bf);

        // Retrieve stream information
        p_stream = &(p_grp->streams[stream_lid]);

        // Stop stream
        status = iap_dp_remove(stream_lid, IAP_DP_DIRECTION_OUTPUT);
        if(status != GAF_ERR_NO_ERROR) break;

        // Remove memory no more needed
        if(p_stream->p_ltv_cfg != NULL)
        {
            ke_free((void*) p_stream->p_ltv_cfg);
            p_stream->p_ltv_cfg = NULL;
        }

        // mark stream busy
        p_grp->busy_stream_pos_bf |= stream_bit;
    } while(0);

    return (status);
}

uint16_t bap_bc_sink_enable_cfm(uint8_t grp_lid, bool accept, uint16_t timeout_s, uint8_t mse)
{
    uint16_t status = GAF_ERR_LOCAL_NOT_SUPPORT;

    #if (GAF_BAP_BC_DELEG)
    bap_bc_sink_grp_t* p_grp = NULL;

    do
    {
        uint8_t pa_lid;
        const bap_bc_sink_int_cb_t* p_cb;
        const gaf_bcast_code_t* p_bcast_code;

        // retrieve environment
        p_grp = bap_bc_sink_grp_get(grp_lid);
        // check that procedure is on-going
        if(   (p_grp == NULL) || (p_grp->user != BAP_BC_SINK_USER_DELEG)
           || !GETB(p_grp->info_bf, BAP_BC_SINK_INFO_ESTAB_REQ))
        {
            p_grp = NULL;
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // retrieve broadcast code and pa_lid
        p_cb   = bap_bc_deleg_sink_itf_get();
        status = p_cb->cb_info_get(grp_lid, p_grp->src_lid, &pa_lid, &p_bcast_code);
        if(status != GAF_ERR_NO_ERROR) break;

        if(accept)
        {
            uint8_t stream_lid;
            uint8_t stream_lids[IAP_NB_STREAMS];
            uint8_t sync_actv_lid = gaf_al_actv_idx_get(pa_lid);
            uint8_t nb_streams = CO_BIT_CNT(p_grp->stream_pos_bf);

            // retrieve activity index
            sync_actv_lid = gaf_al_actv_idx_get(pa_lid);
            if(sync_actv_lid == GAP_INVALID_ACTV_IDX)
            {
                status = GAF_ERR_FAILED;
                break;
            }

            // put stream_lid list in a buffer
            status = iap_bg_sync(p_bcast_code->bcast_code, p_grp->stream_pos_bf, timeout_s, grp_lid, sync_actv_lid, mse,
                                 p_bap_bc_sink_env->iap_intf_lid,  &(p_grp->iap_group_lid),  stream_lids);
            if(status != GAF_ERR_NO_ERROR) break;

            // Assign IAP stream_lid to stream structure
            for(stream_lid = 0 ; stream_lid < nb_streams ; stream_lid++)
            {
                bap_bc_sink_stream_t* p_stream = &(p_grp->streams[stream_lid]);
                p_stream->iap_stream_lid = stream_lids[stream_lid];
            }
        }
    } while(0);

    if(p_grp != NULL)
    {
        uint8_t src_lid = p_grp->src_lid;
        const bap_bc_sink_int_cb_t* p_cb;

        if((status != GAF_ERR_NO_ERROR) || !accept)
        {
            // remove group
            p_bap_bc_sink_env->grp_free_bf |= CO_BIT(grp_lid);
            p_bap_bc_sink_env->p_grp[grp_lid] = NULL;
            ke_free(p_grp);
        }

        // Inform that establishment failed
        p_cb = bap_bc_deleg_sink_itf_get();
        p_cb->cb_cmp_evt(grp_lid, src_lid, BAP_BC_SINK_ENABLE, (!accept ? GAF_ERR_FAILED : status));
    }
    #endif // (GAF_BAP_BC_DELEG)

    return (status);
}

uint16_t bap_bc_sink_disable_cfm(uint8_t grp_lid, bool accept)
{
    uint16_t status = GAF_ERR_LOCAL_NOT_SUPPORT;
    bap_bc_sink_grp_t* p_grp = NULL;

    #if (GAF_BAP_BC_DELEG)
    do
    {
        // retrieve environment
        p_grp = bap_bc_sink_grp_get(grp_lid);
        // check that procedure is on-going
        if(   (p_grp == NULL) || (p_grp->user != BAP_BC_SINK_USER_DELEG)
           || !GETB(p_grp->info_bf, BAP_BC_SINK_INFO_DISABLE_REQ))
        {
            p_grp = NULL;
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        if(accept)
        {
            // disable group
            status = iap_bg_disable(p_grp->iap_group_lid);
        }

    } while(0);

    if(p_grp != NULL)
    {
        uint8_t src_lid = p_grp->src_lid;
        const bap_bc_sink_int_cb_t* p_cb;

        if((status != GAF_ERR_NO_ERROR) || !accept)
        {
            SETB(p_grp->info_bf, BAP_BC_SINK_INFO_IN_PROC,     false);
            SETB(p_grp->info_bf, BAP_BC_SINK_INFO_DISABLE_REQ, false);
        }

        // Inform that establishment failed
        p_cb = bap_bc_deleg_sink_itf_get();
        p_cb->cb_cmp_evt(grp_lid, src_lid, BAP_BC_SINK_DISABLE, (!accept ? GAF_ERR_FAILED : status));
    }
    #endif // (GAF_BAP_BC_DELEG)

    return (status);
}


#endif //(GAF_BAP_BC_SINK)

/// @} BAP_BC_SINK
