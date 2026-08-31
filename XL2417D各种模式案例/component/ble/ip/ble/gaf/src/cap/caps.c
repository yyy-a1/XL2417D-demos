/**
 ****************************************************************************************
 *
 * @file caps.c
 *
 * @brief Common Audio Profile - Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CAPS Common Audio Profile - Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "caps.h"            // Common Audio Profile Server Definitions

#if (GAF_CAPS)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions
#if (BLE_CSIS_MEMBER)
#include "csism.h"           // Coordinated Set Identification Service Set Member Definitions
#endif // (BLE_CSIS_MEMBER)

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Status bit field meaning
enum caps_status_bf
{
    /// Indicate if module is enabled
    CAPS_STATUS_ENABLED_POS = 0,
    CAPS_STATUS_ENABLED_BIT = CO_BIT(CAPS_STATUS_ENABLED_POS),
};

/// Index of attributes for Common Audio Service
enum caps_att
{
    /// Common Audio Service Declaration
    CAPS_ATT_SVC,

    /// Included Service
    CAPS_ATT_INC_SVC,

    /// Maximum number of attributes that can be present in the service
    CAPS_ATT_MAX_NB,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Common Audio Profile Server environment structure
typedef struct caps_env
{
    /// Service start handle
    uint16_t shdl;
    /// GATT User local index
    uint8_t user_lid;
    /// Status
    uint8_t status_bf;
} caps_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Common Audio Profile Server environment
__STATIC caps_env_t* p_caps_env;

/// Full Microphone Control Service description
__STATIC const gatt_att16_desc_t caps_att[CAPS_ATT_MAX_NB] =
{
    /// Common Audio Service Declaration
    [CAPS_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// Include Service
    [CAPS_ATT_INC_SVC] = {GATT_DECL_INCLUDE, PROP(RD), 0},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Add Common Audio Service in the database
 *
 * @param[in] csis_shdl     Start handle of included Coordinated Set Identification service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t caps_cas_add(uint16_t csis_shdl)
{
    // Status
    uint16_t status;
    // List of attribute information
    gatt_att16_desc_t cas_att[CAPS_ATT_MAX_NB];

    // Copy initial service information
    memcpy(&cas_att[CAPS_ATT_SVC], &caps_att[CAPS_ATT_SVC], CAPS_ATT_MAX_NB* sizeof(gatt_att16_desc_t));

    // Set start handle of included service
    cas_att[CAPS_ATT_INC_SVC].ext_info = csis_shdl;

    // Add the service in the database
    status = gatt_db_svc16_add(p_caps_env->user_lid, 0, GATT_SVC_COMMON_AUDIO, CAPS_ATT_MAX_NB, NULL, &cas_att[0],
                               CAPS_ATT_MAX_NB, &p_caps_env->shdl);

    return (status);
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t caps_gatt_cb = {
    .cb_event_sent = NULL,
    .cb_att_read_get = NULL,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = NULL,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void caps_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_caps_env != NULL)
        {
            // Free the environment
            ke_free(p_caps_env);
        }
    }

    // Reset pointer to environment
    p_caps_env = NULL;
}

void caps_disconnect(uint8_t con_lid)
{
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t caps_configure(void)
{
    // Status
    uint16_t status;

    do
    {
        if (p_caps_env != NULL)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Allocate environment
        p_caps_env = (caps_env_t*)ke_malloc(sizeof(caps_env_t), KE_MEM_ENV);

        if (p_caps_env == NULL)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_caps_env, 0, sizeof(caps_env_t));

        // Register as GATT User
        status = gatt_user_srv_register(L2CAP_LE_MTU_MIN, 0, &caps_gatt_cb, &p_caps_env->user_lid);

        if (status != GAF_ERR_NO_ERROR)
        {
            // Free the environment
            ke_free(p_caps_env);
            p_caps_env = NULL;
        }
    } while (0);

    return (status);
}

uint16_t caps_enable(uint8_t set_lid)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    // Check that module has been configured and is not enabled
    if ((p_caps_env != NULL)
            && !GETB(p_caps_env->status_bf, CAPS_STATUS_ENABLED))
    {
        // Start handle of the included Coordinated Set Identification Service instance
        uint16_t csis_shdl = GATT_INVALID_HDL;

        #if (BLE_CSIS_MEMBER)
        status = csism_get_shdl(set_lid, &csis_shdl);
        #endif // (BLE_CSIS_MEMBER)

        if (status == GAP_ERR_NO_ERROR)
        {
            // Add Common Audio Service in the database
            status = caps_cas_add(csis_shdl);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Keep in mind that module has been enabled
                SETB(p_caps_env->status_bf, CAPS_STATUS_ENABLED, 1);
            }
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

#endif //(GAF_CAPS)

/// @} CAPS
