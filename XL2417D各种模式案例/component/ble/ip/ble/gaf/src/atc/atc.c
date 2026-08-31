/**
 ****************************************************************************************
 *
 * @file atc.c
 *
 * @brief Audio Topology Control
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ATC Audio Topology Control
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "atc.h"             // Audio Topology Control Definitions

#if (GAF_ATC)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions

/*
 * EXTERNAL GLOBAL VARIABLES
 ****************************************************************************************
 */

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_ATC_RAAS)
extern void atc_raas_init(uint8_t init_type);
extern void atc_raas_disconnect(uint8_t con_lid);
#endif //(GAF_ATC_RAAS)

#if (GAF_ATC_RAAC)
extern void atc_raac_init(uint8_t init_type);
extern void atc_raac_disconnect(uint8_t con_lid);
#endif //(GAF_ATC_RAAC)

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void atc_init(uint8_t init_type)
{
    if (init_type != RWIP_INIT)
    {
        // Initialize each module
        #if (GAF_ATC_RAAS)
        atc_raas_init(init_type);
        #endif //(GAF_ATC_RAAS)
        #if (GAF_ATC_RAAC)
        atc_raac_init(init_type);
        #endif //(GAF_ATC_RAAC)
    }
}

void atc_disconnect(uint8_t con_lid)
{
    #if (GAF_ATC_RAAS)
    atc_raas_disconnect(con_lid);
    #endif //(GAF_ATC_RAAS)
    #if (GAF_ATC_RAAC)
    atc_raac_disconnect(con_lid);
    #endif //(GAF_ATC_RAAC)
}

#endif //(GAF_ATC)

/// @} ATC
