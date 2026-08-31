/**
 ****************************************************************************************
 *
 * @file ke_task.c
 *
 * @brief This file contains the implementation of the kernel task management.
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup TASK
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"       // stack configuration

#include <stddef.h>            // standard definition
#include <stdint.h>            // standard integer
#include <stdbool.h>           // standard boolean
#include <string.h>            // memcpy defintion

#include "ke_task.h"           // kernel task
#include "ke_env.h"            // kernel environment
#include "ke_queue.h"          // kernel queue
#include "ke_event.h"          // kernel event
#include "ke_mem.h"            // kernel memory


#include "dbg.h"
/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * STRUCTURES DEFINTIONS
 ****************************************************************************************
 */

