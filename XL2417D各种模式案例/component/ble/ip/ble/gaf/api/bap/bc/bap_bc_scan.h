/**
 ****************************************************************************************
 *
 * @file bap_bc_scan.h
 *
 * @brief Basic Audio Profile - Broadcast Scan - Native API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_SCAN_H_
#define BAP_BC_SCAN_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SCAN Basic Audio Profile - Broadcast Scan - Native API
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

/// List of GAF_CMD command codes for Basic Audio Profile - Broadcast Scan
enum bap_bc_scan_cmd_codes
{
    /// Start seeking for Broadcast Audio Announcements sent by Broadcast Source devices.
    BAP_BC_SCAN_START              = GAF_CODE(BAP, BC_SCAN, 0),
    /// Stop all Scan procedures currently in progress.
    BAP_BC_SCAN_STOP               = GAF_CODE(BAP, BC_SCAN, 1),
    /// Establish a periodic sync using Scanning
    BAP_BC_SCAN_PA_SYNCHRONIZE     = GAF_CODE(BAP, BC_SCAN, 2),
    /// Establish a periodic sync using connection
    BAP_BC_SCAN_PA_SYNCHRONIZE_CON = GAF_CODE(BAP, BC_SCAN, 3),
    /// Transfer information about synchronization with a Periodic Advertising
    BAP_BC_SCAN_PA_TRANSFER        = GAF_CODE(BAP, BC_SCAN, 4),
};

/// List of GAF_REQ request codes for Basic Audio Profile - Broadcast Scan
enum bap_bc_scan_req_codes
{
    /// Set scan parameters to be used for all scan procedures
    BAP_BC_SCAN_SET_PARAMS     = GAF_CODE(BAP, BC_SCAN, 0),
    /// Terminate or cancel establishment of a periodic advertising sync activity
    BAP_BC_SCAN_PA_TERMINATE   = GAF_CODE(BAP, BC_SCAN, 1),
    /// Control reception or not of periodic advertising reports
    BAP_BC_SCAN_PA_REPORT_CTRL = GAF_CODE(BAP, BC_SCAN, 2),
};

/// List of GAF_IND indication codes for Basic Audio Profile - Broadcast Scan
enum bap_bc_scan_ind_codes
{
    /// Inform upper layer that discovery of Broadcast Source devices has been stopped due to a timeout.
    BAP_BC_SCAN_TIMEOUT         = GAF_CODE(BAP, BC_SCAN, 0),
    /// Inform upper layer that a Broadcast Source device has been discovered.
    BAP_BC_SCAN_REPORT          = GAF_CODE(BAP, BC_SCAN, 1),
    /// Inform upper layer that a periodic advertising sync has been established
    BAP_BC_SCAN_PA_ESTABLISHED  = GAF_CODE(BAP, BC_SCAN, 2),
    /// Inform upper layer that a periodic advertising sync has been terminated, lost or establishment has been aborted
    BAP_BC_SCAN_PA_TERMINATED   = GAF_CODE(BAP, BC_SCAN, 3),
    /// Inform upper layer that a periodic advertising report has been received
    BAP_BC_SCAN_PA_REPORT       = GAF_CODE(BAP, BC_SCAN, 4),
    /// Inform upper layer that a BIG Info advertising report has been received
    BAP_BC_SCAN_BIG_INFO_REPORT = GAF_CODE(BAP, BC_SCAN, 5),

    /// Inform upper layer about Broadcast group info in basic audio announcement advertising data
    BAP_BC_SCAN_GROUP_REPORT    = GAF_CODE(BAP, BC_SCAN, 6),
    /// Inform upper layer about Broadcast sub-group info in basic audio announcement advertising data
    BAP_BC_SCAN_SUBGROUP_REPORT = GAF_CODE(BAP, BC_SCAN, 7),
    /// Inform upper layer about Broadcast stream info in basic audio announcement advertising data
    BAP_BC_SCAN_STREAM_REPORT   = GAF_CODE(BAP, BC_SCAN, 8),
};

/// List of GAF_REQ_IND request indication codes for Basic Audio Profile - Broadcast Scan
enum bap_bc_scan_req_ind_codes
{
    /// Scan delegator receives request to establish a periodic advertising sync
    BAP_BC_SCAN_PA_SYNCHRONIZE_RI      = GAF_CODE(BAP, BC_SCAN, 0),
    /// Scan delegator receives request to terminate a periodic advertising sync
    BAP_BC_SCAN_PA_TERMINATE_RI = GAF_CODE(BAP, BC_SCAN, 1),
};

/// Bit Field of periodic advertising information that is supposed to be report by scan module
/// Filtering level to report information about basic audio announcement present in periodic advertising report
enum bap_bc_scan_report_filter_bf
{
    /// Report Periodic advertising data (in raw format)
    BAP_BC_SCAN_REPORT_PER_ADV_DATA_BIT     = 0x01,
    BAP_BC_SCAN_REPORT_PER_ADV_DATA_POS     = 0,
    /// Report BIG Info present in ACAD data of a periodic advertising report
    BAP_BC_SCAN_REPORT_BIG_INFO_BIT         = 0x02,
    BAP_BC_SCAN_REPORT_BIG_INFO_POS         = 1,
    /// Report Broadcast Group information of basic audio announcement present in periodic advertising report
    BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_1_BIT   = 0x04,
    BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_1_POS   = 2,
    /// Report Broadcast SubGroups information of basic audio announcement present in periodic advertising report
    BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_2_BIT   = 0x08,
    BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_2_POS   = 3,
    /// Report Broadcast Stream information of basic audio announcement present in periodic advertising report
    BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_3_BIT   = 0x10,
    BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_3_POS   = 4,
};

/*
 * TYPES DEFINITION
 ****************************************************************************************
 */

/// Scan Parameters structure
typedef struct bap_bc_scan_param
{
    /// Scan configuration bit field (see TODO)
    uint8_t  cfg_bf;
    /// Scan interval for LE 1M PHY in multiple of 0.625ms - Must be higher than 2.5ms
    uint16_t intv_1m_slot;
    /// Scan interval for LE Codec PHY in multiple of 0.625ms - Must be higher than 2.5ms
    uint16_t intv_coded_slot;
    /// Scan window for LE 1M PHY in multiple of 0.625ms - Must be higher than 2.5ms
    uint16_t wd_1m_slot;
    /// Scan window for LE Codec PHY in multiple of 0.625ms - Must be higher than 2.5ms
    uint16_t wd_coded_slot;
} bap_bc_scan_param_t;

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */
/**
 ****************************************************************************************
 * @brief Callback function called each time a Broadcast scan command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum bap_bc_scan_cmd_codes)
 * @param[in] status        Status of command execution (@see enum gaf_err)
 * @param[in] pa_lid        Periodic Advertising local index
 *                          meaningful only for periodic advertising sync command,
 *                          equals to GAF_INVALID_LID otherwise
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t pa_lid);

/**
 ****************************************************************************************
 * @brief Callback function called when scan has timeout
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_timeout)(void);

/**
 ****************************************************************************************
 * @brief Callback function called when a Broadcast Source device has been discovered.
 *
 * @param[in] p_addr    Pointer to address that report event
 * @param[in] adv_sid   Advertising SID
 * @param[in] length    Length of complete advertising data
 * @param[in] p_data    Pointer to complete advertising data containing the complete Broadcast Audio Announcement
 *
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_found)(const gap_bdaddr_t* p_addr, uint8_t adv_sid,
                                     uint8_t length, const uint8_t* p_data);


/**
 ****************************************************************************************
 * @brief Callback function called when periodic sync has been established
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] p_adv_addr    Pointer to periodic advertising address information
 * @param[in] serv_data     Only valid for a Periodic Advertising Sync Transfer, else ignore
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_pa_established)(uint8_t pa_lid, const gap_per_adv_bdaddr_t* p_adv_addr, uint16_t serv_data);

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see bap_bc_scan_pa_terminate function or if
 *        the periodic sync establishment is canceled or periodic sync is lost
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_pa_terminated)(uint8_t pa_lid, uint16_t reason);

/**
 ****************************************************************************************
 * @brief Callback function called when a periodic advertising report is received *
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] length        Length of advertising data
 * @param[in] p_data        Pointer to complete periodic advertising report
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_pa_report)(uint8_t pa_lid, uint8_t length, const uint8_t* p_data);

/**
 ****************************************************************************************
 * @brief Callback function called when a BIG Info report is received
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] p_report      Pointer to structure that contains Big Info data
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_big_info_report)(uint8_t pa_lid, const gap_big_info_t* p_report);

/**
 ****************************************************************************************
 * @brief Callback function called when an advertising report is received with audio announcement
 *        It provides information about Broadcast Group
 *
 * @note Triggered when audio announcement filtering level 1 is set (@ see enum bap_bc_scan_report_filter_bf)
 *
 * @param[in] pa_lid            Periodic Advertising local index
 * @param[in] nb_subgroups      Number of subgroups in the Broadcast Group
 * @param[in] nb_streams        Total number of streams in the Broadcast Group
 * @param[in] pres_delay_us     Presentation delay in microseconds
 * @param[in] p_codec_id        Pointer to codec identifier
 * @param[in] p_cfg             Pointer to group codec configuration in LTV format, NULL if no codec configuration
 * @param[in] p_metadata        Pointer to group metadata in LTV format, NULL if no metadata
 *
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_group_report)(uint8_t pa_lid, uint8_t nb_subgroups, uint8_t nb_streams,
                                            uint32_t pres_delay_us, const gaf_codec_id_t* p_codec_id,
                                            const gaf_ltv_t* p_cfg, const gaf_ltv_t* p_metadata);


/**
 ****************************************************************************************
 * @brief Callback function called when an advertising report is received with audio announcement
 *        It provides information about Broadcast Sub-Group
 *
 * @note Triggered when audio announcement filtering level 2 is set (@ see enum bap_bc_scan_report_filter_bf)
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] sgrp_id       Subgroup identifier
 * @param[in] stream_pos_bf Stream position index bit field indicating for which streams are part of the subgroup
 * @param[in] p_codec_id    Pointer to codec identifier if codec group surcharged, NULL otherwise
 * @param[in] p_cfg         Pointer to subgroup codec configuration in LTV format, NULL if no codec configuration
 * @param[in] p_metadata    Pointer to subgroup metadata, NULL if no metadata

 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_subgroup_report)(uint8_t pa_lid, uint8_t sgrp_id, uint32_t stream_pos_bf,
                                               const gaf_codec_id_t* p_codec_id, const gaf_ltv_t* p_cfg,
                                               const gaf_ltv_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Callback function called when an advertising report is received with audio announcement
 *        It provides information about Broadcast Streams
 *
 * @note Triggered when audio announcement filtering level 3 is set (@ see enum bap_bc_scan_report_filter_bf)
 *
 * @param[in] pa_lid        Periodic Advertising local index
 * @param[in] stream_pos    Stream position in group
 * @param[in] p_cfg         Pointer to stream codec configuration in LTV format, NULL if no codec configuration
 *
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_stream_report)(uint8_t pa_lid, uint8_t stream_pos, const gaf_ltv_t* p_cfg);

/**
 ****************************************************************************************
 * @brief Callback executed when scan delegator receives request to establish a periodic advertising sync
 *        @see bap_bc_scan_pa_synchronize_cfm must be called to accept or reject request
 *
 * @param[in]  pa_lid        Periodic Advertising local index
 * @param[in]  src_lid       Source local index
 * @param[in]  con_lid       Connection Local Identifier of requester
 * @param[in]  p_adv_addr    Pointer to targeted periodic advertiser
 *
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_pa_sync_req)(uint8_t pa_lid, uint8_t src_lid, uint8_t con_lid,
                                           const gap_per_adv_bdaddr_t* p_adv_addr);

/**
 ****************************************************************************************
 * @brief Callback executed when scan delegator receives request to terminate a periodic advertising sync
 *        @see bap_bc_scan_pa_terminate_cfm must be called to accept or reject request
 *
 * @param[in]  pa_lid        Periodic Advertising local index
 * @param[in]  src_lid       Source local index
 * @param[in]  con_lid       Connection Local Identifier of requester
 *
 ****************************************************************************************
 */
typedef void (*bap_bc_scan_cb_pa_terminate_req)(uint8_t pa_lid, uint8_t src_lid, uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Basic Audio Profile - Broadcast scan role
typedef struct bap_bc_scan_cb
{
    /// Callback function called when a command has been completed
    bap_bc_scan_cb_cmp_evt          cb_cmp_evt;
    /// Callback function called when a scan has timeout
    bap_bc_scan_cb_timeout          cb_timeout;
    /// Callback function called when a Broadcast Source device has been discovered.
    bap_bc_scan_cb_found            cb_found;

    /// Callback function called when a Periodic Advertising Sync is established
    bap_bc_scan_cb_pa_established   cb_pa_established;
    /// Callback function called when a Periodic Advertising Sync is lost, canceled or terminated
    bap_bc_scan_cb_pa_terminated    cb_pa_terminated;
    /// Callback function called when a Periodic Advertising Sync report is received
    bap_bc_scan_cb_pa_report        cb_pa_report;
    /// Callback function called when a BIG Info report is received
    bap_bc_scan_cb_big_info_report  cb_big_info_report;

    /// Callback function called when an advertising report is received with audio announcement (level 1)
    bap_bc_scan_cb_group_report     cb_group_report;
    /// Callback function called when an advertising report is received with audio announcement (level 2)
    bap_bc_scan_cb_subgroup_report  cb_subgroup_report;
    /// Callback function called when an advertising report is received with audio announcement (level 3)
    bap_bc_scan_cb_stream_report    cb_stream_report;

    /// Callback function called when peer scan assistant requests to perform a periodic advertising synchronization
    /// - Mandatory only if Delegator role supported
    bap_bc_scan_cb_pa_sync_req      cb_pa_sync_req;
    /// Callback function called when peer scan assistant requests to terminate periodic advertising sync
    /// - Mandatory only if Delegator role supported
    bap_bc_scan_cb_pa_terminate_req cb_pa_terminate_req;
} bap_bc_scan_cb_t;

#if (GAF_BAP_BC_SCAN)
/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Set scan parameters to be used for all scan procedures.
 *        By default, following scan parameters are used:
 *          - LE 1M PHY only
 *          - Scan Windows = 5ms
 *          - Scan Interval = 10ms
 *
 * @param[in]  p_scan_param      Pointer to new scan parameters
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_set_params(const bap_bc_scan_param_t* p_scan_param);

/**
 ****************************************************************************************
 * @brief Start seeking for Broadcast Audio Announcements sent by Broadcast Source devices.
 *
 *        When Broadcast Assistant role is supported and configured, all connected Broadcast
 *        Delegators are informed that scan on their behalf has been started.
 *
 * @param[in]  timeout_s    Timeout duration in seconds
 *                          0 means that sending of solicitation requests will last for ever
 *
 * @return Function execution status code. (@see enum gaf_err).
 *         If no error, no new function should be executed until @see bap_bc_scan_cb_cmp_evt
 *         with BAP_BC_SCAN_START command code  is called.
 ****************************************************************************************
 */
uint16_t bap_bc_scan_start(uint16_t timeout_s);

/**
 ****************************************************************************************
 * @brief Stop all Scan procedures currently in progress.
 *
 *        When Broadcast Assistant role is supported and configured, all connected
 *        Broadcast Delegators are informed that scan on their behalf has been stopped.
 *
 * @return Function execution status code. (@see enum gaf_err).
 *         If no error, no new function should be executed until @see bap_bc_scan_cb_cmp_evt
 *         with BAP_BC_SCAN_STOP command code  is called.
 ****************************************************************************************
 */
uint16_t bap_bc_scan_stop(void);

/**
 ****************************************************************************************
 * @brief Establish a periodic sync using Scanning
 *
 *        Once the periodic sync is established, @see cb_pa_established callback is executed.
 *
 * @param[in]  p_adv_addr         Pointer to periodic advertising address information
 * @param[in]  skip               Number of periodic advertising that can be skipped after a successful receive.
 *                                Maximum authorized value is 499
 * @param[in]  report_filter_bf   Bit field of filtered report types
 *                                (@see enum bap_bc_scan_report_filter_bf)
 * @param[in]  sync_to            Synchronization timeout for the periodic advertising
 *                                (in unit of 10ms between 100ms and 163.84s)
 * @param[in]  timeout_s          Scan Timeout in seconds
 * @param[out] p_pa_lid           Pointert at which allocated Periodic Advertising local index will be returned
 *
 *
 * @return Status of function execution(@see enum gaf_err)
 *         If no error, no new function should be executed until @see bap_bc_scan_cb_cmp_evt
 *         with BAP_BC_SCAN_PA_SYNCHRONIZE command code is called.
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_synchronize(const gap_per_adv_bdaddr_t* p_adv_addr, uint16_t skip, uint8_t report_filter_bf,
                                    uint16_t sync_to, uint16_t timeout_s, uint8_t* p_pa_lid);

/**
 ****************************************************************************************
 * @brief Establish a periodic sync using connection
 *
 *        Once the periodic sync is established, @see cb_pa_established callback is executed.
 *
 * @param[in]  act_lid            Activity local identifier
 * @param[in]  con_lid            Connection local identifier
 * @param[in]  skip               Number of periodic advertising that can be skipped after a successful receive.
 *                                Maximum authorized value is 499
 * @param[in]  report_filter_bf   Bit field of filtered report types
 *                                (@see enum bap_bc_scan_report_filter_bf)
 * @param[in]  sync_to            Synchronization timeout for the periodic advertising
 *                                (in unit of 10ms between 100ms and 163.84s)
 * @param[out] p_pa_lid           Pointert at which allocated Periodic Advertising local index will be returned
 *
 * @return Status of function execution(@see enum gaf_err)
 *         If no error, no new function should be executed until @see bap_bc_scan_cb_cmp_evt
 *         with BAP_BC_SCAN_PA_SYNCHRONIZE_CON command code is called.
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_synchronize_con(uint8_t con_lid, uint16_t skip, uint8_t report_filter_bf, uint16_t sync_to,
                                        uint8_t* p_pa_lid);

/**
 ****************************************************************************************
 * @brief Transfer information about a Periodic Synchronization with a Periodic Advertising
 *
 *        Once the transfer has been performed, @see cb_cmp_evt callback is executed.
 *
 * @param[in]  pa_lid          Periodic Advertising local index
 * @param[in]  con_lid         Connection local index
 *
 * @return Status of function execution (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_transfer(uint8_t pa_lid, uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Terminate periodic sync activity, according to state of the activity it cancels
 *        periodic sync establishment or terminate it
 *
 *        Once the periodic sync is terminated, @see cb_pa_terminated callback is executed.
 *
 * @param[in]  pa_lid          Periodic Advertising local index
 *
 * @return Status of function execution (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_terminate(uint8_t pa_lid);

/**
 ****************************************************************************************
 * @brief Enable or disable reception of periodic advertising reports
 *
 * @param[in] pa_lid              Periodic Advertising local index
 * @param[in] report_filter_bf    Bit field of filtered report types
 *                                (@see enum bap_bc_scan_report_filter_bf)
 *
 * @return Status of function execution (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_report_ctrl(uint8_t pa_lid, uint8_t report_filter_bf);

/**
 ****************************************************************************************
 * @brief Confirm or not establishment of a periodic sync
 *
 *        Once the periodic sync is established, @see cb_pa_established callback is executed.
 *
 * @param[in]  pa_lid             Periodic Advertising local index
 * @param[in]  accept             True to accept request, False to reject it
 * @param[in]  skip               Number of periodic advertising that can be skipped after a successful receive.
 *                                Maximum authorized value is 499
 * @param[in]  report_filter_bf   Bit field of filtered report types (@see enum bap_bc_scan_report_filter_bf)
 * @param[in]  sync_to            Synchronization timeout for the periodic advertising
 *                                (in unit of 10ms between 100ms and 163.84s)
 * @param[in]  timeout_s          Sync establishment timeout in seconds
 *
 * @return Status of function execution (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_synchronize_cfm(uint8_t pa_lid, bool accept, uint16_t skip, uint8_t report_filter_bf,
                                        uint16_t sync_to, uint16_t timeout_s);

/**
 ****************************************************************************************
 * @brief Confirm or not termination of periodic sync activity,
 *        according to state of the activity it cancels
 *        periodic sync establishment or terminate it
 *
 *        Once the periodic sync is terminated, @see cb_pa_terminated callback is executed.
 *
 * @param[in]  pa_lid             Periodic Advertising local index
 * @param[in]  accept             True to accept request, False to reject it
 *
 * @return Status of function execution (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_pa_terminate_cfm(uint8_t pa_lid, bool accept);

#endif //(GAF_BAP_BC_SCAN)

/// @}

#endif // BAP_BC_SCAN_H_
