/**
 ****************************************************************************************
 *
 * @file bap_bc_assist.h
 *
 * @brief Basic Audio Profile - Broadcast Assistant - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_ASSIST_H_
#define BAP_BC_ASSIST_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_ASSIST Basic Audio Profile - Broadcast Assistant
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"             // GAF Defines
#include "bap.h"             // Basic Audio Profile Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Command type values
enum bap_bc_assist_cmd_type
{
    BAP_BC_ASSIST_CMD_TYPE_START_SCAN = 0,
    BAP_BC_ASSIST_CMD_TYPE_STOP_SCAN,
    BAP_BC_ASSIST_CMD_TYPE_DISCOVER,
    BAP_BC_ASSIST_CMD_TYPE_GET_STATE,
    BAP_BC_ASSIST_CMD_TYPE_GET_CFG,
    BAP_BC_ASSIST_CMD_TYPE_SET_CFG,
    BAP_BC_ASSIST_CMD_TYPE_UPDATE_SCAN,
    BAP_BC_ASSIST_CMD_TYPE_SOURCE_ADD,
    BAP_BC_ASSIST_CMD_TYPE_SOURCE_ADD_LOCAL,
    BAP_BC_ASSIST_CMD_TYPE_SOURCE_REMOVE,
    BAP_BC_ASSIST_CMD_TYPE_SOURCE_UPDATE,

    BAP_BC_ASSIST_CMD_TYPE_MAX
};

/// List of GAF_CMD command codes for BAP Broadcast Assistant
enum bap_bc_assist_cmd_code
{
    BAP_BC_ASSIST_START_SCAN = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_START_SCAN),
    BAP_BC_ASSIST_STOP_SCAN = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_STOP_SCAN),
    BAP_BC_ASSIST_DISCOVER = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_DISCOVER),
    BAP_BC_ASSIST_GET_STATE = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_GET_STATE),
    BAP_BC_ASSIST_GET_CFG = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_GET_CFG),
    BAP_BC_ASSIST_SET_CFG = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_SET_CFG),
    BAP_BC_ASSIST_UPDATE_SCAN = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_UPDATE_SCAN),
    BAP_BC_ASSIST_SOURCE_ADD = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_SOURCE_ADD),
    BAP_BC_ASSIST_SOURCE_ADD_LOCAL = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_SOURCE_ADD_LOCAL),
    BAP_BC_ASSIST_SOURCE_REMOVE = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_SOURCE_REMOVE),
    BAP_BC_ASSIST_SOURCE_UPDATE = GAF_CODE(BAP, BC_ASSIST, BAP_BC_ASSIST_CMD_TYPE_SOURCE_UPDATE),
};

/// List of GAF_REQ request codes for BAP Broadcast Assistant
enum bap_bc_assist_req_code
{
    BAP_BC_ASSIST_RESTORE_BOND_DATA = GAF_CODE(BAP, BC_ASSIST, 2),
};

/// List of GAF_IND indication codes for BAP Broadcast Assistant
enum bap_bc_assist_ind_code
{
    BAP_BC_ASSIST_SCAN_TIMEOUT = GAF_CODE(BAP, BC_ASSIST, 0),
    BAP_BC_ASSIST_SOLICITATION = GAF_CODE(BAP, BC_ASSIST, 1),
    BAP_BC_ASSIST_BOND_DATA = GAF_CODE(BAP, BC_ASSIST, 2),
    BAP_BC_ASSIST_CFG = GAF_CODE(BAP, BC_ASSIST, 3),
    BAP_BC_ASSIST_SOURCE_STATE = GAF_CODE(BAP, BC_ASSIST, 4),
    BAP_BC_ASSIST_SVC_CHANGED = GAF_CODE(BAP, BC_ASSIST, 5),
};

/// List of GAF_REQ_IND request indication codes for BAP Broadcast Assistant
enum bap_bc_assist_req_ind_code
{
    BAP_BC_ASSIST_BCAST_CODE = GAF_CODE(BAP, BC_ASSIST, 0),
};

/// List of Broadcast Audio Scan Service characteristics
enum bap_bc_char_type
{
    /// Broadcast Audio Scan Control Point characteristic
    BAP_BC_CHAR_TYPE_CP = 0,

    /// Number of mono-instantiated characteristics
    BAP_BC_CHAR_TYPE_MAX_MONO,
};


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Broadcast Receive State characteristic description structure
typedef struct bap_bc_assist_rx_state_char
{
    /// Characteristic value handle
    uint16_t val_hdl;
    /// Client characteristic configuration descriptor handle
    uint16_t desc_hdl;
    /// Source ID
    uint8_t src_id;
} bap_bc_assist_rx_state_char_t;

/// Broadcast Audio Scan Service content description structure
typedef struct bap_bc_assist_bass
{
    /// Service description
    prf_svc_t svc_info;
    /// Characteristic value handle for Broadcast Audio Scan Control Point characteristic
    uint16_t cp_val_hdl;
    /// Number of discovered Broadcast Receive State characteristics
    uint8_t nb_rx_state;
    /// Pointer to information structures for Broadcast Receive State characteristic
    bap_bc_assist_rx_state_char_t rx_state_char_info[__ARRAY_EMPTY];
} bap_bc_assist_bass_t;

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum asc_cmd_codes)
 * @param[in] status        Status
 * @param[in] con_lid       Connection local index
 * @param[in] src_lid       Source local index
 ****************************************************************************************
 */
typedef void (*bap_bc_assist_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t src_lid);

/**
 ****************************************************************************************
 * @brief Callback function called when Broadcast Scan Audio Service has been discovered in a peer service device
 * database
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_bass_info       Pointer to Broadcast Audio Scan Service description structure
 ****************************************************************************************
 */
typedef void (*bap_bc_assist_cb_bond_data)(uint8_t con_lid, const bap_bc_assist_bass_t* p_bass_info);

/**
 ****************************************************************************************
 * @brief Callback function called when a receive state for a Broadcast Source has been received
 *
 * @param[in] con_lid               Connection local index
 * @param[in] src_lid               Source local index
 * @param[in] src_id                Source ID
 * @param[in] src_adv_sid           Source Advertiser SID
 * @param[in] src_addr_type         Source Address Type
 * @param[in] p_src_addr            Pointer to Source Address
 * @param[in] pa_sync               Synchronization state for PA
 * @param[in] big_enc               Encryption state for BIG
 * @param[in] big_sync_bf           Synchronization bit field for BIG
 * @param[in] p_metadata            Pointer to Metadata
 ****************************************************************************************
 */
typedef void (*bap_bc_assist_cb_source_state)(uint8_t con_lid, uint8_t src_lid, uint8_t src_id, uint8_t src_adv_sid,
                                              uint8_t src_addr_type, const uint8_t* p_src_addr, uint8_t pa_sync,
                                              uint8_t big_enc, uint32_t big_sync_bf, const gaf_ltv_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Callback function called when a client characteristic configuration value has been received from a peer
 * server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] sec_lid           Source local index
 * @param[in] enabled           Indicate if sending of event is enabled (!= 0) or not
 ****************************************************************************************
 */
typedef void (*bap_bc_assist_cb_cfg)(uint8_t con_lid, uint8_t src_lid, uint8_t enabled);

/**
 ****************************************************************************************
 * @brief Callback function called when a Delegator requires Broadcast Code for a given Source
 *
 * @param[in] con_lid           Connection local index
 * @param[in] src_lid           Source local index
 ****************************************************************************************
 */
typedef void (*bap_bc_assist_cb_bcast_code_req)(uint8_t con_lid, uint8_t src_lid);

/**
 ****************************************************************************************
 * @brief Callback function called when a Solicitation Request has been received
 *
 * @param[in] addr_type         Address type
 * @param[in] p_addr            Pointer to address
 * @param[in] context_bf        Available audio contexts bit field
 * @param[in] length            Length of advertising data
 * @param[in] p_adv_data        Pointer to advertising data
 ****************************************************************************************
 */
typedef void (*bap_bc_assist_cb_solicitation)(uint8_t addr_type, const uint8_t* p_addr, uint32_t context_bf,
                                              uint16_t length, const uint8_t* p_adv_data);

/**
 ****************************************************************************************
 * @brief Callback function called when scan allowing to find Solicitation Requests has been stopped due to a timeout
 ****************************************************************************************
 */
typedef void (*bap_bc_assist_cb_timeout)(void);

/**
 ****************************************************************************************
 * @brief Callback function called when a service changed indication has been received from a Delegator device
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
typedef void (*bap_bc_assist_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for volume management (client)
typedef struct bap_bc_assist_cb
{
    /// Callback function called when a command has been completed
    bap_bc_assist_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when a receive state for a Broadcast Source has been received
    bap_bc_assist_cb_source_state cb_source_state;
    #if (GAF_DBG)
    /// Callback function called when a client characteristic configuration value has been received from a peer server
    /// device
    bap_bc_assist_cb_cfg cb_cfg;
    #endif //(GAF_DBG)
    /// Callback function called when a Delegator requires Broadcast Code for a given Source
    bap_bc_assist_cb_bcast_code_req cb_bcast_code_req;
    /// Callback function called     when Broadcast Scan Audio Service has been discovered in a peer service device
    /// database
    bap_bc_assist_cb_bond_data cb_bond_data;
    /// Callback function called when a Solicitation Request has been received
    bap_bc_assist_cb_solicitation cb_solicitation;
    /// Callback function called when scan allowing to find Solicitation Requests has been stopped due to a timeout
    bap_bc_assist_cb_timeout cb_timeout;
    /// Callback function called when a service changed indication has been received from a Delegator device
    bap_bc_assist_cb_svc_changed cb_svc_changed;
} bap_bc_assist_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_BAP_BC_ASSIST)

/**
 ****************************************************************************************
 * @brief Enable use of Broadcast Scan Audio Service as Client and start discovery of the service in peer server
 * device database
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_discover(uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Enable use of Broadcast Scan Audio Service as Client and set bonding information after reconnection with
 * peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_bass_info       Pointer to Broadcast Audio Scan Service description structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_restore_bond_data(uint8_t con_lid, const bap_bc_assist_bass_t* p_bass_info);

/**
 ****************************************************************************************
 * @brief Start scanning for Solicitation Requests sent by Broadcast Delegator devices
 *
 * @param[in] timeout_s     Timeout in seconds
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_start_scan(uint16_t timeout_s);

/**
 ****************************************************************************************
 * @brief Stop scanning for Solicitation Requests
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_stop_scan(void);

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Get value for a Broadcast Receive Source instance of a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] src_lid       Source local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_get_state(uint8_t con_lid, uint8_t src_lid);

/**
 ****************************************************************************************
 * @brief Get Client Characteristic Configuration Descriptor value for for a Broadcast Receive Source instance of a
 * peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] src_lid           Source local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_get_cfg(uint8_t con_lid, uint8_t src_lid);

/**
 ****************************************************************************************
 * @brief Set Client Characteristic Configuration Descriptor value for for a Broadcast Receive Source instance of a
 * peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] src_lid           Source local index
 * @param[in] enable            Indicate if sending of events must be enabled (!= 0) or disabled
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_set_cfg(uint8_t con_lid, uint8_t src_lid, uint8_t enable);
#endif //(GAF_DBG

/**
 ****************************************************************************************
 * @brief Inform server that scanning on its behalf has been either started or stopped
 *
 * @param[in] con_lid       Connection local index
 * @param[in] started       Indicate if scan has been started (!= 0) or stopped
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_update_scan(uint8_t con_lid, uint8_t started);

/**
 ****************************************************************************************
 * @brief Inform the server about discovery of a Broadcast Source
 *
 * @param[in] con_lid           Connection local index
 * @param[in] src_adv_sid       Source Advertiser SID
 * @param[in] src_addr_type     Source Address Type
 * @param[in] p_src_addr        Pointer to Source Address
 * @param[in] pa_sync           Required PA synchronization state
 * @param[in] big_sync_bf       Required BIG synchronization bit field
 * @param[in] p_metadata        Pointer to Metadata
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_source_add(uint8_t con_lid, uint8_t src_adv_sid, uint8_t src_addr_type,
                                  const uint8_t* p_src_addr, uint8_t pa_sync, uint32_t big_sync_bf,
                                  const gaf_ltv_t* p_metadata);

#if (GAF_BAP_BC_SRC)
/**
 ****************************************************************************************
 * @brief Inform the server about a local Broadcast Source
 *
 * @param[in] con_lid           Connection local index
 * @param[in] grp_lid           Group local index
 * @param[in] pa_sync           Required PA synchronization state
 * @param[in] big_sync_bf       Required BIG synchronization bit field
 * @param[in] p_metadata        Pointer to Metadata
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_source_add_local(uint8_t con_lid, uint8_t grp_lid, uint8_t pa_sync, uint32_t big_sync_bf,
                                        const gaf_ltv_t* p_metadata);
#endif //(GAF_BAP_BC_SRC)

/**
 ****************************************************************************************
 * @brief Request the server to remove information about a Broadcast Source
 *
 * @param[in] con_lid       Connection local index
 * @param[in] src_lid       Source local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_source_remove(uint8_t con_lid, uint8_t src_lid);

/**
 ****************************************************************************************
 * @brief Request the server to synchronize to, or to stop synchronization to, a PA and/or a BIS
 *
 * @param[in] con_lid           Connection local index
 * @param[in] src_lid           Source local index
 * @param[in] pa_sync           Required PA synchronization state
 * @param[in] big_sync_bf       Required BIG synchronization bit field
 * @param[in] p_metadata        Pointer to Metadata
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_bc_assist_source_update(uint8_t con_lid, uint8_t src_lid, uint8_t pa_sync, uint32_t big_sync_bf,
                                     const gaf_ltv_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Confirmation for BAP_BC_ASSIST_BCAST_CODE request indication
 *
 * @param[in] status        Status
 * @param[in] con_lid       Connection local index
 * @param[in] src_lid       Source local index
 * @param[in] p_bcast_code  Pointer to Broadcast Code value
 *
 * @return An error status
 ****************************************************************************************
 */
void bap_bc_assist_bcast_code_cfm(uint16_t status, uint8_t con_lid, uint8_t src_lid, const uint8_t* p_bcast_code);

#endif //(GAF_BAP_BC_ASSIST)

/// @}

#endif // BAP_BC_ASSIST_H_
