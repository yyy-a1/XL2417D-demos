/**
 ****************************************************************************************
 *
 * @file cap_msg.c
 *
 * @brief Common Audio Profile - API Messages Handling
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CAP_MSG Common Audio Profile - API Messages Handling
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Common Audio Profile Configuration

#if (GAF_API_MSG)

#include "cap_msg.h"            // Common Audio Profile Messages Definitions
#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_CAPS)
extern const gaf_msg_cbs_t* caps_msg_itf_get(void);
#endif // (GAF_CAPS)

#if (GAF_CAPC)
extern const gaf_msg_cbs_t* capc_msg_itf_get(void);
#endif // (GAF_CAPS)

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */

/// Common Audio Profile Message handlers callback functions
__STATIC const gaf_msg_itf_t cap_msg_itf[CAP_MODULE_MAX] =
{
    [CAP_MODULE_COMMON] = NULL,
    #if (GAF_CAPS)
    [CAP_MODULE_CAPS]   = caps_msg_itf_get,
    #else // !(GAF_CAPS)
    [CAP_MODULE_CAPS]   = NULL,
    #endif // (GAF_CAPS)
    #if (GAF_CAPC)
    [CAP_MODULE_CAPC]   = capc_msg_itf_get,
    #else // !(GAF_CAPC)
    [CAP_MODULE_CAPC]   = NULL,
    #endif // (GAF_CAPS)
};

/*
 * EXTERNAL FUNCTION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * Get message interface for specific module in a layer
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* cap_msg_module_itf_get(uint8_t module)
{
    const gaf_msg_cbs_t* p_ret = NULL;

    if ((module < CAP_MODULE_MAX) && (cap_msg_itf[module] != NULL))
    {
        p_ret = cap_msg_itf[module]();
    }

    return (p_ret);
}

#endif //(GAF_API_MSG)

/// @} CAP_MSG
