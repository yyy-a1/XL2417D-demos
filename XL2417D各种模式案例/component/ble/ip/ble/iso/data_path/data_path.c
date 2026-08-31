/**
 ****************************************************************************************
 *
 * @file data_path.c
 *
 * @brief Definition of the functions used by the Link Layer Data Path ISO manager
 *
 * Copyright (C) RivieraWaves 2009-2017
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup DATA_PATH
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"    // IP configuration
#if (BLE_ISO_PRESENT)

#include "data_path.h"      // Data Path API
#include "plf_data_path.h"  // Data Path API - platform specific

#include "co_bt.h"          // Specification defines

#if (BLE_ISOOHCI)
#include "isoohci.h"        // Isochronous data over HCI data path driver
#endif //(BLE_ISOOHCI)

#if (BLE_ISOGEN)
#include "isogen.h"         // Isochronous Payload generator
#endif //(BLE_ISOGEN)

#include <stddef.h>

/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * CONSTANTS DEFINITION
 *****************************************************************************************
 */

/*
 * GLOBAL VARIABLE DEFINITION
 *****************************************************************************************
 */
__STATIC const struct data_path_itf data_path_itf_default = {NULL, NULL, NULL, NULL};

/*
 * MODULE INTERNAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */


/*
 * EXPORTED FUNCTION DEFINITIONS
 ****************************************************************************************
 */

void data_path_init(uint8_t init_type)
{
    #if (BLE_ISOOHCI)
    isoohci_init(init_type);
    #endif //(BLE_ISOOHCI)

    #if (BLE_ISOGEN)
    isogen_init(init_type);
    #endif //(BLE_ISOGEN)

    // platform data path initialization
    plf_data_path_init(init_type);
}

const struct data_path_itf* data_path_itf_get(uint8_t type, uint8_t direction)
{
    const struct data_path_itf* res = NULL;

    switch(type)
    {
        /// load the default data path
        case ISO_DP_DISABLE:
        {
            res = &data_path_itf_default;
        } break;

        #if (BLE_ISOOHCI)
        case ISO_DP_ISOOHCI:
        {
            res = isoohci_itf_get(direction);
        } break;
        #endif //(BLE_ISOOHCI)

        #if (BLE_ISOGEN)
        case ISO_DP_ISOGEN:
        {
            res = isogen_itf_get(direction);
        } break;
        #endif //(BLE_ISOGEN)

        default:
        {
            /* Check if there is a platform data_path that can be loaded */
            res = plf_data_path_itf_get(type, direction);
        } break;
    }

    return res;
}

bool data_path_is_disabled(const struct data_path_itf* dp)
{
    return (dp == &data_path_itf_default);
}

#endif // (BLE_ISO_PRESENT)

/// @} DATA_PATH
