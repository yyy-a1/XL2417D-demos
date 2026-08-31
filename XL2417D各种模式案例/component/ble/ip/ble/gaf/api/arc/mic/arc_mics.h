/**
 ****************************************************************************************
 *
 * @file arc_mics.h
 *
 * @brief Audio Rendering Control - Microphone Control Server - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_MICS_H_
#define ARC_MICS_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_MICS Audio Rendering Control - Microphone Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_mic.h"           // Microphone Control Definitions

#if (GAF_ARC_MICS)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_REQ request codes for Microphone Control Server
enum arc_mics_req_code
{
    ARC_MICS_CONFIGURE = GAF_CODE(ARC, MICS, 0),
    ARC_MICS_ENABLE = GAF_CODE(ARC, MICS, 1),
    ARC_MICS_RESTORE_BOND_DATA = GAF_CODE(ARC, MICS, 2),
    ARC_MICS_SET_MUTE = GAF_CODE(ARC, MICS, 3),
};

/// List of GAF_IND indication codes for Microphone Control Server
enum arc_mics_ind_code
{
    ARC_MICS_BOND_DATA = GAF_CODE(ARC, MICS, 0),
    ARC_MICS_MUTE = GAF_CODE(ARC, MICS, 1),
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when Client Characteristic Configuration value has been updated by a peer client for
 * Mute characteristic
 *
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
typedef void (*arc_mics_cb_bond_data)(uint8_t con_lid, uint8_t cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when Mute characteristic value has been updated
 *
 * @param[in] mute         Mute value
 ****************************************************************************************
 */
typedef void (*arc_mics_cb_mute)(uint8_t mute);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Microphone Control Server
typedef struct arc_mics_cb
{
    /// Callback function called when Client Characteristic Configuration value has been updated by a peer client for
    /// Mute characteristic
    arc_mics_cb_bond_data cb_bond_data;
    /// Callback function called when Mute characteristic value has been updated
    arc_mics_cb_mute cb_mute;
} arc_mics_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure Microphone Control Server module
 *
 * @param[in] p_cb          Pointer to set of callback functions for communication with upper layers
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_mics_configure(const arc_mics_cb_t* p_cb);

/**
 ****************************************************************************************
 * @brief Enable Microphone Control Server module
 *
 * @param[in] nb_att_rsvd       Number of attributes reserved for the service
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_mics_enable(uint16_t nb_att_rsvd);

/**
 ****************************************************************************************
 * @brief Set bonding information related to Microphone Control after connection with a peer device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 * @param[in] evt_cfg_bf    Event configuration bit field
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_mics_restore_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf);

/**
 ****************************************************************************************
 * @brief Set value of Mute characteristic
 *
 * @param[in] mute          Mute value
 ****************************************************************************************
 */
uint16_t arc_mics_set_mute(uint8_t mute);

#endif //(GAF_ARC_MICS)

/// @}

#endif // ARC_MICS_H_
