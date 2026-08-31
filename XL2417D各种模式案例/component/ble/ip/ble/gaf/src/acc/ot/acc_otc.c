/**
 ****************************************************************************************
 *
 * @file acc_otc.c
 *
 * @brief Audio Content Control - Object Transfer Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_OTC Audio Content Control - Object Transfer Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "acc_otc.h"           // Object Transfer Client Definitions

#if (GAF_ACC_OTC)

#include "gaf_int.h"           // Generic Audio Framework Internal Definitions
#include "prf.h"               // Profiles Definitions

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t acc_otc_configure(const acc_otc_cb_t* p_cb)
{
    // Add the profile
    return (prf_add_profile(TASK_ID_OTC, 0, 0, NULL, p_cb, NULL));
}

#endif //(GAF_ACC_OTC)

/// @} ACC_OTC
