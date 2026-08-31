/**
 ****************************************************************************************
 *
 * @file acc_mcc.h
 *
 * @brief Audio Content Control - Media Control Client - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ACC_MCC_H_
#define ACC_MCC_H_

/**
 ****************************************************************************************
 * @addtogroup ACC_MCC Audio Content Control - Media Control Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "acc_mc.h"            // Audio Content Control - Media Control Definition

#if (GAF_ACC_MCC)

#include "gaf.h"                // Generic Audio Framework Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Maximum number of Media Control Service (Generic Media COntrol Service excluded)
/// that can be handled (limited by Media local index set in dummy value provided to GATT)
#define ACC_MCC_NB_MCS_MAX          (126)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes
enum acc_mcc_cmd_codes
{
    ACC_MCC_DISCOVER = GAF_CODE(ACC, MCC, 0),
    ACC_MCC_GET = GAF_CODE(ACC, MCC, 1),
    ACC_MCC_GET_CFG = GAF_CODE(ACC, MCC, 2),
    ACC_MCC_SET_CFG = GAF_CODE(ACC, MCC, 3),
    ACC_MCC_SET = GAF_CODE(ACC, MCC, 4),
    ACC_MCC_SET_OBJECT_ID = GAF_CODE(ACC, MCC, 5),
    ACC_MCC_CONTROL = GAF_CODE(ACC, MCC, 6),
    ACC_MCC_SEARCH = GAF_CODE(ACC, MCC, 7),
};

/// List of GAF_REQ request codes
enum acc_mcc_msg_req_codes
{
    ACC_MCC_CONFIGURE = GAF_CODE(ACC, MCC, 0),
    ACC_MCC_RESTORE_BOND_DATA = GAF_CODE(ACC, MCC, 1),
};

/// List of GAF_IND indication codes
enum acc_mcc_msg_ind_codes
{
    ACC_MCC_BOND_DATA = GAF_CODE(ACC, MCC, 0),
    ACC_MCC_CFG = GAF_CODE(ACC, MCC, 1),
    ACC_MCC_VALUE_LONG = GAF_CODE(ACC, MCC, 2),
    ACC_MCC_VALUE = GAF_CODE(ACC, MCC, 3),
    ACC_MCC_OBJECT_ID = GAF_CODE(ACC, MCC, 4),
    ACC_MCC_TRACK_CHANGED = GAF_CODE(ACC, MCC, 5),
    ACC_MCC_INCLUDED_SVC = GAF_CODE(ACC, MCC, 6),
    ACC_MCC_SVC_CHANGED = GAF_CODE(ACC, MCC, 7),
};
/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Content description structure for Media Control Service
typedef struct acc_mcc_mcs_info
{
    /// Service description
    prf_svc_t svc_info;
    /// UUID
    uint16_t uuid;
    /// Characteristics description
    prf_char_t char_info[ACC_MC_CHAR_TYPE_MAX];
    /// Descriptors description
    prf_desc_t desc_info[ACC_MC_DESC_TYPE_MAX];
} acc_mcc_mcs_info_t;

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when handling of a command has been completed
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] con_lid       Connection local index
 * @param[in] media_lid     Media local index
 * @param[in] param         Additional parameter
 *                              - Characteristic type
 *                              - Characteristic type
 *                              - Operation code
 * @param[in] result        Result code
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_cmp_evt)(uint16_t cmd_code, uint16_t status,
                                   uint8_t con_lid, uint8_t media_lid, uint8_t param,
                                   uint8_t result);

/**
 ****************************************************************************************
 * @brief Callback function called when Client Characteristic Configuration of a notification-capable
 * characteristic has been received
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type     Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled or not
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_cfg)(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                               uint8_t enabled);

/**
 ****************************************************************************************
 * @brief Callback function called when value of one of the following characteristic is
 * received:
 *      - Media Player Icon Object ID characteristic
 *      - Current Track Segments Object ID characteristic
 *      - Current Track Object ID characteristic
 *      - Next Track Object ID characteristic
 *      - Current Group Object ID characteristic
 *      - Parent Group Object ID characteristic
 *      - Search Results Object ID characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type         Characteristic type
 * @param[in] p_obj_id          Pointer to Object Id
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_object_id)(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                                     acc_mc_object_id_t* p_obj_id);

/**
 ****************************************************************************************
 * @brief Callback function called when a notification indicating that current track has
 * changed has been received
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_track_changed)(uint8_t con_lid, uint8_t media_lid);

/**
 ****************************************************************************************
 * @brief Callback function called when value of one of the following characteristic is
 * received:
 *      - Media Player Name characteristic
 *      - Media Player Icon URL characteristic
 *      - Track Title characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Bearer local index
 * @param[in] char_type         Characteristic type
 * @param[in] val_len           Length of value
 * @param[in] p_val             Pointer to value
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_value_long)(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                                      uint16_t val_len, uint8_t* p_val);

/**
 ****************************************************************************************
 * @brief Callback function called when value of one of the following characteristic is
 * received:
 *      - Track Duration characteristic
 *      - Track Position characteristic
 *      - Playback Speed characteristic
 *      - Seeking Speed characteristic
 *      - Playing Order characteristic
 *      - Playing Order Supported characteristic
 *      - Media State characteristic
 *      - Media Control Point Opcodes Supported characteristic
 *      - Content Control ID characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type         Characteristic type
 * @param[in] val               Value to be casted as follow:
 *                                  - Playback speed (uint8_t)
 *                                  - Seeking speed (int8_t)
 *                                  - State (uint8_t)
 *                                  - Supported operation codes bit field (uint32_t)
 *                                  - Playing order (uint8_t)
 *                                  - Supported playing orders bit field (uint32_t)
 *                                  - Track duration (uint32_t)
 *                                  - Track position (uint32_t)
 *                                  - CCID (uint8_t)
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_value)(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                                 uint32_t val);

/**
 ****************************************************************************************
 * @brief Callback function called when an instance of (Generic) Media Control Control
 * Service has been discovered
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] p_mcs_info        Pointer to Content description structure
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_bond_data)(uint8_t con_lid, uint8_t media_lid, acc_mcc_mcs_info_t* p_mcs_info);

/**
 ****************************************************************************************
 * @brief Callback function called when an included Object Transfer Service instance has been
 * discovered
 *
 * @param[in] con_lid           Connection local index
 * @param[in] shdl              Start handle
 * @param[in] ehdl              End handle
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_included_svc)(uint8_t con_lid, uint16_t shdl, uint16_t ehdl);

/**
 ****************************************************************************************
 * @brief Callback function called when a service changed indication has been received from a Server device
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
typedef void (*acc_mcc_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Media Control Client
typedef struct acc_mcc_cb
{
    /// Callback function called when handling of a command has been completed
    acc_mcc_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when Client Characteristic Configuration of a notification-capable
    /// characteristic has been received
    acc_mcc_cb_cfg cb_cfg;
    /// Callback function called when value of one of the following characteristic is
    /// received:
    ///       - Media Player Icon Object ID characteristic
    ///       - Current Track Segments Object ID characteristic
    ///       - Current Track Object ID characteristic
    ///       - Next Track Object ID characteristic
    ///       - Current Group Object ID characteristic
    ///       - Parent Group Object ID characteristic
    ///       - Search Results Object ID characteristic
    acc_mcc_cb_object_id cb_object_id;
    /// Callback function called when a notification indicating that current track has
    /// changed has been received
    acc_mcc_cb_track_changed cb_track_changed;
    /// Callback function called when value of one of the following characteristic is
    /// received:
    ///     - Media Player Name characteristic
    ///     - Media Player Icon URL characteristic
    ///     - Track Title characteristic
    acc_mcc_cb_value_long cb_value_long;
    /// Callback function called when value of one of the following characteristic is
    /// received:
    ///     - Track Duration characteristic
    ///     - Track Position characteristic
    ///     - Playback Speed characteristic
    ///     - Seeking Speed characteristic
    ///     - Playing Order characteristic
    ///     - Playing Order Supported characteristic
    ///     - Media State characteristic
    ///     - Media Control Point Opcodes Supported characteristic
    ///     - Content Control ID characteristic
    acc_mcc_cb_value cb_value;
    /// Callback function called when an instance of (Generic) Media Control Control
    /// Service has been discovered
    acc_mcc_cb_bond_data cb_bond_data;
    /// Callback function called when an included Object Transfer Service instance has been
    /// discovered
    acc_mcc_cb_included_svc cb_included_svc;
    /// Callback function called when a service changed indication has been received from a Server device
    acc_mcc_cb_svc_changed cb_svc_changed;
} acc_mcc_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure use of Media Control Client module as Client
 *
 * @param[in] p_cb          Pointer to set of callback functions for communication with upper
 * layers
 * @param[in] pref_mtu      Preferred MTU. Values from 0 to 63 are equivalent to 64
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_configure(const acc_mcc_cb_t* p_cb, uint16_t pref_mtu);

/**
 ****************************************************************************************
 * @brief Enable use of Media Control Service block as Client for a Server device with which
 * a bonding has been established during a previous connection.
 *
 * @param[in] con_lid       Connection local index
 * @param[in] nb_media      Number of instances of the (Generic) Media Control Service
 * @param[in] p_mcs_info    Pointer to Content description structures
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_restore_bond_data(uint8_t con_lid, uint8_t nb_media, acc_mcc_mcs_info_t* p_mcs_info);

/**
 ****************************************************************************************
 * @brief Enable use of Media Control Service block as Client for a connected device with which
 * no bonding has been established during a previous connection.
 *
 * @param[in] con_lid       Connection local index
 * @param[in] nb_mcs_max    Maximum number of (Generic) Media Control Service instances that can be
 *                          found in peer device database
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_discover(uint8_t con_lid, uint8_t nb_tbs_max);

/**
 ****************************************************************************************
 * @brief Get value for one of the following characteristics for a Media exposed by a Server
 * device:
 *      - Media Player Name characteristic
 *      - Media Player Icon Object ID if characteristic is supported for the indicated Media
 *      - Media Player Icon URL characteristic if characteristic is supported for the indicated Media
 *      - Track Title characteristic
 *      - Track Duration characteristic
 *      - Track Position characteristic
 *      - Playback Speed characteristic if characteristic is supported for the indicated Media
 *      - Seeking Speed characteristic if characteristic is supported for the indicated Media
 *      - Current Track Segments Object ID characteristic if characteristic is supported for the
 *      indicated Media
 *      - Current Track Object ID characteristic if characteristic is supported for the indicated Media
 *      - Next Track Object ID characteristic if characteristic is supported for the indicated Media
 *      - Current Group Object ID characteristic if characteristic is supported for the indicated Media
 *      - Parent Group Object ID characteristic if characteristic is supported for the indicated Media
 *      - Playing Order characteristic if characteristic is supported for the indicated Media
 *      - Playing Order Supported characteristic if characteristic is supported for the indicated Media
 *      - Media State characteristic
 *      - Media Control Point Opcodes Supported characteristic if characteristic is supported for
 *      the indicated Media
 *      - Search Results Object ID characteristic if characteristic is supported for the indicated Media
 *      - Content Control ID characteristic
 *
 * @param[in] con_lid       Connection local index
 * @param[in] media_lid     Media local index
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_get(uint8_t con_lid, uint8_t media_lid, uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Enable or disable sending of notifications for one of the following characteristics for
 * a Media exposed by a Server device:
 *      - Media Player Name characteristic if sending of notifications is supported for the characteristic
 *      - Track Changed characteristic
 *      - Track Title characteristic if sending of notifications is supported for the characteristic
 *      - Track Duration characteristic if sending of notifications is supported for the characteristic
 *      - Track Position characteristic if sending of notifications is supported for the characteristic
 *      - Playback Speed characteristic if characteristic is supported for the indicated Media and if
 *      sending of notifications if supported for the characteristic
 *      - Seeking Speed characteristic if characteristic is supported for the indicated Media and if
 *      sending of notifications if supported for the characteristic
 *      - Current Track Object ID characteristic if characteristic is supported for the indicated Media
 *      and if sending of notifications if supported for the characteristic
 *      - Next Track Object ID characteristic if characteristic is supported for the indicated Media and
 *      if sending of notifications if supported for the characteristic
 *      - Current Group Object ID characteristic if characteristic is supported for the indicated Media
 *      and if sending of notifications if supported for the characteristic
 *      - Parent Group Object ID characteristic if characteristic is supported for the indicated Media and
 *       if sending of notifications if supported for the characteristic
 *      - Playing Order characteristic if characteristic is supported for the indicated Media and if
 *      sending of notifications if supported for the characteristic
 *      - Media State characteristic
 *      - Media Control Point characteristic if characteristic is supported for the indicated Media
 *      - Media Control Point Opcodes Supported characteristic if characteristic is supported for the
 *      indicated Media and if sending of notifications if supported for the characteristic
 *      - Search Results Object ID characteristic if characteristic is supported for the indicated Media
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type     Characteristic type
 * @param[in] enable            Indicate if sending of notifications must be enabled (!= 0) or
 * disabled for the indicated characteristic
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_set_cfg(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                         uint8_t enable);

/**
 ****************************************************************************************
 * @brief Get current client configuration for one of the following characteristics for a Media
 * exposed by a Server device:
 *      - Media Player Name characteristic if sending of notifications is supported for the characteristic
 *      - Track Changed characteristic
 *      - Track Title characteristic if sending of notifications is supported for the characteristic
 *      - Track Duration characteristic if sending of notifications is supported for the characteristic
 *      - Track Position characteristic if sending of notifications is supported for the characteristic
 *      - Playback Speed characteristic if characteristic is supported for the indicated Media and if
 *      sending of notifications if supported for the characteristic
 *      - Seeking Speed characteristic if characteristic is supported for the indicated Media and if
 *      sending of notifications if supported for the characteristic
 *      - Current Track Object ID characteristic if characteristic is supported for the indicated Media
 *      and if sending of notifications if supported for the characteristic
 *      - Next Track Object ID characteristic if characteristic is supported for the indicated Media and
 *      if sending of notifications if supported for the characteristic
 *      - Current Group Object ID characteristic if characteristic is supported for the indicated Media
 *      and if sending of notifications if supported for the characteristic
 *      - Parent Group Object ID characteristic if characteristic is supported for the indicated Media and
 *       if sending of notifications if supported for the characteristic
 *      - Playing Order characteristic if characteristic is supported for the indicated Media and if
 *      sending of notifications if supported for the characteristic
 *      - Media State characteristic
 *      - Media Control Point characteristic if characteristic is supported for the indicated Media
 *      - Media Control Point Opcodes Supported characteristic if characteristic is supported for the
 *      indicated Media and if sending of notifications if supported for the characteristic
 *      - Search Results Object ID characteristic if characteristic is supported for the indicated Media
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_get_cfg(uint8_t con_lid, uint8_t media_lid, uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Set value of one of the following characteristics for a Media exposed by a Server device:
 *      - Track Position characteristic
 *      - Playback Speed characteristic if characteristic is supported for the indicated Media
 *      - Playing Order characteristic if characteristic is supported for the indicated Media
 *
 * @param[in] con_lid               Connection local index
 * @param[in] media_lid             Media local index
 * @param[in] char_type             Characteristic type
 * @param[in] reliable              Indicate if feedback from Server device is required (!= 0)
 * or not
 * @param[in] val                   Value to be casted as follow:
 *                                      - Track position (uint32_t)
 *                                      - Playback speed (int8_t)
 *                                      - Playing order (uint8_t)
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_set(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                     uint8_t reliable, uint32_t val);

#if (GAF_ACC_OTC)
/**
 ****************************************************************************************
 * @brief Set value of one of the following characteristics for a Media exposed by a Server device:
 *      - Current Track Segments Object ID characteristic if characteristic is supported
 *      for the indicated Media
 *      - Next Track Object ID characteristic if characteristic is supported for the
 *      indicated Media
 *      - Current Group Object ID characteristic if characteristic is supported for the
 *      indicated Media
 *
 * @param[in] con_lid               Connection local index
 * @param[in] media_lid             Media local index
 * @param[in] char_type             Characteristic type
 * @param[in] reliable              Indicate if feedback from Server device is required (!= 0)
 * or not
 * @param[in] p_object_id           Pointer to Object ID
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_set_object_id(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                               uint8_t reliable, acc_mc_object_id_t* p_obj_id);
#endif //(GAF_ACC_OTC)

/**
 ****************************************************************************************
 * @brief Control behavior of a Media exposed by a Server device if Media Control Point
 * characteristic is supported for this Media.
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] opcode            Operation code
 * @param[in] reliable          Indicate if feedback from Server device is required (!= 0)
 * or not
 * @param[in] val               Value (for Goto Segment or Move Relative or Goto Track or
 * Goto Group)
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_control(uint8_t con_lid, uint8_t media_lid, uint8_t opcode,
                         uint8_t reliable, uint32_t val);

#if (GAF_ACC_OTC)
/**
 ****************************************************************************************
 * @brief Request from a Service device to perform a search of all the media for one of its
 * exposed Media.
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] reliable          Indicate if feedback from Server device is required (!= 0)
 * or not
 * @param[in] param_len         Length of parameter value
 * @param[in] p_param           Pointer to parameter value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcc_search(uint8_t con_lid, uint8_t media_lid, uint8_t reliable,
                        uint8_t param_len, uint8_t* p_param);
#endif //(GAF_ACC_OTC)

#endif //(GAF_ACC_MCC)

/// @}

#endif // ACC_MCC_H_
