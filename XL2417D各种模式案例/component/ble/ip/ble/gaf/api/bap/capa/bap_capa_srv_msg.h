/**
 ****************************************************************************************
 *
 * @file bap_capa_srv_msg.h
 *
 * @brief Basic Audio Profile - Definition of Kernel Messages (Capabilities Server)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_CAPA_SRV_MSG_H_
#define BAP_CAPA_SRV_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA_SRV_MSG Basic Audio Profile - Definition of Kernel Messages
 * (Capabilities Server)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_msg.h"         // Basic Audio Profile Kernel Messages Definitions
#include "bap_capa_srv.h"    // Basic Audio Profile - Capabilities Server Definitions

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for BAP_CAPA_SRV_RESTORE_BOND_DATA request message
typedef struct bap_capa_srv_restore_bond_data_req
{
    /// Request code (@see enum bap_capa_srv_req_code)
    uint16_t req_code;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    /// Each bit corresponds to a characteristic in the range [0, BAP_CAPA_CHAR_TYPE_PAC[
    uint8_t cli_cfg_bf;
    /// Client configuration bit field for Sink/Source PAC characteristic
    /// Each bit corresponds to an instance of the Sink/Source PAC characteristic (Sink placed first)
    uint16_t pac_cli_cfg_bf;
    /// Event bit field
    /// Each bit corresponds to a characteristic in the range [0, BAP_CAPA_CHAR_TYPE_PAC[
    uint8_t evt_bf;
    /// Event configuration bit field for Sink/Source PAC characteristics
    /// Each bit corresponds to an instance of the Sink/Source PAC characteristic (Sink placed first)
    uint16_t pac_evt_bf;
    /// Available Audio Contexts for Sink direction
    uint16_t context_bf_sink;
    /// Available Audio Contexts for Source direction
    uint16_t context_bf_src;
} bap_capa_srv_restore_bond_data_req_t;

/// Structure for BAP_CAPA_SRV_SET_RECORD request message
typedef struct bap_capa_srv_set_record_req
{
    /// Request code (@see enum bap_capa_srv_req_code)
    uint16_t req_code;
    /// PAC local index
    uint8_t pac_lid;
    /// Record identifier
    uint8_t record_id;
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// Length of Codec Capabilities structure value
    uint16_t capa_len;
    /// Codec Capabilities structure value
    /// To be casted as bap_lc3_capa_t for LC3.
    /// To be casted as bap_vendor_codec_capa_t for Vendor Codec
    uint8_t capa[__ARRAY_EMPTY];
} bap_capa_srv_set_record_req_t;

/// Structure for BAP_CAPA_SRV_REMOVE_RECORD request message
typedef struct bap_capa_srv_remove_record_req
{
    /// Request code (@see enum bap_capa_srv_req_code)
    uint16_t req_code;
    /// Record identifier
    uint8_t record_id;
} bap_capa_srv_remove_record_req_t;

/// Structure for BAP_CAPA_SRV_SET_LOCATION request message
typedef struct bap_capa_srv_set_location_req
{
    /// Request code (@see enum bap_capa_srv_req_code)
    uint16_t req_code;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Location bit field
    uint32_t location_bf;
} bap_capa_srv_set_location_req_t;

/// Structure for BAP_CAPA_SRV_SET_CONTEXT request message
typedef struct bap_capa_srv_set_context_req
{
    /// Request code (@see enum bap_capa_srv_req_code)
    uint16_t req_code;
    /// Context type (@see enum bap_capa_context_type)
    uint8_t context_type;
    /// Connection local index
    /// Meaningful only for Available Audio Contexts value
    /// Must be set to GAP_INVALID_CONIDX if indicated audio contexts are available for all connections
    uint8_t con_lid;
    /// Context bit field value for Sink direction
    uint16_t context_bf_sink;
    /// Context bit field value for Source direction
    uint16_t context_bf_src;
} bap_capa_srv_set_context_req_t;

/// Structure for BAP_CAPA_SRV_SET_CONTEXT response message
typedef struct bap_capa_srv_rsp
{
    /// Request code (@see enum bap_capa_srv_req_code)
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// First parameter
    union
    {
        uint8_t param;
        /// Connection local index
        /// Meaningful only for BAP_CAPA_SRV_RESTORE_BOND_DATA and BAP_CAPA_SRV_SET_CONTEXT requests
        uint8_t con_lid;
        /// Record ID
        /// Meaningful only for BAP_CAPA_SRV_SET_RECORD and BAP_CAPA_SRV_REMOVE_RECORD requests
        uint8_t record_id;
        /// Direction (@see enum gaf_direction)
        /// Meaningful only for BAP_CAPA_SRV_SET_LOCATION request
        uint8_t direction;
    } u1;
    /// Second parameter
    union
    {
        uint8_t param;
        /// Context type (@see enum bap_capa_context_type)
        /// Meaningful only for BAP_CAPA_SRV_SET_CONTEXT request
        uint8_t context_type;
        /// PAC local index
        /// Meaningful only for BAP_CAPA_SRV_SET_RECORD request
        uint8_t pac_lid;
    } u2;
} bap_capa_srv_rsp_t;

/// Structure for BAP_CAPA_SRV_BOND_DATA indication message
typedef struct bap_capa_srv_bond_data_ind
{
    /// Indication code (@see enum bap_capa_srv_ind_code)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Client configuration bit field
    /// Each bit corresponds to a characteristic in the range [0, BAP_CAPA_CHAR_TYPE_PAC[
    uint8_t cli_cfg_bf;
    /// Client configuration bit field for Sink/Source PAC characteristic
    /// Each bit corresponds to an instance of the Sink/Source PAC characteristic (Sink placed first)
    uint16_t pac_cli_cfg_bf;
} bap_capa_srv_bond_data_ind_t;

/// Structure for BAP_CAPA_SRV_LOCATION indication message
typedef struct bap_capa_srv_location_ind
{
    /// Indication code (@see enum bap_capa_srv_ind_code)
    uint16_t ind_code;
    /// Connection local index
    uint8_t con_lid;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Location bit field
    uint32_t location_bf;
} bap_capa_srv_location_ind_t;

/// @}

#endif // BAP_CAPA_SRV_MSG_H_
