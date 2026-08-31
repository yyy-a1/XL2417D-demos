/**
 ****************************************************************************************
 *
 * @file bap_bc_sink.h
 *
 * @brief Basic Audio Profile - Broadcast Sink - Native API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_SINK_H_
#define BAP_BC_SINK_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SINK Basic Audio Profile - Broadcast Sink - Native API
 * @ingroup BAP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Defines
#include "bap.h"                // Basic Audio Profile Definitions
#include "gap.h"                // GAP Definitions
#include "iap.h"                // IAP Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Basic Audio Profile - Broadcast Sink
enum bap_bc_sink_cmd_codes
{
    /// Enable a Broadcast Group Sink - it creates a corresponding Broadcast group.
    BAP_BC_SINK_ENABLE          = GAF_CODE(BAP, BC_SINK, 0),
    /// Disable a Broadcast Group Sink - it removes Broadcast group and included streams.
    BAP_BC_SINK_DISABLE         = GAF_CODE(BAP, BC_SINK, 1),
    /// Start reception of audio data onto a Broadcast stream.
    BAP_BC_SINK_START_STREAMING = GAF_CODE(BAP, BC_SINK, 2),
    /// Stop reception of audio data onto a Broadcast stream.
    BAP_BC_SINK_STOP_STREAMING  = GAF_CODE(BAP, BC_SINK, 3),
};

/// List of GAF_REQ_IND request indication codes for Basic Audio Profile - Broadcast Sink
enum bap_bc_sink_req_ind_codes
{
    /// Request to enable a Broadcast Group Sink - it creates a corresponding Broadcast group.
    BAP_BC_SINK_ENABLE_RI       = GAF_CODE(BAP, BC_SINK, 0),
    /// Request to disable a Broadcast Group Sink - it removes Broadcast group and included streams.
    BAP_BC_SINK_DISABLE_RI      = GAF_CODE(BAP, BC_SINK, 1),
};

/// List of GAF_IND request indication codes for Basic Audio Profile - Broadcast Sink
enum bap_bc_sink_ind_codes
{
    /// Inform upper layer about status of synchronization with a Broadcast Group
    BAP_BC_SINK_STATUS      = GAF_CODE(BAP, BC_SINK, 0),
};

/// Broadcast group sink state
enum bap_bc_sink_state
{
    /// Broadcast Sink establishment succeed
    BAP_BC_SINK_ESTABLISHED     = 0x00,
    /// Broadcast Sink establishment failed due to LL error
    BAP_BC_SINK_FAILED          = 0x01,
    /// Broadcast Sink establishment canceled
    BAP_BC_SINK_CANCELLED       = 0x02,
    /// Broadcast Sink connection lost
    BAP_BC_SINK_LOST            = 0x03,
    /// Broadcast Sink connection stop due to peer termination
    BAP_BC_SINK_PEER_TERMINATE  = 0x04,
    /// Broadcast Sink connection stop due to upper layer termination
    BAP_BC_SINK_UPPER_TERMINATE = 0x05,
    /// Broadcast Sink connection stop due to an encryption error
    BAP_BC_SINK_MIC_FAILURE     = 0x06,
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a Broadcast sink command has been completed
 *
 *
 * @param[in] cmd_code      Command code (@see enum bap_bc_sink_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 * @param[in] grp_lid       Broadcast group local index
 * @param[in] stream_pos    Stream positing in group BAP_BC_SINK_START_STREAMING and BAP_BC_SINK_STOP_STREAMING commands
 ****************************************************************************************
 */
typedef void (*bap_bc_sink_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t grp_lid, uint8_t stream_pos);

/**
 ****************************************************************************************
 * @brief Inform upper layer about status of synchronization with a Broadcast Group
 *
 * Group local index is removed in case of sync termination (if state != BAP_BC_SINK_ESTABLISHED).
 *
 * @param[in] grp_lid           Broadcast group local index
 * @param[in] state             Broadcast Sink state (@see enum bap_bc_sink_state)
 * @param[in] stream_pos_bf     Stream position bit field in broadcast group to receive
 * @param[in] p_bg_cfg          When sync established, provides information about broadcast group
 ****************************************************************************************
 */
typedef void (*bap_bc_sink_cb_status)(uint8_t grp_lid, uint8_t state, uint32_t stream_pos_bf,
                                      const iap_bg_config_t* p_bg_cfg);

/**
 ****************************************************************************************
 * @brief Callback executed when scan delegator receives request to establish a broadcast sink
 *        @see bap_bc_sink_enable_cfm must be called to accept or reject Broadcast sink establishment
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  src_lid           Delegator Source local index
 * @param[in]  con_lid           Connection Local Identifier of requester
 * @param[in]  stream_pos_bf     Stream position bit field indicating streams to synchronize with.
 *
 ****************************************************************************************
 */
typedef void (*bap_bc_sink_cb_enable_req)(uint8_t grp_lid, uint8_t src_lid, uint8_t con_lid, uint32_t stream_pos_bf);

/**
 ****************************************************************************************
 * @brief Callback executed when scan delegator receives request to terminate a broadcast sink
 *        @see bap_bc_sink_disable_cfm must be called to accept or reject Broadcast sink termination
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  src_lid           Delegator Source local index
 * @param[in]  con_lid           Connection Local Identifier of requester
 *
 ****************************************************************************************
 */
typedef void (*bap_bc_sink_cb_disable_req)(uint8_t grp_lid, uint8_t src_lid, uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Basic Audio Profile - Broadcast Sink role
typedef struct bap_bc_sink_cb
{
    /// Callback function called when a command has been completed
    bap_bc_sink_cb_cmp_evt      cb_cmp_evt;
    /// Callback function called when status of synchronization with a Broadcast Group changed
    bap_bc_sink_cb_status       cb_status;
    /// Callback function called when peer scan assistant requests to establish a broadcast sink
    bap_bc_sink_cb_enable_req   cb_enable_req;
    /// Callback function called when peer scan assistant requests to terminate broadcast sink
    bap_bc_sink_cb_disable_req  cb_disable_req;
} bap_bc_sink_cb_t;

#if (GAF_BAP_BC_SINK)
/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Create a broadcast sync group and synchronize with.
 *        Synchronization with the Periodic Advertising must have been established using @see bap_bc_scan_pa_sync
 *
 *        Broadcast Sync status is provided with @see cb_status callback
 *
 *        TODO: when IAP updated, used cb_cmp_evt to inform when HCI status event received
 *
 * @param[in]  pa_lid            Periodic Advertising local index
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
uint16_t bap_bc_sink_enable(uint8_t pa_lid, uint32_t stream_pos_bf, const gaf_bcast_code_t* p_bcast_code,
                            uint8_t mse, uint16_t timeout, uint8_t* p_grp_lid);

/**
 ****************************************************************************************
 * @brief Stop synchronization with a Broadcast Group or cancel establishment.
 *
 *        TODO: when IAP updated, used cb_cmp_evt to inform that procedure is over (is it needed)
 *
 * @param[in] grp_lid           Broadcast group local index
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_disable(uint8_t grp_lid);

/**
 ****************************************************************************************
 * @brief Stop synchronization with a Broadcast Group or cancel establishment.
 *
 *        Wait for @see cb_cmp_evt before stopping same stream
 *
 * @param[in] grp_lid           Broadcast group local index
 * @param[in] stream_pos        Position of the stream in the group (range 1 to 32)
 * @param[in] p_codec_id        Pointer to Codec ID value
 * @param[in] dp_id             Datapath identifier
 * @param[in] ctl_delay_us      Controller delay in microseconds
 * @param[in] p_cfg             Pointer to Codec Configuration - to be casted as bap_lc3_cfg_t for LC3 codec.
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_start_streaming(uint8_t grp_lid, uint8_t stream_pos, const gaf_codec_id_t* p_codec_id, uint8_t dp_id,
                                     uint32_t ctl_delay_us, const void* p_cfg);

/**
 ****************************************************************************************
 * @brief Stop synchronization with a Broadcast Group or cancel establishment.
 *
 *        Wait for @see cb_cmp_evt before starting same stream
 *
 * @param[in] grp_lid           Broadcast group local index
 * @param[in] stream_pos        Position of the stream in the group (range 1 to 32)
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_stop_streaming(uint8_t grp_lid, uint8_t stream_pos);

#if (GAF_BAP_BC_DELEG)
/**
 ****************************************************************************************
 * @brief This function must be called in response of @see cb_enable_req callback execution to accept or reject
 *        Broadcast sink establishment
 *
 *        Broadcast Sync status is then provided with @see cb_status callback
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  accept            True to accept broadcast sink establishment, False otherwise
 * @param[in]  timeout_s         Timeout duration in seconds for synchronization establishment with the Broadcast Group
 * @param[in]  mse               Maximum number of subevents the controller should use to received data
 *                               payloads in each interval
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_enable_cfm(uint8_t grp_lid, bool accept, uint16_t timeout_s, uint8_t mse);

/**
 ****************************************************************************************
 * @brief This function must be called in response of @see cb_disable_req callback execution to accept or reject
 *        Broadcast sink termination
 *
 * @param[in]  grp_lid           Broadcast group local index
 * @param[in]  accept            True to accept broadcast sink termination, False otherwise
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_sink_disable_cfm(uint8_t grp_lid, bool accept);
#endif // (GAF_BAP_BC_DELEG)
#endif //(GAF_BAP_BC_SINK)

/// @}

#endif // BAP_BC_SINK_H_
