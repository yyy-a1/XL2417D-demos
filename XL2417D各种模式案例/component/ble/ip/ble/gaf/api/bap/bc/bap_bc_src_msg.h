/**
 ****************************************************************************************
 *
 * @file bap_bc_src_msg.h
 *
 * @brief Basic Audio Profile - Broadcast Source - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_SRC_MSG_H_
#define BAP_BC_SRC_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SRC Basic Audio Profile - Broadcast Source - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_src.h"     // Basic Audio Profile - Broadcast Source Definitions
#include "bap_msg.h"        // Message API Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for BAP_BC_SRC_ADD_GROUP, BAP_BC_SRC_SET_GROUP and BAP_BC_SRC_REMOVE_GROUP response message
typedef struct bap_bc_src_rsp
{
    /// Request code (@see enum bap_bc_src_req_codes)
    /// - BAP_BC_SRC_ADD_GROUP
    /// - BAP_BC_SRC_SET_GROUP
    /// - BAP_BC_SRC_REMOVE_GROUP
    uint16_t        req_code;
    /// Status of request execution (@see enum gaf_err)
    uint16_t        status;
    /// Group local index
    uint8_t         grp_lid;
} bap_bc_src_rsp_t;

/// Structure for BAP_BC_SRC_ADD_GROUP request message
typedef struct bap_bc_src_add_group_req
{
    /// Request code (@see enum bap_bc_src_req_codes)
    /// - BAP_BC_SRC_ADD_GROUP
    uint16_t               req_code;
    /// Number of Streams in the Broadcast Group. Cannot be 0
    uint8_t                nb_streams;
    /// Number of Subgroups in the Broadcast Group. Cannot be 0
    uint8_t                nb_subgroups;
    /// Broadcast Group parameters
    bap_bc_grp_param_t     grp_param;
    /// Advertising parameters
    bap_bc_adv_param_t     adv_param;
    /// Periodic Advertising parameters
    bap_bc_per_adv_param_t per_adv_param;
} bap_bc_src_add_group_req_t;

/// Structure for BAP_BC_SRC_SET_GROUP request message
typedef struct bap_bc_src_set_group_req
{
    /// Request code (@see enum bap_bc_src_req_codes)
    /// - BAP_BC_SRC_SET_GROUP
    uint16_t       req_code;
    /// Group local index
    uint8_t        grp_lid;
    /// Audio output presentation delay in microseconds
    uint32_t       pres_delay_us;
    /// Codec ID value
    gaf_codec_id_t codec_id;
    /// Length of Codec Configuration value
    uint8_t        cfg_len;
    /// Length of Metadata value
    uint8_t        metadata_len;
    /// Codec Configuration value followed by Metadata value
    /// Codec Configuration part to be casted as bap_lc3_cfg_t for LC3 codec.
    uint32_t       val[__ARRAY_EMPTY];
} bap_bc_src_set_group_req_t;

/// Structure for BAP_BC_SRC_SET_SUBGROUP request message
typedef struct bap_bc_src_set_subgroup_req
{
    /// Request code (@see enum bap_bc_src_req_codes)
    /// - BAP_BC_SRC_SET_SUBGROUP
    uint16_t       req_code;
    /// Group local index
    uint8_t        grp_lid;
    /// Subgroup local index
    uint8_t        sgrp_lid;
    /// Length of Metadata value for the subgroup
    uint8_t        metadata_len;
    /// Metadata value for the subgroup (in LTV format)
    uint8_t        metadata[__ARRAY_EMPTY];
} bap_bc_src_set_subgroup_req_t;

/// Structure for BAP_BC_SRC_SET_SUBGROUP response message
typedef struct bap_bc_src_set_subgroup_rsp
{
    /// Request code (@see enum bap_bc_src_req_codes)
    /// - BAP_BC_SRC_SET_SUBGROUP
    uint16_t        req_code;
    /// Status of request execution (@see enum gaf_err)
    uint16_t        status;
    /// Group local index
    uint8_t         grp_lid;
    /// Subgroup local index
    uint8_t         sgrp_lid;
} bap_bc_src_set_subgroup_rsp_t;

/// Structure for BAP_BC_SRC_SET_STREAM request message
typedef struct bap_bc_src_set_stream_req
{
    /// Request code (@see enum bap_bc_src_req_codes)
    /// - BAP_BC_SRC_SET_STREAM
    uint16_t       req_code;
    /// Group local index
    uint8_t        grp_lid;
    /// Subgroup local index the Stream belongs to
    uint8_t        sgrp_lid;
    /// Stream local index
    uint8_t        stream_lid;
    /// Controller delay in microseconds
    uint32_t       ctl_delay_us;
    /// Datapath ID
    uint8_t        dp_id;
    /// Length of Codec Configuration value for the Stream
    uint8_t        cfg_len;
    /// Codec Configuration value for the Stream (in LTV format)
    uint8_t        cfg[__ARRAY_EMPTY];
} bap_bc_src_set_stream_req_t;

/// Structure for BAP_BC_SRC_SET_SUBGROUP response message
typedef struct bap_bc_src_set_stream_rsp
{
    /// Request code (@see enum bap_bc_src_req_codes)
    /// - BAP_BC_SRC_SET_SUBGROUP
    uint16_t        req_code;
    /// Status of request execution (@see enum gaf_err)
    uint16_t        status;
    /// Group local index
    uint8_t         grp_lid;
    /// Subgroup local index
    uint8_t         sgrp_lid;
    /// Stream local index
    uint8_t         stream_lid;
} bap_bc_src_set_stream_rsp_t;

/// Structure for BAP_BC_SRC_REMOVE_GROUP request message
typedef struct bap_bc_src_remove_group_req
{
    /// Request code (@see enum bap_bc_src_cmd_codes)
    /// - BAP_BC_SRC_REMOVE_GROUP
    uint16_t       req_code;
    /// Group local index
    uint8_t        grp_lid;
} bap_bc_src_remove_group_req_t;

/// Structure for command complete message
typedef struct bap_bc_src_cmp_evt
{
    /// Command code (@see enum bap_bc_src_cmd_codes)
    /// - BAP_BC_SRC_ENABLE_PA
    /// - BAP_BC_SRC_ENABLE
    /// - BAP_BC_SRC_START_STREAMING
    /// - BAP_BC_SRC_STOP_STREAMING
    /// - BAP_BC_SRC_DISABLE_PA
    /// - BAP_BC_SRC_DISABLE
    uint16_t        cmd_code;
    /// Status of command execution (@see enum gaf_err)
    uint16_t        status;
    /// Group local index
    uint8_t         grp_lid;
    /// Stream local index bit field. Meaningful only for
    /// BAP_BC_SRC_START_STREAMING and BAP_BC_SRC_STOP_STREAMING commands
    uint32_t        stream_lid_bf;
} bap_bc_src_cmp_evt_t;

/// Structure for BAP_BC_SRC_ENABLE_PA command message
typedef struct bap_bc_src_enable_pa_cmd
{
    /// Request code (@see enum bap_bc_src_cmd_codes)
    /// - BAP_BC_SRC_ENABLE_PA
    uint16_t       cmd_code;
    /// Group local index
    uint8_t        grp_lid;
    /// Length of additional advertising data
    uint8_t        adv_data_len;
    /// Length of additional periodic advertising data
    uint8_t        per_adv_data_len;
    /// Additional advertising data followed by additional periodic advertising data
    uint8_t        data[__ARRAY_EMPTY];
} bap_bc_src_enable_pa_cmd_t;

/// Structure for BAP_BC_SRC_ENABLE command message
typedef struct bap_bc_src_enable_cmd
{
    /// Request code (@see enum bap_bc_src_cmd_codes)
    /// - BAP_BC_SRC_ENABLE
    uint16_t            cmd_code;
    /// Group local index
    uint8_t             grp_lid;
    /// Indicate if streams are encrypted (!= 0) or not
    uint8_t             encrypted;
    /// Broadcast code. Meaningful only if encrypted parameter indicates that streams are encrypted
    gaf_bcast_code_t    bcast_code;
} bap_bc_src_enable_cmd_t;

/// Structure for BAP_BC_SRC_START_STREAMING command message
typedef struct bap_bc_src_start_streaming_cmd
{
    /// Request code (@see enum bap_bc_src_cmd_codes)
    /// - BAP_BC_SRC_START_STREAMING
    uint16_t            cmd_code;
    /// Group local index
    uint8_t             grp_lid;
    /// Stream local index bit field indicating for which stream streaming must be started
    /// 0xFFFFFFFF means that streaming must be started for all BISes
    uint32_t            stream_lid_bf;
} bap_bc_src_start_streaming_cmd_t;

/// Structure for BAP_BC_SRC_STOP_STREAMING command message
typedef struct bap_bc_src_stop_streaming_cmd
{
    /// Request code (@see enum bap_bc_src_cmd_codes)
    /// - BAP_BC_SRC_STOP_STREAMING
    uint16_t            cmd_code;
    /// Group local index
    uint8_t             grp_lid;
    /// Stream local index bit field indicating for which stream streaming must be stopped
    /// 0xFFFFFFFF means that streaming must be stopped for all BISes
    uint32_t            stream_lid_bf;
} bap_bc_src_stop_streaming_cmd_t;

/// Structure for BAP_BC_SRC_DISABLE_PA command message
typedef struct bap_bc_src_disable_pa_cmd
{
    /// Request code (@see enum bap_bc_src_cmd_codes)
    /// - BAP_BC_SRC_DISABLE_PA
    uint16_t            cmd_code;
    /// Group local index
    uint8_t             grp_lid;
} bap_bc_src_disable_pa_cmd_t;

/// Structure for BAP_BC_SRC_DISABLE command message
typedef struct bap_bc_src_disable_cmd
{
    /// Request code (@see enum bap_bc_src_cmd_codes)
    /// - BAP_BC_SRC_DISABLE
    uint16_t            cmd_code;
    /// Group local index
    uint8_t             grp_lid;
} bap_bc_src_disable_cmd_t;

/// @}

#endif // BAP_BC_SRC_MSG_H_
