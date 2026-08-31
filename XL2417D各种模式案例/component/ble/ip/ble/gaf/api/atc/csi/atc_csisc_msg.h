/**
 ****************************************************************************************
 *
 * @file atc_csisc_msg.h
 *
 * @brief Audio Topology Control - Definition of Kernel Messages (Coordinated Set
 * Identification Set Coordinator)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ATC_CSISC_MSG_H_
#define ATC_CSISC_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup ATC_CSISC_MSG Audio Topology Control - Definition of Kernel Messages
 * (Coordinated Set Identification Set Coordinator)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "atc_msg.h"         // Audio Topology Control Kernel Messages Definitions
#include "csisc_msg.h"       // Coordinated Set Identification Set Coordinator - Message API Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for ATC_CSISC_RESOLVE command message
typedef csisc_resolve_cmd_t atc_csisc_resolve_cmd_t;

/// Structure for ATC_CSISC_DISCOVER command message
typedef csisc_discover_cmd_t atc_csisc_discover_cmd_t;

/// Structure for ATC_CSISC_LOCK command message
typedef csisc_lock_cmd_t atc_csisc_lock_cmd_t;

/// Structure for ATC_CSISC_GET command message
typedef csisc_get_cmd_t atc_csisc_get_cmd_t;

/// Structure for ATC_CSISC_GET_CFG command message
typedef csisc_get_cfg_cmd_t atc_csisc_get_cfg_cmd_t;

/// Structure for ATC_CSISC_SET_CFG command message
typedef csisc_set_cfg_cmd_t atc_csisc_set_cfg_cmd_t;

/// Structure command complete event
typedef csisc_cmp_evt_t atc_csisc_cmp_evt_t;

/// Structure for ATC_CSISC_CONFIGURE request message
typedef struct atc_csisc_configure_req
{
    /// Request code
    uint16_t req_code;
    /// Number of SIRK values that can be stored
    uint8_t nb_sirk;
} atc_csisc_configure_req_t;

/// Structure for ATC_CSISC_RESTORE_BOND_DATA request message
typedef csisc_restore_bond_data_req_t atc_csisc_restore_bond_data_req_t;

/// Structure for CSISC_ADD_SIRK request message
typedef csisc_add_sirk_req_t atc_csisc_add_sirk_req_t;

/// Structure for CSISC_REMOVE_SIRK request message
typedef csisc_remove_sirk_req_t atc_csisc_remove_sirk_req_t;

/// Structure for response message
typedef csisc_rsp_t atc_csisc_rsp_t;

/// Structure for ATC_CSISC_BOND_DATA indication message
typedef csisc_bond_data_ind_t atc_csisc_bond_data_ind_t;

/// Structure for ATC_CSISC_SIRK indication message
typedef csisc_sirk_ind_t atc_csisc_sirk_ind_t;

/// Structure for ATC_CSISC_INFO indication message
typedef csisc_info_ind_t atc_csisc_info_ind_t;

/// Structure for ATC_CSISC_CFG indication message
typedef csisc_cfg_ind_t atc_csisc_cfg_ind_t;

/// Structure for ATC_CSISC_SVC_CHANGED indication message
typedef csisc_svc_changed_ind_t atc_csisc_svc_changed_ind_t;

/// @}

#endif // ATC_CSISC_MSG_H_
