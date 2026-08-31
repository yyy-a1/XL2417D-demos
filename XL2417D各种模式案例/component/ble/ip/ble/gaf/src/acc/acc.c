/**
 ****************************************************************************************
 *
 * @file acc.c
 *
 * @brief Audio Content Control
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC Audio Content Control
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "acc.h"             // Audio Content Control Definitions

#if (GAF_ACC)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions

/*
 * EXTERNAL GLOBAL VARIABLES
 ****************************************************************************************
 */


/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_ACC_TBS)
/// Functions present in acc_tbs.c
extern void acc_tbs_init(uint8_t init_type);
extern void acc_tbs_disconnect(uint8_t con_lid);
#endif //(GAF_ACC_TBS)

#if (GAF_ACC_MCS)
/// Functions present in acc_mcs.c
extern void acc_mcs_init(uint8_t init_type);
extern void acc_mcs_disconnect(uint8_t con_lid);
#endif //(GAF_ACC_MCS)

#if (GAF_ACC_TBC)
/// Functions present in acc_tbc.c
extern void acc_tbc_init(uint8_t init_type);
extern void acc_tbc_disconnect(uint8_t con_lid);
#endif //(GAF_ACC_TBC)

#if (GAF_ACC_MCC)
/// Functions present in acc_mcc.c
extern void acc_mcc_init(uint8_t init_type);
extern void acc_mcc_disconnect(uint8_t con_lid);
#endif //(GAF_ACC_MCC)

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void acc_init(uint8_t init_type)
{
    if (init_type != RWIP_INIT)
    {
        // Initialize each module
        #if (GAF_ACC_TBS)
        acc_tbs_init(init_type);
        #endif //(GAF_ACC_TBS)
        #if (GAF_ACC_MCS)
        acc_mcs_init(init_type);
        #endif //(GAF_ACC_MCS)
        // Initialize each module
        #if (GAF_ACC_TBC)
        acc_tbc_init(init_type);
        #endif //(GAF_ACC_TBC)
        #if (GAF_ACC_MCC)
        acc_mcc_init(init_type);
        #endif //(GAF_ACC_MCC)
    }
}

void acc_disconnect(uint8_t con_lid)
{
    // Initialize each module
    #if (GAF_ACC_TBS)
    acc_tbs_disconnect(con_lid);
    #endif //(GAF_ACC_TBS)
    #if (GAF_ACC_MCS)
    acc_mcs_disconnect(con_lid);
    #endif //(GAF_ACC_MCS)
    // Inform all modules about the disconnection
    #if (GAF_ACC_TBC)
    acc_tbc_disconnect(con_lid);
    #endif //(GAF_ACC_TBC)
    #if (GAF_ACC_MCC)
    acc_mcc_disconnect(con_lid);
    #endif //(GAF_ACC_MCC)
}

#endif //(GAF_ACC)

/// @} ACC
