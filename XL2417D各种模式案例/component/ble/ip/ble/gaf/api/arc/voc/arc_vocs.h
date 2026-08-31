/**
 ****************************************************************************************
 *
 * @file arc_vocs.h
 *
 * @brief Audio Rendering Control - Volume Offset Control Server - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_VOCS_H_
#define ARC_VOCS_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_VOCS Audio Rendering Control - Volume Offset Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_voc.h"            // Audio Rendering Control - Volume Offset Control Definitions

#if (GAF_ARC_VOCS)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_REQ request codes for Volume Offset Control Server
enum arc_vocs_req_code
{
    ARC_VOCS_CONFIGURE = GAF_CODE(ARC, VOCS, 0),
    ARC_VOCS_ADD = GAF_CODE(ARC, VOCS, 1),
    ARC_VOCS_ENABLE = GAF_CODE(ARC, VOCS, 2),
    ARC_VOCS_RESTORE_BOND_DATA = GAF_CODE(ARC, VOCS, 3),
    ARC_VOCS_SET = GAF_CODE(ARC, VOCS, 4),
    ARC_VOCS_SET_DESCRIPTION = GAF_CODE(ARC, VOCS, 5),
};

/// List of GAF_IND indication codes for Volume Offset Control Server
enum arc_vocs_ind_code
{
    ARC_VOCS_OFFSET = GAF_CODE(ARC, VOCS, 0),
    ARC_VOCS_BOND_DATA = GAF_CODE(ARC, VOCS, 1),
};

/// List of GAF_REQ_IND indication codes for Volume Offset Control Server
enum arc_vocs_req_ind_code
{
    ARC_VOCS_SET_DESCRIPTION_RI = GAF_CODE(ARC, VOCS, 0),
    ARC_VOCS_SET_LOCATION = GAF_CODE(ARC, VOCS, 1),
};

/// Output configuration bit field
enum arc_vocs_cfg_bf
{
    /// Set to 1 if Audio Location characteristic is notification-capable
    ARC_VOCS_CFG_LOC_NTF_POS = 0,
    ARC_VOCS_CFG_LOC_NTF_BIT = CO_BIT(ARC_VOCS_CFG_LOC_NTF_POS),

    /// Set to 1 if Audio Location characteristic is writable
    ARC_VOCS_CFG_LOC_WR_POS = 1,
    ARC_VOCS_CFG_LOC_WR_BIT = CO_BIT(ARC_VOCS_CFG_LOC_WR_POS),

    /// Set to 1 if Audio Output Description characteristic is notification-capable
    ARC_VOCS_CFG_DESC_NTF_POS = 2,
    ARC_VOCS_CFG_DESC_NTF_BIT = CO_BIT(ARC_VOCS_CFG_DESC_NTF_POS),

    /// Set to 1 if Audio Output Description characteristic is writable
    ARC_VOCS_CFG_DESC_WR_POS = 3,
    ARC_VOCS_CFG_DESC_WR_BIT = CO_BIT(ARC_VOCS_CFG_DESC_WR_POS),
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when Offset State characteristic value has been updated
 *
 * @param[in] output_lid    Output local index
 * @param[in] offset        Offset value
 ****************************************************************************************
 */
typedef void (*arc_vocs_cb_offset)(uint8_t output_lid, int16_t offset);

/**
 ****************************************************************************************
 * @brief Callback function called when Client Characteristic Configuration of a notification-capable
 * characteristic has been updated by a peer client
 *
 * @param[in] output_lid    Output local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
typedef void (*arc_vocs_cb_bond_data)(uint8_t output_lid, uint8_t con_lid, uint8_t cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when value of Audio Output Description characteristic has been written so that it
 * can be confirmed by upper layers
 *
 * @param[in] output_lid    Output local index
 * @param[in] con_lid       Connection local index
 * @param[in] desc_len      Audio output description length
 * @param[in] p_desc        Pointer to audio output description value
 ****************************************************************************************
 */
typedef void (*arc_vocs_cb_description)(uint8_t output_lid, uint8_t con_lid, uint8_t desc_len, uint8_t* p_desc);

/**
 ****************************************************************************************
 * @brief Callback function called when value of Audio Location characteristic has been written so that it can be
 * confirmed by upper layers
 *
 * @param[in] output_lid    Output local index
 * @param[in] con_lid       Connection local index
 * @param[in] location      Audio location
 ****************************************************************************************
 */
typedef void (*arc_vocs_cb_location)(uint8_t output_lid, uint8_t con_lid, uint8_t location);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for volume management (server)
typedef struct arc_vocs_cb
{
    /// Callback function called when Client Characteristic Configuration of a notification-capable
    /// characteristic has been updated by a peer client
    arc_vocs_cb_bond_data cb_bond_data;
    /// Callback function called when Offset State characteristic value has been updated
    arc_vocs_cb_offset cb_offset;
    /// Callback function called when value of Audio Output Description characteristic has been written so that it can
    /// be confirmed by upper layers
    arc_vocs_cb_description cb_description;
    /// Callback function called when value of Audio Location characteristic has been written so that it can be
    /// confirmed by upper layers
    arc_vocs_cb_location cb_location;
} arc_vocs_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure Volume Offset Control Server module
 *
 * @param[in] p_cb          Pointer to set of callback functions for communication with upper layers
 * @param[in] nb_outputs    Number of outputs
 * @param[in] pref_mtu      Preferred MTU
 *                          Values from 0 to 63 are equivalent to 64
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocs_configure(const arc_vocs_cb_t* p_cb, uint8_t nb_outputs, uint16_t pref_mtu);

/**
 ****************************************************************************************
 * @brief Add an output
 *
 * @param[in] desc_max_len      Audio Output Description maximum length
 * @param[in] cfg_bf            Configuration bit field
 * @param[in] nb_att_rsvd       Number of attributes reserved for the service
 * @param[out] p_output_lid     Pointer at which allocated output local index is returned
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocs_add(uint8_t desc_max_len, uint8_t cfg_bf, uint16_t nb_att_rsvd, uint8_t* p_output_lid);

/**
 ****************************************************************************************
 * @brief Enable Volume Offset Control Server module
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocs_enable(void);

/**
 ****************************************************************************************
 * @brief Set bonding information related to an input after establishment of a connection
 *
 * @param[in] output_lid    Output local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 * @param[in] evt_bf        Event bit field
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocs_restore_bond_data(uint8_t output_lid, uint8_t con_lid, uint8_t cli_cfg_bf, uint8_t evt_bf);

/**
 ****************************************************************************************
 * @brief Set value of Audio Location or Offset State characteristic
 *
 * @param[in] output_lid    Output local index
 * @param[in] set_type      Set type
 * @param[in] value         Value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocs_set(uint8_t output_lid, uint8_t set_type, uint32_t val);

/**
 ****************************************************************************************
 * @brief Set value of Audio Output Description characteristic value
 *
 * @param[in] output_lid    Output local index
 * @param[in] desc_len      Audio output description length
 * @param[in] p_desc        Pointer to Audio output description value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocs_set_description(uint8_t output_lid, uint8_t desc_len, uint8_t *p_desc);

/**
 ****************************************************************************************
 * @brief Confirm or not value written for Audio Output Description characteristic
 *
 * @param[in] cfm_status        Confirmation status
 * @param[in] output_lid        Output local index
 * @param[in] desc_len          Audio output description length
 * @param[in] p_desc            Pointer to Audio output description value
 ****************************************************************************************
 */
void arc_vocs_cfm_set_description(uint16_t cfm_status, uint8_t output_lid, uint8_t desc_len, uint8_t *p_desc);

/**
 ****************************************************************************************
 * @brief Confirm or not value written for Audio Location characteristic
 *
 * @param[in] cfm_status        Confirmation status
 * @param[in] output_lid        Output local index
 * @param[in] location          Audio location
 ****************************************************************************************
 */
void arc_vocs_cfm_set_location(uint16_t cfm_status, uint8_t output_lid, uint8_t location);

#endif //(GAF_ARC_VOCS)

/// @}

#endif // ARC_VOCS_H_
