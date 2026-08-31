/**
 ****************************************************************************************
 *
 * @file bap_bc_assist_msg.h
 *
 * @brief Basic Audio Profile - Definition of Kernel Messages (Broadcast Assistant)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_ASSIST_MSG_H_
#define BAP_BC_ASSIST_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_ASSIST_MSG Basic Audio Profile - Definition of Kernel Messages (Broadcast Assistant)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_msg.h"         // Basic Audio Profile API Messages Definitions
#include "bap_bc_assist.h"   // Basic Audio Profile - Broadcast Assistant Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for BAP_BC_ASSIST_START_SCAN command message
typedef struct bap_bc_assist_start_scan_cmd
{
    /// Request code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_START_SCAN
    uint16_t cmd_code;
    /// Timeout in seconds
    uint16_t timeout_s;
} bap_bc_assist_start_scan_cmd_t;

/// Structure for BAP_BC_ASSIST_STOP_SCAN command message
typedef struct bap_bc_assist_stop_scan_cmd
{
    /// Request code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_STOP_SCAN
    uint16_t cmd_code;
} bap_bc_assist_stop_scan_cmd_t;

/// Structure for BAP_BC_ASSIST_DISCOVER command message
typedef struct bap_bc_assist_discover_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_DISCOVER
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
} bap_bc_assist_discover_cmd_t;

/// Structure for BAP_BC_ASSIST_GET_STATE command message
typedef struct bap_bc_assist_get_state_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_GET
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Source local index
    uint8_t src_lid;
} bap_bc_assist_get_state_cmd_t;

/// Structure for BAP_BC_ASSIST_GET_CFG command message
typedef struct bap_bc_assist_get_cfg_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_GET_CFG
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Source local index
    uint8_t src_lid;
} bap_bc_assist_get_cfg_cmd_t;

/// Structure for BAP_BC_ASSIST_SET_CFG command message
typedef struct bap_bc_assist_set_cfg_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_SET_CFG
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Source local index
    uint8_t src_lid;
    /// Enable
    uint8_t enable;
} bap_bc_assist_set_cfg_cmd_t;

/// Structure for BAP_BC_ASSIST_UPDATE_SCAN command message
typedef struct bap_bc_assist_update_scan_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_UPDATE_SCAN
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;;
    /// Started
    uint8_t started;
} bap_bc_assist_update_scan_cmd_t;

/// Structure for BAP_BC_ASSIST_SOURCE_UPDATE command message
typedef struct bap_bc_assist_source_update_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_SOURCE_UPDATE
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;;
    /// Source local index
    uint8_t src_lid;
    /// Required PA synchronization state
    uint8_t pa_sync;
    /// Required BIG synchronization bit field
    uint32_t big_sync_bf;
    /// Metadata
    gaf_ltv_t metadata;
} bap_bc_assist_source_update_cmd_t;

/// Structure for BAP_BC_ASSIST_SOURCE_ADD command message
typedef struct bap_bc_assist_source_add_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_SOURCE_ADD
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;;
    /// Source Advertiser SID
    uint8_t src_adv_sid;
    /// Source Address Type
    uint8_t src_addr_type;
    /// Source Address
    uint8_t src_addr[GAP_BD_ADDR_LEN];
    /// Required PA synchronization state
    uint8_t pa_sync;
    /// Required BIG synchronization bit field
    uint32_t big_sync_bf;
    /// Metadata
    gaf_ltv_t metadata;
} bap_bc_assist_source_add_cmd_t;

/// Structure for BAP_BC_ASSIST_SOURCE_ADD_LOCAL command message
typedef struct bap_bc_assist_source_add_local_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_SOURCE_ADD_LOCAL
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;;
    /// Group local index
    uint8_t grp_lid;
    /// Required PA synchronization state
    uint8_t pa_sync;
    /// Required BIG synchronization bit field
    uint32_t big_sync_bf;
    /// Metadata
    gaf_ltv_t metadata;
} bap_bc_assist_source_add_local_cmd_t;

/// Structure for BAP_BC_ASSIST_SOURCE_REMOVE command message
typedef struct bap_bc_assist_source_remove_cmd
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    ///  - BAP_BC_ASSIST_SOURCE_REMOVE
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;;
    /// Source local index
    uint8_t src_lid;
} bap_bc_assist_source_remove_cmd_t;

/// Structure for command complete event message
typedef struct bap_bc_assist_cmp_evt
{
    /// Command code (@see enum bap_bc_assist_cmd_code)
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
    /// Source local index
    uint8_t src_lid;
} bap_bc_assist_cmp_evt_t;

/// Structure for BAP_BC_ASSIST_RESTORE_BOND_DATA request message
typedef struct bap_bc_assist_restore_bond_data_req
{
    /// Request code (@see enum bap_bc_assist_req_code)
    ///  - BAP_BC_ASSIST_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Service description
    bap_bc_assist_bass_t bass_info;
} bap_bc_assist_restore_bond_data_req_t;

/// Structure for BAP_BC_ASSIST_BOND_DATA indication message
typedef struct bap_bc_assist_bond_data_ind
{
    /// Indication code (@see enum bap_bc_assist_ind_code)
    ///  - BAP_BC_ASSIST_BOND_DATA
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Service description
    bap_bc_assist_bass_t bass_info;
} bap_bc_assist_bond_data_ind_t;

/// Structure for BAP_BC_ASSIST_SOURCE_STATE indication message
typedef struct bap_bc_assist_source_state_ind
{
    /// Indication code (@see enum bap_bc_assist_ind_code)
    ///  - BAP_BC_ASSIST_SOURCE_STATE
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Source local index
    uint8_t src_lid;
    /// Source index
    uint8_t src_id;
    /// Source Advertiser SID
    uint8_t src_adv_sid;
    /// Source Address Type
    uint8_t src_addr_type;
    /// Source Address
    uint8_t src_addr[GAP_BD_ADDR_LEN];
    /// Synchronization state for PA
    uint8_t pa_sync;
    /// Encryption state for BIG
    uint8_t big_enc;
    /// Synchronization bit field for BIG
    uint32_t big_sync_bf;
    /// Metadata
    gaf_ltv_t metadata;
} bap_bc_assist_source_state_ind_t;

/// Structure for BAP_BC_ASSIST_CFG indication message
typedef struct bap_bc_assist_cfg_ind
{
    /// Indication code (@see enum bap_bc_assist_ind_code)
    ///  - BAP_BC_ASSIST_CFG
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Source local index
    uint8_t src_lid;
    /// Indicate if sending of events is enabled (!= 0) for the indicated characteristic
    uint8_t enabled;
} bap_bc_assist_cfg_ind_t;

/// Structure for BAP_BC_ASSIST_SCAN_TIMEOUT indication message
typedef struct bap_bc_assist_scan_timeout_ind
{
    /// Indication code (@see enum bap_bc_assist_ind_code)
    ///  - BAP_BC_ASSIST_SCAN_TIMEOUT
    uint16_t ind_code;
} bap_bc_assist_scan_timeout_ind_t;

/// Structure for BAP_BC_ASSIST_SOLICITATION indication message
typedef struct bap_bc_assist_solicitation_ind
{
    /// Indication code (@see enum bap_bc_assist_ind_code)
    ///  - BAP_BC_ASSIST_SOLICITATION
    uint16_t ind_code;
    /// Address type
    uint8_t addr_type;
    /// Address
    uint8_t addr[GAP_BD_ADDR_LEN];
    /// Available Audio Contexts bit field
    uint8_t context_bf;
    /// Length of advertising data
    uint16_t length;
    /// Advertising data
    uint8_t adv_data[__ARRAY_EMPTY];
} bap_bc_assist_solicitation_ind_t;

/// Structure for BAP_BC_ASSIST_SVC_CHANGED indication message
typedef struct bap_bc_assist_svc_changed_ind
{
    /// Indication code (@see enum bap_bc_assist_ind_code)
    ///  - BAP_BC_ASSIST_SVC_CHANGED
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
} bap_bc_assist_svc_changed_ind_t;

/// Structure for BAP_BC_ASSIST_BCAST_CODE request indication message
typedef struct bap_bc_assist_bcast_code_req_ind
{
    /// Command code (@see enum bap_bc_assist_req_ind_code)
    ///  - BAP_BC_ASSIST_BCAST_CODE
    uint16_t req_ind_code;
    /// Connection local index
    uint8_t con_lid;;
    /// Source local index
    uint8_t src_lid;
} bap_bc_assist_bcast_code_req_ind_t;

/// Structure for BAP_BC_ASSIST_BCAST_CODE confirmation message
typedef struct bap_bc_assist_bcast_code_cfm
{
    /// Command code (@see enum bap_bc_assist_req_ind_code)
    ///  - BAP_BC_ASSIST_BCAST_CODE
    uint16_t req_ind_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
    /// Source local index
    uint8_t src_lid;
    /// Broadcast code
    uint8_t bcast_code[GAP_KEY_LEN];
} bap_bc_assist_bcast_code_cfm_t;

/// @}

#endif // BAP_BC_ASSIST_MSG_H_
