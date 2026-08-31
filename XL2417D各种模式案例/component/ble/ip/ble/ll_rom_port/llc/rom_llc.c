/**
 ****************************************************************************************
 *
 * @file llc.c
 *
 * @brief Definition of the functions used by the logical link controller
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup LLC
 * @{
 ****************************************************************************************
 */
#include "rwip_config.h"


/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"    // stack configuration
#include "rwip.h"           // RW definitions

#include <string.h>
#include "co_utils.h"
#include "co_bt.h"          // BLE standard definitions
#include "co_math.h"        // For co_max
#include "ke_task.h"        // Kernel task
#include "ke_mem.h"         // Kernel memory management
#include "ke_timer.h"       // Kernel timer management

#include "llc.h"            // link layer controller definitions
#include "llc_int.h"        // link layer controller internal definitions
#include "llc_llcp.h"       // link layer L2CAP manager

#include "lld.h"            // link layer driver definitions
#include "llm.h"            // link layer manager definitions

#if (BLE_PERIPHERAL || BLE_CENTRAL)

#include "dbg.h"

/*
 * DEFINES
 ****************************************************************************************
 */
/**
 * Internal LLCP transaction timer state
 *
 * title: State machine of procedure timer
 *
 * @startuml llc_trans_timer_state.png
 * "OFF" -->[enable] "STARTED"
 * "STARTED" -->[disable] "OFF"
 * "STARTED" -->[pause]"PAUSED"
 * "PAUSED"  -->[resume]"STARTED"
 * "OFF" -->[pause] "DISABLED"
 * "DISABLED" -->[resume] "OFF"
 * "DISABLED" -->[enable] "PAUSED"
 * "PAUSED" -->[disable] "DISABLED"
 * "OFF" -->[disable, resume]"OFF"
 * note left: LLCP Timer is off
 * "STARTED" -->[enable, resume]"STARTED"
 * note left #aqua: LLCP Timer is on
 * "PAUSED" -->[enable, pause] "PAUSED"
 * note left: LLCP Timer is off
 * "DISABLED" -->[disable, pause] "DISABLED"
 * note left: LLCP Timer is off
 * @enduml
 */
/*@TRACE*/
enum llc_timer_state
{
    /// Timer is OFF
    LLC_TIMER_OFF,     //!< LLC_TIMER_OFF
    /// Timer is Started
    LLC_TIMER_STARTED, //!< LLC_TIMER_STARTED
    /// Timer is Paused
    LLC_TIMER_PAUSED,  //!< LLC_TIMER_PAUSED
    /// Timer cannot be started but can enter in paused state.
    LLC_TIMER_DISABLED,//!< LLC_TIMER_DISABLED
};


/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */
/// LLC environment
extern struct llc_env_tag* llc_env[BLE_ACTIVITY_MAX];



// __RAM_CODE uint8_t rom_llc_start(uint8_t link_id, struct llc_init_parameters *con_params)
// {

//     // if(PATCH_FUN[LLC_START_ID]){    rom_llc_start
//     //     return ((uint8_t (*)(uint8_t link_id, struct llc_init_parameters *con_params))PATCH_FUN[LLC_START_ID])( link_id, con_params);
//     // }
//     // Gets the environment
//     //Status to check if the allocation is done
//     PATCH_FUN[LLC_START_ID] = NULL;
//     uint8_t status = llc_start(link_id, con_params);
//     struct llc_env_tag * llc_env_ptr = llc_env[link_id];
//     llc_env_ptr->suggested_max_rx_octets       = 120; //251 bytes
//     llc_env_ptr->suggested_max_rx_time         = BLE_MAX_TIME/2;
//     // rom_env.stack_printf("rom_llc_start: %x %x\n", llc_env_ptr->suggested_max_rx_octets, llc_env_ptr->suggested_max_rx_time);
//     PATCH_FUN[LLC_START_ID] = rom_llc_start;
//     return(status);
// }


#endif // #if (BLE_PERIPHERAL || BLE_CENTRAL)
/// @} LLC
