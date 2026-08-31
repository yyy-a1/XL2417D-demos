/**
 ****************************************************************************************
 *
 * @file atc_csism_msg.h
 *
 * @brief Audio Topology Control - Definition of Kernel Messages (Coordinated Set
 * Identification Set Member)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ATC_CSISM_MSG_H_
#define ATC_CSISM_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup ATC_CSISM_MSG Audio Topology Control - Definition of Kernel Messages
 * (Coordinated Set Identification Set Member)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "atc_msg.h"         // Audio Topology Control Kernel Messages Definitions

#include "csism_msg.h"       // Coordinated Set Identification Set Member - Message API Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for ATC_CSISM_ADD command message
typedef csism_add_cmd_t atc_csism_add_cmd_t;

/// Structure for ATC_CSISM_SET_SIRK command message
typedef  csism_set_sirk_cmd_t atc_csism_set_sirk_cmd_t;

/// Structure for ATC_CSISM_UPDATE_PSRI command message
typedef  csism_update_psri_cmd_t atc_csism_update_psri_cmd_t;

/// Structure command complete event
typedef csism_cmp_evt_t atc_csism_cmp_evt_t;

/// Structure for ATC_CSISM_CONFIGURE request message
typedef struct atc_csism_configure_req
{
    /// Request code
    uint16_t req_code;
    /// Number of Coordinated Sets
    uint8_t nb_sets;
} atc_csism_configure_req_t;

/// Structure for ATC_CSISM_RESTORE_BOND_DATA request message
typedef csism_restore_bond_data_req_t atc_csism_restore_bond_data_req_t;

/// Structure for ATC_CSISM_SET_SIZE request message
typedef csism_set_size_req_t atc_csism_set_size_req_t;

/// Structure for response message
typedef csism_rsp_t atc_csism_rsp_t;

/// Structure for ATC_CSISM_LOCK indication message
typedef csism_lock_ind_t atc_csism_lock_ind_t;

/// Structure for ATC_CSISM_BOND_DATA indication message
typedef csism_bond_data_ind_t atc_csism_bond_data_ind_t;

/// Structure for ATC_CSISM_AUTHORIZATION request indication message
typedef csism_authorization_req_ind_t atc_csism_authorization_req_ind_t;

/// Structure for ATC_CSISM_AUTHORIZATION confirmation message
typedef csism_authorization_cfm_t atc_csism_authorization_cfm_t;

/// @}

#endif // ATC_CSISM_MSG_H_
