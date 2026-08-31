/**
 ****************************************************************************************
 *
 * @file arc_vocc.h
 *
 * @brief Audio Rendering Control - Volume Offset Control Client - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_VOCC_H_
#define ARC_VOCC_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_VOCC Audio Rendering Control - Volume Offset Control Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Defines
#include "arc_voc.h"            // Audio Rendering Control - Volume Offset Control Definitions

#if (GAF_ARC_VOCC)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Volume Offset Control Client
enum arc_vocc_cmd_codes
{
    ARC_VOCC_DISCOVER = GAF_CODE(ARC, VOCC, 0),
    ARC_VOCC_GET = GAF_CODE(ARC, VOCC, 1),
    ARC_VOCC_SET_DESCRIPTION = GAF_CODE(ARC, VOCC, 2),
    ARC_VOCC_SET = GAF_CODE(ARC, VOCC, 3),
    ARC_VOCC_GET_CFG = GAF_CODE(ARC, VOCC, 4),
    ARC_VOCC_SET_CFG = GAF_CODE(ARC, VOCC, 5),
};

/// List of GAF_REQ request codes for Volume Offset Control Client
enum arc_vocc_req_codes
{
    ARC_VOCC_CONFIGURE = GAF_CODE(ARC, VOCC, 0),
    ARC_VOCC_RESTORE_BOND_DATA = GAF_CODE(ARC, VOCC, 1),
};

/// List of GAF_IND indication codes for Volume Offset Control Client
enum arc_vocc_ind_codes
{
    ARC_VOCC_BOND_DATA = GAF_CODE(ARC, VOCC, 0),
    ARC_VOCC_VALUE = GAF_CODE(ARC, VOCC, 1),
    ARC_VOCC_DESCRIPTION = GAF_CODE(ARC, VOCC, 2),
    ARC_VOCC_CFG = GAF_CODE(ARC, VOCC, 3),
    ARC_VOCC_SVC_CHANGED = GAF_CODE(ARC, VOCC, 4),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Volume Offset Control Service content description structure
typedef struct arc_vocc_vocs
{
    /// Service description
    prf_svc_t svc_info;
    /// Characteristics description
    prf_char_t char_info[ARC_VOC_CHAR_TYPE_MAX];
    /// Descriptors description
    prf_desc_t desc_info[ARC_VOC_DESC_TYPE_MAX];
} arc_vocc_vocs_t;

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
 * @param[in] output_lid    Output local index
 * @param[in] param         Additional parameter
 ****************************************************************************************
 */
typedef void (*arc_vocc_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t output_lid,
                                    uint8_t param);

/**
 ****************************************************************************************
 * @brief Callback function called when a Volume Offset Control Service instance has been discovered in a peer server
 * database
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] p_svc_info    Pointer to service content description
 ****************************************************************************************
 */
typedef void (*arc_vocc_cb_bond_data)(uint8_t con_lid, uint8_t output_lid, arc_vocc_vocs_t* p_svc_info);

/**
 ****************************************************************************************
 * @brief Callback function called when Audio Location or Offset Staet characteristic value has been received from a
 * peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] char_type     Characteristic type
 * @param[in] val           Value
 ****************************************************************************************
 */
typedef void (*arc_vocc_cb_value)(uint8_t con_lid, uint8_t output_lid, uint8_t char_type, uint16_t val);

/**
 ****************************************************************************************
 * @brief Callback function called when Audio Output Description characteristic value has been received from a peer
 * server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] desc_len      Audio output description length
 * @param[in] p_desc        Pointer to audio output description value
 ****************************************************************************************
 */
typedef void (*arc_vocc_cb_description)(uint8_t con_lid, uint8_t output_lid, uint16_t desc_len, uint8_t* p_desc);

/**
 ****************************************************************************************
 * @brief Callback function called when Client Characteristic Configuration value has been received for a
 * characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] output_lid        Output local index
 * @param[in] char_type         Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled
 ****************************************************************************************
 */
typedef void (*arc_vocc_cb_cfg)(uint8_t con_lid, uint8_t output_lid, uint8_t char_type, uint8_t enabled);

/**
 ****************************************************************************************
 * @brief Callback function called when a service changed indication is received from a Server device
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
typedef void (*arc_vocc_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Volume Offset Control Client
typedef struct arc_vocc_cb
{
    /// Callback function called when a command has been completed
    arc_vocc_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when Audio Location or Offset State characteristic value has been received from a
    /// peer server device
    arc_vocc_cb_value cb_value;
    /// Callback function called when Audio Output Description characteristic value has been received from a peer
    /// server device
    arc_vocc_cb_description cb_description;
    /// Callback function called when a client characteristic configuration value has been received from a peer server
    /// device
    arc_vocc_cb_cfg cb_cfg;
    /// Callback function called when a Volume Offset Control Service instance has been discovered in a peer server
    /// database
    arc_vocc_cb_bond_data cb_bond_data;
    /// Callback function called when a service changed indication is received from a Server device
    arc_vocc_cb_svc_changed cb_svc_changed;
} arc_vocc_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure use of Volume Offset Control Client module
 *
 * @param[in] p_cb          Pointer to set of callback functions
 * @param[in] pref_mtu      Preferred MTU
 *                          Values from 0 to 63 are equivalent to 64
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocc_configure(const arc_vocc_cb_t* p_cb, uint16_t pref_mtu);

/**
 ****************************************************************************************
 * @brief Discover Volume Offset Control Service Services in peer server device database
 *
 * @param[in] con_lid       Connection local index
 * @param[in] nb_outputs    Number of outputs
 * @param[in] p_svc_hdl     Pointer to service handles
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocc_discover(uint8_t con_lid, uint8_t nb_outputs, prf_svc_t* p_svc_hdl);

/**
 ****************************************************************************************
 * @brief Set bonding information related to Volume Offset Control after connection with a peer device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] nb_outputs    Number of outputs
 * @param[in] p_vocs_info   Pointer to Volume Offset Control Service description structures
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocc_restore_bond_data(uint8_t con_lid, uint8_t nb_outputs, arc_vocc_vocs_t* p_vocs_info);

/**
 ****************************************************************************************
 * @brief Set value for Audio Location characteristic of a peer server device output
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] set_type      Set type
 * @param[in] val           Value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocc_set(uint8_t con_lid, uint8_t output_lid, uint8_t set_type, uint32_t val);

/**
 ****************************************************************************************
 * @brief Set value for Audio Output Description characteristic of a peer server device output
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] desc_len      Audio output description length
 * @param[in] p_desc        Pointer to audio output description value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocc_set_description(uint8_t con_lid, uint8_t output_lid, uint16_t desc_len, uint8_t* p_desc);

/**
 ****************************************************************************************
 * @brief Get value for either Offset State or Audio Location or Audio Output Description characteristic of a peer
 * server device output
 *
 * @param[in] con_lid       Connection local index
 * @param[in] output_lid    Output local index
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocc_get(uint8_t con_lid, uint8_t output_lid, uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Get Client Characteristic Configuration value for either Offset State or Audio Location or Audio Output
 * Description characteristic of a peer server device output
 *
 * @param[in] con_lid           Connection local index
 * @param[in] output_lid        Output local index
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocc_get_cfg(uint8_t con_lid, uint8_t output_lid, uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Set Client Characteristic Configuration value for either Offset State or Audio Location or Audio Output
 * Description characteristic of a peer server device output
 *
 * @param[in] con_lid           Connection local index
 * @param[in] output_lid        Output local index
 * @param[in] char_type         Characteristic type
 * @param[in] enable            Indicate if sending of notifications must be enabled or disabled
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vocc_set_cfg(uint8_t con_lid, uint8_t output_lid, uint8_t char_type, uint8_t enable);

#endif //(GAF_ARC_VOCC)

/// @}

#endif // ARC_VOCC_H_
