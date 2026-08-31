/**
 ****************************************************************************************
 *
 * @file bap_bc_scan_msg.h
 *
 * @brief Basic Audio Profile - Broadcast Scan - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_SCAN_MSG_H_
#define BAP_BC_SCAN_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SCAN Basic Audio Profile - Broadcast Scan - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_scan.h"     // Basic Audio Profile - Broadcast scan Definitions
#include "bap_msg.h"         // Message API Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for BAP_BC_SCAN_SET_PARAMS request message
typedef struct bap_bc_scan_set_params_req
{
    /// Request code (@see enum bap_bc_scan_req_codes)
    /// - BAP_BC_SCAN_SET_PARAMS
    uint16_t            req_code;
    /// Scan parameters
    bap_bc_scan_param_t scan_param;
} bap_bc_scan_set_params_req_t;

/// Structure for BAP_BC_SCAN_START command message
typedef struct bap_bc_scan_start_cmd
{
    /// Request code (@see enum bap_bc_scan_cmd_codes)
    /// - BAP_BC_SCAN_START
    uint16_t       cmd_code;
    /// Timeout duration in seconds
    uint16_t       timeout_s;
} bap_bc_scan_start_cmd_t;

/// Structure for BAP_BC_SCAN_STOP command message
typedef struct bap_bc_scan_stop_cmd
{
    /// Request code (@see enum bap_bc_scan_cmd_codes)
    /// - BAP_BC_SCAN_STOP
    uint16_t            cmd_code;
} bap_bc_scan_stop_cmd_t;

/// Structure for BAP_BC_SCAN_TIMEOUT indication message
typedef struct bap_bc_scan_timeout_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_TIMEOUT
    uint16_t            ind_code;
} bap_bc_scan_timeout_ind_t;

/// Structure for BAP_BC_SCAN_REPORT indication message
typedef struct bap_bc_scan_report_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_REPORT
    uint16_t            ind_code;
    /// Device Address
    gap_bdaddr_t        addr;
    /// Advertising SID
    uint8_t             adv_sid;
    /// Length of complete advertising data
    uint8_t             length;
    /// Complete advertising data containing the complete Broadcast Audio Announcement
    uint8_t             data[__ARRAY_EMPTY];
} bap_bc_scan_report_ind_t;

/// Structure for BAP_BC_SCAN_PA_SYNCHRONIZE and BAP_BC_SCAN_PA_SYNCHRONIZE_CON command complete event message
typedef struct bap_bc_scan_pa_synchronize_cmp_evt
{
    /// Command code (@see enum bap_bc_scan_cmd_codes)
    /// - BAP_BC_SCAN_PA_SYNCHRONIZE
    /// - BAP_BC_SCAN_PA_SYNCHRONIZE_CON
    uint16_t       cmd_code;
    /// Command execution status code (@see enum gaf_err)
    uint16_t       status;
    /// Periodic Advertising local index assigned (meaningful is command succeed)
    uint8_t        pa_lid;
} bap_bc_scan_pa_synchronize_cmp_evt_t;

/// Structure for BAP_BC_SCAN_PA_SYNCHRONIZE command message
typedef struct bap_bc_scan_pa_synchronize_cmd
{
    /// Command code (@see enum bap_bc_scan_cmd_codes)
    /// - BAP_BC_SCAN_PA_SYNCHRONIZE
    uint16_t             cmd_code;
    /// Periodic advertising address information
    gap_per_adv_bdaddr_t adv_addr;
    /// Number of periodic advertising that can be skipped after a successful receive.
    /// Maximum authorized value is 499
    uint16_t             skip;
    /// Bit field of filtered report types (@see enum bap_bc_scan_report_filter_bf)
    uint8_t              report_filter_bf;
    /// Synchronization timeout for the periodic advertising (in unit of 10ms between 100ms and 163.84s)
    uint16_t             sync_to;
    /// Scan Timeout in seconds
    uint16_t             timeout_s;
} bap_bc_scan_pa_synchronize_cmd_t;

/// Structure for BAP_BC_SCAN_PA_SYNCHRONIZE_CON command message
typedef struct bap_bc_scan_pa_synchronize_con_cmd
{
    /// Command code (@see enum bap_bc_scan_cmd_codes)
    /// - BAP_BC_SCAN_PA_SYNCHRONIZE_CON
    uint16_t             cmd_code;
    /// Connection local identifier
    uint8_t              con_lid;
    /// Number of periodic advertising that can be skipped after a successful receive.
    /// Maximum authorized value is 499
    uint16_t             skip;
    /// Bit field of filtered report types (@see enum bap_bc_scan_report_filter_bf)
    uint8_t              report_filter_bf;
    /// Synchronization timeout for the periodic advertising (in unit of 10ms between 100ms and 163.84s)
    uint16_t             sync_to;
} bap_bc_scan_pa_synchronize_con_cmd_t;

/// Structure for BAP_BC_SCAN_PA_TERMINATE request message
typedef struct bap_bc_scan_pa_terminate_req
{
    /// Request code (@see enum bap_bc_scan_req_codes)
    /// - BAP_BC_SCAN_PA_TERMINATE
    uint16_t             req_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
} bap_bc_scan_pa_terminate_req_t;

/// Structure for BAP_BC_SCAN_PA_REPORT_CTRL request message
typedef struct bap_bc_scan_pa_report_ctrl_req
{
    /// Request code (@see enum bap_bc_scan_req_codes)
    /// - BAP_BC_SCAN_PA_REPORT_CTRL
    uint16_t             req_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Bit field of filtered report types (@see enum bap_bc_scan_report_filter_bf)
    uint8_t              report_filter_bf;
} bap_bc_scan_pa_report_ctrl_req_t;

/// Structure for BAP_BC_SCAN_PA_ESTABLISHED indication message
typedef struct bap_bc_scan_pa_established_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_PA_ESTABLISHED
    uint16_t             ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Periodic advertising address information
    gap_per_adv_bdaddr_t adv_addr;
    /// Only valid for a Periodic Advertising Sync Transfer, else ignore
    uint16_t             serv_data;
} bap_bc_scan_pa_established_ind_t;

/// Structure for BAP_BC_SCAN_PA_TERMINATED indication message
typedef struct bap_bc_scan_pa_terminated_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_PA_TERMINATED
    uint16_t             ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Stop reason (@see enum gaf_err)
    uint16_t             reason;
} bap_bc_scan_pa_terminated_ind_t;

/// Structure for BAP_BC_SCAN_PA_REPORT indication message
typedef struct bap_bc_scan_pa_report_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_PA_REPORT
    uint16_t             ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Length of advertising data
    uint8_t              length;
    /// Complete periodic advertising report
    uint8_t              data[__ARRAY_EMPTY];
} bap_bc_scan_pa_report_ind_t;

/// Structure for BAP_BC_SCAN_BIG_INFO_REPORT indication message
typedef struct bap_bc_scan_big_info_report_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_BIG_INFO_REPORT
    uint16_t             ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// BIG Info Report
    gap_big_info_t       report;
} bap_bc_scan_big_info_report_ind_t;


/// Structure for BAP_BC_SCAN_GROUP_REPORT indication message
typedef struct bap_bc_scan_group_report_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_GROUP_REPORT
    uint16_t             ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Number of subgroups in the Broadcast Group
    uint8_t              nb_subgroups;
    /// Total number of streams in the Broadcast Group
    uint8_t              nb_streams;
    /// Codec ID value
    gaf_codec_id_t       codec_id;
    /// Audio output presentation delay in microseconds
    uint32_t             pres_delay_us;
    /// Length of Codec Configuration value
    uint8_t              cfg_len;
    /// Length of Metadata value
    uint8_t              metadata_len;
    /// Codec Configuration value followed by Metadata value
    /// Both values are in LTV format
    uint8_t              val[__ARRAY_EMPTY];
} bap_bc_scan_group_report_ind_t;


/// Structure for BAP_BC_SCAN_SUBGROUP_REPORT indication message
typedef struct bap_bc_scan_subgroup_report_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_SUBGROUP_REPORT
    uint16_t             ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Subgroup identifier
    uint8_t              sgrp_id;
    /// Codec ID value
    /// (Octet  = 0xFE if equals to group codec, surcharged otherwise)
    gaf_codec_id_t       codec_id;
    /// Stream position index bit field indicating for which streams are part of the subgroup
    uint32_t             stream_pos_bf;
    /// Length of Codec Configuration value
    uint8_t              cfg_len;
    /// Length of Metadata value
    uint8_t              metadata_len;
    /// Codec Configuration value followed by Metadata value
    /// Both values are in LTV format
    uint8_t              val[__ARRAY_EMPTY];
} bap_bc_scan_subgroup_report_ind_t;


/// Structure for BAP_BC_SCAN_STREAM_REPORT indication message
typedef struct bap_bc_scan_stream_report_ind
{
    /// Indication code (@see enum bap_bc_scan_ind_codes)
    /// - BAP_BC_SCAN_STREAM_REPORT
    uint16_t             ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Stream position in group
    uint8_t              stream_pos;
    /// Codec configuration length
    uint8_t              cfg_len;
    /// Codec configuration data in LTV format
    uint8_t              cfg[__ARRAY_EMPTY];
} bap_bc_scan_stream_report_ind_t;

/// Structure for BAP_BC_SCAN_PA_SYNCHRONIZE_RI request indication message
typedef struct bap_bc_scan_pa_synchronize_req_ind
{
    /// Indication code (@see enum bap_bc_scan_req_ind_codes)
    /// - BAP_BC_SCAN_PA_SYNCHRONIZE_RI
    uint16_t             req_ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Source local index
    uint8_t              src_lid;
    /// Connection Local Identifier of requester
    uint8_t              con_lid;
    /// Targeted periodic advertiser
    gap_per_adv_bdaddr_t addr;
} bap_bc_scan_pa_synchronize_req_ind_t;

/// Structure for BAP_BC_SCAN_PA_TERMINATE_RI request indication message
typedef struct bap_bc_scan_pa_terminate_req_ind
{
    /// Indication code (@see enum bap_bc_scan_req_ind_codes)
    /// - BAP_BC_SCAN_PA_TERMINATE_RI
    uint16_t             req_ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// Source local index
    uint8_t              src_lid;
    /// Connection Local Identifier of requester
    uint8_t              con_lid;
} bap_bc_scan_pa_terminate_req_ind_t;

/// Structure for BAP_BC_SCAN_PA_SYNCHRONIZE_RI confirmation message
typedef struct bap_bc_scan_pa_synchronize_cfm
{
    /// Indication code (@see enum bap_bc_scan_req_ind_codes)
    /// - BAP_BC_SCAN_PA_SYNCHRONIZE_RI
    uint16_t             req_ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// True to accept request, False to reject it
    bool                 accept;
    /// Bit field of filtered report types (@see enum bap_bc_scan_report_filter_bf)
    uint8_t              report_filter_bf;
    /// Number of periodic advertising that can be skipped after a successful receive.
    /// Maximum authorized value is 499
    uint16_t             skip;
    /// Synchronization timeout for the periodic advertising (in unit of 10ms between 100ms and 163.84s)
    uint16_t             sync_to;
    /// Sync establishment timeout in seconds
    uint16_t             timeout_s;
} bap_bc_scan_pa_synchronize_cfm_t;

/// Structure for BAP_BC_SCAN_PA_TERMINATE_RI confirmation message
typedef struct bap_bc_scan_pa_terminate_cfm
{
    /// Indication code (@see enum bap_bc_scan_req_ind_codes)
    /// - BAP_BC_SCAN_PA_TERMINATE_RI
    uint16_t             req_ind_code;
    /// Periodic Advertising local index
    uint8_t              pa_lid;
    /// True to accept request, False to reject it
    bool                 accept;
} bap_bc_scan_pa_terminate_cfm_t;
/// @}

#endif // BAP_BC_SCAN_MSG_H_
