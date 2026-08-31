/**
 ****************************************************************************************
 *
 * @file csism_msg.h
 *
 * @brief Coordinated Set Identification Service Set Member - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef CSISM_MSG_H_
#define CSISM_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup CSISM Coordinated Set Identification Service Set Member - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "csism.h"           // Coordinated Set Identification Service Set Member Definitions

#if (BLE_CSIS_MEMBER)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Messages for Coordinated Set Identification Profile Set Member
enum csism_msg_id
{
    CSISM_CMD = MSG_ID(CSISM, 0x00),
    CSISM_CMP_EVT = MSG_ID(CSISM, 0x01),
    CSISM_REQ = MSG_ID(CSISM, 0x02),
    CSISM_RSP = MSG_ID(CSISM, 0x03),
    CSISM_IND = MSG_ID(CSISM, 0x04),
    CSISM_REQ_IND = MSG_ID(CSISM, 0x05),
    CSISM_CFM = MSG_ID(CSISM, 0x06),
};

/// List of CSISM_REQ request codes
enum csism_msg_req_codes
{
    CSISM_RESTORE_BOND_DATA = 0x0000,
    CSISM_SET_SIZE = 0x0001,
};

/// List of CSISM_IND indication codes
enum csism_msg_ind_codes
{
    CSISM_LOCK = 0x0000,
    CSISM_BOND_DATA = 0x0001,
    CSISM_UNKNOWN_MSG = 0x0002,
};

/// List of CSISM_REQ_IND request indication codes
enum csism_msg_req_ind_codes
{
    CSISM_AUTHORIZATION = 0x0000,
};

/*
 * KERNEL MESSAGES
 ****************************************************************************************
 */

/// Basic structure for CSISM_CMD message
typedef struct csism_cmd
{
    /// Command code
    uint16_t cmd_code;
} csism_cmd_t;

/// Basic structure for CSISM_REQ message
typedef struct csism_req
{
    /// Request code
    uint16_t req_code;
} csism_req_t;

/// Basic structure for CSISM_IND message
typedef struct csism_ind
{
    /// Indication code
    uint16_t ind_code;
} csism_ind_t;

/// Basic structure for CSISM_REQ_IND message
typedef struct csism_req_ind
{
    /// Request indication code
    uint16_t req_ind_code;
} csism_req_ind_t;

/// Basic structure for CSISM_CFM message
typedef struct csism_cfm
{
    /// Request indication code
    uint16_t req_ind_code;
    /// Status
    uint16_t status;
} csism_cfm_t;

/// Structure for CSISM_ADD command message
typedef struct csism_add_cmd
{
    /// Command code
    uint16_t cmd_code;
    /// Configuration bit field
    uint8_t cfg_bf;
    /// Number of members in the added Coordinated Set
    uint8_t size;
    /// Rank
    uint8_t rank;
    /// Lock timeout duration in seconds
    uint8_t lock_timeout_s;
    /// Number of attributes reserved for the service
    uint8_t nb_att_rsvd;
    /// SIRK value
    csis_sirk_t sirk;
} csism_add_cmd_t;

/// Structure for CSISM_SET_SIRK command message
typedef struct csism_set_sirk_cmd
{
    /// Command code
    uint16_t cmd_code;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// SIRK value
    csis_sirk_t sirk;
} csism_set_sirk_cmd_t;

/// Structure for CSISM_UPDATE_PSRI command message
typedef struct csism_update_psri_cmd
{
    /// Command code
    uint16_t cmd_code;
    /// Coordinated Set local index
    uint8_t set_lid;
} csism_update_psri_cmd_t;

/// Structure command complete event
typedef struct csism_cmp_evt
{
    /// Command code
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Generated PSRI value for CSISM_ADD, CSISM_SET_SIRK and CSISM_UPDATE_PSRI commands
    csis_psri_t psri;
} csism_cmp_evt_t;

/// Structure for CSISM_RESTORE_BOND_DATA request message
typedef struct csism_restore_bond_data_req
{
    /// Request code
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Client configuration bit field
    uint8_t cli_cfg_bf;
    /// Event configuration bit field
    uint8_t evt_cfg_bf;
} csism_restore_bond_data_req_t;

/// Structure for CSISM_SET_SIZE request message
typedef struct csism_set_size_req
{
    /// Request code
    uint16_t req_code;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Number of members in the Coordinated Set
    uint8_t size;
} csism_set_size_req_t;

/// Structure for response message
typedef struct csism_rsp
{
    /// Request code
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Connection local index for CSISM_RESTORE_BOND_DATA request
    uint8_t con_lid;
} csism_rsp_t;

/// Structure for CSISM_LOCK indication message
typedef struct csism_lock_ind
{
    /// Indication code
    uint16_t ind_code;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// New lock state
    uint8_t lock;
    /// Connection local index of connection for which Coordinated Set has been locked
    /// or was locked
    uint8_t con_lid;
    /// Reason why Coordinated Set is not locked anymore
    uint8_t reason;
} csism_lock_ind_t;

/// Structure for CSISM_BOND_DATA indication message
typedef struct csism_bond_data_ind
{
    /// Indication code
    uint16_t ind_code;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    uint8_t cli_cfg_bf;
} csism_bond_data_ind_t;

/// Structure for CSISM_UNKNOWN_MSG indication message
typedef struct csism_unknown_msg_ind
{
    /// Indication code
    uint16_t ind_code;
    /// Message ID
    ke_msg_id_t msg_id;
} csism_unknown_msg_ind_t;

/// Structure for CSISM_AUTHORIZATION request indication message
typedef struct csism_authorization_req_ind
{
    /// Request indication code
    uint16_t req_ind_code;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Connection local index
    uint8_t con_lid;
    /// Action for which authorization is required
    uint8_t action;
} csism_authorization_req_ind_t;

/// Structure for CSISM_AUTHORIZATION confirmation message
typedef struct csism_authorization_cfm
{
    /// Request indication code
    uint16_t req_ind_code;
    /// Status
    uint16_t status;
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Connection local index
    uint8_t con_lid;
    /// Indicate if authorization is given for all next accesses to Set Identity Resolving
    /// Key characteristic (!= 0) or not
    /// Meaningful only if status does not contain an error
    uint8_t dont_ask;
} csism_authorization_cfm_t;

#endif //(BLE_CSIS_MEMBER)

/// @}

#endif // CSISM_MSG_H_
