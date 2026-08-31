/**
 ****************************************************************************************
 *
 * @file bap_bc_sink_msg.h
 *
 * @brief Basic Audio Profile - Broadcast Sink - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_SINK_MSG_H_
#define BAP_BC_SINK_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SINK Basic Audio Profile - Broadcast Sink - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_sink.h"     // Basic Audio Profile - Broadcast Sink Definitions
#include "bap_msg.h"         // Message API Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for command complete message
typedef struct bap_bc_sink_cmp_evt
{
    /// Command code (@see enum bap_bc_sink_cmd_codes)
    uint16_t        cmd_code;
    /// Status of command execution (@see enum gaf_err)
    uint16_t        status;
    /// Group local index
    uint8_t         grp_lid;
    /// Stream position. Meaningful only for
    /// BAP_BC_SINK_START_STREAMING and BAP_BC_SINK_STOP_STREAMING commands
    uint8_t         stream_pos;
} bap_bc_sink_cmp_evt_t;

/// Structure for BAP_BC_SINK_ENABLE command message
typedef struct bap_bc_sink_enable_cmd
{
    /// Request code (@see enum bap_bc_sink_cmd_codes)
    /// - BAP_BC_SINK_ENABLE
    uint16_t            cmd_code;
    /// Periodic Advertising local index
    uint8_t             pa_lid;
    /// Maximum number of subevents the controller should use to receive data payloads in each interval
    uint8_t             mse;
    /// Stream position bit field indicating streams to synchronize with.
    uint32_t            stream_pos_bf;
    /// Timeout duration (10ms unit) before considering synchronization lost (Range 100 ms to 163.84 s).
    uint16_t            timeout_s;
    /// Indicate if streams are encrypted (!= 0) or not
    uint8_t             encrypted;
    /// Broadcast code. Meaningful only if encrypted parameter indicates that streams are encrypted
    gaf_bcast_code_t    bcast_code;
} bap_bc_sink_enable_cmd_t;

/// Structure for BAP_BC_SINK_DISABLE command message
typedef struct bap_bc_sink_disable_cmd
{
    /// Request code (@see enum bap_bc_sink_cmd_codes)
    /// - BAP_BC_SINK_DISABLE
    uint16_t            cmd_code;
    /// Group local index
    uint8_t             grp_lid;
} bap_bc_sink_disable_cmd_t;


/// Structure for BAP_BC_SINK_START_STREAMING command message
typedef struct bap_bc_sink_start_streaming_cmd
{
    /// Request code (@see enum bap_bc_sink_cmd_codes)
    /// - BAP_BC_SINK_START_STREAMING
    uint16_t            cmd_code;
    /// Group local index
    uint8_t             grp_lid;
    /// Position of the stream in the group (range 1 to 32)
    uint8_t             stream_pos;
    /// Controller delay in microseconds
    uint32_t            ctl_delay_us;
    /// Codec ID value
    gaf_codec_id_t      codec_id;
    /// Datapath identifier
    uint8_t             dp_id;
    /// Length of Codec Configuration value - in bytes
    uint8_t             cfg_len;
    /// Codec Configuration - to be casted as bap_lc3_cfg_t for LC3 codec.
    /// Array of bytes - 32-bit aligned to be casted as a SW structure
    uint32_t            cfg[__ARRAY_EMPTY];
} bap_bc_sink_start_streaming_cmd_t;

/// Structure for BAP_BC_SINK_STOP_STREAMING command message
typedef struct bap_bc_sink_stop_streaming_cmd
{
    /// Request code (@see enum bap_bc_sink_cmd_codes)
    /// - BAP_BC_SINK_STOP_STREAMING
    uint16_t            cmd_code;
    /// Group local index
    uint8_t             grp_lid;
    /// Position of the stream in the group (range 1 to 32)
    uint8_t             stream_pos;
} bap_bc_sink_stop_streaming_cmd_t;

/// Structure for BAP_BC_SINK_STATUS indication message
typedef struct bap_bc_sink_status_ind
{
    /// Indication code (@see enum bap_bc_sink_ind_codes)
    /// - BAP_BC_SINK_STATUS
    uint16_t            ind_code;
    /// Group local index
    uint8_t             grp_lid;
    /// Broadcast Sink state (@see enum bap_bc_sink_state)
    uint8_t             state;
    /// Stream position bit field in broadcast group to receive
    uint32_t            stream_pos_bf;
    /// When sync established, provides information about broadcast group else meaningless
    iap_bg_config_t     bg_cfg;
} bap_bc_sink_status_ind_t;

/// Structure for BAP_BC_SINK_ENABLE_RI request indication message
typedef struct bap_bc_sink_enable_req_ind
{
    /// Request Indication code (@see enum bap_bc_sink_req_ind_codes)
    /// -  BAP_BC_SINK_ENABLE_RI
    uint16_t            req_ind_code;
    /// Group local index
    uint8_t             grp_lid;
    /// Source local index
    uint8_t             src_lid;
    /// Connection Local Identifier of requester
    uint8_t             con_lid;
    /// Stream position bit field indicating streams to synchronize with.
    uint32_t            stream_pos_bf;
} bap_bc_sink_enable_req_ind_t;

/// Structure for BAP_BC_SINK_ENABLE_RI confirm message
typedef struct bap_bc_sink_enable_cfm
{
    /// Request Indication code (@see enum bap_bc_sink_req_ind_codes)
    /// -  BAP_BC_SINK_ENABLE_RI
    uint16_t            req_ind_code;
    /// Group local index
    uint8_t             grp_lid;
    /// True to accept broadcast sink establishment, False otherwise
    bool                accept;
    /// Timeout duration (10ms unit) before considering synchronization lost (Range 100 ms to 163.84 s).
    uint16_t            timeout_s;
    /// Maximum number of subevents the controller should use to received data payloads in each interval
    uint8_t             mse;
} bap_bc_sink_enable_cfm_t;

/// Structure for BAP_BC_SINK_DISABLE_RI request indication message
typedef struct bap_bc_sink_disable_req_ind
{
    /// Request Indication code (@see enum bap_bc_sink_req_ind_codes)
    /// -  BAP_BC_SINK_DISABLE_RI
    uint16_t            req_ind_code;
    /// Group local index
    uint8_t             grp_lid;
    /// Source local index
    uint8_t             src_lid;
    /// Connection Local Identifier of requester
    uint8_t             con_lid;
} bap_bc_sink_disable_req_ind_t;

/// Structure for BAP_BC_SINK_DISABLE_RI confirm message
typedef struct bap_bc_sink_disable_cfm
{
    /// Request Indication code (@see enum bap_bc_sink_req_ind_codes)
    /// -  BAP_BC_SINK_DISABLE_RI
    uint16_t            req_ind_code;
    /// Group local index
    uint8_t             grp_lid;
    /// True to accept broadcast sink termination, False otherwise
    bool                accept;
} bap_bc_sink_disable_cfm_t;

/// @}

#endif // BAP_BC_SINK_MSG_H_
