/**
 ****************************************************************************************
 *
 * @file arc_vcs_msg.h
 *
 * @brief Audio Rendering Control - Volume Control Server - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_VCS_MSG_H_
#define ARC_VCS_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_VCS_MSG Audio Rendering Control - Volume Control Server - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"            // GAF Defines
#include "arc_msg.h"        // Message API Definitions
#include "arc_vcs.h"        // Volume Control Server Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for ARC_VCS_CONFIGURE request message
typedef struct arc_vcs_configure_req
{
    /// Request code (@see enum arc_vcs_req_code)
    ///  - ARC_VCS_CONFIGURE
    uint16_t req_code;
    /// Step size
    uint8_t step_size;
    /// Volume Flags characteristic value
    uint8_t flags;
} arc_vcs_configure_req_t;

/// Structure for ARC_VCS_ENABLE request message
typedef struct arc_vcs_enable_req
{
    /// Request code (@see enum arc_vcs_req_code)
    ///  - ARC_VCS_ENABLE
    uint16_t req_code;
} arc_vcs_enable_req_t;

/// Structure for ARC_VCS_RESTORE_BOND_DATA request message
typedef struct arc_vcs_restore_bond_data_req
{
    /// Request code (@see enum arc_vcs_req_code)
    ///  - ARC_VCS_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    uint8_t cli_cfg_bf;
    /// Event configuration bit field
    uint8_t evt_cfg_bf;
} arc_vcs_restore_bond_data_req_t;

/// Structure for ARC_VCS_CONTROL request message
typedef struct arc_vcs_control_req
{
    /// Request code (@see enum arc_vcs_req_code)
    ///  - ARC_VCS_CONTROL
    uint16_t req_code;
    /// Operation code
    uint8_t opcode;
    /// Volume
    uint8_t volume;
} arc_vcs_control_req_t;

/// Structure for request message
typedef struct arc_vcs_rsp
{
    /// Request code (@see enum arc_vcs_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    union
    {
        /// Value
        uint8_t value;
        /// Connection local index
        uint8_t con_lid;
        /// Operation code
        uint8_t opcode;
    } u;
} arc_vcs_rsp_t;

/// Structure for ARC_VCS_BOND_DATA indication message
typedef struct arc_vcs_cfg_ind
{
    /// Indication code (@see enum arc_vcs_ind_code)
    ///  - ARC_VCS_BOND_DATA
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    uint8_t cli_cfg_bf;
} arc_vcs_cfg_ind_t;

/// Structure for ARC_VCS_VOLUME indication message
typedef struct arc_vcs_volume_ind
{
    /// Indication code (@see enum arc_vcs_ind_code)
    ///  - ARC_VCS_VOLUME
    uint16_t ind_code;
    /// Volume
    uint8_t volume;
    /// Mute
    uint8_t mute;
} arc_vcs_volume_ind_t;

/// Structure for ARC_VCS_FLAGS indication message
typedef struct arc_vcs_flags_ind
{
    /// Indication code (@see enum arc_vcs_ind_code)
    ///  - ARC_VCS_FLAGS
    uint16_t ind_code;
    /// Volume Flags
    uint8_t flags;
} arc_vcs_flags_ind_t;

/// @}

#endif // ARC_VCS_MSG_H_
