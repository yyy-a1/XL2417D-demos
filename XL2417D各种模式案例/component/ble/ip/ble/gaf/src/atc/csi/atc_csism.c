/**
 ****************************************************************************************
 *
 * @file atc_csism.c
 *
 * @brief Audio Topology Control - Coordinated Set Identification Set Member
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ATC_CSISM Audio Topology Control - Coordinated Set Identification Set Member
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "atc_csism.h"         // Coordinated Set Identification Definitions

#if (GAF_ATC_CSISM)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions
#include "prf.h"               // Profiles Definitions

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t atc_csism_configure(uint8_t nb_sets, const atc_csism_cb_t* p_cb)
{
    // Configuration structure
    csism_cfg_t cfg = {
        .nb_sets = nb_sets,
    };

    // Add the profile
    return (prf_add_profile(TASK_ID_CSISM, 0, 0, &cfg, p_cb, NULL));
}

#endif //(GAF_ATC_CSISM)

/// @} ATC_CSISM
