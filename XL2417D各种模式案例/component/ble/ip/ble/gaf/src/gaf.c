/**
 ****************************************************************************************
 *
 * @file gaf.c
 *
 * @brief Generic Audio Framemwork
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAF - Generic Audio Framework
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_inc.h"        // Generic Audio Framework Definitions
#include "rwip_task.h"      // RW IP Task Definitions
#include "ke_task.h"        // Kernel Task Definitions
#include "gaf_cfg.h"        // Generic Audio Framework Configuration
#include "gaf.h"            // Generic Audio Framework Definitions
#include "gapc.h"           // GAPC Definitions
#include "rwip.h"           // Init type


/*
 * EXTERNAL GLOBAL VARIABLE
 ****************************************************************************************
 */
// present in gaf_msg.c
extern const struct ke_task_desc TASK_DESC_GAF;

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_IAP)
/// Functions present in iap.c
extern void iap_init(uint8_t init_type);
extern void iap_disconnect(uint8_t con_lid);
#endif //(GAF_IAP)

#if (GAF_ACC)
/// Functions present in acc.c
extern void acc_init(uint8_t init_type);
extern void acc_disconnect(uint8_t con_lid);
#endif //(GAF_ACC)
#if (GAF_ARC)
/// Functions present in arc.c
extern void arc_init(uint8_t init_type);
extern void arc_disconnect(uint8_t con_lid);
#endif //(GAF_ARC)
#if (GAF_ATC)
/// Functions present in atc.c
extern void atc_init(uint8_t init_type);
extern void atc_disconnect(uint8_t con_lid);
#endif //(GAF_ATC)
#if (GAF_BAP)
/// Functions present in bap.c
extern void bap_init(uint8_t init_type);
extern void bap_disconnect(uint8_t con_lid);
#endif //(GAF_BAP)
#if (GAF_CAP)
/// Functions present in cap.c
extern void cap_init(uint8_t init_type);
extern void cap_disconnect(uint8_t con_lid);
#endif //(GAF_CAP)
#if (GAF_API_MSG)
/// Functions present in gaf_msg.c
extern void gaf_msg_init(uint8_t init_type);
#endif //(GAF_API_MSG)

#if (GAF_AL)
/// Functions present in gaf_al.c
extern void gaf_al_init(uint8_t init_type);
#endif // (GAF_AL)


/*
 * API FUNCTIONS
 ****************************************************************************************
 */

void gaf_init(uint8_t init_type)
{
    if (init_type == RWIP_INIT)
    {
        // Create ARC task
        ke_task_create(TASK_GAF, &TASK_DESC_GAF);
    }

    // Initialize all modules belonging to Generic Audio Framework
    #if (GAF_AL)
    gaf_al_init(init_type);
    #endif // (GAF_AL)
    #if (GAF_IAP)
    iap_init(init_type);
    #endif //(GAF_IAP)
    #if (GAF_ACC)
    acc_init(init_type);
    #endif //(GAF_ACC)
    #if (GAF_ARC)
    arc_init(init_type);
    #endif //(GAF_ARC)
    #if (GAF_ATC)
    atc_init(init_type);
    #endif //(GAF_ATC)
    #if (GAF_BAP)
    bap_init(init_type);
    #endif //(GAF_BAP)
    #if (GAF_CAP)
    cap_init(init_type);
    #endif //(GAF_CAP)

    #if (GAF_API_MSG)
    gaf_msg_init(init_type);
    #endif //(GAF_API_MSG)
}

void gaf_connect(uint8_t con_lid)
{

}

void gaf_disconnect(uint8_t con_lid)
{
    // Forward the information
    #if (GAF_IAP)
    iap_disconnect(con_lid);
    #endif //(GAF_IAP)
    #if (GAF_ACC)
    acc_disconnect(con_lid);
    #endif //(GAF_ACC)
    #if (GAF_ARC)
    arc_disconnect(con_lid);
    #endif //(GAF_ARC)
    #if (GAF_ATC)
    atc_disconnect(con_lid);
    #endif //(GAF_ATC)
    #if (GAF_BAP)
    bap_disconnect(con_lid);
    #endif //(GAF_BAP)
    #if (GAF_CAP)
    cap_disconnect(con_lid);
    #endif //(GAF_CAP)
}

uint16_t gaf_check_con_lid(uint8_t con_lid)
{
    // Status
    uint16_t status;

    // Check provided connection handle
    if (con_lid < BLE_CONNECTION_MAX)
    {
        // Check that connection well exists
        if (gapc_get_conhdl(con_lid) != GAP_INVALID_CONHDL)
        {
            status = GAF_ERR_NO_ERROR;
        }
        else
        {
            status = GAF_ERR_INVALID_CONNECTION;
        }
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }

    return (status);
}

/// @} GAF
