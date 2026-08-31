/**
 ****************************************************************************************
 *
 * @file atc_csisc.c
 *
 * @brief Audio Topology Control - Coordinated Set Identification Set Coordinator
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ATC_CSISC Audio Topology Control - Coordinated Set Identification Set Coordinator
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "atc_csisc.h"         // Coordinated Set Identification Definitions

#if (GAF_ATC_CSISC)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions
#include "prf.h"               // Profiles Definitions

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t atc_csisc_configure(uint8_t nb_sirk, const atc_csisc_cb_t* p_cb)
{
    // Configuration structure
    csisc_cfg_t cfg = {
        .nb_sirk = nb_sirk,
    };

    // Add the profile
    return (prf_add_profile(TASK_ID_CSISC, 0, 0, &cfg, p_cb, NULL));
}

#endif //(GAF_ATC_CSISC)

/// @} ATC_CSISC
