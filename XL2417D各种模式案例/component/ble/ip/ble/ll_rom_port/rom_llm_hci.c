/**
 ****************************************************************************************
 *
 * @file llm_hci.c
 *
 * @brief LLM HCI source file
 *
 * Copyright (C) RivieraWaves 2009-2017
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup LLMHCI
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"    // stack configuration

#include <string.h>
#include "co_math.h"
#include "co_bt.h"          // BLE standard definitions
#include "co_version.h"
#include "co_utils.h"
#include "ble_util.h"       // BLE utility functions

#include "ke_mem.h"         // kernel memory definitions
#include "ke_timer.h"       // kernel timer definitions
#include "ke_msg.h"         // kernel message definitions
#include "ke_task.h"        // kernel task definitions

#include "llm.h"            // link layer manager definitions
#include "llc.h"            // link layer controller
#include "lld.h"            // link layer driver
#include "llm_int.h"        // link layer manager internal definitions

#include "rwip.h"           // stack main module

#include "sch_plan.h"           // Scheduling Planner

#if HCI_PRESENT
#include "hci.h"            // host controller interface
#endif //HCI_PRESENT

#include "ecc_p256.h"

#include "aes.h"            // AES encryption function

#include <stdio.h>
#include "dbg.h"
