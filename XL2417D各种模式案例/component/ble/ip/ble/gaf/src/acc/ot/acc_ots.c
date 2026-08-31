/**
 ****************************************************************************************
 *
 * @file acc_ots.c
 *
 * @brief Audio Content Control - Object Transfer Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_OTS Audio Content Control - Object Transfer Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "acc_ots.h"           // Object Transfer Server Definitions

#if (GAF_ACC_OTS)

#include "gaf_int.h"           // Generic Audio Framework Internal Definitions
#include "prf.h"               // Profiles Definitions

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t acc_ots_configure(uint8_t nb_transfers, const acc_ots_cb_t* p_cb)
{
    // Configuration structure
    ots_cfg_t cfg = {
        .nb_transfers = nb_transfers,
    };

    // Add the profile
    return (prf_add_profile(TASK_ID_OTS, 0, 0, (const void*)&cfg, p_cb, NULL));
}

#endif //(GAF_ACC_OTC)

/// @} ACC_OTC
