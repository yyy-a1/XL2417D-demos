/**
 ****************************************************************************************
 *
 * @file bap_capa_cli_msg.h
 *
 * @brief Basic Audio Profile - Definition of Kernel Messages (Capabilities Client)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_CAPA_CLI_MSG_H_
#define BAP_CAPA_CLI_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA_CLI_MSG Basic Audio Profile - Definition of Kernel Messages (Capabilities Client)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_msg.h"         // Basic Audio Profile Kernel Messages Definitions
#include "bap_capa_cli.h"    // Basic Audio Profile - Capabilities Client Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for BAP_CAPA_CLI_DISCOVER command message
typedef struct bap_capa_cli_discover_cmd
{
    /// Command code (@see enum bap_capa_cli_cmd_code)
    ///  - BAP_CAPA_CLI_DISCOVER
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
} bap_capa_cli_discover_cmd_t;

/// Structure for BAP_CAPA_CLI_GET command message
typedef struct bap_capa_cli_get_cmd
{
    /// Command code (@see enum bap_capa_cli_cmd_code)
    ///  - BAP_CAPA_CLI_GET
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type (@enum bap_capa_char_type)
    uint8_t char_type;
    /// PAC local index
    uint8_t pac_lid;
} bap_capa_cli_get_cmd_t;

/// Structure for BAP_CAPA_CLI_GET_CFG command message
typedef struct bap_capa_cli_get_cfg_cmd
{
    /// Command code (@see enum bap_capa_cli_cmd_code)
    ///  - BAP_CAPA_CLI_GET_CFG
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type (@enum bap_capa_char_type)
    uint8_t char_type;
    /// PAC local index
    uint8_t pac_lid;
} bap_capa_cli_get_cfg_cmd_t;

/// Structure for BAP_CAPA_CLI_SET_CFG command message
typedef struct bap_capa_cli_set_cfg_cmd
{
    /// Command code (@see enum bap_capa_cli_cmd_code)
    ///  - BAP_CAPA_CLI_SET_CFG
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type (@enum bap_capa_char_type)
    uint8_t char_type;
    /// PAC local index
    uint8_t pac_lid;
    /// Enable
    uint8_t enable;
} bap_capa_cli_set_cfg_cmd_t;

/// Structure for BAP_CAPA_CLI_SET_LOCATION command message
typedef struct bap_capa_cli_set_location_cmd
{
    /// Command code (@see enum bap_capa_cli_cmd_code)
    ///  - BAP_CAPA_CLI_SET_LOCATION
    uint16_t cmd_code;
    /// Connection local index
    uint8_t con_lid;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Location bit field
    uint32_t location_bf;
} bap_capa_cli_set_location_cmd_t;

/// Structure for command complete event message
typedef struct bap_capa_cli_cmp_evt
{
    /// Command code (@see enum bap_capa_cli_cmd_code)
    uint16_t cmd_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
    union
    {
        uint8_t param;
        /// Direction (@see enum gaf_direction)
        /// Meaningful only for BAP_CAPA_CLI_SET_LOCATION command
        uint8_t direction;
        /// Characteristic type (@enum bap_capa_char_type)
        /// Meaningless for BAP_CAPA_CLI_SET_LOCATION and BAP_CAPA_CLI_DISCOVER commands
        uint8_t char_type;
    } u;
    /// PAC local index
    /// Meaningless for BAP_CAPA_CLI_SET_LOCATION and BAP_CAPA_CLI_DISCOVER commands
    uint8_t pac_lid;
} bap_capa_cli_cmp_evt_t;

/// Structure for BAP_CAPA_CLI_RESTORE_BOND_DATA request message
typedef struct bap_capa_cli_restore_bond_data_req
{
    /// Request code (@see enum bap_capa_cli_req_code)
    ///  - BAP_CAPA_CLI_RESTORE_BOND_DATA
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Published Audio Capabilities Service content description
    bap_capa_cli_pacs_t pacs_info;
} bap_capa_cli_restore_bond_data_req_t;

/// Structure for response message
typedef struct bap_capa_cli_rsp
{
    /// Request code (@see enum bap_capa_cli_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Connection local index
    uint8_t con_lid;
} bap_capa_cli_rsp_t;

/// Structure for BAP_CAPA_CLI_BOND_DATA indication message
typedef struct bap_capa_cli_bond_data_ind
{
    /// Indication code (@see enum bap_capa_cli_ind_code)
    ///  - BAP_CAPA_CLI_BOND_DATA
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Published Audio Capabilities Service content description
    bap_capa_cli_pacs_t pacs_info;
} bap_capa_cli_bond_data_ind_t;

/// Structure for BAP_CAPA_CLI_RECORD indication message
typedef struct bap_capa_cli_record_ind
{
    /// Indication code (@see enum bap_capa_cli_ind_code)
    ///  - BAP_CAPA_CLI_RECORD
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// PAC local index
    uint8_t pac_lid;
    /// Record local index
    uint8_t record_lid;
    /// Number of records
    uint8_t nb_records;
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// Length of Codec Capabilities value
    uint16_t capa_len;
    /// Codec Capabilities value
    uint8_t capa[__ARRAY_EMPTY];
} bap_capa_cli_record_ind_t;

/// Structure for BAP_CAPA_CLI_CONTEXT indication message
typedef struct bap_capa_cli_context_ind
{
    /// Indication code (@see enum bap_capa_cli_ind_code)
    ///  - BAP_CAPA_CLI_CONTEXT
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Context type (@see enum bap_capa_context_type)
    uint8_t context_type;
    /// Context type bit field for Sink direction
    uint16_t context_bf_sink;
    /// Context type bit field for Source direction
    uint16_t context_bf_src;
} bap_capa_cli_context_ind_t;

/// Structure for BAP_CAPA_CLI_LOCATION indication message
typedef struct bap_capa_cli_location_ind
{
    /// Indication code (@see enum bap_capa_cli_ind_code)
    ///  - BAP_CAPA_CLI_LOCATION
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Location bit field
    uint32_t location_bf;
} bap_capa_cli_location_ind_t;

/// Structure for BAP_CAPA_CLI_CFG indication message
typedef struct bap_capa_cli_cfg_ind
{
    /// Indication code (@see enum bap_capa_cli_ind_code)
    ///  - BAP_CAPA_CLI_CFG
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type (@see enum bap_capa_char_type)
    uint8_t char_type;
    /// PAC local index for Sink/Source PAC characteristic
    uint8_t pac_lid;
    /// Indicate if sending of notifications is enabled (!= 0) for the indicated characteristic
    uint8_t enabled;
} bap_capa_cli_cfg_ind_t;

/// Structure for BAP_CAPA_CLI_SVC_CHANGED indication message
typedef struct bap_capa_cli_svc_changed_ind
{
    /// Indication code (@see enum bap_capa_cli_ind_code)
    ///  - BAP_CAPA_CLI_SVC_CHANGED
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
} bap_capa_cli_svc_changed_ind_t;

/// @}

#endif // BAP_CAPA_CLI_MSG_H_
