/**
 ****************************************************************************************
 *
 * @file arc_vcs.h
 *
 * @brief Audio Rendering Control - Volume Control Server - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_VCS_H_
#define ARC_VCS_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_VCS Audio Rendering Control - Volume Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_vc.h"            // Volume Control Definitions

#if (GAF_ARC_VCS)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_REQ request codes for Volume Control Server
enum arc_vcs_req_code
{
    ARC_VCS_CONFIGURE = GAF_CODE(ARC, VCS, 0),
    ARC_VCS_ENABLE = GAF_CODE(ARC, VCS, 1),
    ARC_VCS_RESTORE_BOND_DATA = GAF_CODE(ARC, VCS, 2),
    ARC_VCS_CONTROL = GAF_CODE(ARC, VCS, 3),
};

/// List of GAF_IND indication codes for Volume Control Server
enum arc_vcs_ind_code
{
    ARC_VCS_VOLUME = GAF_CODE(ARC, VCS, 0),
    ARC_VCS_BOND_DATA = GAF_CODE(ARC, VCS, 1),
    ARC_VCS_FLAGS = GAF_CODE(ARC, VCS, 2),
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when Client Characteristic Configuration of a notification-capable
 * characteristic has been updated by a peer client
 *
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
typedef void (*arc_vcs_cb_bond_data)(uint8_t con_lid, uint8_t cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when Volume State characteristic value has been updated
 *
 * @param[in] volume        Volume Setting value
 * @param[in] mute          Mute value
 ****************************************************************************************
 */
typedef void (*arc_vcs_cb_volume)(uint8_t volume, uint8_t mute);

/**
 ****************************************************************************************
 * @brief Callback function called when Volume Flags characteristic value has been updated
 *
 * @param[in] flags         Volume Flags value
 ****************************************************************************************
 */
typedef void (*arc_vcs_cb_flags)(uint8_t flags);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for volume management (server)
typedef struct arc_vcs_cb
{
    /// Callback function called when Client Characteristic Configuration of a notification-capable characteristic has
    /// been updated by a peer client
    arc_vcs_cb_bond_data cb_bond_data;
    /// Callback function called when Volume State characteristic value has been updated
    arc_vcs_cb_volume cb_volume;
    /// Callback function called when Volume Flags characteristic value has been updated
    arc_vcs_cb_flags cb_flags;
} arc_vcs_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure Volume Control Server module
 *
 * @param[in] p_cb          Pointer to set of callback functions
 * @param[in] step_size     Step Size value
 * @param[in] flags         Volume Flags value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcs_configure(const arc_vcs_cb_t* p_cb, uint8_t step_size, uint8_t flags);

/**
 ****************************************************************************************
 * @brief Enable Volume Control Server module
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcs_enable(void);

/**
 ****************************************************************************************
 * @brief Set bonding information related to Volume Control after connection with a peer device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 * @param[in] evt_cfg_bf    Event configuration bit field
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcs_restore_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf);

/**
 ****************************************************************************************
 * @brief Control Volume State characteristic value
 *
 * @param[in] opcode        Operation code
 * @param[in] volume        Volume
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcs_control(uint8_t opcode, uint8_t volume);

#endif //(GAF_ARC_VCS)

/// @}

#endif // ARC_VCS_H_
