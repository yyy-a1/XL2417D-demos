/**
 ****************************************************************************************
 *
 * @file bap_capa_cli.h
 *
 * @brief Basic Audio Profile - Capabilities Client - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_CAPA_CLI_H_
#define BAP_CAPA_CLI_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA_CLI Basic Audio Profile - Capabilities Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Defines
#include "bap_capa.h"           // Basic Audio Profile - Capabilities Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of command types for BAP Capabilities Client
enum bap_capa_cli_cmd_type
{
    BAP_CAPA_CLI_CMD_TYPE_DISCOVER = 0,
    BAP_CAPA_CLI_CMD_TYPE_GET,
    BAP_CAPA_CLI_CMD_TYPE_GET_CFG,
    BAP_CAPA_CLI_CMD_TYPE_SET_CFG,
    BAP_CAPA_CLI_CMD_TYPE_SET_LOCATION,
};

/// List of GAF_CMD command codes for BAP Capabilities Client
enum bap_capa_cli_cmd_code
{
    BAP_CAPA_CLI_DISCOVER = GAF_CODE(BAP, CAPA_CLI, BAP_CAPA_CLI_CMD_TYPE_DISCOVER),
    BAP_CAPA_CLI_GET = GAF_CODE(BAP, CAPA_CLI, BAP_CAPA_CLI_CMD_TYPE_GET),
    BAP_CAPA_CLI_GET_CFG = GAF_CODE(BAP, CAPA_CLI,BAP_CAPA_CLI_CMD_TYPE_GET_CFG),
    BAP_CAPA_CLI_SET_CFG = GAF_CODE(BAP, CAPA_CLI, BAP_CAPA_CLI_CMD_TYPE_SET_CFG),
    BAP_CAPA_CLI_SET_LOCATION = GAF_CODE(BAP, CAPA_CLI, BAP_CAPA_CLI_CMD_TYPE_SET_LOCATION),
};

/// List of GAF_REQ request codes for BAP Capabilities Client
enum bap_capa_cli_req_code
{
    BAP_CAPA_CLI_RESTORE_BOND_DATA = GAF_CODE(BAP, CAPA_CLI, 0),
};

/// List of GAF_IND indication codes for BAP Capabilities Client
enum bap_capa_cli_ind_code
{
    BAP_CAPA_CLI_BOND_DATA = GAF_CODE(BAP, CAPA_CLI, 0),
    BAP_CAPA_CLI_RECORD = GAF_CODE(BAP, CAPA_CLI, 1),
    BAP_CAPA_CLI_LOCATION = GAF_CODE(BAP, CAPA_CLI, 2),
    BAP_CAPA_CLI_CONTEXT = GAF_CODE(BAP, CAPA_CLI, 3),
    BAP_CAPA_CLI_CFG = GAF_CODE(BAP, CAPA_CLI, 4),
    BAP_CAPA_CLI_SVC_CHANGED = GAF_CODE(BAP, CAPA_CLI, 5),
};

/// Optional features bit field meaning
enum bap_capa_cli_feat_bf
{
    /// Indicate if Sink Audio Locations characteristic is writable or not
    BAP_CAPA_CLI_FEAT_SINK_LOC_WR_POS = 0,
    BAP_CAPA_CLI_FEAT_SINK_LOC_WR_BIT = CO_BIT(BAP_CAPA_CLI_FEAT_SINK_LOC_WR_POS),

    /// Indicate if Sink Audio Locations characteristic is writable or not
    BAP_CAPA_CLI_FEAT_SRC_LOC_WR_POS = 1,
    BAP_CAPA_CLI_FEAT_SRC_LOC_WR_BIT = CO_BIT(BAP_CAPA_CLI_FEAT_SRC_LOC_WR_POS),
};

/*
 * TYPES DEFINITION
 ****************************************************************************************
 */

/// Published Audio Capabilities Service characteristic description structure
typedef struct bap_capa_cli_pacs_char
{
    /// Characteristic value handle
    uint16_t val_hdl;
    /// Client Characteristic Configuration descriptor handle
    uint16_t desc_hdl;
} bap_capa_cli_pacs_char_t;

/// Published Audio Capabilities Service content description structure
typedef struct bap_capa_cli_pacs
{
    /// Service description
    prf_svc_t svc_info;
    /// Number of PAC Groups for Sink direction
    uint8_t nb_pacs_sink;
    /// Number of PAC Group for Source direction
    uint8_t nb_pacs_src;
    /// Optional features bit field (@see enum bap_capa_cli_feat_bf)
    uint8_t opt_feat_bf;
    /// Characteristic information structures
    bap_capa_cli_pacs_char_t char_info[__ARRAY_EMPTY];
} bap_capa_cli_pacs_t;

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum bap_capa_cli_cmd_code)
 * @param[in] status        Status
 * @param[in] con_lid       Connection local index
 * @param[in] param_1       Characteristic type or Direction
 *     - Direction: Meaningful only for BAP_CAPA_CLI_SET_LOCATION command (@see enum gaf_direction)
 *     - Characteristic type: Meaningless for BAP_CAPA_CLI_SET_LOCATION and BAP_CAPA_CLI_DISCOVER
 *     commands (@see enum bap_capa_char_type)
 * @param[in] pac_lid       PAC local index
 ****************************************************************************************
 */
typedef void (*bap_capa_cli_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t con_lid,
                                        uint8_t param_1, uint8_t pac_lid);

/**
 ****************************************************************************************
 * @brief Callback function called when Published Audio Capabilities Service has been discovered in a peer service
 * device database
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_pacs_info       Pointer to Published Audio Capabilities Service content description structure
 ****************************************************************************************
 */
typedef void (*bap_capa_cli_cb_bond_data)(uint8_t con_lid, bap_capa_cli_pacs_t* p_pacs_info);

/**
 ****************************************************************************************
 * @brief Callback function called when a PAC record has been received from a peer server device
 *
 * @param[in] con_lid               Connection local index
 * @param[in] pac_lid               PAC local index
 * @param[in] record_lid            Record local index
 * @param[in] nb_records            Number of records
 * @param[in] p_codec_id            Pointer to Codec ID
 * @param[in] p_codec_capa          Pointer to Codec Specific Capabilities value
 ****************************************************************************************
 */
typedef void (*bap_capa_cli_cb_record)(uint8_t con_lid, uint8_t pac_lid, uint8_t record_lid, uint8_t nb_records,
                                       gaf_codec_id_t* p_codec_id, void* p_codec_capa);

/**
 ****************************************************************************************
 * @brief Callback function called when value for Sink/Source Audio Locations characteristic has been received from
 * a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] direction     Direction (@see enum gaf_direction)
 * @param[in] location_bf   Location bit field
 ****************************************************************************************
 */
typedef void (*bap_capa_cli_cb_location)(uint8_t con_lid, uint8_t direction, uint32_t location_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when value for Sink/Source Audio Locations or Audio Content Availability or
 * Supported Audio Content characteristic has been received from a peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] context_type      Context type (@see enum bap_capa_context_type)
 * @param[in] context_bf_sink   Context bit field for Sink direction
 * @param[in] context_bf_src    Context bit field for Source direction
 ****************************************************************************************
 */
typedef void (*bap_capa_cli_cb_context)(uint8_t con_lid, uint8_t context_type,
                                        uint16_t context_bf_sink, uint16_t context_bf_src);

/**
 ****************************************************************************************
 * @brief Callback function called when a client characteristic configuration value has been received from a peer
 * server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type (@see enum bap_capa_char_type)
 * @param[in] pac_lid           PAC local index for Sink/Source PAC characteristic
 * @param[in] enabled           Indicate if sending of event is enabled (!= 0) or not
 ****************************************************************************************
 */
typedef void (*bap_capa_cli_cb_cfg)(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid, uint8_t enabled);

/**
 ****************************************************************************************
 * @brief Callback function called when service changed indication for the Published Audio Capabilities Service has
 * been received
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
typedef void (*bap_capa_cli_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for BAP Capabilities Client module
typedef struct bap_capa_cli_cb
{
    /// Callback function called when a command has been completed
    bap_capa_cli_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when Published Audio Capabilities Service instance has been discovered in a peer
    /// server database
    bap_capa_cli_cb_bond_data cb_bond_data;
    /// Callback function called when a PAC record has been received from a peer server device
    bap_capa_cli_cb_record cb_record;
    /// Callback function called when value for Sink/Source Audio Locations characteristic has been received from a
    /// peer server device
    bap_capa_cli_cb_location cb_location;
    /// Callback function called when value for Available Audio Contexts or Supported Audio Contexts characteristic
    /// has been received from a peer server device
    bap_capa_cli_cb_context cb_context;
    /// Callback function called when a client characteristic configuration value has been received from a peer server
    /// device
    bap_capa_cli_cb_cfg cb_cfg;
    /// Callback function called when service changed indication for the Published Audio Capabilities Service has been
    /// received
    bap_capa_cli_cb_svc_changed cb_svc_changed;
} bap_capa_cli_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_BAP_CAPA_CLI)

/**
 ****************************************************************************************
 * @brief Discover Audio Capabilities exposed by a Server device.
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status. cb_cmp_evt callback function called once procedure is finished.
 ****************************************************************************************
 */
uint16_t bap_capa_cli_discover(uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Restore Published Capabilities Audio Service information after connection with a server device with which
 * discovery has already been performed and with which a trusted relationship has been established.
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_pacs_info       Pointer to Service information structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_capa_cli_restore_bond_data(uint8_t con_lid, bap_capa_cli_pacs_t* p_pacs_info);

/**
 ****************************************************************************************
 * @brief Set value for either Source Audio Locations or Sink Audio Locations characteristic of a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] direction     Direction
 * @param[in] location_bf   Location bit field
 *
 * @return An error status. cb_cmp_evt callback function called once procedure is finished.
 ****************************************************************************************
 */
uint16_t bap_capa_cli_set_location(uint8_t con_lid, uint8_t direction, uint32_t location_bf);

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Get value for either Source Audio Locations or Sink Audio Locations or Sink PAC or Source PAC or Available
 * Audio Contexts or Supported Audio Contexts characteristic of a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] pac_lid       PAC local index for Sink/Source PAC characteristic
 *
 * @return An error status. cb_cmp_evt callback function called once procedure is finished.
 ****************************************************************************************
 */
uint16_t bap_capa_cli_get(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid);

/**
 ****************************************************************************************
 * @brief Get Client Characteristic Configuration Descriptor value for either Source Audio Locations or Sink Audio
 * Locations or Sink PAC or Source PAC or Available Audio Contexts or Supported Audio Contexts characteristic of a peer
 * server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] pac_lid       PAC local index for Sink/Source PAC characteristic
 *
 * @return An error status. cb_cmp_evt callback function called once procedure is finished.
 ****************************************************************************************
 */
uint16_t bap_capa_cli_get_cfg(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid);

/**
 ****************************************************************************************
 * @brief Set Client Characteristic Configuration Descriptor value for either Source Audio Locations or Sink Audio
 * Locations or Sink PAC or Source PAC or Available Audio Contexts or Supported Audio Contexts characteristic of a peer
 * server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] pac_lid       PAC local index for Sink/Source PAC characteristic
 * @param[in] enable        Indicate if sending of events must be enabled (!= 0) or disabled
 *
 * @return An error status. cb_cmp_evt callback function called once procedure is finished.
 ****************************************************************************************
 */
uint16_t bap_capa_cli_set_cfg(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid, uint8_t enable);
#endif //(GAF_DBG)

#endif //(GAF_BAP_CAPA_CLI)

/// @}

#endif // BAP_CAPA_CLI_H_
