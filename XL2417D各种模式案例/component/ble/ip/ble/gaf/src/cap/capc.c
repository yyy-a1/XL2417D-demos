/**
 ****************************************************************************************
 *
 * @file capc.c
 *
 * @brief Common Audio Profile - Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CAPC Common Audio Profile - Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "capc.h"            // Common Audio Profile Client Definitions

#if (GAF_CAPC)

#include "gaf_int.h"         // Generic Audio Framework Internals Definitions
#include "gapc.h"            // GAP Client Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// State values for a connection
enum capc_con_state
{
    /// Idle
    CAPC_CON_STATE_IDLE = 0,
    /// Discovering
    CAPC_CON_STATE_DISCOVERING,
    /// Enabled
    CAPC_CON_STATE_ENABLED,
};

/// Connection status bit field meaning
enum capc_con_status_bf
{
    /// State
    CAPC_CON_STATUS_STATE_LSB = 0,
    CAPC_CON_STATUS_STATE_MASK = 0x03,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Connection information structure
typedef struct capc_con
{
    /// Service information
    prf_svc_t svc_info;
    /// Status bit field
    uint8_t status_bf;
    /// Start handle of included Coordinated Set Identification Service
    uint16_t csis_shdl;
    /// End handle of included Coordinated Set Identification Service
    uint16_t csis_ehdl;
} capc_con_t;

/// Common Audio Profile Client environment structure
typedef struct capc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const capc_cb_t* p_cb;
    /// Connection information structures
    capc_con_t con_info[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
} capc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Common Audio Profile Client environment
__STATIC capc_env_t* p_capc_env;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Free environment allocated for a Connection
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
__STATIC void capc_con_env_free(uint8_t con_lid)
{
    // Pointer to Connection information structure
    capc_con_t* p_con_info = &p_capc_env->con_info[con_lid];

    // Go back to IDLE state
    SETF(p_con_info->status_bf, CAPC_CON_STATUS_STATE, CAPC_CON_STATE_IDLE);
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
****************************************************************************************
* @brief Callback function called when a discovery procedure has been completed
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] dummy         Dummy value
* @param[in] status        Procedure status
****************************************************************************************
*/
__STATIC void capc_cb_gatt_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Pointer to Connection information structure
    capc_con_t* p_con_info = &p_capc_env->con_info[con_lid];
    // Pointer to set of callback for communication with upper layer
    const capc_cb_t* p_cb = p_capc_env->p_cb;

    if (status == GAP_ERR_NO_ERROR)
    {
        // Inform upper layer about the found service
        p_cb->cb_bond_data(con_lid, &p_con_info->svc_info, p_con_info->csis_shdl,
                       p_con_info->csis_ehdl);

        // Go to ENABLED state
        SETF(p_con_info->status_bf, CAPC_CON_STATUS_STATE, CAPC_CON_STATE_ENABLED);
    }

    // Inform upper layer about the completed command
    p_cb->cb_cmp_evt(CAPC_DISCOVER, status, con_lid);
}

/**
****************************************************************************************
* @brief Callback function called when content of a full service has been discovered in a peer device database
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] dummy         Dummy value
* @param[in] hdl           First handle value of provided list of attributes
* @param[in] disc_info     Discovery information
* @param[in] nb_att        Number of attributes
* @param[in] p_atts        Pointer to attribute information
****************************************************************************************
*/
__STATIC void capc_cb_gatt_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint8_t disc_info,
                               uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    do
    {
        // Pointer to Connection information structure
        capc_con_t* p_con_info = &p_capc_env->con_info[con_lid];
        // Counter
        uint8_t cnt;

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_START))
        {
            // Keep start handle of the service
            p_con_info->svc_info.shdl = hdl;
        }

        for (cnt = 0; cnt < nb_att; cnt++)
        {
            gatt_svc_att_t *p_att = (gatt_svc_att_t *)&p_atts[cnt];

            if (p_att->att_type == GATT_ATT_INCL_SVC)
            {
                // TODO [LT] - Check that service is the Coordinated Set Identification Service

                // If required, call callback function for discovery of included services
                if (p_att->info.svc.start_hdl < p_att->info.svc.end_hdl)
                {
                    // Keep information about the included service
                    p_con_info->csis_shdl = p_att->info.svc.start_hdl;
                    p_con_info->csis_ehdl = p_att->info.svc.end_hdl;
                }
            }
        }

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_END))
        {
            // Update service end handle
            p_con_info->svc_info.ehdl = hdl + nb_att - 1;
        }
    } while (0);
}

/**
****************************************************************************************
* @brief Callback function called by GATT when it is notified about a service changed for a range of attributes handles
* or when an attribute transaction is ended due to an out of synchronization error
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] out_of_sync   Indicate if synchronization has been lost
* @param[in] shdl          Start handle
* @param[in] ehdl          End handle
****************************************************************************************
*/
__STATIC void capc_cb_gatt_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,  uint16_t shdl,
                                       uint16_t ehdl)
{
    // TODO [LT]
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t capc_cb_gatt = {
    .cb_discover_cmp = capc_cb_gatt_discover_cmp,
    .cb_read_cmp = NULL,
    .cb_write_cmp = NULL,
    .cb_att_val_get = NULL,
    .cb_svc = capc_cb_gatt_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = NULL,
    .cb_att_val_evt = NULL,
    .cb_svc_changed = capc_cb_gatt_svc_changed,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void capc_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_capc_env != NULL)
        {
            // Free the environment
            ke_free(p_capc_env);
        }
    }

    // Reset pointer to environment
    p_capc_env = NULL;
}

void capc_disconnect(uint8_t con_lid)
{
    if (p_capc_env != NULL)
    {
        // Free the Connection information structure
        capc_con_env_free(con_lid);
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t capc_configure(const capc_cb_t* p_cb)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Common Audio Profile Client block is not already configured
    if (p_capc_env == NULL)
    {
        // Check provided callback function
        if ((p_cb != NULL)
                && (p_cb->cb_cmp_evt != NULL)
                && (p_cb->cb_bond_data != NULL)
                && (p_cb->cb_svc_changed != NULL))
        {
            p_capc_env = (capc_env_t*)ke_malloc(sizeof(capc_env_t), KE_MEM_ENV);

            if (p_capc_env != NULL)
            {
                // Initialize Environment structure
                memset(p_capc_env, 0, sizeof(capc_env_t));

                // Keep pointer to set of callback functions
                p_capc_env->p_cb = p_cb;

                // Register as GATT User Client
                status = gatt_user_cli_register(L2CAP_LE_MTU_MIN, 0, &capc_cb_gatt, &p_capc_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_capc_env);
                    p_capc_env = NULL;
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
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t capc_discover(uint8_t con_lid)
{
    // Status
    uint16_t status;

    if (p_capc_env != NULL)
    {
        // Check provided parameters
        if (con_lid < BLE_CONNECTION_MAX)
        {
            do
            {
                // Pointer to Connection information structure
                capc_con_t* p_con_info = &p_capc_env->con_info[con_lid];
                // Service UUID
                uint16_t svc_uuid = GATT_SVC_COMMON_AUDIO;

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAF_ERR_INVALID_CONNECTION;
                    break;
                }

                if (GETF(p_con_info->status_bf, CAPC_CON_STATUS_STATE) != CAPC_CON_STATE_IDLE)
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Start the discovery
                status = gatt_cli_discover_svc(con_lid, p_capc_env->user_lid, 0, GATT_DISCOVER_SVC_PRIMARY_BY_UUID,
                                               true, GATT_MIN_HDL, GATT_MAX_HDL, GATT_UUID_16, (uint8_t*)&svc_uuid);

                if (status != GAP_ERR_NO_ERROR)
                {
                    break;
                }

                // Fill the Connection information structure
                SETF(p_con_info->status_bf, CAPC_CON_STATUS_STATE, CAPC_CON_STATE_DISCOVERING);
                p_con_info->csis_shdl = 0;
                p_con_info->csis_ehdl = 0;
                p_con_info->svc_info.shdl = 0;
                p_con_info->svc_info.ehdl = 0;
            } while (0);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t capc_restore_bond_data(uint8_t con_lid, prf_svc_t* p_svc_info)
{
    // Status
    uint16_t status;

    if (p_capc_env != NULL)
    {
        // Check provided parameters
        if ((con_lid < BLE_CONNECTION_MAX)
                && (p_svc_info != NULL)
                && (p_svc_info->shdl != GATT_INVALID_HDL)
                && (p_svc_info->ehdl != GATT_INVALID_HDL)
                && (p_svc_info->shdl < p_svc_info->ehdl))
        {
            do
            {
                // Pointer to Connection information structure
                capc_con_t* p_con_info = &p_capc_env->con_info[con_lid];

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAF_ERR_INVALID_CONNECTION;
                    break;
                }

                if (GETF(p_con_info->status_bf, CAPC_CON_STATUS_STATE) != CAPC_CON_STATE_IDLE)
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Fill the Connection information structure
                SETF(p_con_info->status_bf, CAPC_CON_STATUS_STATE, CAPC_CON_STATE_ENABLED);
                p_con_info->svc_info.shdl = p_svc_info->shdl;
                p_con_info->svc_info.ehdl = p_svc_info->ehdl;
                status = GAF_ERR_NO_ERROR;
            } while (0);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

#endif //(GAF_CAPC)

/// @} CAPC
