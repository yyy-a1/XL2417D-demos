/**
 ****************************************************************************************
 *
 * @file bap_capa_srv.h
 *
 * @brief Basic Audio Profile - Capabilities Server - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_CAPA_SRV_H_
#define BAP_CAPA_SRV_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA_SRV Basic Audio Profile - Capabilities Server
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
 * DEFINES
 ****************************************************************************************
 */

/// Maximum number of PACs
#define BAP_CAPA_SRV_PAC_NB_MAX         (15)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for BAP Capabilities Server
enum bap_capa_srv_req_code
{
    BAP_CAPA_SRV_SET_RECORD = GAF_CODE(BAP, CAPA_SRV, 0),
    BAP_CAPA_SRV_REMOVE_RECORD = GAF_CODE(BAP, CAPA_SRV, 1),
    BAP_CAPA_SRV_RESTORE_BOND_DATA = GAF_CODE(BAP, CAPA_SRV, 2),
    BAP_CAPA_SRV_SET_LOCATION = GAF_CODE(BAP, CAPA_SRV, 3),
    BAP_CAPA_SRV_SET_CONTEXT = GAF_CODE(BAP, CAPA_SRV, 4),
};

/// List of GAF_IND indication codes for BAP Capabilities Server
enum bap_capa_srv_ind_code
{
    BAP_CAPA_SRV_BOND_DATA = GAF_CODE(BAP, CAPA_SRV, 0),
    BAP_CAPA_SRV_LOCATION = GAF_CODE(BAP, CAPA_SRV, 1),
};

/// Service configuration bit field meaning
enum bap_capa_srv_cfg_bf
{
    /// Indicate if sending of notifications is supported for Sink/Source PACs characteristics
    BAP_CAPA_SRV_CFG_PAC_NTF_POS = 0,
    BAP_CAPA_SRV_CFG_PAC_NTF_BIT = CO_BIT(BAP_CAPA_SRV_CFG_PAC_NTF_POS),

    /// Indicate if sending of notifications is supported for Sink/Source Audio Locations characteristic
    BAP_CAPA_SRV_CFG_LOC_NTF_POS = 1,
    BAP_CAPA_SRV_CFG_LOC_NTF_BIT = CO_BIT(BAP_CAPA_SRV_CFG_LOC_NTF_POS),

    /// Indicate if sending of notifications is supported for Supported Audio Contexts characteristic
    BAP_CAPA_SRV_CFG_SUPP_CONTEXT_NTF_POS = 2,
    BAP_CAPA_SRV_CFG_SUPP_CONTEXT_NTF_BIT = CO_BIT(BAP_CAPA_SRV_CFG_SUPP_CONTEXT_NTF_POS),

    /// Indicate if Sink/Source Audio Locations characteristics are writable
    /// If these characteristic are writable, sending of notifications will also be supported
    BAP_CAPA_SRV_CFG_LOC_WR_POS = 3,
    BAP_CAPA_SRV_CFG_LOC_WR_BIT = CO_BIT(BAP_CAPA_SRV_CFG_LOC_WR_POS),
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when client configuration for Published Audio Capabilities Service has been
 * updated
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client configuration bit field (no direction)
 * @param[in] pac_cli_cfg_bf    Client configuration bit field for sink direction
 ****************************************************************************************
 */
typedef void (*bap_capa_srv_cb_bond_data)(uint8_t con_lid, uint8_t cli_cfg_bf, uint16_t pac_cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when either Sink Audio Locations or Source Audio Locations characteristic has been
 * written by a client device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] direction         Direction (@see enum gaf_direction)
 * @param[in] location_bf       Location bit field
 ****************************************************************************************
 */
typedef void (*bap_capa_srv_cb_location)(uint8_t con_lid, uint8_t direction, uint32_t location_bf);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for BAP Capabilities Server module
typedef struct bap_capa_srv_cb
{
    /// Callback function called when client configuration for Published Audio Capabilities Service has been updated
    bap_capa_srv_cb_bond_data cb_bond_data;
    /// Callback function called when either Sink Audio Locations or Source Audio Locations characteristic has been
    /// written by a client device
    bap_capa_srv_cb_location cb_location;
} bap_capa_srv_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_BAP_CAPA_SRV)

/**
 ****************************************************************************************
 * @brief Add or update a PAC Record.
 * PAC Record is identified using a Record ID provided by the upper layer. The provided Record ID shall be unique
 * (meaning not used for any other PAC Record whatever the PAC Group it belongs to).
 *
 * @param[in] pac_lid             PAC local index
 * @param[in] record_id           Record identifier
 * @param[in] p_codec_id          Pointer to Codec ID value
 * @param[in] p_codec_capa        Pointer to Codec Capabilities structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_capa_srv_set_record(uint8_t pac_lid, uint8_t record_id, gaf_codec_id_t* p_codec_id, void* p_codec_capa);

/**
 ****************************************************************************************
 * @brief Remove a PAC record
 *
 * @param[in] record_id             Record identifier
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_capa_srv_remove_record(uint8_t record_id);

/**
 ****************************************************************************************
 * @brief Set bonding information related to Published Audio Capabilities Service after
 * connection with a peer device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client configuration bit field
 *                              Each bit corresponds to a characteristic in the range [0, BAP_CAPA_CHAR_TYPE_PAC[
 * @param[in] pac_cli_cfg_bf    Client configuration bit field for Sink/Source PAC characteristic
 *                              Each bit corresponds to an instance of the Sink/Source PAC characteristic
 *                              (Sink placed first)
 * @param[in] evt_bf            Event bit field
 *                              Each bit corresponds to a characteristic in the range [0, BAP_CAPA_CHAR_TYPE_PAC[
 * @param[in] pac_evt_bf        Event configuration bit field for Sink/Source PAC characteristics
 *                              Each bit corresponds to an instance of the Sink/Source PAC characteristic
 *                              (Sink placed first)
 * @param[in] context_bf_sink   Available Audio Contexts for Sink direction
 * @param[in] context_bf_src    Available Audio Contexts for Source direction
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_capa_srv_restore_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint16_t pac_cli_cfg_bf, uint8_t evt_bf,
                                        uint16_t pac_evt_bf, uint16_t context_bf_sink, uint16_t context_bf_src);

/**
 ****************************************************************************************
 * @brief Update value of either Available Audio Contexts or Supported Audio Contexts characteristic
 *
 * @param[in] context_type      Context type (@see enum bap_capa_context_type)
 * @param[in] con_lid           Connection local index
 *                              Meaningful only for Available Audio Contexts value
 *                              Must be set to GAP_INVALID_CONIDX if indicated audio contexts are available for all
 *                              connections
 * @param[in] context_bf_sink   Context bit field for Sink direction
 * @param[in] context_bf_src    Context bit field for Source direction
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_capa_srv_set_context(uint8_t context_type, uint8_t con_lid, uint16_t context_bf_sink,
                                  uint16_t context_bf_src);

/**
 ****************************************************************************************
 * @brief Update value of either Sink Audio Locations or Source Audio Locations characteristic
 *
 * @param[in] direction     Direction (@see enum gaf_direction)
 * @param[in] location_bf   Location bit field
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_capa_srv_set_location(uint8_t direction, uint32_t location_bf);

#endif //(GAF_BAP_CAPA_SRV)

/// @}

#endif // BAP_CAPA_SRV_H_
