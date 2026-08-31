/**
 ****************************************************************************************
 *
 * @file bap_uc_cli_msg.h
 *
 * @brief Basic Audio Profile - Unicast Client - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_UC_CLI_MSG_H_
#define BAP_UC_CLI_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_UC_CLI_MSG Basic Audio Profile - Unicast Client - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_msg.h"        // Basic Audio Profile Message API Definitions
#include "bap_uc_cli.h"     // Basic Audio Profile - Unicast Client Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for BAP_UC_CLI_RESTORE_BOND_DATA request message
typedef struct bap_uc_cli_restore_bond_data_req
{
    /// Request code (@see enum bap_uc_cli_req_code)
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Audio Stream Control Service content description
    bap_uc_cli_ascs_t ascs_info;
} bap_uc_cli_restore_bond_data_req_t;

/// Structure for BAP_UC_CLI_RESTORE_BOND_DATA_CODEC request message
typedef struct bap_uc_cli_restore_bond_data_codec_req
{
    /// Request code (@see enum bap_uc_cli_req_code)
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// ASE local index
    uint8_t ase_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Data Path ID
    uint8_t dp_id;
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// Controller Delay in microseconds
    uint32_t ctl_delay_us;
    /// Length of Codec Configuration value
    uint16_t cfg_len;
    /// Codec Configuration value, length is cfg_len
    /// To be casted as @see bap_lc3_cfg_t for LC3
    /// To be casted as @see bap_vendor_codec_cfg_t for Vendor Codec
    uint8_t cfg[__ARRAY_EMPTY];
} bap_uc_cli_restore_bond_data_codec_req_t;

/// Structure for BAP_UC_CLI_CREATE_GROUP request message
typedef struct bap_uc_cli_create_group_req
{
    /// Request code (@see enum bap_uc_cli_req_code)
    uint16_t req_code;
    /// CIG ID
    uint8_t cig_id;
    /// Group parameters
    bap_uc_cli_grp_param_t params;
} bap_uc_cli_create_group_req_t;

/// Structure for BAP_UC_CLI_REMOVE_GROUP request message
typedef struct bap_uc_cli_remove_group_req
{
    /// Request code (@see enum bap_uc_cli_req_code)
    uint16_t req_code;
    /// Group local index
    uint8_t grp_lid;
} bap_uc_cli_remove_group_req_t;

/// Structure for response message
typedef struct bap_uc_cli_rsp
{
    /// Request code (@see enum bap_uc_cli_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    union
    {
        /// Local index
        uint8_t lid;
        /// Connection local index
        uint8_t con_lid;
        /// Group local index
        uint8_t grp_lid;
    } lid;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_cli_rsp_t;

/// Structure for BAP_UC_CLI_DISCOVER command message
typedef struct bap_uc_cli_discover_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
} bap_uc_cli_discover_cmd_t;

/// Structure for BAP_UC_CLI_CONFIGURE_CODEC command message
typedef struct bap_uc_cli_configure_codec_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// ASE local index
    uint8_t ase_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Data Path ID
    uint8_t dp_id;
    /// Target Latency (@see enum bap_uc_tgt_latency)
    uint8_t tgt_latency;
    /// Target PHY (@see enum bap_uc_tgt_phy)
    uint8_t tgt_phy;
    /// Target PHY
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// Controller Delay in microseconds
    uint32_t ctl_delay_us;
    /// Length of Codec Configuration value
    uint16_t cfg_len;
    /// Codec Configuration value, length is cfg_len
    /// To be casted as @see bap_lc3_cfg_t for LC3
    /// To be casted as @see bap_vendor_codec_cfg_t for Vendor Codec
    uint8_t cfg[__ARRAY_EMPTY];
} bap_uc_cli_configure_codec_cmd_t;

/// Structure for BAP_UC_CLI_CONFIGURE_QOS command message
typedef struct bap_uc_cli_configure_qos_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Group local index
    uint8_t grp_lid;
    /// CIS ID
    uint8_t cis_id;
    /// QoS Configuration
    bap_uc_cli_qos_cfg_t qos_cfg;
} bap_uc_cli_configure_qos_cmd_t;

/// Structure for BAP_UC_CLI_ENABLE command message
typedef struct bap_uc_cli_enable_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Metadata
    bap_metadata_cfg_t metadata;
} bap_uc_cli_enable_cmd_t;

/// Structure for BAP_UC_CLI_UPDATE_METADATA command message
typedef struct bap_uc_cli_update_metadata_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Metadata
    bap_metadata_cfg_t metadata;
} bap_uc_cli_update_metadata_cmd_t;

/// Structure for BAP_UC_CLI_DISABLE command message
typedef struct bap_uc_cli_disable_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_cli_disable_cmd_t;

/// Structure for BAP_UC_CLI_RELEASE command message
typedef struct bap_uc_cli_release_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_cli_release_cmd_t;

/// Structure for BAP_UC_CLI_GET_QUALITY command message
typedef struct bap_uc_cli_get_quality_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_cli_get_quality_cmd_t;

/// Structure for BAP_UC_CLI_VS_SET_TRIGGER command message
typedef struct bap_uc_cli_vs_set_trigger_cmd
{
    /// Command code (@see enum bap_uc_srv_cmd_code)
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Indicate if periodic trigger must be enabled or disabled
    uint8_t enable;
    /// Trigger offset in microseconds
    ///     - For source direction, trigger offset is applied using SDU at source reference
    ///     - For sink direction, trigger offset is applied using SDU at direction reference
    /// (SDU at source + transport latency)
    uint32_t trigger_offset_us;
} bap_uc_cli_vs_set_trigger_cmd_t;

/// Structure for BAP_UC_CLI_GET_CFG command message
typedef struct bap_uc_cli_get_cfg_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
    /// ASE instance index
    /// Meaningful only if configuration for an instance of the ASE characteristic is requested
    uint8_t ase_instance_idx;
} bap_uc_cli_get_cfg_cmd_t;

/// Structure for BAP_UC_CLI_SET_CFG command message
typedef struct bap_uc_cli_set_cfg_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
    /// ASE instance index
    /// Meaningful only if configuration for an instance of the ASE characteristic is requested
    uint8_t ase_instance_idx;
    /// Indicate if sending of notifications must be enabled (!= 0) or disabled for the indicated characteristic
    uint8_t enable;
} bap_uc_cli_set_cfg_cmd_t;

/// Structure for BAP_UC_CLI_GET_STATE command message
typedef struct bap_uc_cli_get_state_cmd
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// ASE instance index
    /// Meaningful only if configuration for an instance of the ASE characteristic is requested
    uint8_t ase_instance_idx;
} bap_uc_cli_get_state_cmd_t;

/// Structure for command complete event message
typedef struct bap_uc_cli_cmp_evt
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
    union
    {
        /// ASE parameter
        uint8_t ase_param;
        /// ASE instance index
        uint8_t ase_instance_idx;
        /// ASE local index
        uint8_t ase_lid;
    } u;
    /// Characteristic type
    uint8_t char_type;

} bap_uc_cli_cmp_evt_t;

/// Structure for BAP_UC_CLI_GET_QUALITY command complete event message
typedef struct bap_uc_cli_get_quality_cmp_evt
{
    /// Command code (@see enum bap_uc_cli_cmd_code)
    ///  - BAP_UC_CLI_GET_QUALITY
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// ASE local index
    uint8_t ase_lid;
    /// Number of packets transmitted and unacked
    uint32_t tx_unacked_packets;
    /// Number of flushed transmitted packets
    uint32_t tx_flushed_packets;
    /// Number of packets transmitted during last subevent
    uint32_t tx_last_subevent_packets;
    /// Number of retransmitted packets
    uint32_t retx_packets;
    /// Number of packets received with a CRC error
    uint32_t crc_error_packets;
    /// Number of unreceived packets
    uint32_t rx_unrx_packets;
    /// Number of duplicate packets received
    uint32_t duplicate_packets;
} bap_uc_cli_get_quality_cmp_evt_t;

/// Structure for BAP_UC_CLI_BOND_DATA indication message
typedef struct bap_uc_cli_bond_data_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Audio Stream Control Service content description
    bap_uc_cli_ascs_t ascs_info;
} bap_uc_cli_bond_data_ind_t;

/// Structure for BAP_UC_CLI_CFG indication message
typedef struct bap_uc_cli_cfg_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type
    uint8_t char_type;
    /// ASE instance index
    /// Meaningful only if configuration for an instance of the ASE characteristic is requested
    uint8_t ase_instance_idx;
    /// Enabled
    uint8_t enabled;
} bap_uc_cli_cfg_ind_t;

/// Structure for BAP_UC_CLI_CIS_STATE indication message
typedef struct bap_uc_cli_cis_state_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// ASE local index for Sink direction
    uint8_t ase_lid_sink;
    /// ASE local index for Source direction
    uint8_t ase_lid_src;
    /// Group local index
    uint8_t grp_lid;
    /// CIS ID
    uint8_t cis_id;
    /// Connection handle allocated for the CIS by Controller
    /// GAP_INVALID_CONHDL indicates that CIS has been lost
    uint16_t conhdl;
} bap_uc_cli_cis_state_ind_t;

/// Structure for BAP_UC_CLI_ASE_STATE_EMPTY indication message
typedef struct bap_uc_cli_state_empty_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// ASE local index
    uint8_t ase_lid;
    /// ASE State
    uint8_t state;
} bap_uc_cli_state_empty_ind_t;

/// Structure for BAP_UC_CLI_STATE_CODEC indication message
typedef struct bap_uc_cli_state_codec_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// ASE local index
    uint8_t ase_lid;
    /// Direction
    uint8_t direction;
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// QoS Requirements
    bap_qos_req_t qos_req;
    /// Length of Codec Configuration value
    uint16_t cfg_len;
    /// Codec Configuration value, length is cfg_len
    /// To be casted as @see bap_lc3_cfg_t for LC3
    /// To be casted as @see bap_vendor_codec_cfg_t for Vendor Codec
    uint8_t cfg[__ARRAY_EMPTY];
} bap_uc_cli_state_codec_ind_t;

/// Structure for BAP_UC_CLI_STATE_QOS indication message
typedef struct bap_uc_cli_state_qos_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// ASE local index
    uint8_t ase_lid;
    /// QoS Configuration
    bap_qos_cfg_t qos_cfg;
} bap_uc_cli_state_qos_ind_t;

/// Structure for BAP_UC_CLI_STATE_METADATA indication message
typedef struct bap_uc_cli_state_metadata_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// ASE local index
    uint8_t ase_lid;
    /// State
    uint8_t state;
    /// Metadata
    bap_metadata_cfg_t metadata;
} bap_uc_cli_state_metadata_ind_t;

/// Structure for BAP_UC_CLI_SVC_CHANGED indication message
typedef struct bap_uc_cli_svc_changed_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
} bap_uc_cli_svc_changed_ind_t;

/// Structure for BAP_UC_CLI_ERROR indication message
typedef struct bap_uc_cli_error_ind
{
    /// Indication code (@see enum bap_uc_cli_ind_code)
    uint16_t ind_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Operation code
    uint8_t opcode;
    /// Response code
    uint8_t rsp_code;
    /// Reason
    uint8_t reason;
} bap_uc_cli_error_ind_t;

/// @}

#endif // BAP_UC_CLI_MSG_H_
