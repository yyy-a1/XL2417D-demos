/**
 ****************************************************************************************
 *
 * @file bap_bc_deleg_msg.h
 *
 * @brief Basic Audio Profile - Definition of Kernel Messages (Broadcast Delegator)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_DELEG_MSG_H_
#define BAP_BC_DELEG_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_DELEG_MSG Basic Audio Profile - Definition of Kernel Messages (Broadcast Delegator)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_msg.h"         // Basic Audio Profile API Messages Definitions
#include "bap_bc_deleg.h"    // Basic Audio Profile - Broadcast Delegator Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for BAP_BC_DELEG_START_SOLICITE command message
typedef struct bap_bc_deleg_start_solicite_cmd
{
    /// Command code (@see enum bap_bc_deleg_cmd_code)
    ///  - BAP_BC_DELEG_START_SOLICITE
    uint16_t           cmd_code;
    /// Timeout duration in seconds
    /// 0 means that sending of Solicitation Requests will last until stopped by the upper layer
    uint16_t           timeout_s;
    /// Available audio contexts bit field
    uint32_t           context_bf;
    /// Advertising parameters
    bap_bc_adv_param_t adv_param;
    /// Additional advertising data (in LTV format)
    gaf_ltv_t          adv_data;
} bap_bc_deleg_start_solicite_cmd_t;

/// Structure for BAP_BC_DELEG_STOP_SOLICITE command message
typedef struct bap_bc_deleg_stop_solicite_cmd
{
    /// Command code (@see enum bap_bc_deleg_cmd_code)
    ///  - BAP_BC_DELEG_STOP_SOLICITE
    uint16_t cmd_code;
} bap_bc_deleg_stop_solicite_cmd_t;

/// Structure for BAP_BC_DELEG_PA_SYNCHRONIZE command message
typedef struct bap_bc_deleg_pa_synchronize_cmd
{
    /// Command code (@see enum bap_bc_deleg_cmd_code)
    ///  - BAP_BC_DELEG_PA_SYNCHRONIZE
    uint16_t cmd_code;
    /// Source local index
    uint8_t  src_lid;
    /// Bit field of filtered report types - The reception of BIGInfo is forced to enable
    /// (@see enum bap_bc_scan_report_filter_bf)
    uint8_t  report_filter_bf;
    /// Number of periodic advertising that can be skipped after a successful receive.
    /// Maximum authorized value is 499
    uint16_t skip;
    /// Synchronization timeout for the periodic advertising
    /// (in unit of 10ms between 100ms and 163.84s)
    uint16_t sync_to;
    /// Sync establishment timeout in seconds
    uint16_t timeout_s;
} bap_bc_deleg_pa_synchronize_cmd_t;

/// Structure for BAP_BC_DELEG_BIG_SYNCHRONIZE command message
typedef struct bap_bc_deleg_big_synchronize_cmd
{
    /// Command code (@see enum bap_bc_deleg_cmd_code)
    ///  - BAP_BC_DELEG_BIG_SYNCHRONIZE
    uint16_t         cmd_code;
    /// Source local index
    uint8_t          src_lid;
    /// True if Broadcast code is meaningful, False otherwise
    /// if False it means that broadcast code has already been received by delegator or Broadcast group isn't encrypted
    bool             bcast_code_present;
    /// Broadcast code
    gaf_bcast_code_t bcast_code;
    /// Stream position bit field indicating streams to synchronize with.
    uint32_t         stream_pos_bf;
    /// Timeout duration (10ms unit) before considering synchronization lost - (Range 100 ms to 163.84 s).
    uint16_t         timeout;
    /// Maximum number of subevents the controller should use to received data payloads in each interval
    uint8_t          mse;
} bap_bc_deleg_big_synchronize_cmd_t;

/// Structure for command complete message
typedef struct bap_bc_deleg_cmp_evt
{
    /// Command code (@see enum bap_bc_deleg_cmd_code)
    uint16_t         cmd_code;
    /// Status of command execution (@see enum gaf_err)
    uint16_t         status;
    /// Source local index (valid only for BAP_BC_DELEG_PA_SYNCHRONIZE and BAP_BC_DELEG_BIG_SYNCHRONIZE)
    uint8_t          src_lid;
} bap_bc_deleg_cmp_evt_t;

/// Structure for BAP_BC_DELEG_RESTORE_BOND_DATA request message
typedef struct bap_bc_deleg_restore_bond_data_req
{
    /// Request code (@see enum bap_bc_deleg_req_code)
    ///  - BAP_BC_DELEG_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Connection local index
    uint8_t  con_lid;
    /// Configuration bit field (1 bit per broadcast source)
    uint8_t  cfg_bf;
    /// Event bit field (1 bit per broadcast source) to notify
    uint8_t  evt_bf;
} bap_bc_deleg_restore_bond_data_req_t;

/// Structure for BAP_BC_DELEG_SOURCE_ADD request message
typedef struct bap_bc_deleg_source_add_req
{
    /// Request code (@see enum bap_bc_deleg_req_code)
    ///  - BAP_BC_DELEG_SOURCE_ADD
    uint16_t             req_code;
    /// Periodic advertising address
    gap_per_adv_bdaddr_t addr;
    /// Metadata in LTV format
    gaf_ltv_t            metadata;
} bap_bc_deleg_source_add_req_t;

/// Structure for BAP_BC_DELEG_SOURCE_UPDATE request message
typedef struct bap_bc_deleg_source_update_req
{
    /// Request code (@see enum bap_bc_deleg_req_code)
    ///  - BAP_BC_DELEG_SOURCE_UPDATE
    uint16_t  req_code;
    /// Source local index
    uint8_t   src_lid;
    /// Metadata in LTV format
    gaf_ltv_t metadata;
} bap_bc_deleg_source_update_req_t;

/// Structure for BAP_BC_DELEG_SOURCE_REMOVE request message
typedef struct bap_bc_deleg_source_remove_req
{
    /// Request code (@see enum bap_bc_deleg_req_code)
    ///  - BAP_BC_DELEG_SOURCE_REMOVE
    uint16_t req_code;
    /// Source local index
    uint8_t  src_lid;
} bap_bc_deleg_source_remove_req_t;


/// Structure for Delegator response message
typedef struct bap_bc_deleg_rsp
{
    /// Request code (@see enum bap_bc_deleg_req_code)
    uint16_t req_code;
    /// Request execution status (@see enum gaf_err)
    uint16_t status;
    /// Connection local index for BAP_BC_DELEG_RESTORE_BOND_DATA, Source local index otherwise
    uint8_t  lid;
} bap_bc_deleg_rsp_t;

/// Structure for BAP_BC_DELEG_SOLICITE_STOPPED indication message
typedef struct bap_bc_deleg_solicite_stopped_ind
{
    /// Indication code (@see enum bap_bc_deleg_ind_code)
    ///  - BAP_BC_DELEG_SOLICITE_STOPPED
    uint16_t ind_code;
    /// Reason why sending of solicitation request has been stopped (@see enum bap_bc_deleg_reason)
    uint16_t reason;
} bap_bc_deleg_solicite_stopped_ind_t;

/// Structure for BAP_BC_DELEG_BOND_DATA indication message
typedef struct bap_bc_deleg_bond_data_ind
{
    /// Indication code (@see enum bap_bc_deleg_ind_code)
    ///  - BAP_BC_DELEG_BOND_DATA
    uint16_t ind_code;
    /// Connection local index
    uint8_t  con_lid;
    /// Client configuration bit field
    uint8_t  cli_cfg_bf;
} bap_bc_deleg_bond_data_ind_t;

/// Structure for BAP_BC_DELEG_BOND_REMOTE_SCAN indication message
typedef struct bap_bc_deleg_bond_remote_scan_ind
{
    /// Indication code (@see enum bap_bc_deleg_ind_code)
    ///  - BAP_BC_DELEG_BOND_REMOTE_SCAN
    uint16_t ind_code;
    /// Connection local index
    uint8_t  con_lid;
    /// Broadcast Assistant device scan state (@see enum bap_bc_deleg_scan_state)
    uint8_t  state;
} bap_bc_deleg_bond_remote_scan_ind_t;

/// Structure for BAP_BC_DELEG_SOURCE_ADD_RI request indication message
typedef struct bap_bc_deleg_source_add_req_ind
{
    /// Request Indication code (@see enum bap_bc_deleg_req_ind_code)
    ///  - BAP_BC_DELEG_SOURCE_ADD_RI
    uint16_t             req_ind_code;
    /// Allocated Source local index
    uint8_t              src_lid;
    /// Connection local index for device that has added the source
    uint8_t              con_lid;
    /// Periodic advertising address
    gap_per_adv_bdaddr_t addr;
    /// Metadata in LTV format
    gaf_ltv_t            metadata;
} bap_bc_deleg_source_add_req_ind_t;

/// Structure for BAP_BC_DELEG_SOURCE_UPDATE_RI request indication message
typedef struct bap_bc_deleg_source_update_req_ind
{
    /// Request Indication code (@see enum bap_bc_deleg_req_ind_code)
    ///  - BAP_BC_DELEG_SOURCE_UPDATE_RI
    uint16_t             req_ind_code;
    /// Source local index
    uint8_t              src_lid;
    /// Connection local index
    uint8_t              con_lid;
    /// Metadata in LTV format
    gaf_ltv_t            metadata;
} bap_bc_deleg_source_update_req_ind_t;

/// Structure for BAP_BC_DELEG_SOURCE_REMOVE_RI request indication message
typedef struct bap_bc_deleg_source_remove_req_ind
{
    /// Request Indication code (@see enum bap_bc_deleg_req_ind_code)
    ///  - BAP_BC_DELEG_SOURCE_REMOVE_RI
    uint16_t             req_ind_code;
    /// Source local index
    uint8_t              src_lid;
    /// Connection local index
    uint8_t              con_lid;
} bap_bc_deleg_source_remove_req_ind_t;

/// Structure for BAP_BC_DELEG_SOURCE_ADD_RI confirmation message
typedef struct bap_bc_deleg_source_add_cfm
{
    /// Request Indication code (@see enum bap_bc_deleg_req_ind_code)
    ///  - BAP_BC_DELEG_SOURCE_ADD_RI
    uint16_t             req_ind_code;
    /// Source local index
    uint8_t              src_lid;
    /// Connection local index
    uint8_t              con_lid;
    /// True to accept new broadcast source, False to reject
    bool                 accept;
} bap_bc_deleg_source_add_cfm_t;

/// Structure for BAP_BC_DELEG_SOURCE_UPDATE_RI confirmation message
typedef struct bap_bc_deleg_source_update_cfm
{
    /// Request Indication code (@see enum bap_bc_deleg_req_ind_code)
    ///  - BAP_BC_DELEG_SOURCE_UPDATE_RI
    uint16_t             req_ind_code;
    /// Source local index
    uint8_t              src_lid;
    /// Connection local index
    uint8_t              con_lid;
    /// True to accept metadata update, False to reject
    bool                 accept;
} bap_bc_deleg_source_update_cfm_t;

/// Structure for BAP_BC_DELEG_SOURCE_REMOVE_RI confirmation message
typedef struct bap_bc_deleg_source_remove_cfm
{
    /// Request Indication code (@see enum bap_bc_deleg_req_ind_code)
    ///  - BAP_BC_DELEG_SOURCE_REMOVE_RI
    uint16_t             req_ind_code;
    /// Source local index
    uint8_t              src_lid;
    /// Connection local index
    uint8_t              con_lid;
    /// True to accept broadcast source removal, False to reject
    bool                 accept;
} bap_bc_deleg_source_remove_cfm_t;
/// @}

#endif // BAP_BC_DELEG_MSG_H_
