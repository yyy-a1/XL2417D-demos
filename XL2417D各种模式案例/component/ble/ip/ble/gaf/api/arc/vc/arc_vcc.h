/**
 ****************************************************************************************
 *
 * @file arc_vcc.h
 *
 * @brief Audio Rendering Control - Volume Control Client - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_VCC_H_
#define ARC_VCC_H_

/**
 ****************************************************************************************
 * @addtogroup ARC_VCC Audio Rendering Control - Volume Control Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"               // GAF Defines
#include "arc_vc.h"            // Audio Rendering Control - Volume Control Definitions

#if (GAF_ARC_VCC)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Volume Control Client
enum arc_vcc_cmd_code
{
    ARC_VCC_DISCOVER = GAF_CODE(ARC, VCC, 0),
    ARC_VCC_CONTROL = GAF_CODE(ARC, VCC, 1),
    ARC_VCC_GET = GAF_CODE(ARC, VCC, 2),
    ARC_VCC_GET_CFG = GAF_CODE(ARC, VCC, 3),
    ARC_VCC_SET_CFG = GAF_CODE(ARC, VCC, 4),
};

/// List of GAF_REQ request codes for Volume Control Client
enum arc_vcc_req_code
{
    ARC_VCC_CONFIGURE = GAF_CODE(ARC, VCC, 0),
    ARC_VCC_RESTORE_BOND_DATA = GAF_CODE(ARC, VCC, 1),
};

/// List of GAF_IND indication codes for Volume Control Client
enum arc_vcc_ind_code
{
    ARC_VCC_BOND_DATA = GAF_CODE(ARC, VCC, 0),
    ARC_VCC_INCLUDED_SVC = GAF_CODE(ARC, VCC, 1),
    ARC_VCC_VOLUME = GAF_CODE(ARC, VCC, 2),
    ARC_VCC_FLAGS = GAF_CODE(ARC, VCC, 3),
    ARC_VCC_CFG = GAF_CODE(ARC, VCC, 4),
    ARC_VCC_SVC_CHANGED = GAF_CODE(ARC, VCC, 5),
};


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Volume Control Service content description structure
typedef struct arc_vcc_vcs
{
    /// Service description
    prf_svc_t svc_info;
    /// Characteristics description
    prf_char_t char_info[ARC_VC_CHAR_TYPE_MAX];
    /// Descriptors description
    prf_desc_t desc_info[ARC_VC_DESC_TYPE_MAX];
} arc_vcc_vcs_t;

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
 * @param[in] param         Additional parameter
 ****************************************************************************************
 */
typedef void (*arc_vcc_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t param);

/**
 ****************************************************************************************
 * @brief Callback function called when Volume Control Service instance has been discovered in a peer server database
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_svc_info    Pointer to service content description
 ****************************************************************************************
 */
typedef void (*arc_vcc_cb_bond_data)(uint8_t con_lid, arc_vcc_vcs_t* p_svc_info);

/**
 ****************************************************************************************
 * @brief Callback function called when Volume State has been received from a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] volume        Volume Setting value
 * @param[in] mute          Mute value
 ****************************************************************************************
 */
typedef void (*arc_vcc_cb_volume)(uint8_t con_lid, uint8_t volume, uint8_t mute);

/**
 ****************************************************************************************
 * @brief Callback function called when Volume Flags has been received from a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] flags         Volume Flags characteristic value
 ****************************************************************************************
 */
typedef void (*arc_vcc_cb_flags)(uint8_t con_lid, uint8_t flags);

/**
 ****************************************************************************************
 * @brief Callback function called when a Volume Offset Control Service or an Audio Input Control Service instance has
 * been discovered in a peer server
 *
 * @param[in] con_lid       Connection local index
 * @param[in] uuid          UUID
 * @param[in] shdl          Start handle
 * @param[in] ehdl          End handle
 ****************************************************************************************
 */
typedef void (*arc_vcc_cb_included_svc)(uint8_t con_lid, uint16_t uuid, uint16_t shdl, uint16_t ehdl);

/**
 ****************************************************************************************
 * @brief Callback function called each time a client characteristic configuration value has been received from a peer
 * server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled or not
 ****************************************************************************************
 */
typedef void (*arc_vcc_cb_cfg)(uint8_t con_lid, uint8_t char_type, uint8_t enabled);

/**
 ****************************************************************************************
 * @brief Callback function called when a service changed indication is received from a Service device
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
typedef void (*arc_vcc_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for volume management (client)
typedef struct arc_vcc_cb
{
    /// Callback function called when a command has been completed
    arc_vcc_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when Volume State has been received from a peer server device
    arc_vcc_cb_volume cb_volume;
    /// Callback function called when Volume Flags have been received from a peer server device
    arc_vcc_cb_flags cb_flags;
    /// Callback function called when a client characteristic configuration value has been received from a peer server
    /// device
    arc_vcc_cb_cfg cb_cfg;
    /// Callback function called when Volume Control Service instance has been discovered in a peer server database
    arc_vcc_cb_bond_data cb_bond_data;
    /// Callback function called when a Volume Offset Control Service or an Audio Input Control Service instance has
    /// been discovered in a peer server
    arc_vcc_cb_included_svc cb_included_svc;
    /// Callback function called when a service changed indication is received from a Service device
    arc_vcc_cb_svc_changed cb_svc_changed;
} arc_vcc_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Create and configure Volume Control Client module
 *
 * @param[in] p_cb      Pointer to set of callback functions for communications with upper layers
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcc_configure(const arc_vcc_cb_t* p_cb);

/**
 ****************************************************************************************
 * @brief Initiate discovery of Volume Control Service in peer server device database
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcc_discover(uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Set bonding information related to Volume Control after connection with a peer device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_vcs_info    Pointer to Volume Control Service description structures
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcc_restore_bond_data(uint8_t con_lid, arc_vcc_vcs_t* p_vcs_info);

/**
 ****************************************************************************************
 * @brief Control peer server device's Volume State values
 *
 * @param[in] con_lid       Connection local index
 * @param[in] opcode        Operation code
 * @param[in] volume        Volume
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcc_control(uint8_t con_lid, uint8_t opcode, uint8_t volume);

/**
 ****************************************************************************************
 * @brief Get value for either Volume State or Volume Flags characteristic of a peer server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcc_get(uint8_t con_lid, uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Get Client Characteristic Configuration value for either Volume State or Volume Flags characteristic of a
 * peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcc_get_cfg(uint8_t con_lid, uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Set Client Characteristic Configuration value for either Volume State or Volume Flags characteristic of a
 * peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 * @param[in] enable            Indicate if sending of notifications must be enabled or disabled
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t arc_vcc_set_cfg(uint8_t con_lid, uint8_t char_type, uint8_t enable);

#endif //(GAF_ARC_VCC)

/// @}

#endif // ARC_VCC_H_
