/**
 ****************************************************************************************
 *
 * @file bap_bc_bass_int.h
 *
 * @brief Basic Audio Profile - Internals
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_INT_H_
#define BAP_BC_INT_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC Basic Audio Profile - Internals
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap.h"            // Basic Audio Profile Definitions
#include "gaf_inc.h"        // Generic Audio Framework Included Definitions
#if (GAF_BAP_BC_SCAN)
#include "bap_bc_scan.h"    // Scan definitions
#endif // (GAF_BAP_BC_SCAN)
/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

#if (GAF_BAP_BC_SCAN)
/**
 ****************************************************************************************
 * @brief Internal callback function called each time a Broadcast scan command has been completed
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] cmd_code      Command code (@see enum bap_bc_scan_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_int_cb_cmp_evt)(uint8_t pa_lid, uint8_t src_lid, uint16_t cmd_code, uint16_t status);

/**
 ****************************************************************************************
 * @brief Internal callback function called when periodic sync has been established
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] p_adv_addr    Pointer to periodic advertising address information
 * @param[in] serv_data     Only valid for a Periodic Advertising Sync Transfer, else ignore
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_int_cb_pa_established)(uint8_t pa_lid, uint8_t src_lid, const gap_per_adv_bdaddr_t* p_adv_addr,
                                              uint16_t serv_data);

/**
 ****************************************************************************************
 * @brief Internal callback function called as result of @see bap_bc_scan_pa_terminate function or if
 *        the periodic sync establishment is canceled or periodic sync is lost
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_int_cb_pa_terminated)(uint8_t pa_lid, uint8_t src_lid, uint16_t reason);

/**
 ****************************************************************************************
 * @brief Internal callback function called when a BIG Info report is received
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] p_report      Pointer to structure that contains Big Info data
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_int_cb_big_info_report)(uint8_t pa_lid, uint8_t src_lid, const gap_big_info_t* p_report);

/// Set of callback functions for internal communication with Broadcast Assistant or Delegator module
typedef struct bap_bc_scan_int_cb
{
    /// Callback function called when a command has been completed
    bap_bc_scan_int_cb_cmp_evt         cb_cmp_evt;

    /// Callback function called when a Periodic Advertising Sync is established
    bap_bc_scan_int_cb_pa_established  cb_pa_established;
    /// Callback function called when a Periodic Advertising Sync is lost, canceled or terminated
    bap_bc_scan_int_cb_pa_terminated   cb_pa_terminated;
    /// Callback function called when a BIG Info report is received
    bap_bc_scan_int_cb_big_info_report cb_big_info_report;
} bap_bc_scan_int_cb_t;
#endif // (GAF_BAP_BC_SCAN)


#if (GAF_BAP_BC_SINK && GAF_BAP_BC_DELEG)
/**
 ****************************************************************************************
 * @brief Callback function called each time a Broadcast sink command has been completed
 *
 * @param[in] grp_lid       Broadcast group local index
 * @param[in] src_lid       Source Local identifier
 * @param[in] cmd_code      Command code (@see enum bap_bc_sink_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 ****************************************************************************************
 */
typedef void (*bap_bc_sink_int_cb_cmp_evt)(uint8_t grp_lid, uint8_t src_lid, uint16_t cmd_code, uint16_t status);

/**
 ****************************************************************************************
 * @brief Inform upper layer about status of synchronization with a Broadcast Group
 *
 * @param[in] grp_lid           Broadcast group local index
 * @param[in] src_lid           Source Local identifier
 * @param[in] state        Broadcast Sink state (@see enum bap_bc_sink_state)
 * @param[in] stream_pos_bf     Stream position bit field in broadcast group to receive
 ****************************************************************************************
 */
typedef void (*bap_bc_sink_int_cb_status)(uint8_t grp_lid, uint8_t src_lid, uint8_t state, uint32_t stream_pos_bf);


/**
 ****************************************************************************************
 * @brief Get information about how to establish BIG Sink:
 *           - Periodic ADV sync local identifier
 *           - If encrypted, value of broadcast code
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  src_lid           Source Local identifier
 * @param[out] p_pa_lid          Pointer to periodic adv sync local identifier
 * @param[out] pp_bcast_code     Pointer to broadcast code information, returns NULL if not encrypted
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
typedef uint16_t (*bap_bc_sink_int_cb_info_get)(uint8_t grp_lid, uint8_t src_lid, uint8_t* p_pa_lid,
                                                 const gaf_bcast_code_t** pp_bcast_code);


/// Set of callback functions for internal communication with Broadcast Delegator module
typedef struct bap_bc_sink_int_cb
{
    /// Callback function called when a command has been completed
    bap_bc_sink_int_cb_cmp_evt  cb_cmp_evt;
    /// Callback function called when status of synchronization with a Broadcast Group changed
    bap_bc_sink_int_cb_status   cb_status;
    /// Callback used to get get information about how to establish BIG Sink
    bap_bc_sink_int_cb_info_get cb_info_get;
} bap_bc_sink_int_cb_t;
#endif // (GAF_BAP_BC_SCAN && GAF_BAP_BC_DELEG)

/*
 * MACROS
 ****************************************************************************************
 */

/*
 * GLOBAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/*
 * FUNCTIONS DECLARATIONS
 ****************************************************************************************
 */

#if(GAF_BAP_BC_DELEG)
/**
 ****************************************************************************************
 * @brief Retrieve Broadcast Delegator scan interface
 *
 * @return Scan callback interface (shall not be NULL)
 ****************************************************************************************
 */
const bap_bc_scan_int_cb_t* bap_bc_deleg_scan_itf_get(void);


/**
 ****************************************************************************************
 * @brief Establish a Periodic Adv Sync initiated by delegator
 *
 * @param[in]  src_lid            Source local identifier in delegator
 * @param[in]  p_adv_addr         Pointer to periodic advertising address information
 * @param[in]  skip               Number of periodic advertising that can be skipped after a successful receive.
 *                                Maximum authorized value is 499
 * @param[in]  report_filter_bf   Bit field of filtered report types - The reception of BIGInfo is forced to enable
 *                                (@see enum bap_bc_scan_report_filter_bf)
 * @param[in]  sync_to            Synchronization timeout for the periodic advertising
 *                                (in unit of 10ms between 100ms and 163.84s)
 * @param[in]  timeout_s          Sync establishment timeout in seconds
 * @param[out] p_pa_lid           Pointer to allocated periodic advertising sync local identifier
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_synchronize_from_deleg(uint8_t src_lid, const gap_per_adv_bdaddr_t* p_adv_addr,
                                        uint16_t skip, uint8_t report_filter_bf, uint16_t sync_to, uint16_t timeout_s,
                                        uint8_t* p_pa_lid);


/**
 ****************************************************************************************
 * @brief Establish a Periodic Adv Sync initiated by delegator
 *        Upper layer application will be inform about establishment to accept or reject it.
 *
 * @param[in]  src_lid            Source local identifier in delegator
 * @param[in]  con_lid            Connection local identifier that requests the sync establishment
 * @param[in]  p_adv_addr         Pointer to periodic advertising address information
 * @param[in]  past               True if sync transfer is expected, False otherwise
 *
 * @param[out] p_pa_lid           Pointer to allocated periodic advertising sync local identifier
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_synchronize_req_from_deleg(uint8_t src_lid, uint8_t con_lid, const gap_per_adv_bdaddr_t* p_adv_addr,
                                            bool past, uint8_t* p_pa_lid);

/**
 ****************************************************************************************
 * @brief Terminate a Periodic Adv Sync initiated by delegator
 *        Upper layer application will be inform about termination to accept or reject it.
 *
 * @param[in] pa_lid            Periodic Advertising local index
 * @param[in] src_lid           Source local identifier in delegator
 * @param[in] con_lid           Connection local identifier that requests the sync terminate
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_terminate_req_from_deleg(uint8_t pa_lid, uint8_t src_lid, uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Retrieve Broadcast delegator sink interface
 *
 * @return SINK callback interface (shall not be NULL)
 ****************************************************************************************
 */
const bap_bc_sink_int_cb_t* bap_bc_deleg_sink_itf_get(void);


/**
 ****************************************************************************************
 * @brief  Establish a BIG Sink initiated by application through delegator
 *
 * @param[in]  pa_lid            Periodic Advertising local index
 * @param[in]  src_lid           Source local identifier in delegator
 * @param[in]  stream_pos_bf     Stream position bit field indicating streams to synchronize with.
 * @param[in]  p_bcast_code      Pointer to broadcast code, NULL if not encrypted
 * @param[in]  mse               Maximum number of subevents the controller should use to received data
 *                               payloads in each interval
 * @param[in]  timeout           Timeout duration (10ms unit) before considering synchronization lost
 *                               (Range 100 ms to 163.84 s).
 * @param[out] p_grp_lid         Pointer at which allocated Group local index is returned
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_enable_from_deleg(uint8_t pa_lid, uint8_t src_lid, uint32_t stream_pos_bf,
                                       const gaf_bcast_code_t* p_bcast_code, uint8_t mse, uint16_t timeout,
                                       uint8_t* p_grp_lid);

/**
 ****************************************************************************************
 * @brief Establish a BIG Sink initiated by delegator
 *        Upper layer application will be inform about establishment to accept or reject it.
 *        and provide Sink parameters
 *
 * @param[in]  src_lid           Source local identifier in delegator
 * @param[in]  con_lid           Connection local identifier that requests the sync terminate
 * @param[in]  stream_pos_bf     Stream position bit field indicating streams to synchronize with.
 * @param[out] p_grp_lid         Pointer at which allocated Group local index is returned
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_enable_req_from_deleg(uint8_t src_lid, uint8_t con_lid, uint32_t stream_pos_bf, uint8_t* p_grp_lid);

/**
 ****************************************************************************************
 * @brief Terminate a BIG Sink initiated by delegator
 *        Upper layer application will be inform about termination to accept or reject it.
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  src_lid           Source local identifier in delegator
 * @param[in]  con_lid           Connection local identifier that requests the sync terminate
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_disable_req_from_deleg(uint8_t grp_lid, uint8_t src_lid, uint8_t con_lid);
#endif // (GAF_BAP_BC_DELEG)

#if(GAF_BAP_BC_ASSIST)
/**
 ****************************************************************************************
 * @brief Retrieve Broadcast Assistant scan interface
 *
 * @return Scan callback interface (shall not be NULL)
 ****************************************************************************************
 */
const bap_bc_scan_int_cb_t* bap_bc_assist_scan_itf_get(void);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_synchronize_from_assist(const gap_per_adv_bdaddr_t* p_adv_addr, uint8_t* p_pa_lid);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_terminate_from_assist(uint8_t pa_lid);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
bool bap_bc_scan_pa_is_synced(const gap_per_adv_bdaddr_t* p_adv_addr, uint8_t* p_pa_lid);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
bool bap_bc_src_is_local(gap_per_adv_bdaddr_t* p_src_addr, uint8_t* p_pa_lid);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_bc_src_get_grp_addr(uint8_t grp_lid, uint8_t** pp_addr, uint8_t* p_addr_type, uint8_t* p_adv_sid);
#endif // (GAF_BAP_BC_ASSIST)

/// @}

#endif // BAP_BC_INT_H_
