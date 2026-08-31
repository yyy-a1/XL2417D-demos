/**
 ****************************************************************************************
 *
 * @file arc_aics.h
 *
 * @brief Audio Rendering Control - Audio Input Control Server - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_AICS_H_
#define ARC_AICS_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_AICS Audio Rendering Control - Audio Input Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "arc_aic.h"            // Audio Rendering Control - Audio Input Control Definition

#if (GAF_ARC_AICS)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_REQ request codes for Audio Input Control Server
enum arc_aics_req_code
{
    ARC_AICS_CONFIGURE = GAF_CODE(ARC, AICS, 0),
    ARC_AICS_ADD = GAF_CODE(ARC, AICS, 1),
    ARC_AICS_ENABLE = GAF_CODE(ARC, AICS, 2),
    ARC_AICS_RESTORE_BOND_DATA = GAF_CODE(ARC, AICS, 3),
    ARC_AICS_SET = GAF_CODE(ARC, AICS, 4),
    ARC_AICS_SET_DESCRIPTION = GAF_CODE(ARC, AICS, 5),
};

/// List of GAF_IND indication codes for Audio Input Control Server
enum arc_aics_ind_code
{
    ARC_AICS_STATE = GAF_CODE(ARC, AICS, 0),
    ARC_AICS_BOND_DATA = GAF_CODE(ARC, AICS, 1),
};

/// List of GAF_REQ_IND indication codes for Audio Input Control Server
enum arc_aics_req_ind_code
{
    ARC_AICS_SET_DESCRIPTION_RI = GAF_CODE(ARC, AICS, 0),
};

/// Input configuration bit field
enum arc_aics_cfg_bf
{
    /// Set to 1 if Audio Input Description characteristic is writable
    ARC_AICS_CFG_DESC_WR_POS = 0,
    ARC_AICS_CFG_DESC_WR_BIT = CO_BIT(ARC_AICS_CFG_DESC_WR_POS),

    /// Set to 1 if Audio Input Description characteristic supports sending of notifications
    ARC_AICS_CFG_DESC_NTF_POS = 1,
    ARC_AICS_CFG_DESC_NTF_BIT = CO_BIT(ARC_AICS_CFG_DESC_NTF_POS),
};

/// Set type values
enum arc_aics_set_type
{
    /// Set Input Status
    ARC_AICS_SET_TYPE_INPUT_STATUS = 0,
    /// Set Gain Setting
    ARC_AICS_SET_TYPE_GAIN,
    /// Set Mute
    ARC_AICS_SET_TYPE_MUTE,
    /// Set Gain Mode
    ARC_AICS_SET_TYPE_GAIN_MODE,

    ARC_AICS_SET_TYPE_MAX,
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
 * @param[in] input_lid     Input local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field (@see enum arc_aics_cli_cfg_bf)
 ****************************************************************************************
 */
typedef void (*arc_aics_cb_bond_data)(uint8_t input_lid, uint8_t con_lid, uint8_t cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when Input State characteristic value has been updated
 *
 * @param[in] input_lid     Input local index
 * @param[in] p_state       Pointer to Input State value
 ****************************************************************************************
 */
typedef void (*arc_aics_cb_state)(uint8_t input_lid, arc_aic_state_t* p_state);

/**
 ****************************************************************************************
 * @brief Callback function called when Audio Input Description characteristic value has been updated
 *
 * @param[in] input_lid     Input local index
 * @param[in] con_lid       Connection local index
 * @param[in] desc_len      Value length
 * @param[in] p_desc        Pointer to value
 ****************************************************************************************
 */
typedef void (*arc_aics_cb_description)(uint8_t input_lid, uint8_t con_lid, uint8_t desc_len, uint8_t* p_desc);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Audio Input Control Server
typedef struct arc_aics_cb
{
    /// Callback function called when Client Characteristic Configuration of a notification-capable characteristic has
    ///  been updated by a peer client
    arc_aics_cb_bond_data cb_bond_data;
    /// Callback function called when Input State characteristic value has been updated
    arc_aics_cb_state cb_state;
    /// Callback function called when Audio Input Description characteristic value has been updated
    arc_aics_cb_description cb_description;
} arc_aics_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure Audio Input Control Server module
 *
 * @param[in] p_cb          Pointer to set of callback functions
 * @param[in] nb_inputs     Number of inputs
 * @param[in] pref_mtu      Preferred MTU
 *                          Values from 0 to 63 are equivalent to 64
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aics_configure(const arc_aics_cb_t* p_cb, uint8_t nb_inputs, uint16_t pref_mtu);

/**
 ****************************************************************************************
 * @brief Add an input
 *
 * @param[in] p_gain_prop       Pointer to Gain Setting Properties initial value
 * @param[in] input_type        Input Type
 * @param[in] input_status      Input Status
 * @param[in] desc_max_len      Maximum length of Audio Input Description
 * @param[in] cfg_bf            Configuration bit field (@see enum arc_aics_cfg_bf)
 * @param[in] nb_att_rsvd       Number of attributes reserved for the service
 * @param[out] p_input_lid      Pointer at which allocated input local index is returned
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aics_add(arc_aic_gain_prop_t* p_gain_prop, uint8_t input_type,uint8_t desc_max_len, uint8_t cfg_bf,
                      uint16_t nb_att_rsvd, uint8_t* p_input_lid);

/**
 ****************************************************************************************
 * @brief Enable Audio Input Control Server module
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aics_enable(void);

/**
 ****************************************************************************************
 * @brief Set bonding information related to an input after establishment of a connection
 *
 * @param[in] input_lid     Input local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 * @param[in] evt_cfg_bf    Event configuration bit field
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aics_restore_bond_data(uint8_t input_lid, uint8_t con_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf);

/**
 ****************************************************************************************
 * @brief Set value of Input Status characteristic
 *
 * @param[in] input_lid     Input local index
 * @param[in] set_type      Set type
 * @param[in] value         Value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aics_set(uint8_t input_lid, uint8_t set_type, uint32_t val);

/**
 ****************************************************************************************
 * @brief Set value of Audio Input Description characteristic value
 *
 * @param[in] input_lid      Input local index
 * @param[in] desc_len       Value length
 * @param[in] p_desc         Pointer to value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aics_set_description(uint8_t input_lid, uint8_t desc_len, uint8_t *p_desc);

/**
 ****************************************************************************************
 * @brief Confirm or not value written for Audio Input Description characteristic
 *
 * @param[in] cfm_status        Confirmation status
 * @param[in] input_lid         Input local index
 * @param[in] desc_len          Audio input description length
 * @param[in] p_desc            Pointer to Audio input description value
 ****************************************************************************************
 */
void arc_aics_cfm_set_description(uint16_t cfm_status, uint8_t input_lid, uint8_t desc_len, uint8_t *p_desc);

#endif //(GAF_ARC_AICS)

/// @}

#endif // ARC_AICS_H_
