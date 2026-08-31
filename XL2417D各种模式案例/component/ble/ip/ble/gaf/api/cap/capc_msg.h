/**
 ****************************************************************************************
 *
 * @file capc_msg.h
 *
 * @brief Common Audio Profile - Client - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef CAPC_MSG_H_
#define CAPC_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup CAPC_MSG Common Audio Profile - Client - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "cap_msg.h"        // Message API Definitions
#include "capc.h"           // Common Audio Profile - Client Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for CAPC_CONFIGURE request message
typedef struct capc_configure_req
{
    /// Request code (@see enum capc_msg_req_codes)
    uint16_t req_code;
} capc_configure_req_t;

/// Structure for CAPC_RESTORE_BOND_DATA request message
typedef struct capc_restore_bond_data_req
{
    /// Request code (@see enum capc_msg_req_codes)
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Service information
    prf_svc_t svc_info;
} capc_restore_bond_data_req_t;

/// Structure for response message
typedef struct capc_rsp
{
    /// Request code (@see enum capc_msg_req_codes)
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
} capc_rsp_t;

/// Structure for CAPC_DISCOVER command message
typedef struct capc_discover_cmd
{
    /// Command code (@see enum capc_cmd_codes)
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
} capc_discover_cmd_t;

/// Structure for GAF_CMP_EVT message
typedef struct capc_cmp_evt
{
    /// Command code (@see enum capc_cmd_codes)
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
} capc_cmp_evt_t;

/// Structure for CAPC_BOND_DATA indication message
typedef struct capc_bond_data_ind
{
    /// Indication code (@see enum capc_ind_codes)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Common Audio Service Information
    prf_svc_t svc_info;
    /// Start handle of included Coordinated Set Identification Service
    uint16_t csis_shdl;
    /// End handle of included Coordinated Set Identification Service
    uint16_t csis_ehdl;
} capc_bond_data_ind_t;

/// Structure for CAPC_SVC_CHANGED indication message
typedef struct capc_svc_changed_ind
{
    /// Indication code (@see enum capc_ind_codes)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
} capc_svc_changed_ind_t;

/// @}

#endif // CAPC_MSG_H_
