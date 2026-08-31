/**
 ****************************************************************************************
 *
 * @file acc_mcs.h
 *
 * @brief Audio Content Control - Media Control Server - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ACC_MCS_H_
#define ACC_MCS_H_

/**
 ****************************************************************************************
 * @addtogroup ACC_MCS Audio Content Control - Media Control Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "acc_mc.h"            // Audio Content Control - Media Control Definition

#if (GAF_ACC_MCS)
#include "gaf.h"                // Generic Audio Framework Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_REQ request codes
enum acc_mcs_msg_req_codes
{
    ACC_MCS_CONFIGURE = GAF_CODE(ACC, MCS, 0),
    ACC_MCS_ADD = GAF_CODE(ACC, MCS, 1),
    ACC_MCS_ENABLE = GAF_CODE(ACC, MCS, 2),
    ACC_MCS_RESTORE_BOND_DATA = GAF_CODE(ACC, MCS, 3),
    ACC_MCS_SET = GAF_CODE(ACC, MCS, 4),
    ACC_MCS_SET_OBJECT_ID = GAF_CODE(ACC, MCS, 5),
    ACC_MCS_SET_PLAYER_NAME = GAF_CODE(ACC, MCS, 6),
    ACC_MCS_ACTION = GAF_CODE(ACC, MCS, 7),
    ACC_MCS_TRACK_CHANGE = GAF_CODE(ACC, MCS, 8),
};

/// List of GAF_IND indication codes
enum acc_mcs_msg_ind_codes
{
    ACC_MCS_BOND_DATA = GAF_CODE(ACC, MCS, 0),
};

/// List of GAF_REQ_IND request indication codes
enum acc_mcs_msg_req_ind_codes
{
    ACC_MCS_SET_OBJECT_ID_RI = GAF_CODE(ACC, MCS, 0),
    ACC_MCS_CONTROL = GAF_CODE(ACC, MCS, 1),
    ACC_MCS_SEARCH = GAF_CODE(ACC, MCS, 2),
    ACC_MCS_GET = GAF_CODE(ACC, MCS, 3),
    ACC_MCS_GET_POSITION = GAF_CODE(ACC, MCS, 4),
    ACC_MCS_SET_RI = GAF_CODE(ACC, MCS, 5),
};


/// Media configuration bit field
enum acc_mcs_cfg_bf
{
    /// Indicate if added Service if the Generic Media Control Service (= 1) or an instance
    /// of the Media Control Service
    ACC_MCS_CFG_GENERIC_POS = 0,
    ACC_MCS_CFG_GENERIC_BIT = CO_BIT(ACC_MCS_CFG_GENERIC_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Media Player Name
    /// characteristic
    /// Meaningless for Generic Media Control Service as support is mandatory
    ACC_MCS_CFG_PLAYER_NAME_NTF_SUPP_POS = 1,
    ACC_MCS_CFG_PLAYER_NAME_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PLAYER_NAME_NTF_SUPP_POS),
    /// Indicate if Media Player Icon Object ID characteristic is supported (= 1) or not
    ACC_MCS_CFG_PLAYER_ICON_OBJ_ID_SUPP_POS = 2,
    ACC_MCS_CFG_PLAYER_ICON_OBJ_ID_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PLAYER_ICON_OBJ_ID_SUPP_POS),
    /// Indicate if Media Player Icon URL characteristic is supported
    ACC_MCS_CFG_PLAYER_ICON_URL_SUPP_POS = 3,
    ACC_MCS_CFG_PLAYER_ICON_URL_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PLAYER_ICON_URL_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Track Title characteristic
    ACC_MCS_CFG_TRACK_TITLE_NTF_SUPP_POS = 4,
    ACC_MCS_CFG_TRACK_TITLE_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_TRACK_TITLE_NTF_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Track Duration characteristic
    ACC_MCS_CFG_TRACK_DURATION_NTF_SUPP_POS = 5,
    ACC_MCS_CFG_TRACK_DURATION_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_TRACK_DURATION_NTF_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Track Position characteristic
    ACC_MCS_CFG_TRACK_POSITION_NTF_SUPP_POS = 6,
    ACC_MCS_CFG_TRACK_POSITION_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_TRACK_POSITION_NTF_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Playback Speed characteristic
    ACC_MCS_CFG_PLAYBACK_SPEED_NTF_SUPP_POS = 7,
    ACC_MCS_CFG_PLAYBACK_SPEED_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PLAYBACK_SPEED_NTF_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Seeking Speed characteristic
    ACC_MCS_CFG_SEEKING_SPEED_NTF_SUPP_POS = 8,
    ACC_MCS_CFG_SEEKING_SPEED_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_SEEKING_SPEED_NTF_SUPP_POS),
    /// Indicate if Current Track Object ID characteristic is supported (= 1) or not
    /// If supported, following characteristic are also supported:
    ///     - Current Track Segments Object ID characteristic
    ///     - Next Track Object ID characteristic
    ///     - Current Group Object ID characteristic
    ///     - Parent Group Object ID characteristic
    ACC_MCS_CFG_CURR_TRACK_OBJ_ID_SUPP_POS = 9,
    ACC_MCS_CFG_CURR_TRACK_OBJ_ID_SUPP_BIT = CO_BIT(ACC_MCS_CFG_CURR_TRACK_OBJ_ID_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Current Track Object ID
    /// characteristic
    ACC_MCS_CFG_CURR_TRACK_NTF_SUPP_POS = 10,
    ACC_MCS_CFG_CURR_TRACK_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_CURR_TRACK_NTF_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Next Track Object ID
    /// characteristic
    ACC_MCS_CFG_NEXT_TRACK_NTF_SUPP_POS = 11,
    ACC_MCS_CFG_NEXT_TRACK_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_NEXT_TRACK_NTF_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Current Group Object ID
    /// characteristic
    ACC_MCS_CFG_CURR_GROUP_NTF_SUPP_POS = 12,
    ACC_MCS_CFG_CURR_GROUP_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_CURR_GROUP_NTF_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Parent Group Object ID
    /// characteristic
    ACC_MCS_CFG_PARENT_GROUP_NTF_SUPP_POS = 13,
    ACC_MCS_CFG_PARENT_GROUP_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PARENT_GROUP_NTF_SUPP_POS),
    /// Indicate if Player Order characteristic is supported (= 1) or not
    ACC_MCS_CFG_PLAYING_ORDER_SUPP_POS = 14,
    ACC_MCS_CFG_PLAYING_ORDER_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PLAYING_ORDER_SUPP_POS),
    /// Indicate if Player Order Supported characteristic is supported (= 1) or not
    ACC_MCS_CFG_PLAYING_ORDER_SUPP_SUPP_POS = 15,
    ACC_MCS_CFG_PLAYING_ORDER_SUPP_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PLAYING_ORDER_SUPP_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Playing Order characteristic
    ACC_MCS_CFG_PLAYING_ORDER_NTF_SUPP_POS = 16,
    ACC_MCS_CFG_PLAYING_ORDER_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PLAYING_ORDER_NTF_SUPP_POS),
    /// Indicate if Media Control Point characteristic (= 1) is supported or not
    /// If supported, the Media Control Point Opcodes Supported characteristic is also supported
    ACC_MCS_CFG_MEDIA_CP_SUPP_POS = 17,
    ACC_MCS_CFG_MEDIA_CP_SUPP_BIT = CO_BIT(ACC_MCS_CFG_MEDIA_CP_SUPP_POS),
    /// Indicate if sending of notifications is supported (= 1) for the Media Control Point
    /// Opcodes Supported characteristic
    ACC_MCS_CFG_MEDIA_CP_OPCODE_NTF_SUPP_POS = 18,
    ACC_MCS_CFG_MEDIA_CP_OPCODE_NTF_SUPP_BIT = CO_BIT(ACC_MCS_CFG_MEDIA_CP_OPCODE_NTF_SUPP_POS),
    /// Indicate if Search Results Object ID characteristic is supported (= 1) or not
    /// If supported, the Search Control Point characteristic is also supported
    ACC_MCS_CFG_SEARCH_RESULT_OBJ_ID_SUPP_POS = 19,
    ACC_MCS_CFG_SEARCH_RESULT_OBJ_ID_SUPP_BIT = CO_BIT(ACC_MCS_CFG_SEARCH_RESULT_OBJ_ID_SUPP_POS),
    /// Indicate if Seeking Speed characteristic is supported
    ACC_MCS_CFG_SEEKING_SPEED_SUPP_POS = 20,
    ACC_MCS_CFG_SEEKING_SPEED_SUPP_BIT = CO_BIT(ACC_MCS_CFG_SEEKING_SPEED_SUPP_POS),
    /// Indicate if Playback Speed characteristic is supported
    ACC_MCS_CFG_PLAYBACK_SPEED_SUPP_POS = 21,
    ACC_MCS_CFG_PLAYBACK_SPEED_SUPP_BIT = CO_BIT(ACC_MCS_CFG_PLAYBACK_SPEED_SUPP_POS),
};

/// Action type values
enum acc_mcs_action
{
    /// No action
    ACC_MCS_ACTION_NO_ACTION = 0,
    /// Play
    ACC_MCS_ACTION_PLAY,
    /// Pause
    ACC_MCS_ACTION_PAUSE,
    /// Stop
    ACC_MCS_ACTION_STOP,
    /// Fast Forward or Fast Rewind
    ACC_MCS_ACTION_SEEK,
    /// Current Track becomes invalid
    ACC_MCS_ACTION_INACTIVE,
    /// Change track
    ACC_MCS_ACTION_CHANGE_TRACK,

    ACC_MCS_ACTION_MAX
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when Client Characteristic Configuration of a
 * notification-capable characteristic has been updated by a peer client
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
typedef void (*acc_mcs_cb_bond_data)(uint8_t media_lid, uint8_t con_lid, uint32_t cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when either Current Track Object ID or Next Track Object
 * ID or CUrrent Group Object ID characteristic value has been written by a Client device
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] p_obj_id      Pointer to Object ID
 ****************************************************************************************
 */
typedef void (*acc_mcs_cb_set_object_id_req)(uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                                             acc_mc_object_id_t* p_obj_id);

/**
 ****************************************************************************************
 * @brief Callback function called when a Client device request a control on a Media
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] opcode        Operation code
 * @param[in] val           Value
 ****************************************************************************************
 */
typedef void (*acc_mcs_cb_control_req)(uint8_t media_lid, uint8_t con_lid,
                                       uint8_t opcode, uint32_t val);

/**
 ****************************************************************************************
 * @brief Callback function called when a Search request has been received from Client device
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] param_len     Length of Search Parameters value
 * @param[in] p_param       Pointer to Search Parameters value
 ****************************************************************************************
 */
typedef void (*acc_mcs_cb_search_req)(uint8_t media_lid, uint8_t con_lid,
                                      uint8_t param_len, uint8_t* p_param);

/**
 ****************************************************************************************
 * @brief Callback function called when a Client device request to set value for either
 * Media Player Name or Media Player Icon Object URL or Track Title characteristic
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] token         Token
 * @param[in] offset        Offset
 * @param[in] length        Maximum length
 ****************************************************************************************
 */
typedef void (*acc_mcs_cb_get_req)(uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                                   uint16_t token, uint16_t offset, uint16_t length);

/**
 ****************************************************************************************
 * @brief Callback function called when Client device tries to get the current Track Position
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] token         Token
 ****************************************************************************************
 */
typedef void (*acc_mcs_cb_get_position_req)(uint8_t media_lid, uint8_t con_lid, uint16_t token);

/**
 ****************************************************************************************
 * @brief Callback function called when a Client device request to set value for either
 * Track Position or Playback Speed or Playing Order characteristic
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] val           Value
 ****************************************************************************************
 */
typedef void (*acc_mcs_cb_set_req)(uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                                   uint32_t val);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Media Control Server
typedef struct acc_mcs_cb
{
    /// Callback function called when Client Characteristic Configuration of a notification-capable
    /// characteristic has been updated by a peer client
    acc_mcs_cb_bond_data cb_bond_data;
    /// Callback function called when either Current Track Object ID or Next Track Object
    /// ID or CUrrent Group Object ID characteristic value has been written by a Client device
    acc_mcs_cb_set_object_id_req cb_set_object_id_req;
    /// Callback function called when a Search request has been received from Client device
    acc_mcs_cb_search_req cb_search_req;
    /// Callback function called when a Client device request a control on a Media
    acc_mcs_cb_control_req cb_control_req;
    /// Callback function called when a Client device request to set value for either
    /// Media Player Name or Media Player Icon Object URL or Track Title characteristic
    acc_mcs_cb_get_req cb_get_req;
    /// Callback function called when Client device tries to get the current Track Position
    acc_mcs_cb_get_position_req cb_get_position_req;
    /// Callback function called when a Client device request to set value for either
    /// Track Position or Playback Speed or Playing Order characteristic
    acc_mcs_cb_set_req cb_set_req;
} acc_mcs_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Configure use of Media Control Server module as Server
 *
 * @param[in] nb_mcs                 Number of instances of the (Generic) Media Control Service
 *                                   Value 0 is prohibited
 * @param[in] p_cb                   Pointer to set of callback functions for communication with upper
 *                                   layer
 * @param[in] pref_mtu               Preferred MTU
 *                                   Values from 0 to 63 are equivalent to 64
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_configure(uint8_t nb_mcs, const acc_mcs_cb_t* p_cb, uint16_t pref_mtu);

/**
 ****************************************************************************************
 * @brief Add and configure an instance of the Media Control Service in the database
 *
 * @param[in] cfg_bf                    Configuration bit field
 * @param[in] playing_order_supp_bf     Supported playing order bit field
 * @param[in] ots_shdl                  Start handle of included Object Transfer Service
 * @param[in] ots_ehdl                  End handle of included Object Transfer Service
 * @param[in] ccid                      Content Control ID
 * @param[in] p_icon_obj_id             Pointer to Media Player Icon Object ID
 * @param[in] nb_att_rsvd               Number of attributes reserved
 * @param[out] p_media_lid              Pointer at which allocated Media local index is returned
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_add(uint32_t cfg_bf, uint32_t playing_order_supp_bf, uint16_t ots_shdl,
                     uint16_t ots_ehdl, uint8_t ccid, acc_mc_object_id_t* p_icon_obj_id,
                     uint8_t nb_att_rsvd, uint8_t* p_media_lid);

/**
 ****************************************************************************************
 * @brief Enable use of Media Control Server module as Server
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_enable(void);

/**
 ****************************************************************************************
 * @brief Set bonding information for either the Generic Media Control Service or an instance
 * of the Media Control Service Service after connection with a Client device with which a
 * bonded relationship had been established during a previous connection.
 *
 * @param[in] media_lid                Media local index
 * @param[in] con_lid                  Connection local index
 * @param[in] cli_cfg_bf               Client configuration bit field
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_restore_bond_data(uint8_t media_lid, uint8_t con_lid, uint32_t cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Set value for either of Track Position characteristic or Playback Speed characteristic
 * or Media Control Point Opcodes Supported characteristic or Playing Order characteristic
 *
 * @param[in] media_lid                Media local index
 * @param[in] char_type                Characteristic type
 * @param[in] val                      Value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_set(uint8_t media_lid, uint8_t char_type, uint32_t val);

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Set value for Next Track Object ID characteristic
 *
 * @param[in] media_lid         Media local index
 * @param[in] p_obj_id          Pointer to Object ID
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_set_object_id(uint8_t media_lid, acc_mc_object_id_t* p_obj_id);
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Indicate an update of the Media Player Name value
 *
 * @param[in] media_lid         Media local index
 * @param[in] name_len          Length of Media Player Name value
 * @param[in] p_name            Pointer to Media Player Name value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_set_player_name(uint8_t media_lid, uint8_t name_len, uint8_t* p_name);

/**
 ****************************************************************************************
 * @brief Indicate that an action has been performed on a media (play, pause, stop, ...)
 *
 * @param[in] media_lid         Media local index
 * @param[in] action            Action
 * @param[in] track_pos         Track Position
 * @param[in] seeking_speed     Seeking Speed
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_action(uint8_t media_lid, uint8_t action, int32_t track_pos,
                        int8_t seeking_speed);

/**
 ****************************************************************************************
 * @brief Indicate that current track has changed for a media
 *
 * @param[in] media_lid             Media local index
 * @param[in] track_dur             Track Duration
 * @param[in] p_segments_obj_id     Pointer to Current Track Segments Object ID value
 * @param[in] p_current_obj_id      Pointer to Current Track Object ID value
 * @param[in] p_next_obj_id         Pointer to Next Track Object ID value
 * @param[in] p_group_obj_id        Pointer to Current Group Object ID value
 * @param[in] p_parent_obj_id       Pointer to Parent Group Object ID value
 * @param[in] title_len             Length of Track Title value
 * @param[in] p_title               Pointer to Track Title value
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t acc_mcs_track_change(uint8_t media_lid, int32_t track_dur,
                              acc_mc_object_id_t* p_segments_obj_id, acc_mc_object_id_t* p_current_obj_id,
                              acc_mc_object_id_t* p_next_obj_id, acc_mc_object_id_t* p_group_obj_id,
                              acc_mc_object_id_t* p_parent_obj_id,
                              uint16_t title_len, uint8_t* p_title);

/**
 ****************************************************************************************
 * @brief Confirmation for ACC_MCS_SET_OBJECT_ID or ACC_MCS_SET request indication.
 *
 * @param[in] status        Status
 * @param[in] media_lid     Media local index
 * @param[in] val           Track position or Playback Speed value
 *
 * @return An error status
 ****************************************************************************************
 */
void acc_mcs_cfm_set(uint16_t status, uint8_t media_lid, uint32_t val);

/**
 ****************************************************************************************
 * @brief Confirmation for ACC_MCS_CONTROL request indication.
 *
 * @param[in] media_lid         Media local index
 * @param[in] result            Result
 * @param[in] action            Action
 * @param[in] track_pos         Track Position
 * @param[in] seeking_speed     Seeking Speed
 *
 * @return An error status
 ****************************************************************************************
 */
void acc_mcs_cfm_control(uint8_t media_lid, uint8_t result,
                         uint8_t action, int32_t track_pos, int8_t seeking_speed);

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Confirmation for ACC_MCS_SEARCH request indication.
 *
 * @param[in] status        Status
 * @param[in] media_lid     Media local index
 * @param[in] p_obj_id      Pointer to Search Result Object ID value
 *
 * @return An error status
 ****************************************************************************************
 */
void acc_mcs_cfm_search(uint16_t status, uint8_t media_lid, acc_mc_object_id_t* p_obj_id);
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Confirmation for ACC_MCS_GET request indication.
 *
 * @param[in] status        Status
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] token         Token
 * @param[in] length        Length
 * @param[in] p_val         Pointer to value
 *
 * @return An error status
 ****************************************************************************************
 */
void acc_mcs_cfm_get(uint16_t status, uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                     uint16_t token, uint16_t length, uint8_t* p_val);

/**
 ****************************************************************************************
 * @brief Confirmation for ACC_MCS_GET_POSITION request indication.
 *
 * @param[in] status        Status
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] token         Token
 * @param[in] track_pos     Track Position
 *
 * @return An error status
 ****************************************************************************************
 */
void acc_mcs_cfm_get_position(uint16_t status, uint8_t media_lid, uint8_t con_lid, uint16_t token,
                              int32_t track_pos);

#endif //(GAF_ACC_MCS)

/// @}

#endif // ACC_MCS_H_
