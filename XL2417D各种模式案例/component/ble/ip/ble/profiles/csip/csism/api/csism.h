/**
 ****************************************************************************************
 *
 * @file csism.h
 *
 * @brief Coordinated Set Identification Service Set Member - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef CSISM_H_
#define CSISM_H_

/**
 ****************************************************************************************
 * @addtogroup CSISM Coordinated Set Identification Service Set Member - Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "csis.h"            // Coordinated Set Identification Service Definitions

#if (BLE_CSIS_MEMBER)

#include "co_math.h"         // Common Math Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of CSISM_CMD command codes
enum csism_cmd_codes
{
    CSISM_ADD = 0x0000,
    CSISM_SET_SIRK = 0x0001,
    CSISM_UPDATE_PSRI = 0x0002,
};

/// Actions for which an authorization from upper layer can be required
enum csism_action
{
    /// Client tries to read Set Identity Resolving Key characteristic value
    CSISM_ACTION_READ_SIRK = 0,
    /// Client tries to read Client Characteristic Configuration descriptor for Set Identity
    /// Resolving Key characteristic
    CSISM_ACTION_READ_SIRK_CFG,
    /// Client tries to enable sending of notification for Set Identity Resolving Key
    /// characteristic
    CSISM_ACTION_NTF_EN,
    /// Client tries to disable sending of notification for Set Identity Resolving Key
    /// characteristic
    CSISM_ACTION_NTF_DIS,
};

/// Configuration bit field meaning for CSISM ADD command
enum csism_add_cfg_bf
{
    /// Indicate if sending of notifications is supported or not for Set Identity
    /// Resolving Key characteristic
    CSISM_ADD_CFG_SIRK_NTF_POS = 0,
    CSISM_ADD_CFG_SIRK_NTF_BIT = CO_BIT(CSISM_ADD_CFG_SIRK_NTF_POS),

    /// Indicate if Size characteristic is supported
    CSISM_ADD_CFG_SIZE_POS = 1,
    CSISM_ADD_CFG_SIZE_BIT = CO_BIT(CSISM_ADD_CFG_SIZE_POS),

    /// Indicate if sending of notifications is supported or not for Size characteristic
    CSISM_ADD_CFG_SIZE_NTF_POS = 2,
    CSISM_ADD_CFG_SIZE_NTF_BIT = CO_BIT(CSISM_ADD_CFG_SIZE_NTF_POS),

    /// Indicate if Lock characteristic is supported
    CSISM_ADD_CFG_LOCK_POS = 3,
    CSISM_ADD_CFG_LOCK_BIT = CO_BIT(CSISM_ADD_CFG_LOCK_POS),

    /// Indicate if authorization is required for read of Set Identity Resolving Key
    /// characteristic
    CSISM_ADD_CFG_SIRK_AUTH_POS = 4,
    CSISM_ADD_CFG_SIRK_AUTH_BIT = CO_BIT(CSISM_ADD_CFG_SIRK_AUTH_POS),
};

/// Unlock reason values
enum csism_unlock_reason
{
    /// Lock released due to peer request
    CSISM_UNLOCK_REASON_PEER_REQ = 0,
    /// Lock released due to timeout
    CSISM_UNLOCK_REASON_TIMEOUT,
};

/*
 * TYPES DEFINITION
 ****************************************************************************************
 */

/// Configuration structure
typedef struct csism_cfg
{
    /// Number of Coordinated Sets the device may belongs to
    uint8_t nb_sets;
} csism_cfg_t;

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when lock state for a Coordinated Set has been updated
 *
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] lock          New lock state
 * @param[in] con_lid       Connection local index of connection for which Coordinated Set
 * has been locked or was locked
 * @param[in] reason        Reason why Coordinated Set is not locked anymore
 ****************************************************************************************
 */
typedef void (*csism_cb_lock)(uint8_t set_lid, uint8_t lock, uint8_t con_lid, uint8_t reason);

/**
 ****************************************************************************************
 * @brief Callback function called when lock state for a Coordinated Set has been updated
 *
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] con_lid       Connection local index of connection for which Coordinated Set
 * has been locked or was locked
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
typedef void (*csism_cb_bond_data)(uint8_t set_lid, uint8_t con_lid, uint8_t cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when upper layer authorization is required for handling
 * of a Set Identity Resolving Key characteristic attribute
 *
 * @param[in] set_lid           Coordinated Set local index
 * @param[in] con_lid           Connection local index
 * @param[in] action            Action for which authorization is required
 ****************************************************************************************
 */
typedef void (*csism_cb_auth_req)(uint8_t set_lid, uint8_t con_lid, uint8_t action);

/**
 ****************************************************************************************
 * @brief Callback function called when a command has been completed
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] p_psri        Pointer to generated PSRI value
 ****************************************************************************************
 */
typedef void (*csism_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t set_lid,
                                 csis_psri_t* p_psri);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Coordinated Set Identification Service Set Member
typedef struct csism_cb
{
    /// Callback function called when lock state for a Coordinated Set has been updated
    csism_cb_lock cb_lock;
    /// Callback function called when client configuration for an instance of the Coordinated Set
    /// Identification Service has been updated
    csism_cb_bond_data cb_bond_data;
    /// Callback function called when upper layer authorization is required for handling
    /// of a Set Identity Resolving Key characteristic attribute
    csism_cb_auth_req cb_auth_req;
    /// Callback function called when a command has been completed
    csism_cb_cmp_evt cb_cmp_evt;
} csism_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Add an instance of the Coordinated Set Identification Service
 *
 * @param[in] cfg_bf            Configuration bit field
 * @param[in] size              Number of members in the added Coordinated Set
 * @param[in] rank              Rank
 * @param[in] lock_timeout_s    Lock timeout duration in seconds
 * @param[in] nb_att_rsvd       Number of attributes reserved for the service
 * @param[in] p_sirk            Pointer to SIRK value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t csism_add(uint8_t cfg_bf, uint8_t size, uint8_t rank, uint8_t lock_timeout_s,
                   uint8_t nb_att_rsvd, csis_sirk_t* p_sirk);

/**
 ****************************************************************************************
 * @brief Set bonding information for an instance of the Coordinated Set Information Service
 * after connection with a Set Coordinator device with which a bonded relationship had been
 * established during a previous connection.
 *
 * @param[in] con_lid           Connection local index
 * @param[in] set_lid           Set local index
 * @param[in] cli_cfg_bf        Client configuration bit field
 * @param[in] evt_cfg_bf        Event configuration bit field
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t csism_restore_bond_data(uint8_t con_lid, uint8_t set_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf);

/**
 ****************************************************************************************
 * @brief Update SIRK value for a Coordinated Set
 *
 * @param[in] set_lid           Coordinated Set local index
 * @param[in] p_sirk            Pointer to SIRK value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t csism_set_sirk(uint8_t set_lid, csis_sirk_t* p_sirk);

/**
 ****************************************************************************************
 * @brief Update PRSI value for a Coordinated Set
 *
 * @param[in] set_lid           Coordinated Set local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t csism_update_psri(uint8_t set_lid);

/**
 ****************************************************************************************
 * @brief Update number of devices belonging to a Coordinated Set
 *
 * @param[in] set_lid           Coordinated Set local index
 * @param[in] size              Number of members in the Coordinated Set
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t csism_set_size(uint8_t set_lid, uint8_t size);

/**
 ****************************************************************************************
 * @brief Request upper layer authorization for
 *
 * @param[in] status            Status
 * @param[in] set_lid           Coordinated Set local index
 * @param[in] con_lid           Connection local index
 * @param[in] dont_ask          Indicate if authorization is given for all next accesses to
 *                              Set Identity Resolving Key characteristic (!= 0) or not
 *                              Meaningful only if status does not contain an error
 ****************************************************************************************
 */
void csism_authorization_cfm(uint16_t status, uint8_t set_lid, uint8_t con_lid, uint8_t dont_ask);

/**
 ****************************************************************************************
 * @brief Get start handle of a Coordinated Set Identification Service instance
 *
 * @param[in] set_lid           Coordinated Set local index
 * @param[in] p_shdl            Pointer at which request start handle value will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t csism_get_shdl(uint8_t set_lid, uint16_t* p_shdl);

#endif //(BLE_CSIS_MEMBER)

/// @}

#endif // CSISM_H_
