/**
 ****************************************************************************************
 *
 * @file iap.c
 *
 * @brief Isochronous Access Profile
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP Isochronous Access Profile
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "ke_task.h"         // Kernel Task Definitions
#include "rwip.h"            // RW IP Definitions

#include "gaf_cfg.h"         // Generic Audio Framework Configuration

/*
 * EXTERNAL GLOBAL VARIABLES
 ****************************************************************************************
 */


/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

// Functions present in iap_sm.c
extern void iap_sm_init(uint8_t init_type);

// Functions present in iap_intf.c
extern void iap_intf_init(uint8_t init_type);

// Functions present in iap_proc.c
extern void iap_proc_init(uint8_t init_type);

// Functions present in iap_dp.c
extern void iap_dp_init(uint8_t init_type);

// Functions present in iap_tm.c
extern void iap_tm_init(uint8_t init_type);

// Functions present in iap_gen.c
extern void iap_gen_init(uint8_t init_type);

#if (GAF_UNICAST_SUPP)
// Functions present in iap_ug.c
extern void iap_ug_init(uint8_t init_type);
extern void iap_ug_disconnect(uint8_t con_lid);
#endif //(GAF_UNICAST_SUPP)

#if (GAF_BROADCAST_SUPP)
// Functions present in iap_bg.c
extern void iap_bg_init(uint8_t init_type);
#endif //(GAF_BROADCAST_SUPP)

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_init(uint8_t init_type)
{
    if (init_type != RWIP_INIT)
    {
        // Initialize all IAP modules
        iap_sm_init(init_type);
        iap_proc_init(init_type);
        iap_intf_init(init_type);
        iap_dp_init(init_type);
        iap_tm_init(init_type);
        iap_gen_init(init_type);
        #if (GAF_UNICAST_SUPP)
        iap_ug_init(init_type);
        #endif //(GAF_UNICAST_SUPP)
        #if (GAF_BROADCAST_SUPP)
        iap_bg_init(init_type);
        #endif //(GAF_BROADCAST_SUPP)
    }
}

void iap_disconnect(uint8_t con_lid)
{
    // Forward the disconnection information
    #if (GAF_UNICAST_SUPP)
    iap_ug_disconnect(con_lid);
    #endif //(GAF_UNICAST_SUPP)
}

/// @} IAP
