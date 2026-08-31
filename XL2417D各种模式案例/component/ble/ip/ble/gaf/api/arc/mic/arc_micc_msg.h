/**
 ****************************************************************************************
 *
 * @file arc_micc_msg.h
 *
 * @brief Audio Rendering Control - Definition of Kernel Messages (Microphone Control Client)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_MICC_MSG_H_
#define ARC_MICC_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_MICC_MSG Audio Rendering Control - Definition of Kernel Messages (Microphone Control Client)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_msg.h"        // Audio Rendering Control Kernel Messages Definitions
#include "arc_micc.h"       // Audio Rendering Control - Microphone Control Client Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for ARC_MICC_DISCOVER request message
typedef struct arc_micc_discover_cmd
{
    /// Command code (@see enum arc_micc_cmd_code)
    ///  - ARC_MICC_DISCOVER
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
} arc_micc_discover_cmd_t;

/// Structure for ARC_MICC_SET_MUTE command message
typedef struct arc_micc_set_mute_cmd
{
    /// Command code (@see enum arc_micc_cmd_code)
    ///  - ARC_MICC_SET_MUTE
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Mute
    uint8_t mute;
} arc_micc_set_mute_cmd_t;

/// Structure for ARC_MICC_GET_MUTE command message
typedef struct arc_micc_get_mute_cmd
{
    /// Command code (@see enum arc_micc_cmd_code)
    ///  - ARR_MICC_GET_MUTE
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
} arc_micc_get_mute_cmd_t;

/// Structure for ARC_MICC_GET_CFG command message
typedef struct arc_micc_get_cfg_cmd
{
    /// Command code (@see enum arc_micc_cmd_code)
    ///  - ARC_MICC_GET_CFG
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
} arc_micc_get_cfg_cmd_t;

/// Structure for ARC_MICC_SET_CFG command message
typedef struct arc_micc_set_cfg_cmd
{
    /// Command code (@see enum arc_micc_cmd_code)
    ///  - ARC_MICC_SET_CFG
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Indicate if sending of notifications must be enabled or not
    uint8_t enable;
} arc_micc_set_cfg_cmd_t;

/// Structure for command complete event message for ARC_MICC_DISCOVER, ARC_MICC_SET_MUTE, ARC_MICC_GET_MUTE,
/// ARC_MICC_GET_CFG, ARC_MICC_SET_CFG commands
typedef struct arc_micc_cmp_evt
{
    /// Command code (@see enum arc_micc_cmd_code)
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
} arc_micc_cmp_evt_t;

/// Structure for ARC_MICC_CONFIGURE request message
typedef struct arc_micc_configure_req
{
    /// Request code (@see enum arc_micc_req_code)
    ///  - ARC_MICC_CONFIGURE
    uint16_t req_code;
} arc_micc_configure_req_t;

/// Structure for ARC_MICC_RESTORE_BOND_DATA request message
typedef struct arc_micc_restore_bond_data_req
{
    /// Request code (@see enum arc_micc_req_code)
    ///  - ARC_MICC_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Microphone Control Service description
    arc_micc_mics_t mics_info;
} arc_micc_restore_bond_data_req_t;

/// Structure for response message
typedef struct arc_micc_rsp
{
    /// Request code (@see enum arc_micc_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
} arc_micc_rsp_t;

/// Structure for ARC_MICC_BOND_DATA indication message
typedef struct arc_micc_bond_data_ind
{
    /// Indication code (@see enum arc_micc_ind_code)
    ///  - ARC_MICC_BOND_DATA
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Description of found Microphone Control Service instance
    arc_micc_mics_t mics_info;
} arc_micc_bond_data_ind_t;

/// Structure for ARC_MICC_INCLUDED_SVC indication message
typedef struct arc_micc_included_svc_ind
{
    /// Indication code (@see enum arc_micc_ind_code)
    ///  - ARC_MICC_INCLUDED_SVC
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Start handle
    uint16_t shdl;
    /// End handle
    uint16_t ehdl;
} arc_micc_included_svc_ind_t;

/// Structure for ARC_MICC_MUTE indication message
typedef struct arc_micc_mute_ind
{
    /// Indication code (@see enum arc_micc_ind_code)
    ///  - ARC_MICC_MUTE
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Mute
    uint8_t mute;
} arc_micc_mute_ind_t;

/// Structure for ARC_MICC_CFG indication message
typedef struct arc_micc_cfg_ind
{
    /// Indication code (@see enum arc_micc_ind_code)
    ///  - ARC_MICC_CFG
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Enabled or disabled
    uint8_t enabled;
} arc_micc_cfg_ind_t;

/// Structure for ARC_MICC_SVC_CHANGED indication message
typedef struct arc_micc_svc_changed_ind
{
    /// Indication code (@see enum arc_micc_ind_code)
    ///  - ARC_MICC_SVC_CHANGED
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
} arc_micc_svc_changed_ind_t;

/// @}

#endif // ARC_MICC_MSG_H_
