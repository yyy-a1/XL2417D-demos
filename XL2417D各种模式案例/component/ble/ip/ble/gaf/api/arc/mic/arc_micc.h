/**
 ****************************************************************************************
 *
 * @file arc_micc.h
 *
 * @brief Audio Rendering Control - Microphone Control Client - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_MICC_H_
#define ARC_MICC_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_MICC Audio Rendering Control - Microphone Control Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"               // GAF Defines
#include "arc_mic.h"           // Audio Rendering Control - Microphone Control Definitions

#if (GAF_ARC_MICC)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Microphone Control Client
enum arc_micc_cmd_code
{
    ARC_MICC_DISCOVER = GAF_CODE(ARC, MICC, 0),
    ARC_MICC_GET_MUTE = GAF_CODE(ARC, MICC, 1),
    ARC_MICC_SET_MUTE = GAF_CODE(ARC, MICC, 2),
    ARC_MICC_GET_CFG = GAF_CODE(ARC, MICC, 3),
    ARC_MICC_SET_CFG = GAF_CODE(ARC, MICC, 4),
};

/// List of GAF_REQ request codes for Microphone Control Client
enum arc_micc_req_code
{
    ARC_MICC_CONFIGURE = GAF_CODE(ARC, MICC, 0),
    ARC_MICC_RESTORE_BOND_DATA = GAF_CODE(ARC, MICC, 1),
};

/// List of GAF_IND indication codes for Microphone Control Client
enum arc_micc_ind_code
{
    ARC_MICC_BOND_DATA = GAF_CODE(ARC, MICC, 0),
    ARC_MICC_INCLUDED_SVC = GAF_CODE(ARC, MICC, 1),
    ARC_MICC_MUTE = GAF_CODE(ARC, MICC, 2),
    ARC_MICC_CFG = GAF_CODE(ARC, MICC, 3),
    ARC_MICC_SVC_CHANGED = GAF_CODE(ARC, MICC, 4),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Microphone Control Service content description structure
typedef struct arc_micc_mics
{
    /// Service description
    prf_svc_t svc_info;
    /// Characteristics description
    prf_char_t char_info[ARC_MIC_CHAR_TYPE_MAX];
    /// Descriptors description
    prf_desc_t desc_info[ARC_MIC_DESC_TYPE_MAX];
} arc_micc_mics_t;

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum arc_cmd_codes)
 * @param[in] status        Status
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
typedef void (*arc_micc_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Callback function called when Microphone Control Service instance has been discovered in a peer server
 * database
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_mics_info   Pointer to service content description
 ****************************************************************************************
 */
typedef void (*arc_micc_cb_bond_data)(uint8_t con_lid, arc_micc_mics_t* p_mics_info);

/**
 ****************************************************************************************
 * @brief Callback function called when Mute characteristic value has been received from a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] mute          Mute value
 ****************************************************************************************
 */
typedef void (*arc_micc_cb_mute)(uint8_t con_lid, uint8_t mute);

/**
 ****************************************************************************************
 * @brief Callback function called when an Audio Input Control Service instance has been discovered in a peer server
 *
 * @param[in] con_lid       Connection local index
 * @param[in] shdl          Start handle
 * @param[in] ehdl          End handle
 ****************************************************************************************
 */
typedef void (*arc_micc_cb_included_svc)(uint8_t con_lid, uint16_t shdl, uint16_t ehdl);

/**
 ****************************************************************************************
 * @brief Callback function called when a Client Characteristic Configuration descriptor value for Mute
 * characteristic has been received from a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] enable        Indicate if sending of notifications is enabled for Mute characteristic
 ****************************************************************************************
 */
typedef void (*arc_micc_cb_cfg)(uint8_t con_lid, uint8_t enable);

/**
 ****************************************************************************************
 * @brief Callback function called when a service changed indication is received from a Server device
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
typedef void (*arc_micc_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for microphone management (client)
typedef struct arc_micc_cb
{
    /// Callback function called when a command has been completed
    arc_micc_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when Mute characteristic value has been received from a peer server device
    arc_micc_cb_mute cb_mute;
    /// Callback function called when a Client Characteristic Configuration descriptor value for Mute
    /// characteristic has been received from a peer server device
    arc_micc_cb_cfg cb_cfg;
    /// Callback function called when Microphone Control Service instance has been discovered in a peer server database
    arc_micc_cb_bond_data cb_bond_data;
    /// Callback function called when an Audio Input Control Service instance has been discovered in a peer server
    arc_micc_cb_included_svc cb_included_svc;
    /// Callback function called when a service changed indication is received from a Server device
    arc_micc_cb_svc_changed cb_svc_changed;
} arc_micc_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Create and configure Microphone Control Client module
 *
 * @param[in] p_cb      Pointer to set of callback functions for communications with upper layers
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_micc_configure(const arc_micc_cb_t* p_cb);

/**
 ****************************************************************************************
 * @brief Initiate discovery of Microphone Control Service in peer server device database
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_micc_discover(uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Set bonding information related to Microphone Management after connection with a peer device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_mics_info   Pointer to Microphone Control Service description structures
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_micc_restore_bond_data(uint8_t con_lid, arc_micc_mics_t* p_mics_info);

/**
 ****************************************************************************************
 * @brief Set value for Mute State characteristic of a peer server device output
 *
 * @param[in] con_lid       Connection local index
 * @param[in] mute          Mute value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_micc_set_mute(uint8_t con_lid, uint8_t mute);

/**
 ****************************************************************************************
 * @brief Get value for Mute State characteristic of a peer server device output
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_micc_get_mute(uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Get Client Characteristic Configuration value for Mute characteristic of a peer server device
 *
 * @param[in] con_lid           Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_micc_get_cfg(uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Set Client Characteristic Configuration value for Mute characteristic.
 *
 * @param[in] con_lid           Connection local index
 * @param[in] enable            Indicate if sending of notifications must be enabled or disabled
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_micc_set_cfg(uint8_t con_lid, uint8_t enable);

#endif //(GAF_ARC_MICC)

/// @}

#endif // ARC_MICC_H_
