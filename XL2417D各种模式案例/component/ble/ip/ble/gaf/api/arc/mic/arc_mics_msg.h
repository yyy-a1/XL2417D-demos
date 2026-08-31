/**
 ****************************************************************************************
 *
 * @file arc_mics_msg.h
 *
 * @brief Audio Rendering Control - Microphone Control Server - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_MICS_MSG_H_
#define ARC_MICS_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_MICS_MSG Audio Rendering Control - Microphone Control Server - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"            // GAF Defines
#include "arc_msg.h"        // Message API Definitions
#include "arc_mics.h"       // Microphone Control Server Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for ARC_MICS_ENABLE request message
typedef struct arc_mics_enable_req
{
    /// Request code (@see enum arc_mics_req_code)
    ///  - ARC_MICS_ENABLE
    uint16_t req_code;
    /// Number of attributes reserved for the service
    uint8_t nb_att_rsvd;
} arc_mics_enable_req_t;

/// Structure for ARC_MICS_RESTORE_BOND_DATA request message
typedef struct arc_mics_restore_bond_data_req
{
    /// Request code (@see enum arc_mics_req_code)
    ///  - ARC_MICS_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    uint8_t cli_cfg_bf;
    /// Event configuration bit field
    uint8_t evt_cfg_bf;
} arc_mics_restore_bond_data_req_t;

/// Structure for ARC_MICS_SET_MUTE command message
typedef struct arc_mics_set_mute_req
{
    /// Request code (@see enum arc_mics_req_code)
    ///  - ARC_MICS_SET_MUTE
    uint16_t req_code;
    /// Mute value
    uint8_t mute;
} arc_mics_set_mute_req_t;

/// Structure for request message
typedef struct arc_mics_rsp
{
    /// Request code (@see enum arc_mics_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
} arc_mics_rsp_t;

/// Structure for ARC_MICS_BOND_DATA indication message
typedef struct arc_mics_cfg_ind
{
    /// Indication code (@see enum arc_mics_ind_code)
    ///  - ARC_MICS_BOND_DATA
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    uint8_t cli_cfg_bf;
} arc_mics_cfg_ind_t;

/// Structure for ARC_MICS_MUTE indication message
typedef struct arc_mics_mute_ind
{
    /// Indication code (@see enum arc_mics_ind_code)
    ///  - ARC_MICS_MUTE
    uint16_t ind_code;
    /// Mute value
    uint8_t mute;
} arc_mics_mute_ind_t;

/// @}

#endif // ARC_MICS_MSG_H_
