/**
 ****************************************************************************************
 *
 * @file iap_intf.c
 *
 * @brief Isochronous Access Profile - Interface Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_INTF Isochronous Access Profile - Interface Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "iap_intf.h"           // Interface Manager Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// IAP Interface states
enum iap_intf_states
{
    /// IDLE state
    IAP_INTF_STATE_IDLE = 0,
    /// USED state
    IAP_INTF_STATE_USED,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Interface structure
typedef struct iap_intf
{
    /// Pointer to set of callback functions
    const iap_cb_t* p_cb;
    #if (GAF_API_MSG)
    /// Task ID of task that has been registered using kernel messages
    ke_task_id_t task_id;
    #endif //(GAF_API_MSG)
    /// Interface state (@see enum iap_intf_states)
    uint8_t state;
} iap_intf_t;

/// Interface Manager environment structure
typedef struct iap_intf_env
{
    /// Information about IAP interfaces
    iap_intf_t intf[IAP_INTF_NB];
} iap_intf_env_t;

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Interface Manager environment
__STATIC iap_intf_env_t intf_env;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Get set of callback functions for an interface
 *
 * @param[in] intf_lid          Interface local index
 * @param[out] pp_cb            Pointer at which pointer to set of callback functions will
 * be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t iap_intf_cb_get(uint8_t intf_lid, const iap_cb_t** pp_cb)
{
    // Returned status
    uint16_t status = IAP_ERR_INVALID_PARAM;

    if (intf_lid < IAP_INTF_NB)
    {
        // Get interface information
        iap_intf_t* p_intf = &intf_env.intf[intf_lid];

        if (p_intf->state == IAP_INTF_STATE_USED)
        {
            *pp_cb = p_intf->p_cb;
            status = IAP_ERR_NO_ERROR;
        }
    }

    return (status);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_intf_init(uint8_t init_type)
{
    memset(&intf_env, 0, sizeof(iap_intf_env_t));
}

uint16_t iap_intf_register(uint8_t* p_intf_lid, const iap_cb_t* p_cb)
{
    // Returned status
    uint16_t status = IAP_ERR_NO_ERROR;

    // Check provided parameters
    if (p_intf_lid
            && p_cb
            && p_cb->cb_cmp_evt
//            && p_cb->cb_tm_cnt
            #if (GAF_UNICAST_SUPP)
            && p_cb->cb_us_enabled
            && p_cb->cb_us_disabled
            #endif //(GAF_UNICAST_SUPP)
            #if (GAF_BROADCAST_SUPP)
//            && p_cb->cb_bg_enabled
//            && p_cb->cb_bg_disabled
            #endif //(GAF_BROADCAST_SUPP)
            )
    {
        // Counter
        uint8_t cnt;

        // Look for an unused interface
        for (cnt = 0; cnt < IAP_INTF_NB; cnt++)
        {
            // Get interface information
            iap_intf_t* p_intf = &intf_env.intf[cnt];

            if (p_intf->state == IAP_INTF_STATE_IDLE)
            {
                // Reserve the interface
                *p_intf_lid = cnt;

                p_intf->state   = IAP_INTF_STATE_USED;
                p_intf->p_cb    = p_cb;
                #if (GAF_API_MSG)
                p_intf->task_id = KE_TASK_INVALID;
                #endif //(GAF_API_MSG)
                break;
            }
        }

        // Check if an interface has been found
        if (cnt == IAP_INTF_NB)
        {
            status = IAP_ERR_NO_INTF_AVAILABLE;
        }
    }
    else
    {
        status = IAP_ERR_INVALID_PARAM;
    }

    return (status);
}

#if (GAF_API_MSG)
ke_task_id_t iap_intf_task_id_get(uint8_t intf_lid)
{
    // Returned task identifier
    ke_task_id_t task_id = KE_TASK_INVALID;

    if (intf_lid < IAP_INTF_NB)
    {
        // Get interface information
        iap_intf_t* p_intf = &intf_env.intf[intf_lid];

        if (p_intf->state == IAP_INTF_STATE_USED)
        {
            task_id = p_intf->task_id;
        }
    }

    return (task_id);
}

void iap_intf_task_id_set(uint8_t intf_lid, ke_task_id_t task_id)
{
    if (intf_lid < IAP_INTF_NB)
    {
        // Get interface information
        iap_intf_t* p_intf = &intf_env.intf[intf_lid];
        p_intf->task_id = task_id;
    }
}

uint16_t iap_intf_lid_get(ke_task_id_t task_id, uint8_t* p_intf_lid)
{
    // Returned status
    uint16_t status;

    for ((*p_intf_lid) = 0; (*p_intf_lid) < IAP_INTF_NB; (*p_intf_lid)++)
    {
        // Get interface information
        iap_intf_t* p_intf = &intf_env.intf[(*p_intf_lid)];

        if ((p_intf->state == IAP_INTF_STATE_USED)
                && (p_intf->task_id = task_id))
        {
            status = IAP_ERR_NO_ERROR;
            break;
        }
    }

    if (*p_intf_lid == IAP_INTF_NB)
    {
        status = IAP_ERR_UNKNOWN_INTERFACE;
    }

    return (status);
}
#endif //(GAF_API_MSG)

void iap_intf_cb_cmp_evt(uint8_t intf_lid, uint16_t cmd_code, uint16_t status,
                         uint8_t group_lid, uint8_t stream_lid)
{
    // Pointer to set of callback functions
    const iap_cb_t* p_cb;

    if (iap_intf_cb_get(intf_lid, &p_cb) == IAP_ERR_NO_ERROR)
    {
        p_cb->cb_cmp_evt(intf_lid, cmd_code, status, group_lid, stream_lid);
    }
}

#if (GAF_UNICAST_SUPP)
void iap_intf_cb_us_enabled(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid,
                            iap_ug_config_t* p_ug_cfg, iap_us_config_t* p_us_cfg)
{
    // Pointer to set of callback functions
    const iap_cb_t* p_cb;

    if (iap_intf_cb_get(intf_lid, &p_cb) == IAP_ERR_NO_ERROR)
    {
        p_cb->cb_us_enabled(intf_lid, group_lid, stream_lid, p_ug_cfg, p_us_cfg);
    }
}

void iap_intf_cb_us_disabled(uint8_t intf_lid, uint8_t stream_lid, uint8_t reason)
{
    // Pointer to set of callback functions
    const iap_cb_t* p_cb;

    if (iap_intf_cb_get(intf_lid, &p_cb) == IAP_ERR_NO_ERROR)
    {
        p_cb->cb_us_disabled(intf_lid, stream_lid, reason);
    }
}
#endif //(GAF_UNICAST_SUPP)

#if (GAF_BROADCAST_SUPP)
void iap_intf_cb_bg_enabled(uint8_t intf_lid, uint8_t group_lid, iap_bg_config_t* p_cfg)
{
    // Pointer to set of callback functions
    const iap_cb_t* p_cb;

    if (iap_intf_cb_get(intf_lid, &p_cb) == IAP_ERR_NO_ERROR)
    {
        p_cb->cb_bg_enabled(intf_lid, group_lid, p_cfg);
    }
}

void iap_intf_cb_bg_disabled(uint8_t intf_lid, uint8_t group_lid, uint8_t reason)
{
    // Pointer to set of callback functions
    const iap_cb_t* p_cb;

    if (iap_intf_cb_get(intf_lid, &p_cb) == IAP_ERR_NO_ERROR)
    {
        p_cb->cb_bg_disabled(intf_lid, group_lid, reason);
    }
}
#endif //(GAF_BROADCAST_SUPP)

void iap_intf_cb_dp_update(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid, uint8_t dp_update,
                           uint8_t direction, uint16_t status)
{
    // Pointer to set of callback functions
    const iap_cb_t* p_cb;

    if (iap_intf_cb_get(intf_lid, &p_cb) == IAP_ERR_NO_ERROR)
    {
        p_cb->cb_dp_update(intf_lid, group_lid, stream_lid, dp_update, direction, status);
    }
}

void iap_intf_cb_tm_cnt(uint8_t intf_lid, uint8_t stream_lid, uint32_t nb_rx, uint32_t nb_missed,
                               uint32_t nb_failed)
{
    // Pointer to set of callback functions
    const iap_cb_t* p_cb;

    if (iap_intf_cb_get(intf_lid, &p_cb) == IAP_ERR_NO_ERROR)
    {
        p_cb->cb_tm_cnt(intf_lid, stream_lid, nb_rx, nb_missed, nb_failed);
    }
}

void iap_intf_cb_quality_cmp_evt(uint8_t intf_lid, uint16_t status, uint8_t stream_lid,
                                 uint32_t tx_unacked_packets, uint32_t tx_flushed_packets,
                                 uint32_t tx_last_subevent_packets, uint32_t retransmitted_packets,
                                 uint32_t crc_error_packets, uint32_t rx_unreceived_packets,
                                 uint32_t duplicate_packets)
{
    // Pointer to set of callback functions
    const iap_cb_t* p_cb;

    if (iap_intf_cb_get(intf_lid, &p_cb) == IAP_ERR_NO_ERROR)
    {
        p_cb->cb_quality_cmp_evt(intf_lid, status, stream_lid, tx_unacked_packets, tx_flushed_packets,
                                 tx_last_subevent_packets, retransmitted_packets,
                                 crc_error_packets, rx_unreceived_packets, duplicate_packets);
    }
}

/// @} IAP_INTF
