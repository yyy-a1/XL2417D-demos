/**
 ****************************************************************************************
 *
 * @file arc_vcc_msg.h
 *
 * @brief Audio Rendering Control - Definition of Kernel Messages (Volume Control Client)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_VCC_MSG_H_
#define ARC_VCC_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_VCC_MSG Audio Rendering Control - Definition of Kernel Messages (Volume Control Client)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_msg.h"        // Audio Rendering Control Kernel Messages Definitions
#include "arc_vcc.h"        // Audio Rendering Control - Volume Control Client Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for ARC_VCC_DISCOVER command message
typedef struct arc_vcc_discover_cmd
{
    /// Command code (@see enum arc_vcc_cmd_code)
    ///  - ARC_VCC_DISCOVER
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
} arc_vcc_discover_cmd_t;

/// Structure for ARC_VCC_CONTROL command message
typedef struct arc_vcc_control_cmd
{
    /// Command code (@see enum arc_vcc_cmd_code)
    ///  - ARC_VCC_CONTROL
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Operation code
    uint8_t opcode;
    /// Volume
    uint8_t volume;
} arc_vcc_control_cmd_t;

/// Structure for ARC_VCC_GET command message
typedef struct arc_vcc_get_cmd
{
    /// Command code (@see enum arc_vcc_cmd_code)
    ///  - ARC_VCC_GET
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
} arc_vcc_get_cmd_t;

/// Structure for ARC_VCC_GET_CFG command message
typedef struct arc_vcc_get_cfg_cmd
{
    /// Command code (@see enum arc_vcc_cmd_code)
    ///  - ARC_VCC_GET_CFG
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
} arc_vcc_get_cfg_cmd_t;

/// Structure for ARC_VCC_SET_CFG command message
typedef struct arc_vcc_set_cfg_cmd
{
    /// Command code (@see enum arc_vcc_cmd_code)
    ///  - ARC_VCC_SET_CFG
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
    /// Enable
    uint8_t enable;
} arc_vcc_set_cfg_cmd_t;

/// Structure for command complete event message
typedef struct arc_vcc_cmp_evt
{
    /// Command code (@see enum arc_vcc_cmd_code)
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
    /// Union
    union
    {
        /// Value
        uint8_t value;
        /// Operation code
        uint8_t opcode;
        /// Characteristic type
        uint8_t char_type;
    } u;
} arc_vcc_cmp_evt_t;

/// Structure for ARC_VCC_CONFIGURE request message
typedef struct arc_vcc_configure_req
{
    /// Request code (@see enum arc_vcc_req_code)
    ///  - ARC_VCC_CONFIGURE
    uint16_t req_code;
} arc_vcc_configure_req_t;

/// Structure for ARC_VCC_RESTORE_BOND_DATA request message
typedef struct arc_vcc_restore_bond_data_req
{
    /// Request code (@see enum arc_vcc_req_code)
    ///  - ARC_VCC_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Volume Control Service description
    arc_vcc_vcs_t vcs_info;
} arc_vcc_restore_bond_data_req_t;

/// Structure for response message
typedef struct arc_vcc_rsp
{
    /// Request code (@see enum arc_vcc_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
} arc_vcc_rsp_t;

/// Structure for ARC_VCC_BOND_DATA indication message
typedef struct arc_vcc_bond_data_ind
{
    /// Indication code (@see enum arc_vcc_ind_code)
    ///  - ARC_VCC_BOND_DATA
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Volume Control Service description
    arc_vcc_vcs_t vcs_info;
} arc_vcc_bond_data_ind_t;

/// Structure for ARC_VCC_INCLUDED_SVC indication message
typedef struct arc_vcc_included_svc_ind
{
    /// Indication code (@see enum arc_vcc_ind_code)
    ///  - ARC_VCC_INCLUDED_SVC
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// UUID
    uint16_t uuid;
    /// Start handle
    uint16_t shdl;
    /// End handle
    uint16_t ehdl;
} arc_vcc_included_svc_ind_t;

/// Structure for ARC_VCC_VOLUME indication message
typedef struct arc_vcc_volume_ind
{
    /// Indication code (@see enum arc_vcc_ind_code)
    ///  - ARC_VCC_VOLUME
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Volume
    uint8_t volume;
    /// Mute
    uint8_t mute;
} arc_vcc_volume_ind_t;

/// Structure for ARC_VCC_FLAGS indication message
typedef struct arc_vcc_flags_ind
{
    /// Indication code (@see enum arc_vcc_ind_code)
    ///  - ARC_VCC_FLAGS
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Volume Flags
    uint8_t flags;
} arc_vcc_flags_ind_t;

/// Structure for ARC_VCC_CFG indication message
typedef struct arc_vcc_cfg_ind
{
    /// Indication code (@see enum arc_vcc_ind_code)
    ///  - ARC_VCC_CFG
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
    /// Indicate if sending of notifications is enabled for the indicated characteristic
    uint8_t enabled;
} arc_vcc_cfg_ind_t;

/// Structure for ARC_VCC_SVC_CHANGED indication message
typedef struct arc_vcc_svc_changed_ind
{
    /// Indication code (@see enum arc_vcc_ind_code)
    ///  - ARC_VCC_SVC_CHANGED
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
} arc_vcc_svc_changed_ind_t;

/// @}

#endif // ARC_VCC_MSG_H_
