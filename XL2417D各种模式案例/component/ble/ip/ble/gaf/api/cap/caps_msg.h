/**
 ****************************************************************************************
 *
 * @file caps_msg.h
 *
 * @brief Common Audio Profile - Server - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef CAPS_MSG_H_
#define CAPS_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup CAPS_MSG Common Audio Profile - Server - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "cap_msg.h"        // Message API Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */


/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for CAPS_CONFIGURE request message
typedef struct caps_configure_req
{
    /// Request code (@see enum caps_msg_req_codes)
    uint16_t req_code;
} caps_configure_req_t;

/// Structure for CAPS_ENABLE request message
typedef struct caps_enable_req
{
    /// Request code (@see enum caps_msg_req_codes)
    uint16_t req_code;
    /// Coordinated Set local index
    uint8_t set_lid;
} caps_enable_req_t;

/// Structure for response message
typedef struct caps_rsp
{
    /// Request code (@see enum caps_msg_req_codes)
    uint16_t req_code;
    /// Status
    uint16_t status;
} caps_rsp_t;

/// @}

#endif // CAPS_MSG_H_
