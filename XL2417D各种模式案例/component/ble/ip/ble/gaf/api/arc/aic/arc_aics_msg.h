/**
 ****************************************************************************************
 *
 * @file arc_aics_msg.h
 *
 * @brief Audio Rendering Control - Definition of Kernel Messages (Audio Input Control Server)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_AICS_MSG_H_
#define ARC_AICS_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_AICS_MSG Audio Rendering Control - Definition of Kernel Messages (Audio Input Control Server)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"            // GAF Defines
#include "arc_msg.h"        // Audio Rendering Control Kernel Messages Definitions
#include "arc_aics.h"       // Audio Rendering Control - Audio Input Control Server Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for ARC_AICS_ADD request message
typedef struct arc_aics_add_req
{
    /// Request code (@see enum arc_aics_req_code)
    ///  - ARC_AICS_ADD
    uint16_t req_code;
    /// Maximum length of Audio Input Description
    uint8_t desc_max_len;
    /// Gain Units
    uint8_t gain_units;
    /// Gain Minimum
    int8_t gain_min;
    /// Gain Maximum
    int8_t gain_max;
    /// Input Type
    uint8_t input_type;
    /// Service configuration bit field
    uint8_t cfg_bf;
    /// Number of attributes reserved for all Volume Offset Control Service instances inserted
    /// in the database
    uint16_t nb_att_rsvd;
} arc_aics_add_req_t;

/// Structure for ARC_AICS_RESTORE_BOND_DATA request message
typedef struct arc_aics_restore_bond_data_req
{
    /// Request code (@see enum arc_aics_req_code)
    ///  - ARC_AICS_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Input local index
    uint8_t input_lid;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    uint8_t cli_cfg_bf;
    /// Event configuration bit field
    uint8_t evt_cfg_bf;
} arc_aics_restore_bond_data_req_t;

/// Structure for ARC_AICS_CONFIGURE request message
typedef struct arc_aics_configure_req
{
    /// Request code (@see enum arc_aics_req_code)
    ///  - ARC_AICS_CONFIGURE
    uint16_t req_code;
    /// Number of inputs
    uint8_t nb_inputs;
    /// Preferred MTU
    /// Values from 0 to 63 are equivalent to 64
    uint16_t pref_mtu;
} arc_aics_configure_req_t;

/// Structure for ARC_AICS_SET request message
typedef struct arc_aics_set_req
{
    /// Request code (@see enum arc_aics_req_code)
    ///  - ARC_AICS_SET
    uint16_t req_code;
    /// Input local index
    uint8_t input_lid;
    /// Set type
    uint8_t set_type;
    /// Value
    uint32_t val;
} arc_aics_set_req_t;

/// Structure for ARC_AICS_SET_DESCRIPTION request message
typedef struct arc_aics_set_description_req
{
    /// Request code (@see enum arc_aics_req_code)
    ///  - ARC_AICS_SET_DESCRIPTION
    uint16_t req_code;
    /// Input local index
    uint8_t input_lid;
    /// Value length
    uint8_t desc_len;
    /// Value
    uint8_t desc[__ARRAY_EMPTY];
} arc_aics_set_description_req_t;

/// Structure for request message
typedef struct arc_aics_rsp
{
    /// Request code (@see enum arc_aics_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Input local index
    uint8_t input_lid;
    /// Union
    union
    {
        /// Value
        uint8_t value;
        /// Connection local index
        uint8_t con_lid;
        /// Set type
        uint8_t set_type;
    } u;
} arc_aics_rsp_t;

/// Structure for ARC_AICS_STATE indication message
typedef struct arc_aics_state_ind
{
    /// Indication code (@see enum arc_aics_ind_code)
    ///  - ARC_AICS_STATE
    uint16_t ind_code;
    /// Input local index
    uint8_t input_lid;
    /// Gain
    int8_t gain;
    /// Gain Mode
    uint8_t gain_mode;
    /// Mute
    uint8_t mute;
} arc_aics_state_ind_t;

/// Structure for ARC_AICS_BOND_DATA indication message
typedef struct arc_aics_cfg_ind
{
    /// Indication code (@see enum arc_aics_ind_code)
    ///  - ARC_AICS_BOND_DATA
    uint16_t ind_code;
    /// Input local index
    uint8_t input_lid;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    uint8_t cli_cfg_bf;
} arc_aics_cfg_ind_t;

/// Structure for ARC_AICS_SET_DESCRIPTION request indication message
typedef struct arc_aics_set_description_req_ind
{
    /// Request Indication code (@see enum arc_aics_req_ind_code)
    ///  - ARC_AICS_SET_DESCRIPTION_RI
    uint16_t req_ind_code;
    /// Input local index
    uint8_t input_lid;
    /// Connection local index
    uint8_t con_lid;
    /// Value length
    uint8_t desc_len;
    /// Value
    uint8_t desc[__ARRAY_EMPTY];
} arc_aics_set_description_req_ind_t;

/// Structure for ARC_AICS_SET_DESCRIPTION confirmation message
typedef struct arc_aics_set_description_cfm
{
    /// Request Indication code (@see enum arc_aics_req_ind_code)
    ///  - ARC_AICS_SET_DESCRIPTION_RI
    uint16_t req_ind_code;
    /// Status
    uint16_t status;
    /// Input local index
    uint8_t input_lid;
    /// Value length
    uint8_t desc_len;
    /// Value
    uint8_t desc[__ARRAY_EMPTY];
} arc_aics_set_description_cfm_t;

/// @}

#endif // ARC_AICS_MSG_H_
