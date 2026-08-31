/**
 ****************************************************************************************
 *
 * @file cap.c
 *
 * @brief Common Audio Profile
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CAP Common Audio Profile
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "cap.h"             // Common Audio Profile Definitions

#if (GAF_CAP)

#include "capc.h"            // Common Audio Profile Client Definitions
#include "gaf_int.h"         // Generic Audio Framework Internal Definitions

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_CAPS)
/// Functions present in caps.c
extern void caps_init(uint8_t init_type);
extern void caps_disconnect(uint8_t con_lid);
#endif //(GAF_CAPC)

#if (GAF_CAPC)
/// Functions present in capc.c
extern void capc_init(uint8_t init_type);
extern void capc_disconnect(uint8_t con_lid);
#endif //(GAF_CAPC)

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void cap_init(uint8_t init_type)
{
    if (init_type != RWIP_INIT)
    {
        #if (GAF_CAPS)
        // Initialize Common Audio Profile Server block
        caps_init(init_type);
        #endif //(GAF_CAPS)
        #if (GAF_CAPC)
        // Initialize Common Audio Profile Client block
        capc_init(init_type);
        #endif //(GAF_CAPC)
    }
}

void cap_disconnect(uint8_t con_lid)
{
    #if (GAF_CAPS)
    // Forward the information to Common Audio Profile Server block
    caps_disconnect(con_lid);
    #endif //(GAF_CAPS)
    #if (GAF_CAPC)
    // Forward the information to Common Audio Profile Client block
    capc_disconnect(con_lid);
    #endif //(GAF_CAPC)
}

#endif //(GAF_CAP)

/// @} CAP
