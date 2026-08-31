/**
 ****************************************************************************************
 *
 * @file arc_aicc.h
 *
 * @brief Audio Rendering Control - Audio Input Control Client - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_AICC_H_
#define ARC_AICC_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_AICC Audio Rendering Control - Audio Input Control Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Defines
#include "arc_aic.h"            // Audio Rendering Control - Audio Input Control Definitions

#if (GAF_ARC_AICC)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Audio Input Control Client
enum arc_aicc_cmd_code
{
    ARC_AICC_DISCOVER = GAF_CODE(ARC, AICC, 0),
    ARC_AICC_GET = GAF_CODE(ARC, AICC, 1),
    ARC_AICC_CONTROL = GAF_CODE(ARC, AICC, 2),
    ARC_AICC_SET_DESCRIPTION = GAF_CODE(ARC, AICC, 3),
    ARC_AICC_GET_CFG = GAF_CODE(ARC, AICC, 4),
    ARC_AICC_SET_CFG = GAF_CODE(ARC, AICC, 5),
};

/// List of GAF_REQ request codes for Audio Input Control Client
enum arc_aicc_req_code
{
    ARC_AICC_CONFIGURE = GAF_CODE(ARC, AICC, 0),
    ARC_AICC_RESTORE_BOND_DATA = GAF_CODE(ARC, AICC, 1),
};

/// List of GAF_IND indication codes for Audio Input Control Client
enum arc_aicc_ind_code
{
    /// Audio Input Control Client indications
    ARC_AICC_BOND_DATA = GAF_CODE(ARC, AICC, 0),
    ARC_AICC_GAIN = GAF_CODE(ARC, AICC, 1),
    ARC_AICC_GAIN_PROP = GAF_CODE(ARC, AICC, 2),
    ARC_AICC_VALUE = GAF_CODE(ARC, AICC, 3),
    ARC_AICC_DESCRIPTION = GAF_CODE(ARC, AICC, 4),
    ARC_AICC_CFG = GAF_CODE(ARC, AICC, 5),
    ARC_AICC_SVC_CHANGED = GAF_CODE(ARC, AICC, 6),
};
/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Audio Input Control Service content description structure
typedef struct arc_aicc_aics
{
    /// Service description
    prf_svc_t svc_info;
    /// Characteristics description
    prf_char_t char_info[ARC_AIC_CHAR_TYPE_MAX];
    /// Descriptors description
    prf_desc_t desc_info[ARC_AIC_DESC_TYPE_MAX];
} arc_aicc_aics_t;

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
 * @param[in] input_lid     Input local index
 * @param[in] param         Additional parameter
 ****************************************************************************************
 */
typedef void (*arc_aicc_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t input_lid,
                                    uint8_t param);

/**
 ****************************************************************************************
 * @brief Callback function called when Audio Input Control Service instance has been discovered in a peer server
 * database
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] p_aics_info   Pointer to service content description
 ****************************************************************************************
 */
typedef void (*arc_aicc_cb_bond_data)(uint8_t con_lid, uint8_t input_lid, arc_aicc_aics_t* p_aics_info);

/**
 ****************************************************************************************
 * @brief Callback function called when value for Input State characteristic has been received from a peer server
 * device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] gain          Gain
 * @param[in] mute          Mute
 * @param[in] mode          Gain Mode
 ****************************************************************************************
 */
typedef void (*arc_aicc_cb_gain)(uint8_t con_lid, uint8_t input_lid, int8_t gain, uint8_t mute, uint8_t mode);

/**
 ****************************************************************************************
 * @brief Callback function called when value for Gain Setting Properties characteristic has been received from a peer
 * server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] units         Gain Setting Units
 * @param[in] min           Gain Setting Minimum
 * @param[in] max           Gain Setting Maximum
 ****************************************************************************************
 */
typedef void (*arc_aicc_cb_gain_prop)(uint8_t con_lid, uint8_t input_lid, uint8_t units, int8_t min, int8_t max);

/**
 ****************************************************************************************
 * @brief Callback function called when value for Audio Input Description characteristic has been received from a peer
 * server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] desc_len      Audio input description length
 * @param[in] p_desc        Pointer to audio input description value
 ****************************************************************************************
 */
typedef void (*arc_aicc_cb_description)(uint8_t con_lid, uint8_t input_lid, uint16_t desc_len, uint8_t* p_desc);

/**
 ****************************************************************************************
 * @brief Callback function called when value for Input Type or Input Status characteristic has been received from a
 * peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] char_type     Characteristic type
 * @param[in] val           Value
 ****************************************************************************************
 */
typedef void (*arc_aicc_cb_value)(uint8_t con_lid, uint8_t input_lid, uint8_t char_type, uint8_t val);

/**
 ****************************************************************************************
 * @brief Callback function called when Client Characteristic Configuration value has been received for a
 * characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] input_lid         Input local index
 * @param[in] char_type         Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled
 ****************************************************************************************
 */
typedef void (*arc_aicc_cb_cfg)(uint8_t con_lid, uint8_t input_lid, uint8_t char_type, uint8_t enabled);

/**
 ****************************************************************************************
 * @brief Callback function called when a service changed indication has been received from Server device
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
typedef void (*arc_aicc_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Audio Input Control Client
typedef struct arc_aicc_cb
{
    /// Callback function called when a command has been completed
    arc_aicc_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when value for Input State characteristic has been received from a peer server device
    arc_aicc_cb_gain cb_gain;
    /// Callback function called when value for Gain Setting Properties have been received from a peer server device
    arc_aicc_cb_gain_prop cb_gain_prop;
    /// Callback function called when value for Audio Input Description characteristic has been received from a peer
    /// server device
    arc_aicc_cb_description cb_description;
    /// Callback function called when value for Input Type or Input Status characteristic has been received from a peer
    /// server device
    arc_aicc_cb_value cb_value;
    /// Callback function called when a client characteristic configuration value has been received from a peer server
    /// device
    arc_aicc_cb_cfg cb_cfg;
    /// Callback function called when Audio Input Control Service instance has been discovered in a peer server
    /// database
    arc_aicc_cb_bond_data cb_bond_data;
    /// Callback function called when a service changed indication has been received from Server device
    arc_aicc_cb_svc_changed cb_svc_changed;
} arc_aicc_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure Audio Input Control Client module
 *
 * @param[in] p_cb          Pointer to set of callback functions for communication with upper layers
 * @param[in] pref_mtu      Preferred MTU
 *                          Values from 0 to 63 are equivalent to 64
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aicc_configure(const arc_aicc_cb_t* p_cb, uint16_t pref_mtu);

/**
 ****************************************************************************************
 * @brief Discover Audio Input Control Service Services in peer server device database
 *
 * @param[in] con_lid       Connection local index
 * @param[in] nb_inputs     Number of inputs
 * @param[in] p_svc_hdl     Pointer to service handles
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aicc_discover(uint8_t con_lid, uint8_t nb_inputs, prf_svc_t* p_svc_hdl);

/**
 ****************************************************************************************
 * @brief Set bonding information related to Audio Input Control after connection with a peer device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] nb_inputs     Number of inputs
 * @param[in] p_aics_info   Pointer to Audio Input Control Service description structures
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aicc_restore_bond_data(uint8_t con_lid, uint8_t nb_inputs, arc_aicc_aics_t* p_aics_info);

/**
 ****************************************************************************************
 * @brief Control peer server device's Gain value for one of its inputs
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] opcode        Operation code
 * @param[in] gain          Gain Setting value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aicc_control(uint8_t con_lid, uint8_t input_lid, uint8_t opcode, int8_t gain);

/**
 ****************************************************************************************
 * @brief Set value for Audio Input Description characteristic of a peer server device input
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] desc_len      Audio input description length
 * @param[in] p_desc        Pointer to audio input description value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aicc_set_description(uint8_t con_lid, uint8_t input_lid, uint16_t desc_len, uint8_t* p_desc);

/**
 ****************************************************************************************
 * @brief Get value for either Input State or Gain Setting Properties or Input Type or Input Status or Audio Input
 * Description characteristic of a peer server device output
 *
 * @param[in] con_lid       Connection local index
 * @param[in] input_lid     Input local index
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aicc_get(uint8_t con_lid, uint8_t input_lid, uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Get Client Characteristic Configuration value for either Input State or Input Status or Audio Input
 * Description characteristic of a peer server device input
 *
 * @param[in] con_lid           Connection local index
 * @param[in] input_lid         Input local index
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aicc_get_cfg(uint8_t con_lid, uint8_t input_lid, uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Set Client Characteristic Configuration value for either Input State or Input Status or Audio Input
 * Description characteristic of a peer server device input
 *
 * @param[in] con_lid           Connection local index
 * @param[in] input_lid         Input local index
 * @param[in] char_type         Characteristic type
 * @param[in] enable            Indicate if sending of notifications must be enabled or disabled
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_aicc_set_cfg(uint8_t con_lid, uint8_t input_lid, uint8_t char_type, uint8_t enable);

#endif //(GAF_ARC_AICC)

/// @}

#endif // ARC_AICC_H_
