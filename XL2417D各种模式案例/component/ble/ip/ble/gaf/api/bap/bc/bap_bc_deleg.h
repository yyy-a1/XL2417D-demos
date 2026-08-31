/**
 ****************************************************************************************
 *
 * @file bap_bc_deleg.h
 *
 * @brief Basic Audio Profile - Broadcast Delegator - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_DELEG_H_
#define BAP_BC_DELEG_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_DELEG Basic Audio Profile - Broadcast Delegator
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"            // GAF Defines
#include "bap.h"            // BAP Defines


/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for BAP Broadcast Delegator
enum bap_bc_deleg_cmd_code
{
    /// Start sending of Solicitation Requests so that a Broadcast Assistant may start scanning for
    /// Broadcast Sources on delegator behalf.
    BAP_BC_DELEG_START_SOLICITE    = GAF_CODE(BAP, BC_DELEG, 0),
    /// Stop sending of solicitation requests.
    BAP_BC_DELEG_STOP_SOLICITE     = GAF_CODE(BAP, BC_DELEG, 1),
    /// Ask for Periodic advertising sync establishment
    BAP_BC_DELEG_PA_SYNCHRONIZE    = GAF_CODE(BAP, BC_DELEG, 2),
    /// Ask for Broadcast synchronization establishment
    BAP_BC_DELEG_BIG_SYNCHRONIZE   = GAF_CODE(BAP, BC_DELEG, 4),
};

/// List of GAF_REQ request codes for BAP Broadcast Delegator
enum bap_bc_deleg_req_code
{
    /// Set bonding information related to Broadcast Audio Scan Service after connection with a peer device
    BAP_BC_DELEG_RESTORE_BOND_DATA = GAF_CODE(BAP, BC_DELEG, 0),
    /// Add a broadcast source from upper layer
    BAP_BC_DELEG_SOURCE_ADD        = GAF_CODE(BAP, BC_DELEG, 1),
    /// Update metadata of broadcast source from upper layer
    BAP_BC_DELEG_SOURCE_UPDATE     = GAF_CODE(BAP, BC_DELEG, 2),
    /// Remove broadcast source from upper layer
    BAP_BC_DELEG_SOURCE_REMOVE     = GAF_CODE(BAP, BC_DELEG, 3),
};

/// List of GAF_IND indication codes for BAP Broadcast Delegator
enum bap_bc_deleg_ind_code
{
    /// Inform upper layer that sending of solicitation requests has been stopped.
    BAP_BC_DELEG_SOLICITE_STOPPED  = GAF_CODE(BAP, BC_DELEG, 0),
    /// Inform upper layer about an updated client configuration for Broadcast Audio Scan Service.
    BAP_BC_DELEG_BOND_DATA         = GAF_CODE(BAP, BC_DELEG, 1),
    /// Inform upper layer about broadcast assistant scanning state update
    BAP_BC_DELEG_BOND_REMOTE_SCAN  = GAF_CODE(BAP, BC_DELEG, 2),
};

/// List of GAF_REQ_IND request indication codes for BAP Broadcast Delegator
enum bap_bc_deleg_req_ind_codes
{
    /// Inform upper layer that a Broadcast Scan Assistant device asking to add new Broadcast Source.
    BAP_BC_DELEG_SOURCE_ADD_RI     = GAF_CODE(BAP, BC_DELEG, 0),
    /// Inform upper layer that a Broadcast Scan Assistant device asking to update metadata of a Broadcast Source.
    BAP_BC_DELEG_SOURCE_UPDATE_RI  = GAF_CODE(BAP, BC_DELEG, 1),
    /// Inform upper layer that a Broadcast Scan Assistant device asking to remove a Broadcast Source.
    BAP_BC_DELEG_SOURCE_REMOVE_RI  = GAF_CODE(BAP, BC_DELEG, 2),
};

/// Solicitation stop reason
enum bap_bc_deleg_reason
{
    /// Connection established with a broadcast assistant
    BAP_BC_DELEG_ESTABLISHED     = 0x00,
    /// Broadcast assistant solicitation stops due to timeout
    BAP_BC_DELEG_UPPER_TERMINATE = 0x01,
    /// Broadcast assistant solicitation request timeout.
    BAP_BC_DELEG_TIMEOUT         = 0x02,
};

/// Broadcast assistant device scan state
enum bap_bc_deleg_scan_state
{
    /// Broadcast assistant device has started to scan on behalf of device
    BAP_BC_DELEG_SCAN_STARTED     = 0x00,
    /// Broadcast assistant device has stopped to scan on behalf of device
    BAP_BC_DELEG_SCAN_STOPPED     = 0x01,
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when a command execution completes
 *
 * @param[in] cmd_code      Command code (@see enum bap_bc_deleg_cmd_code)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 * @param[in] src_lid       Source local index
 *                          (valid only for BAP_BC_DELEG_PA_SYNCHRONIZE and BAP_BC_DELEG_BIG_SYNCHRONIZE)
 ****************************************************************************************
 */
typedef void (*bap_bc_deleg_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t src_lid);

/**
 ****************************************************************************************
 * @brief Callback function called when broadcast assitant solicitation requests has been stopped.
 *
 * @param[in] reason        Reason why sending of solicitation request has been stopped (@see enum bap_bc_deleg_reason)
 ****************************************************************************************
 */
typedef void (*bap_bc_deleg_cb_solicite_stopped)(uint16_t reason);

/**
 ****************************************************************************************
 * @brief Callback function called when client configuration for Broadcast Audio Scan Service has been updated
 *
 * @param[in] con_lid       Connection local index
 * @param[in] cfg_bf        Client configuration bit field
 ****************************************************************************************
 */
typedef void (*bap_bc_deleg_cb_bond_data)(uint8_t con_lid, uint16_t cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when Broadcast Assistant device updates its scanning status
 *
 * @param[in] con_lid       Connection local index
 * @param[in] state         Broadcast Assistant device scan state (@see enum bap_bc_deleg_scan_state)
 ****************************************************************************************
 */
typedef void (*bap_bc_deleg_cb_remote_scan)(uint8_t con_lid, uint8_t state);

/**
 ****************************************************************************************
 * @brief Callback function called when a broadcast source is asking to be added by a broadcast assistant
 *
 * @param[in] src_lid           Source local index
 * @param[in] con_lid           Connection local index
 * @param[in] p_addr            Pointer to periodic advertising address
 * @param[in] p_metadata        Pointer to metadata in LTV format
 ****************************************************************************************
 */
typedef void (*bap_bc_deleg_cb_source_add_req)(uint8_t src_lid, uint8_t con_lid, const gap_per_adv_bdaddr_t* p_addr,
                                               const gaf_ltv_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Callback function called when a broadcast assistant asking for broadcast source metadata update
 *
 * @param[in] src_lid           Source local index
 * @param[in] con_lid           Connection local index
 * @param[in] p_metadata        Pointer to metadata in LTV format
 ****************************************************************************************
 */
typedef void (*bap_bc_deleg_cb_source_update_req)(uint8_t src_lid, uint8_t con_lid, const gaf_ltv_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Callback function called when a broadcast assistant asking for broadcast source removal
 *
 * @param[in] src_lid       Source local index
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
typedef void (*bap_bc_deleg_cb_source_remove_req)(uint8_t src_lid, uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Broadcast Audio Scan Service Server
typedef struct bap_bc_deleg_cb
{
    /// Callback function called when a command execution completes
    bap_bc_deleg_cb_cmp_evt             cb_cmp_evt;
    /// Callback function called when broadcast assitant solicitation requests has been stopped.
    bap_bc_deleg_cb_solicite_stopped    cb_solicite_stopped;
    /// Callback function called when client configuration for Broadcast Audio Scan Service has been updated
    bap_bc_deleg_cb_bond_data           cb_bond_data;
    /// Callback function called when Broadcast Assistant device updates its scanning status
    bap_bc_deleg_cb_remote_scan         cb_remote_scan;
    /// Callback function called when a broadcast source is asking to be added by a broadcast assistant
    bap_bc_deleg_cb_source_add_req      cb_source_add_req;
    /// Callback function called when a broadcast assistant asking for broadcast source metadata update
    bap_bc_deleg_cb_source_update_req   cb_source_update_req;
    /// Callback function called when a broadcast assistant asking for broadcast source removal
    bap_bc_deleg_cb_source_remove_req   cb_source_remove_req;
} bap_bc_deleg_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_BAP_BC_DELEG)

/**
 ****************************************************************************************
 * @brief Set bonding information related to Broadcast Audio Scan Service after connection with a peer device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cfg_bf            Configuration bit field (1 bit per broadcast source)
 * @param[in] evt_bf            Event bit field (1 bit per broadcast source) to notify
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_restore_bond_data(uint8_t con_lid, uint8_t cfg_bf, uint8_t evt_bf);

/**
 ****************************************************************************************
 * @brief Add a Broadcast Source
 *
 * @param[in]  p_addr      Pointer to periodic advertising address
 * @param[in]  p_metadata  Pointer to metadata in LTV format
 * @param[out] p_src_lid   Pointer at which allocated Source local index will be returned
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_source_add(const gap_per_adv_bdaddr_t* p_addr, const gaf_ltv_t* p_metadata, uint8_t* p_src_lid);

/**
 ****************************************************************************************
 * @brief Update Broadcast Source metadata
 *
 * @param[in] src_lid       Source local index
 * @param[in] p_metadata    Pointer to metadata in LTV format
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_source_update(uint8_t src_lid, const gaf_ltv_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Remove a Broadcast Source
 *
 * @param[in] src_lid       Source local index
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_source_remove(uint8_t src_lid);

/**
 ****************************************************************************************
 * @brief Start sending of Solicitation Requests so that a Broadcast Assistant may start scanning for
 *        Broadcast Sources on delegator behalf.
 *
 *        When a connection is established or requests timeout, @see cb_solicite_stopped is called
 *
 * @param[in] timeout_s           Timeout duration in seconds
 *                                0 means that sending of Solicitation Requests will last until stopped by the upper layer
 * @param[in] context_bf          Available audio contexts bit field
 * @param[in] p_adv_param         Pointer to Advertising parameters
 * @param[in] p_adv_data          Pointer to additional advertising data
 *
 * @return Function execution status code. (@see enum gaf_err)
           if function returns GAF_ERR_NO_ERROR, wait for @see cb_cmp_evt execution
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_start_solicite(uint16_t timeout_s, uint32_t context_bf, const bap_bc_adv_param_t* p_adv_param,
                                     const gaf_ltv_t* p_adv_data);

/**
 ****************************************************************************************
 * @brief Stop sending of Solicitation Requests
 *
 *        When solicitations stops, @see cb_solicite_stopped is called
 *
 *
 * @return Function execution status code. (@see enum gaf_err)
           if function returns GAF_ERR_NO_ERROR, wait for @see cb_cmp_evt execution
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_stop_solicite(void);

/**
 ****************************************************************************************
 * @brief Ask for a periodic advertising sync establishment
 *
 *        Establishment status of periodic advertising sync is provided by bap_bc_scan module.
 *
 * @param[in] src_lid           Source local index
 * @param[in] skip              Number of periodic advertising that can be skipped after a successful receive.
 *                              Maximum authorized value is 499
 * @param[in] report_filter_bf  Bit field of filtered report types - The reception of BIGInfo is forced to enable
 *                              (@see enum bap_bc_scan_report_filter_bf)
 * @param[in] sync_to           Synchronization timeout for the periodic advertising
 *                              (in unit of 10ms between 100ms and 163.84s)
 * @param[in] timeout_s         Sync establishment timeout in seconds
 *
 * @return Function execution status code. (@see enum gaf_err)
           if function returns GAF_ERR_NO_ERROR, wait for @see cb_cmp_evt execution
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_pa_synchronize(uint8_t src_lid, uint16_t skip, uint8_t report_filter_bf, uint16_t sync_to,
                                     uint16_t timeout_s);

/**
 ****************************************************************************************
 * @brief Ask for broadcast sink establishment
 *
 *        Establishment status of broadcast sink is provided by bap_bc_sink module.
 *        @note If BIG is encrypted and broadcast code not provided (unknown at application level),
 *              it must have been provided by a broadcast assistant
 *
 * @param[in] src_lid           Source local index
 * @param[in] stream_pos_bf     Stream position bit field indicating streams to synchronize with.
 * @param[in] p_bcast_code      Pointer to broadcast code, NULL if not encrypted
 * @param[in] mse               Maximum number of subevents the controller should use to received data
 *                              payloads in each interval
 * @param[in] timeout           Timeout duration (10ms unit) before considering synchronization lost
 *                              (Range 100 ms to 163.84 s).
 *
 * @return Function execution status code. (@see enum gaf_err)
           if function returns GAF_ERR_NO_ERROR, wait for @see cb_cmp_evt execution
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_big_synchronize(uint8_t src_lid, uint32_t stream_pos_bf, const gaf_bcast_code_t* p_bcast_code,
                                      uint8_t mse, uint16_t timeout);

/**
 ****************************************************************************************
 * @brief Confirm addition of a new Broadcast Source
 *
 * @param[in] src_lid               Source local index
 * @param[in] con_lid               Connection local index
 * @param[in] accept                True to accept new broadcast source, False to reject
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_source_add_cfm(uint8_t src_lid, uint8_t con_lid, bool accept);

/**
 ****************************************************************************************
 * @brief Confirm update of Broadcast Source metadata
 *
 * @param[in] src_lid               Source local index
 * @param[in] con_lid               Connection local index
 * @param[in] accept                True to accept metadata update, False to reject
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_source_update_cfm(uint8_t src_lid, uint8_t con_lid, bool accept);

/**
 ****************************************************************************************
 * @brief Confirm removal of a Broadcast Source
 *
 * @param[in] src_lid               Source local index
 * @param[in] con_lid               Connection local index
 * @param[in] accept                True to accept broadcast source removal, False to reject
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_deleg_source_remove_cfm(uint8_t src_lid, uint8_t con_lid, bool accept);

#endif //(GAF_BAP_BC_DELEG)

/// @}

#endif // BAP_BC_DELEG_H_
