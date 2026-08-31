/**
 ****************************************************************************************
 *
 * @file capc.h
 *
 * @brief Common Audio Profile - Client - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef CAPC_H_
#define CAPC_H_

/**
 ****************************************************************************************
 * @addtogroup CAPC Common Audio Profile - Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "cap.h"                // Common Audio Profile Definitions
#include "prf_types.h"          // Profile common types

#if (GAF_CAPC)

#include "gaf.h"                // Generic Audio Framework Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Common Audio Profile Client
enum capc_cmd_codes
{
    CAPC_DISCOVER = GAF_CODE(CAP, CAPC, 0),
};

/// List of GAF_REQ request codes for Common Audio Profile - Client
enum capc_msg_req_codes
{
    CAPC_CONFIGURE = GAF_CODE(CAP, CAPC, 0),
    CAPC_RESTORE_BOND_DATA = GAF_CODE(CAP, CAPC, 1),
};

/// List of GAF_IND indication codes for Common Audio Profile - Client
enum capc_msg_ind_codes
{
    CAPC_BOND_DATA = GAF_CODE(CAP, CAPC, 0),
    CAPC_SVC_CHANGED = GAF_CODE(CAP, CAPC, 1),
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a CAPC command has been completed
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] con_lid       Local index
 ****************************************************************************************
 */
typedef void (*capc_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Callback function called when Common Audio Service has been discovered
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_svc_info    Pointer to Common Audio Service information
 * @param[in] csis_shdl     Start handle of included Coordinated Set Identification Service
 * @param[in] csis_ehdl     End handle of included Coordinated Set Identification Service
 ****************************************************************************************
 */
typedef void (*capc_cb_bond_data)(uint8_t con_lid, prf_svc_t* p_svc_info,
                                  uint16_t csis_shdl, uint16_t csis_ehdl);

/**
 ****************************************************************************************
 * @brief Callback function called when a service changed indication has been received from a Server device
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
typedef void (*capc_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Common Audio Profile - Client role
typedef struct capc_cb
{
    /// Callback function called when a command has been completed
    capc_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when Common Audio Service has been discovered
    capc_cb_bond_data cb_bond_data;
    /// Callback function called when a service changed indication has been received from a Server device
    capc_cb_svc_changed cb_svc_changed;
} capc_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure use of Common Audio Profile block as Client
 *
 * @param[in] p_cb      Pointer to set of callback functions for communication with upper
 * layer
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t capc_configure(const capc_cb_t* p_cb);

/**
 ****************************************************************************************
 * @brief Enable use of Common Audio Profile as Client as discover Common Audio Service in
 * a Server device database
 *
 * @param[in] con_lid           Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t capc_discover(uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Enable use of Common Audio Profile as Client when discovery has already been performed
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_svc_info        Pointer to service information
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t capc_restore_bond_data(uint8_t con_lid, prf_svc_t* p_svc_info);

#endif //(GAF_CAPC)

/// @}

#endif // CAPC_H_
