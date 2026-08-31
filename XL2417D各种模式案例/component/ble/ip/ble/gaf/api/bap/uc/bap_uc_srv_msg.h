/**
 ****************************************************************************************
 *
 * @file bap_uc_srv_msg.h
 *
 * @brief Basic Audio Profile - Unicast Server - Message API Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_UC_SRV_MSG_H_
#define BAP_UC_SRV_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_UC_SRV_MSG Basic Audio Profile - Unicast Server - Message API Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_msg.h"        // Basic Audio Profile Message API Definitions
#include "bap_uc_srv.h"     // Basic Audio Profile - Unicast Server Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for BAP_UC_SRV_RESTORE_BOND_DATA request message
typedef struct bap_uc_srv_restore_bond_data_req
{
    /// Request code (@see enum bap_uc_srv_req_code)
    ///  - BAP_UC_SRV_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field for Audio Stream Control Service
    /// Each bit correspond to a characteristic in the range [0, BAP_UC_CHAR_TYPE_ASE[
    uint8_t cli_cfg_bf;
    /// Client configuration bit field for instances of the ASE characteristics
    /// Each bit correspond to an instance of the ASE characteristic
    uint16_t ase_cli_cfg_bf;
} bap_uc_srv_restore_bond_data_req_t;

/// Structure for BAP_UC_SRV_RESTORE_BOND_DATA_CODEC request message
typedef struct bap_uc_srv_restore_bond_data_codec_req
{
    /// Request code (@see enum bap_uc_srv_req_code)
    ///  - BAP_UC_SRV_RESTORE_BOND_DATA_CODEC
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
    /// QoS Requirements
    bap_qos_req_t qos_req;
    /// Controller delay in microseconds
    uint32_t ctl_delay_us;
    /// Length of Codec Configuration structure value
    uint16_t cfg_len;
    /// Codec Configuration structure value, length is cfg_len
    /// To be casted as @see bap_lc3_cfg_t for LC3
    /// To be casted as @see bap_vendor_codec_cfg_t for Vendor Codec
    uint8_t cfg[__ARRAY_EMPTY];
} bap_uc_srv_restore_bond_data_codec_req_t;

/// Structure for BAP_UC_SRV_CONFIGURE_CODEC request message
typedef struct bap_uc_srv_configure_codec_req
{
    /// Request code (@see enum bap_uc_srv_req_code)
    ///  - BAP_UC_SRV_CONFIGURE_CODEC
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// ASE local index
    uint8_t ase_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// Direction
    uint8_t direction;
    /// Data Path ID
    uint8_t dp_id;
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// QoS Requirements
    bap_qos_req_t qos_req;
    /// Controller delay in microseconds
    uint32_t ctl_delay_us;
    /// Length of Codec Configuration structure value
    uint16_t cfg_len;
    /// Codec Configuration structure value, length is cfg_len
    /// To be casted as @see bap_lc3_cfg_t for LC3
    /// To be casted as @see bap_vendor_codec_cfg_t for Vendor Codec
    uint8_t cfg[__ARRAY_EMPTY];
} bap_uc_srv_configure_codec_req_t;

/// Structure for BAP_UC_SRV_UPDATE_METADATA request message
typedef struct bap_uc_srv_update_metadata_req
{
    /// Request code (@see enum bap_uc_srv_req_code)
    ///  - BAP_UC_SRV_UPDATE_METADATA
    uint16_t req_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Metadata structure
    bap_metadata_cfg_t metadata;
} bap_uc_srv_update_metadata_req_t;

/// Structure for response message
typedef struct bap_uc_srv_rsp
{
    /// Request code (@see enum bap_uc_srv_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_srv_rsp_t;

/// Structure for BAP_UC_SRV_DISABLE command message
typedef struct bap_uc_srv_disable_cmd
{
    /// Command code (@see enum bap_uc_srv_cmd_code)
    ///  - BAP_UC_SRV_DISABLE
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_srv_disable_cmd_t;

/// Structure for BAP_UC_SRV_RELEASE command message
typedef struct bap_uc_srv_release_cmd
{
    /// Command code (@see enum bap_uc_srv_cmd_code)
    ///  - BAP_UC_SRV_RELEASE
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Indicate if ASE next state will be Idle or Codec Configured
    uint8_t idle;
} bap_uc_srv_release_cmd_t;

/// Structure for BAP_UC_SRV_VS_SET_TRIGGER command message
typedef struct bap_uc_srv_vs_set_trigger_cmd
{
    /// Command code (@see enum bap_uc_srv_cmd_code)
    ///  - BAP_UC_SRV_VS_SET_TRIGGER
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
} bap_uc_srv_vs_set_trigger_cmd_t;

/// Structure for BAP_UC_SRV_GET_QUALITY command message
typedef struct bap_uc_srv_get_quality_cmd
{
    /// Command code (@see enum bap_uc_srv_cmd_code)
    ///  - BAP_UC_SRV_GET_QUALITY
    uint16_t cmd_code;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_srv_get_quality_cmd_t;

/// Structure for command complete event message
typedef struct bap_uc_srv_cmp_evt
{
    /// Command code (@see enum bap_uc_srv_cmd_code)
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_srv_cmp_evt_t;

/// Structure for BAP_UC_SRV_GET_QUALITY command complete event message
typedef struct bap_uc_srv_get_quality_cmp_evt
{
    /// Command code (@see enum bap_uc_srv_cmd_code)
    ///  - BAP_UC_SRV_GET_QUALITY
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
} bap_uc_srv_get_quality_cmp_evt_t;

/// Structure for BAP_UC_SRV_BOND_DATA indication message
typedef struct bap_uc_srv_bond_data_ind
{
    /// Indication code (@see enum bap_uc_srv_ind_code)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field for Audio Stream Control Service
    /// Each bit correspond to a characteristic in the range [0, BAP_UC_CHAR_TYPE_ASE[
    uint8_t cli_cfg_bf;
    /// Client configuration bit field for instances of the ASE characteristics
    /// Each bit correspond to an instance of the ASE characteristic
    uint16_t ase_cli_cfg_bf;
} bap_uc_srv_bond_data_ind_t;

/// Structure for BAP_UC_SRV_ASE_STATE indication message
typedef struct bap_uc_srv_ase_state_ind
{
    /// Indication code (@see enum bap_uc_srv_ind_code)
    uint16_t ind_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Connection local index
    uint8_t con_lid;
    /// State (@see enum bap_uc_ase_state)
    uint8_t state;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
} bap_uc_srv_ase_state_ind_t;

/// Structure for BAP_UC_SRV_CIS_STATE indication message
typedef struct bap_uc_srv_cis_state_ind
{
    /// Indication code (@see enum bap_uc_srv_ind_code)
    uint16_t ind_code;
    /// ASE local index for Sink direction
    uint8_t ase_lid_sink;
    /// ASE local index for Source direction
    uint8_t ase_lid_src;
    /// CIG ID
    uint8_t cig_id;
    /// CIS ID
    uint8_t cis_id;
    /// Connection handle allocated by the controller
    /// GAP_INVALID_CONHDL means that the CIS is not established
    uint16_t conhdl;
} bap_uc_srv_cis_state_ind_t;

/// Structure for BAP_UC_SRV_CONFIGURE_CODEC request indication message
typedef struct bap_uc_srv_configure_codec_req_ind
{
    /// Request indication code (@see enum bap_uc_srv_req_ind_code)
    ///  - BAP_UC_SRV_CONFIGURE_CODEC_RI
    uint16_t req_ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// ASE local index
    uint8_t ase_lid;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Target Latency (@see enum bap_uc_tgt_latency)
    uint8_t tgt_latency;
    /// Target PHY (@see enum bap_uc_tgt_phy)
    uint8_t tgt_phy;
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// Length of Codec Configuration value
    uint16_t cfg_len;
    /// Codec Configuration value, length is cfg_len
    /// To be casted as @see bap_lc3_cfg_t for LC3
    /// To be casted as @see bap_vendor_codec_cfg_t for Vendor Codec
    uint8_t cfg[__ARRAY_EMPTY];
} bap_uc_srv_configure_codec_req_ind_t;

/// Structure for BAP_UC_SRV_ENABLE request indication message
typedef struct bap_uc_srv_enable_req_ind
{
    /// Request indication code (@see enum bap_uc_srv_req_ind_code)
    ///  - BAP_UC_SRV_ENABLE
    uint16_t req_ind_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Metadata structure
    bap_metadata_cfg_t metadata;
} bap_uc_srv_enable_req_ind_t;

/// Structure for BAP_UC_SRV_UPDATE_METADATA request indication message
typedef struct bap_uc_srv_update_metadata_req_ind
{
    /// Request indication code (@see enum bap_uc_srv_req_ind_code)
    ///  - BAP_UC_SRV_UPDATE_METADATA_RI
    uint16_t req_ind_code;
    /// ASE local index
    uint8_t ase_lid;
    /// Metadata structure
    bap_metadata_cfg_t metadata;
} bap_uc_srv_update_metadata_req_ind_t;

/// Structure for BAP_UC_SRV_RELEASE request indication message
typedef struct bap_uc_srv_release_req_ind
{
    /// Request indication code (@see enum bap_uc_srv_req_ind_code)
    ///  - BAP_UC_SRV_RELEASE_RI
    uint16_t req_ind_code;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_srv_release_req_ind_t;

/// Structure for BAP_UC_SRV_CONFIGURE_CODEC confirmation message
typedef struct bap_uc_srv_configure_codec_cfm
{
    /// Request indication code (@see enum bap_uc_srv_req_ind_code)
    ///  - BAP_UC_SRV_CONFIGURE_CODEC_RI
    uint16_t req_ind_code;
    /// Status
    uint16_t status;
    /// Response code (@see enum bap_uc_cp_rsp_code)
    uint8_t rsp_code;
    /// Reason (@see enum bap_uc_cp_reason)
    uint8_t reason;
    /// ASE local index
    uint8_t ase_lid;
    /// Data Path ID
    uint8_t dp_id;
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// QoS Requirements
    bap_qos_req_t qos_req;
    /// Controller Delay in microseconds
    uint32_t ctl_delay_us;
    /// Length of Codec Configuration value
    uint16_t cfg_len;
    /// Codec Configuration value, length is cfg_len
    /// To be casted as @see bap_lc3_cfg_t for LC3
    /// To be casted as @see bap_vendor_codec_cfg_t for Vendor Codec
    uint8_t cfg[__ARRAY_EMPTY];
} bap_uc_srv_configure_codec_cfm_t;

/// Structure for BAP_UC_SRV_ENABLE confirmation message
typedef struct bap_uc_srv_enable_cfm
{
    /// Request indication code (@see enum bap_uc_srv_req_ind_code)
    ///  - BAP_UC_SRV_ENABLE
    uint16_t req_ind_code;
    /// Status
    uint16_t status;
    /// Response code (@see enum bap_uc_cp_rsp_code)
    uint8_t rsp_code;
    /// Reason (@see enum bap_uc_cp_reason)
    uint8_t reason;
    /// Metadata structure
    bap_metadata_cfg_t metadata;
} bap_uc_srv_enable_cfm_t;

/// Structure for BAP_UC_SRV_UPDATE_METADATA confirmation message
typedef struct bap_uc_srv_update_metadata_cfm
{
    /// Request indication code (@see enum bap_uc_srv_req_ind_code)
    ///  - BAP_UC_SRV_UPDATE_METADATA_RI
    uint16_t req_ind_code;
    /// Status
    uint16_t status;
    /// Response code (@see enum bap_uc_cp_rsp_code)
    uint8_t rsp_code;
    /// Reason (@see enum bap_uc_cp_reason)
    uint8_t reason;
    /// Metadata structure
    bap_metadata_cfg_t metadata;
} bap_uc_srv_update_metadata_cfm_t;

/// Structure for BAP_UC_SRV_RELEASE confirmation message
typedef struct bap_uc_srv_release_cfm
{
    /// Request indication code (@see enum bap_uc_srv_req_ind_code)
    ///  - BAP_UC_SRV_RELEASE_RI
    uint16_t req_ind_code;
    /// Status
    uint16_t status;
    /// Response code (@see enum bap_uc_cp_rsp_code)
    uint8_t rsp_code;
    /// Reason (@see enum bap_uc_cp_reason)
    uint8_t reason;
    /// Indicate if ASE next state will be Idle or Codec Configured
    uint8_t idle;
} bap_uc_srv_release_cfm_t;

/// @}

#endif // BAP_UC_SRV_MSG_H_
