/**
 ****************************************************************************************
 *
 * @file acc_mcs.c
 *
 * @brief Audio Content Control - Media Control Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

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

#include "acc_mcs.h"         // Media Control Server Definitions

#if (GAF_ACC_MCS)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions
#include "co_time.h"         // Common Timer Definitions
#include "co_endian.h"       // Common Endianness Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

#if (GAF_ACC_OTS)
/// Mask for Client Configuration bit field value
#define ACC_MCS_CLI_CFG_BF_MASK     (CO_BIT(ACC_MC_NTF_CHAR_TYPE_PLAYER_NAME)                \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_TRACK_CHANGED)         \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_TRACK_TITLE)           \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_TRACK_DURATION)        \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_TRACK_POSITION)        \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_PLAYBACK_SPEED)        \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_SEEKING_SPEED)         \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_CUR_TRACK_OBJ_ID)      \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_NEXT_TRACK_OBJ_ID)     \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_CUR_GROUP_OBJ_ID)      \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_PARENT_GRP_OBJ_ID)     \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_PLAYING_ORDER)         \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_MEDIA_STATE)           \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_MEDIA_CP)              \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP) \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID))
#else
/// Mask for Client Configuration bit field value
#define ACC_MCS_CLI_CFG_BF_MASK     (CO_BIT(ACC_MC_NTF_CHAR_TYPE_PLAYER_NAME)                \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_TRACK_CHANGED)         \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_TRACK_TITLE)           \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_TRACK_DURATION)        \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_TRACK_POSITION)        \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_PLAYBACK_SPEED)        \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_SEEKING_SPEED)         \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_PLAYING_ORDER)         \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_MEDIA_STATE)           \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_MEDIA_CP)              \
                                        | CO_BIT(ACC_MC_NTF_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP))
#endif //(GAF_ACC_OTS)

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Index of attributes for Media Control Service
enum acc_mcs_att
{
    /// Media Control Service Declaration
    ACC_MCS_ATT_SVC,

    /// Track Changed Characteristic Declaration
    ACC_MCS_ATT_TRACK_CHANGED_CHAR,
    /// Track Changed Characteristic Value
    ACC_MCS_ATT_TRACK_CHANGED_VAL,
    /// Track Changed Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_TRACK_CHANGED_CFG,

    /// Media State Characteristic Declaration
    ACC_MCS_ATT_MEDIA_STATE_CHAR,
    /// Media State Characteristic Value
    ACC_MCS_ATT_MEDIA_STATE_VAL,
    /// Media State Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_MEDIA_STATE_CFG,

    /// Control Control ID Characteristic Declaration
    ACC_MCS_ATT_CCID_CHAR,
    /// Control Control ID Characteristic Value
    ACC_MCS_ATT_CCID_VAL,
    /// Control Control ID Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_CCID_CFG,

    /// Attributes for mandatory characteristics with no optional attribute
    ACC_MCS_ATT_MIN_NB,

    /// Media Player Name Characteristic Declaration
    ACC_MCS_ATT_PLAYER_NAME_CHAR,
    /// Media Player Name Characteristic Value
    ACC_MCS_ATT_PLAYER_NAME_VAL,
    /// Media Player Name Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_PLAYER_NAME_CFG,

    #if (GAF_ACC_OTS)
    /// Media Player Icon Object ID Characteristic Declaration
    ACC_MCS_ATT_PLAYER_ICON_OBJ_ID_CHAR,
    /// Media Player Icon Object ID Characteristic Value
    ACC_MCS_ATT_PLAYER_ICON_OBJ_ID_VAL,
    #endif //(GAF_ACC_OTS)

    /// Media Player Icon URL Characteristic Declaration
    ACC_MCS_ATT_PLAYER_ICON_URL_CHAR,
    /// Media Player Icon URL Characteristic Value
    ACC_MCS_ATT_PLAYER_ICON_URL_VAL,

    /// Track Title Characteristic Declaration
    ACC_MCS_ATT_TRACK_TITLE_CHAR,
    /// Track Title Characteristic Value
    ACC_MCS_ATT_TRACK_TITLE_VAL,
    /// Track Title Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_TRACK_TITLE_CFG,

    /// Track Duration Characteristic Declaration
    ACC_MCS_ATT_TRACK_DURATION_CHAR,
    /// Track Duration Characteristic Value
    ACC_MCS_ATT_TRACK_DURATION_VAL,
    /// Track Duration Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_TRACK_DURATION_CFG,

    /// Track Position Characteristic Declaration
    ACC_MCS_ATT_TRACK_POSITION_CHAR,
    /// Track Position Characteristic Value
    ACC_MCS_ATT_TRACK_POSITION_VAL,
    /// Track Position Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_TRACK_POSITION_CFG,

    /// Playback Speed Characteristic Declaration
    ACC_MCS_ATT_PLAYBACK_SPEED_CHAR,
    /// Playback Speed Characteristic Value
    ACC_MCS_ATT_PLAYBACK_SPEED_VAL,
    /// Playback Speed Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_PLAYBACK_SPEED_CFG,

    /// Seeking Speed Characteristic Declaration
    ACC_MCS_ATT_SEEKING_SPEED_CHAR,
    /// Seeking Speed Characteristic Value
    ACC_MCS_ATT_SEEKING_SPEED_VAL,
    /// Seeking Speed Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_SEEKING_SPEED_CFG,

    #if (GAF_ACC_OTS)
    /// Current Track Segments Object ID Characteristic Declaration
    ACC_MCS_ATT_CURR_TRACK_SEG_OBJ_ID_CHAR,
    /// Current Track Segments Object ID Characteristic Value
    ACC_MCS_ATT_CURR_TRACK_SEG_OBJ_ID_VAL,

    /// Current Track Object ID Characteristic Declaration
    ACC_MCS_ATT_CURR_TRACK_OBJ_ID_CHAR,
    /// Current Track Object ID Characteristic Value
    ACC_MCS_ATT_CURR_TRACK_OBJ_ID_VAL,
    /// Current Track Object ID Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_CURR_TRACK_OBJ_ID_CFG,

    /// Next Track Object ID Characteristic Declaration
    ACC_MCS_ATT_NEXT_TRACK_OBJ_ID_CHAR,
    /// Next Track Object ID Characteristic Value
    ACC_MCS_ATT_NEXT_TRACK_OBJ_ID_VAL,
    /// Next Track Object ID Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_NEXT_TRACK_OBJ_ID_CFG,

    /// Current Group Object ID Characteristic Declaration
    ACC_MCS_ATT_CURR_GROUP_OBJ_ID_CHAR,
    /// Current Group Object ID Characteristic Value
    ACC_MCS_ATT_CURR_GROUP_OBJ_ID_VAL,
    /// Current Group Object ID Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_CURR_GROUP_OBJ_ID_CFG,

    /// Parent Group Object ID Characteristic Declaration
    ACC_MCS_ATT_PARENT_GROUP_OBJ_ID_CHAR,
    /// Parent Group Object ID Characteristic Value
    ACC_MCS_ATT_PARENT_GROUP_OBJ_ID_VAL,
    /// Parent Group Object ID Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_PARENT_GROUP_OBJ_ID_CFG,
    #endif //(GAF_ACC_OTS)

    /// Playing Order Characteristic Declaration
    ACC_MCS_ATT_PLAYING_ORDER_CHAR,
    /// Playing Order Characteristic Value
    ACC_MCS_ATT_PLAYING_ORDER_VAL,
    /// Playing Order Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_PLAYING_ORDER_CFG,

    /// Playing Order Supported Characteristic Declaration
    ACC_MCS_ATT_PLAYING_ORDER_SUPP_CHAR,
    /// Playing Order Supported Characteristic Value
    ACC_MCS_ATT_PLAYING_ORDER_SUPP_VAL,

    /// Media Control Point Characteristic Declaration
    ACC_MCS_ATT_MEDIA_CP_CHAR,
    /// Media Control Point Characteristic Value
    ACC_MCS_ATT_MEDIA_CP_VAL,
    /// Media Control Point Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_MEDIA_CP_CFG,

    /// Media Control Point Opcodes Supported Characteristic Declaration
    ACC_MCS_ATT_MEDIA_CP_OPCODE_SUPP_CHAR,
    /// Media Control Point Opcodes Supported Characteristic Value
    ACC_MCS_ATT_MEDIA_CP_OPCODE_SUPP_VAL,
    /// Media Control Point Opcodes Supported Characteristic Client Characteristic
    /// Configuration Descriptor
    ACC_MCS_ATT_MEDIA_CP_OPCODE_SUPP_CFG,

    #if (GAF_ACC_OTS)
    /// Search Results Object ID Characteristic Declaration
    ACC_MCS_ATT_SEARCH_RESULTS_OBJ_ID_CHAR,
    /// Search Results Object ID Characteristic Value
    ACC_MCS_ATT_SEARCH_RESULTS_OBJ_ID_VAL,
    /// Search Results Object ID Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_SEARCH_RESULTS_OBJ_ID_CFG,

    /// Search Control Point Characteristic Declaration
    ACC_MCS_ATT_SEARCH_CP_CHAR,
    /// Search Control Point Characteristic Value
    ACC_MCS_ATT_SEARCH_CP_VAL,
    /// Search Control Point Characteristic Client Characteristic Configuration Descriptor
    ACC_MCS_ATT_SEARCH_CP_CFG,
    #endif //(GAF_ACC_OTS)

    /// Maximum number of attributes that can be present in the service
    ACC_MCS_ATT_MAX_NB,
};

/// Media status bit field meaning
enum acc_mcs_media_status_bf
{
    /// Indicate if Media Control Service has been added
    ACC_MCS_MEDIA_STATUS_ADDED_POS = 0,
    ACC_MCS_MEDIA_STATUS_ADDED_BIT = CO_BIT(ACC_MCS_MEDIA_STATUS_ADDED_POS),

    /// Indicate if a notification is being sent
    ACC_MCS_MEDIA_STATUS_SENDING_NTF_POS = 1,
    ACC_MCS_MEDIA_STATUS_SENDING_NTF_BIT = CO_BIT(ACC_MCS_MEDIA_STATUS_SENDING_NTF_POS),

    /// Indicate if instance is a Generic Media Control Service
    ACC_MCS_MEDIA_STATUS_GENERIC_POS = 2,
    ACC_MCS_MEDIA_STATUS_GENERIC_BIT = CO_BIT(ACC_MCS_MEDIA_STATUS_GENERIC_POS),
};

/// General status bit field meaning
enum acc_mcs_status_bf
{
    /// Indicate if Generic Media Control Service has been added
    ACC_MCS_STATUS_GENERIC_ADDED_POS = 0,
    ACC_MCS_STATUS_GENERIC_ADDED_BIT = CO_BIT(ACC_MCS_STATUS_GENERIC_ADDED_POS),
};

/// Dummy value provided to GATT for sending of notifications
enum acc_mcs_gatt_dummy_ntf
{
    /// Media local index
    ACC_MCS_GATT_DUMMY_NTF_MEDIA_LID_LSB = 0,
    ACC_MCS_GATT_DUMMY_NTF_MEDIA_LID_MASK = 0x00FF,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Track information structure
typedef struct acc_mcs_track
{
    /// Track duration in multiple of 0.01 seconds
    int32_t track_dur;
    /// Track position (valid only if Media state is Paused)
    int32_t track_pos;
    #if (GAF_ACC_OTS)
    /// Current Track Segments Object ID
    acc_mc_object_id_t segments_obj_id;
    /// Current Track Object ID
    acc_mc_object_id_t current_obj_id;
    /// Next Track Object ID
    acc_mc_object_id_t next_obj_id;
    /// Current Group Object ID
    acc_mc_object_id_t group_obj_id;
    /// Parent Group Object ID
    acc_mc_object_id_t parent_obj_id;
    #endif //(GAF_ACC_OTS)
} acc_mcs_track_t;

/// Media information structure
typedef struct acc_mcs_media
{
    /// Current Track information structure
    acc_mcs_track_t track_info;
    /// Client configuration bit field
    uint32_t cli_cfg_bf[BLE_CONNECTION_MAX];
    /// Bit field indicating characteristics for which sending of notifications is supported
    uint32_t ntf_supp_bf;
    /// Notification queue
    co_list_t queue_ntf;
    /// Write queue
    co_list_t queue_wr;
    #if (GAF_ACC_OTS)
    /// Media Player Icon Object ID
    acc_mc_object_id_t icon_obj_id;
    /// Search Results Object ID
    acc_mc_object_id_t results_obj_id;
    #endif //(GAF_ACC_OTS)
    /// Supported Media Control Operation Codes bit field
    uint32_t opcodes_supp_bf;
    /// Start handle
    uint16_t shdl;
    /// End handle
    uint16_t ehdl;
    /// Supported Playing Order bit field
    uint16_t playing_order_supp_bf;
    /// Offset of characteristic value attributes in the service
    uint8_t offset[ACC_MC_CHAR_TYPE_MAX];
    /// Media local index
    uint8_t lid;
    /// CCID
    uint8_t ccid;
    /// Status bit field
    uint8_t status_bf;
    /// State
    uint8_t state;
    /// Seeking Speed
    int8_t seeking_speed;
    /// Playback Speed
    int8_t playback_speed;
    /// Playing Order
    uint8_t play_order;
    /// Result code
    uint8_t result;
} acc_mcs_media_t;

/// Buffer Metadata structure for a buffer containing a written value
typedef struct acc_mcs_buf_metadata_wr
{
    /// Pointer to Media information structure
    acc_mcs_media_t* p_media_info;
    /// Token
    uint16_t token;
    /// Connection local index
    uint8_t con_lid;
    /// Characteristic type or notification-capable characteristic type
    uint8_t type;
    /// Indicate if written attribute is a descriptor (!= 0) or not
    uint8_t desc;
    /// Indicate if confirmation is expected from application
    uint8_t wait_cfm;
} acc_mcs_buf_metadata_wr_t;

/// Buffer Metadata structure for a buffer containing a notified value
typedef struct acc_mcs_buf_metadata_ntf
{
    /// Attribute handle
    uint16_t hdl;
    /// Media local index
    uint8_t media_lid;
    /// Characteristic type
    uint8_t char_type;
    /// Notification policy
    uint8_t ntf_policy;
    /// Connection local index
    uint8_t con_lid;
} acc_mcs_buf_metadata_ntf_t;

/// Media Control Server environment structure
typedef struct acc_mcs_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const acc_mcs_cb_t* p_cb;
    /// GATT User local index
    uint8_t user_lid;
    /// Number of medias
    uint8_t nb_medias;
    /// Status bit field
    uint8_t status_bf;
    /// Media information structures
    acc_mcs_media_t media_info[__ARRAY_EMPTY];
} acc_mcs_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Pointer to Media Control Server environment
__STATIC acc_mcs_env_t* p_mcs_env;

/// Media Control Service content description
__STATIC const gatt_att16_desc_t acc_mcs_att[ACC_MCS_ATT_MAX_NB] =
{
    /// Media Control Service Declaration
    [ACC_MCS_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// Track Changed Characteristic Declaration
    [ACC_MCS_ATT_TRACK_CHANGED_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Track Changed Characteristic Value
    [ACC_MCS_ATT_TRACK_CHANGED_VAL] = {GATT_CHAR_MCS_TRACK_CHANGED, PROP(N),
                                       ACC_MC_TRACK_CHANGED_LEN},
    /// Track Changed Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_TRACK_CHANGED_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                       OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Media State Characteristic Declaration
    [ACC_MCS_ATT_MEDIA_STATE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Media State Characteristic Value
    [ACC_MCS_ATT_MEDIA_STATE_VAL] = {GATT_CHAR_MCS_MEDIA_STATE, PROP(RD) | PROP(N),
                                     ACC_MC_MEDIA_STATE_LEN | OPT(NO_OFFSET)},
    /// Media State Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_MEDIA_STATE_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                     OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Control Control ID Characteristic Declaration
    [ACC_MCS_ATT_CCID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Control Control ID Characteristic Value
    [ACC_MCS_ATT_CCID_VAL] = {GATT_CHAR_CCID, PROP(RD), OPT(NO_OFFSET) | GATT_CCID_LEN},
    /// Control Control ID Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_CCID_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                              OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Media Player Name Characteristic Declaration
    [ACC_MCS_ATT_PLAYER_NAME_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Media Player Name Characteristic Value
    [ACC_MCS_ATT_PLAYER_NAME_VAL] = {GATT_CHAR_MCS_PLAYER_NAME, PROP(RD), 0},
    /// Media Player Name Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_PLAYER_NAME_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                     OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    #if (GAF_ACC_OTS)
    /// Media Player Icon Object ID Characteristic Declaration
    [ACC_MCS_ATT_PLAYER_ICON_OBJ_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Media Player Icon Object ID Characteristic Value
    [ACC_MCS_ATT_PLAYER_ICON_OBJ_ID_VAL] = {GATT_CHAR_MCS_PLAYER_ICON_OBJ_ID, PROP(RD),
                                            OPT(NO_OFFSET) | ACC_MC_OBJ_ID_LEN},
    #endif //(GAF_ACC_OTS)

    /// Media Player Icon URL Characteristic Declaration
    [ACC_MCS_ATT_PLAYER_ICON_URL_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Media Player Icon URL Characteristic Value
    [ACC_MCS_ATT_PLAYER_ICON_URL_VAL] = {GATT_CHAR_MCS_PLAYER_ICON_URL, PROP(RD), 0},

    /// Track Title Characteristic Declaration
    [ACC_MCS_ATT_TRACK_TITLE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Track Title Characteristic Value
    [ACC_MCS_ATT_TRACK_TITLE_VAL] = {GATT_CHAR_MCS_TRACK_TITLE, PROP(RD), 0},
    /// Track Title Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_TRACK_TITLE_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                     OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Track Duration Characteristic Declaration
    [ACC_MCS_ATT_TRACK_DURATION_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Track Duration Characteristic Value
    [ACC_MCS_ATT_TRACK_DURATION_VAL] = {GATT_CHAR_MCS_TRACK_DURATION, PROP(RD),
                                        OPT(NO_OFFSET) | ACC_MC_TRACK_DURATION_LEN},
    /// Track Duration Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_TRACK_DURATION_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                        OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Track Position Characteristic Declaration
    [ACC_MCS_ATT_TRACK_POSITION_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Track Position Characteristic Value
    [ACC_MCS_ATT_TRACK_POSITION_VAL] = {GATT_CHAR_MCS_TRACK_POSITION, PROP(RD) | PROP(WR) | PROP(WC),
                                        OPT(NO_OFFSET) | ACC_MC_TRACK_POSITION_LEN},
    /// Track Position Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_TRACK_POSITION_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                        OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Playback Speed Characteristic Declaration
    [ACC_MCS_ATT_PLAYBACK_SPEED_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Playback Speed Characteristic Value
    [ACC_MCS_ATT_PLAYBACK_SPEED_VAL] = {GATT_CHAR_MCS_PLAYBACK_SPEED, PROP(RD) | PROP(WR) | PROP(WC),
                                        OPT(NO_OFFSET) | ACC_MC_PLAYBACK_SPEED_LEN},
    /// Playback Speed Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_PLAYBACK_SPEED_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                        OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Seeking Speed Characteristic Declaration
    [ACC_MCS_ATT_SEEKING_SPEED_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Seeking Speed Characteristic Value
    [ACC_MCS_ATT_SEEKING_SPEED_VAL] = {GATT_CHAR_MCS_SEEKING_SPEED, PROP(RD),
                                       OPT(NO_OFFSET) | ACC_MC_SEEKING_SPEED_LEN},
    /// Seeking Speed Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_SEEKING_SPEED_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                       OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    #if (GAF_ACC_OTS)
    /// Current Track Segments Object ID Characteristic Declaration
    [ACC_MCS_ATT_CURR_TRACK_SEG_OBJ_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Current Track Segments Object ID Characteristic Value
    [ACC_MCS_ATT_CURR_TRACK_SEG_OBJ_ID_VAL] = {GATT_CHAR_MCS_CUR_TRACK_SEG_OBJ_ID, PROP(RD),
                                               OPT(NO_OFFSET) | ACC_MC_OBJ_ID_LEN},

    /// Current Track Object ID Characteristic Declaration
    [ACC_MCS_ATT_CURR_TRACK_OBJ_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Current Track Object ID Characteristic Value
    [ACC_MCS_ATT_CURR_TRACK_OBJ_ID_VAL] = {GATT_CHAR_MCS_CUR_TRACK_OBJ_ID, PROP(RD) | PROP(WR) | PROP(WC),
                                           OPT(NO_OFFSET) | ACC_MC_OBJ_ID_LEN},
    /// Current Track Object ID Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_CURR_TRACK_OBJ_ID_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                           OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Next Track Object ID Characteristic Declaration
    [ACC_MCS_ATT_NEXT_TRACK_OBJ_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Next Track Object ID Characteristic Value
    [ACC_MCS_ATT_NEXT_TRACK_OBJ_ID_VAL] = {GATT_CHAR_MCS_NEXT_TRACK_OBJ_ID, PROP(RD) | PROP(WR) | PROP(WC),
                                           OPT(NO_OFFSET) | ACC_MC_OBJ_ID_LEN},
    /// Next Track Object ID Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_NEXT_TRACK_OBJ_ID_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                           OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Current Group Object ID Characteristic Declaration
    [ACC_MCS_ATT_CURR_GROUP_OBJ_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Current Group Object ID Characteristic Value
    [ACC_MCS_ATT_CURR_GROUP_OBJ_ID_VAL] = {GATT_CHAR_MCS_CUR_GROUP_OBJ_ID, PROP(RD) | PROP(WR) | PROP(WC),
                                           OPT(NO_OFFSET) | ACC_MC_OBJ_ID_LEN},
    /// Current Group Object ID Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_CURR_GROUP_OBJ_ID_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                           OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Parent Group Object ID Characteristic Declaration
    [ACC_MCS_ATT_PARENT_GROUP_OBJ_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Parent Group Object ID Characteristic Value
    [ACC_MCS_ATT_PARENT_GROUP_OBJ_ID_VAL] = {GATT_CHAR_MCS_PARENT_GROUP_OBJ_ID, PROP(RD),
                                             OPT(NO_OFFSET) | ACC_MC_OBJ_ID_LEN},
    /// Parent Group Object ID Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_PARENT_GROUP_OBJ_ID_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                             OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},
    #endif //(GAF_ACC_OTS)

    /// Playing Order Characteristic Declaration
    [ACC_MCS_ATT_PLAYING_ORDER_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Playing Order Characteristic Value
    [ACC_MCS_ATT_PLAYING_ORDER_VAL] = {GATT_CHAR_MCS_PLAYING_ORDER, PROP(RD) | PROP(WR) | PROP(WC),
                                       OPT(NO_OFFSET) | ACC_MC_PLAYING_ORDER_LEN},
    /// Playing Order Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_PLAYING_ORDER_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                       OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Playing Order Supported Characteristic Declaration
    [ACC_MCS_ATT_PLAYING_ORDER_SUPP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Playing Order Supported Characteristic Value
    [ACC_MCS_ATT_PLAYING_ORDER_SUPP_VAL] = {GATT_CHAR_MCS_PLAYING_ORDER_SUPP, PROP(RD),
                                            OPT(NO_OFFSET) | ACC_MC_PLAYING_ORDER_SUPP_LEN},

    /// Media Control Point Characteristic Declaration
    [ACC_MCS_ATT_MEDIA_CP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Media Control Point Characteristic Value
    [ACC_MCS_ATT_MEDIA_CP_VAL] = {GATT_CHAR_MCS_MEDIA_CP, PROP(N) | PROP(WR) | PROP(WC),
                                  OPT(NO_OFFSET) | ACC_MC_CP_POS_WR_LEN_MAX},
    /// Media Control Point Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_MEDIA_CP_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                  OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Media Control Point Opcodes Supported Characteristic Declaration
    [ACC_MCS_ATT_MEDIA_CP_OPCODE_SUPP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Media Control Point Opcodes Supported Characteristic Value
    [ACC_MCS_ATT_MEDIA_CP_OPCODE_SUPP_VAL] = {GATT_CHAR_MCS_MEDIA_CP_OPCODES_SUPP, PROP(RD),
                                              OPT(NO_OFFSET) | ACC_MC_MEDIA_CP_OPCODES_SUPP_LEN},
    /// Media Control Point Opcodes Supported Characteristic Client Characteristic
    /// Configuration Descriptor
    [ACC_MCS_ATT_MEDIA_CP_OPCODE_SUPP_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                              OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    #if (GAF_ACC_OTS)
    /// Search Results Object ID Characteristic Declaration
    [ACC_MCS_ATT_SEARCH_RESULTS_OBJ_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Search Results Object ID Characteristic Value
    [ACC_MCS_ATT_SEARCH_RESULTS_OBJ_ID_VAL] = {GATT_CHAR_MCS_SEARCH_RESULTS_OBJ_ID, PROP(RD) | PROP(N),
                                               OPT(NO_OFFSET) | ACC_MC_OBJ_ID_LEN},
    /// Search Results Object ID Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_SEARCH_RESULTS_OBJ_ID_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                               OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Search Control Point Characteristic Declaration
    [ACC_MCS_ATT_SEARCH_CP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Search Control Point Characteristic Value
    [ACC_MCS_ATT_SEARCH_CP_VAL] = {GATT_CHAR_MCS_SEARCH_CP, PROP(WR) | PROP(WC) | PROP(N),
                                   OPT(NO_OFFSET) | ACC_MC_SEARCH_CP_LEN_MAX},
    /// Search Control Point Characteristic Characteristic Client Characteristic Configuration Descriptor
    [ACC_MCS_ATT_SEARCH_CP_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                   OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},
    #endif //(GAF_ACC_OTS)
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Check validity of Object ID value
 * TODO [LT] - To be removed once OT function is available
 *
 * @param[in] p_object_id   Pointer to Object ID value
 *
 * @return True if provided value is valid, else False
 ****************************************************************************************
 */
__STATIC bool acc_mcs_is_object_id_valid(acc_mc_object_id_t* p_object_id)
{
    // Indicate if Object ID is valid
    bool is_valid = false;
    // Counter
    uint8_t cnt;

    for (cnt = 1; cnt < ACC_MC_OBJ_ID_LEN; cnt++)
    {
        if (p_object_id->obj_id[cnt] != 0)
        {
            is_valid = true;
            break;
        }
    }

    return (is_valid);
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Get pointer to a Media information structure
 *
 * @param[in] media_lid        Media local index
 * @param[out] pp_media_info   Pointer at which pointer to found Media information structure
 * will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_get_media(uint8_t media_lid, acc_mcs_media_t** pp_media_info)
{
    // Status
    uint16_t status;

    if (p_mcs_env != NULL)
    {
        // Check provided local index
        if (media_lid < p_mcs_env->nb_medias)
        {
            // Pointer to Media information structure
            acc_mcs_media_t* p_media_info = &p_mcs_env->media_info[media_lid];

            if (GETB(p_media_info->status_bf, ACC_MCS_MEDIA_STATUS_ADDED))
            {
                *pp_media_info = p_media_info;
                status = GAF_ERR_NO_ERROR;
            }
            else
            {
                status = GAF_ERR_INVALID_MEDIA;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Identify an attribute in a Media Control Service instance
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] hdl               Attribute handle
 * @param[out] p_type           Pointer at which characteristic type or notification-capable
 * characteristic type will be returned
 * @param[out] p_desc           Pointer at which kind of attribute (descriptor or not) will
 * be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_find_attribute(acc_mcs_media_t* p_media_info, uint16_t hdl,
                                         uint8_t* p_type, bool* p_desc)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Offset of attribute in the service
    uint16_t offset = hdl - p_media_info->shdl;
    // Characteristic type
    uint8_t char_type;
    // Initialize attribute status
    *p_desc = false;
    *p_type = ACC_MC_CHAR_TYPE_MAX;

    for (char_type = ACC_MC_CHAR_TYPE_PLAYER_NAME; char_type < ACC_MC_CHAR_TYPE_MAX; char_type++)
    {
        // Check if attribute is a Characteristic Value attribute
        if (offset == (p_media_info->offset[char_type] + PRF_ATT_OFFSET_CHAR_VAL))
        {
            *p_type = char_type;
            break;
        }

        // Check if attribute is a Descriptor attribute
        if (offset == (p_media_info->offset[char_type] + PRF_ATT_OFFSET_FIRST_DESC))
        {
            *p_type = char_type;
            *p_desc = true;
            break;
        }
    }

    if (*p_type == ACC_MC_CHAR_TYPE_MAX)
    {
        // Attribute has not been found
        status = ATT_ERR_ATTRIBUTE_NOT_FOUND;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Add characteristic in a (Generic) Media Control Service
 *
 * @param[in] p_media_info      Pointer to Media Information structure
 * @param[in] char_type         Characteristic type
 * @param[in] att_idx           Characteristic Declaration attribute index
 * @param[in] ntf_supp          Indicate if sending of notifications is supported for the
 *                              characteristic
 * @param[in] p_att             Pointer at which attributes information must be copied
 * @param[in|out] p_nb_atts     Pointer to current number of attributes in the service
 *                              The value is updated based on the added attributes for the
 *                              characteristic
 *
 * @return Number of added attributes
 ****************************************************************************************
 */
__STATIC void acc_mcs_add_char(acc_mcs_media_t* p_media_info, uint8_t char_type,
                               uint8_t att_idx, bool ntf_supp, gatt_att16_desc_t* p_att,
                               uint8_t* p_nb_atts)
{
    // Add the attributes for this characteristic
    memcpy(p_att, &acc_mcs_att[att_idx], PRF_CHAR_NB_ATT_MIN * sizeof(gatt_att16_desc_t));
    p_media_info->offset[char_type] = (*p_nb_atts);
    (*p_nb_atts) += PRF_CHAR_NB_ATT_MIN;

    if (ntf_supp)
    {
        p_att = p_att + PRF_ATT_OFFSET_CHAR_VAL;
        p_att->info |= PROP(N);

        p_att = p_att + (PRF_ATT_OFFSET_FIRST_DESC - PRF_ATT_OFFSET_CHAR_VAL);

        // Add the Client Characteristic Configuration descriptor attribute
        memcpy(p_att, &acc_mcs_att[att_idx + PRF_ATT_OFFSET_FIRST_DESC], sizeof(gatt_att16_desc_t));
        (*p_nb_atts)++;

        // Update notification configuration bit field mask
        p_media_info->ntf_supp_bf |= CO_BIT(char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Add Media Control Service in the database
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] cfg_bf            Configuration bit field
 * @param[in] nb_att_rsvd       Number of attributes reserved for the service
 * @param[in] ots_shdl          Start handle of included Object Transfer Service
 * @param[in] ots_ehdl          End handle of included Object Transfer Service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_add_svc(acc_mcs_media_t* p_media_info, uint32_t cfg_bf, uint16_t nb_att_rsvd,
                                  uint16_t ots_shdl, uint16_t ots_ehdl)
{
    // Status
    uint16_t status;
    // Number of attributes in the service
    uint8_t nb_atts = ACC_MCS_ATT_MIN_NB;
    // List of attribute information
    gatt_att16_desc_t mcs_att[ACC_MCS_ATT_MAX_NB];
    // Service UUID
    uint16_t uuid = GETB(cfg_bf, ACC_MCS_CFG_GENERIC)
                                        ? GATT_SVC_GENERIC_MEDIA_CONTROL : GATT_SVC_MEDIA_CONTROL;

    // Copy information about the mandatory attributes
    memcpy(&mcs_att[0], &acc_mcs_att[0], ACC_MCS_ATT_MIN_NB * sizeof(gatt_att16_desc_t));

    // Keep offset of characteristics
    p_media_info->offset[ACC_MC_CHAR_TYPE_TRACK_CHANGED] = ACC_MCS_ATT_TRACK_CHANGED_CHAR;
    p_media_info->offset[ACC_MC_CHAR_TYPE_MEDIA_STATE] = ACC_MCS_ATT_MEDIA_STATE_CHAR;
    p_media_info->offset[ACC_MC_CHAR_TYPE_CCID] = ACC_MCS_ATT_CCID_CHAR;

    // Update notification configuration bit field mask
    p_media_info->ntf_supp_bf |= (CO_BIT(ACC_MC_CHAR_TYPE_TRACK_CHANGED)
                                    | CO_BIT(ACC_MC_CHAR_TYPE_MEDIA_STATE));

    // Add Media Player Name characteristic
    acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_PLAYER_NAME, ACC_MCS_ATT_PLAYER_NAME_CHAR,
                     GETB(cfg_bf, ACC_MCS_CFG_PLAYER_NAME_NTF_SUPP)
                                     || GETB(cfg_bf, ACC_MCS_CFG_GENERIC),
                     &mcs_att[nb_atts], &nb_atts);

    #if (GAF_ACC_OTS)
    // Check if Media Player Icon Object ID characteristic is supported
    if (GETB(cfg_bf, ACC_MCS_CFG_PLAYER_ICON_OBJ_ID_SUPP))
    {
        // Add Media Player Icon Object ID characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_PLAYER_ICON_OBJ_ID,
                         ACC_MCS_ATT_PLAYER_ICON_OBJ_ID_CHAR, false, &mcs_att[nb_atts], &nb_atts);
    }
    #endif //(GAF_ACC_OTS)

    // Check if Media Player Icon URL characteristic is supported
    if (GETB(cfg_bf, ACC_MCS_CFG_PLAYER_ICON_URL_SUPP))
    {
        // Add Media Player Icon Object ID characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_PLAYER_ICON_URL,
                         ACC_MCS_ATT_PLAYER_ICON_URL_CHAR, false, &mcs_att[nb_atts], &nb_atts);
    }

    // Add Track Title characteristic
    acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_TRACK_TITLE, ACC_MCS_ATT_TRACK_TITLE_CHAR,
                     GETB(cfg_bf, ACC_MCS_CFG_TRACK_TITLE_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);

    // Add Track Duration characteristic
    acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_TRACK_DURATION, ACC_MCS_ATT_TRACK_DURATION_CHAR,
                     GETB(cfg_bf, ACC_MCS_CFG_TRACK_DURATION_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);

    // Add Track Position characteristic
    acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_TRACK_POSITION, ACC_MCS_ATT_TRACK_POSITION_CHAR,
                     GETB(cfg_bf, ACC_MCS_CFG_TRACK_POSITION_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);

    // Check if Playback Speed characteristic is supported
    if (GETB(cfg_bf, ACC_MCS_CFG_PLAYBACK_SPEED_SUPP))
    {
        // Add Playback Speed characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_PLAYBACK_SPEED, ACC_MCS_ATT_PLAYBACK_SPEED_CHAR,
                         GETB(cfg_bf, ACC_MCS_CFG_PLAYBACK_SPEED_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);
    }

    // Check if Seeking Speed characteristic is supported
    if (GETB(cfg_bf, ACC_MCS_CFG_SEEKING_SPEED_SUPP))
    {
        // Add Seeking Speed characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_SEEKING_SPEED, ACC_MCS_ATT_SEEKING_SPEED_CHAR,
                         GETB(cfg_bf, ACC_MCS_CFG_SEEKING_SPEED_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);
    }

    #if (GAF_ACC_OTS)
    // Check if Current Track Object ID characteristic is supported
    if (GETB(cfg_bf, ACC_MCS_CFG_CURR_TRACK_OBJ_ID_SUPP))
    {
        // Add Current Track Object ID characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID,
                         ACC_MCS_ATT_CURR_TRACK_OBJ_ID_CHAR,
                         GETB(cfg_bf, ACC_MCS_CFG_CURR_TRACK_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);

        // Add Current Track Segments Object ID characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID,
                         ACC_MCS_ATT_CURR_TRACK_SEG_OBJ_ID_CHAR, false, &mcs_att[nb_atts], &nb_atts);

        // Add Next Track Object ID characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID,
                         ACC_MCS_ATT_NEXT_TRACK_OBJ_ID_CHAR,
                         GETB(cfg_bf, ACC_MCS_CFG_NEXT_TRACK_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);

        // Add Current Group Object ID characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID,
                         ACC_MCS_ATT_CURR_GROUP_OBJ_ID_CHAR,
                         GETB(cfg_bf, ACC_MCS_CFG_CURR_GROUP_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);

        // Add Parent Group Object ID characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_PARENT_GROUP_OBJ_ID,
                         ACC_MCS_ATT_PARENT_GROUP_OBJ_ID_CHAR,
                         GETB(cfg_bf, ACC_MCS_CFG_PARENT_GROUP_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);
    }
    #endif //(GAF_ACC_OTS)

    // Check if Playing Order characteristic is supported
    if (GETB(cfg_bf, ACC_MCS_CFG_PLAYING_ORDER_SUPP))
    {
        // Add Seeking Speed characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_PLAYING_ORDER, ACC_MCS_ATT_PLAYING_ORDER_CHAR,
                         GETB(cfg_bf, ACC_MCS_CFG_PLAYING_ORDER_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);
    }

    // Check if Playing Order Supported characteristic is supported
    if (GETB(cfg_bf, ACC_MCS_CFG_PLAYING_ORDER_SUPP_SUPP))
    {
        // Add Seeking Speed characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_PLAYING_ORDER_SUPP,
                         ACC_MCS_ATT_PLAYING_ORDER_SUPP_CHAR, false, &mcs_att[nb_atts], &nb_atts);
    }

    // Check if Playing Order Supported characteristic is supported
    if (GETB(cfg_bf, ACC_MCS_CFG_MEDIA_CP_SUPP))
    {
        // Add Media Control Point characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_MEDIA_CP,
                         ACC_MCS_ATT_MEDIA_CP_CHAR, true, &mcs_att[nb_atts], &nb_atts);

        // Add Media Control Point Opcodes Supported characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP,
                         ACC_MCS_ATT_MEDIA_CP_OPCODE_SUPP_CHAR,
                         GETB(cfg_bf, ACC_MCS_CFG_MEDIA_CP_OPCODE_NTF_SUPP), &mcs_att[nb_atts], &nb_atts);
    }

    #if (GAF_ACC_OTS)
    // Check if Search Results Object ID characteristic
    if (GETB(cfg_bf, ACC_MCS_CFG_SEARCH_RESULT_OBJ_ID_SUPP))
    {
        // Add Search Control Point characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_SEARCH_CP,
                         ACC_MCS_ATT_SEARCH_CP_CHAR, true, &mcs_att[nb_atts], &nb_atts);

        // Add Search Results Object ID characteristic
        acc_mcs_add_char(p_media_info, ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID,
                         ACC_MCS_ATT_SEARCH_RESULTS_OBJ_ID_CHAR, true, &mcs_att[nb_atts], &nb_atts);
    }
    #endif //(GAF_ACC_OTS)

    // Add the service in the database
    status = gatt_db_svc16_add(p_mcs_env->user_lid, SVC_SEC_LVL(NO_AUTH), uuid,
                               nb_atts, NULL, (const gatt_att16_desc_t*)&mcs_att,
                               co_max(nb_atts, nb_att_rsvd), &p_media_info->shdl);

    if (status == GAP_ERR_NO_ERROR)
    {
        p_media_info->ehdl = p_media_info->shdl + nb_atts;
    }

    return (status);
}

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Get value of either Media Player Icon Object ID or Current
 * Track Segments Object ID or Current Track Object ID or Next Track Object ID or Current
 * Group Object ID or Parent Group Object ID or Search Results Object ID characteristic
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type         Characteristic type
 *
 * @return Pointer to the requested Object ID value
 ****************************************************************************************
 */
__STATIC acc_mc_object_id_t* acc_mcs_get_obj_id(acc_mcs_media_t* p_media_info, uint8_t char_type)
{
    // Pointer to Object ID value
    acc_mc_object_id_t *p_obj_id;

    switch (char_type)
    {
        case (ACC_MC_CHAR_TYPE_PLAYER_ICON_OBJ_ID):
        {
            p_obj_id = &p_media_info->icon_obj_id;
        } break;

        case (ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID):
        {
            if (p_media_info->state == ACC_MC_MEDIA_STATE_INACTIVE)
            {
                p_obj_id = NULL;
            }
            else
            {
                p_obj_id = &p_media_info->track_info.segments_obj_id;
            }
        } break;

        case (ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID):
        {
            if (p_media_info->state == ACC_MC_MEDIA_STATE_INACTIVE)
            {
                p_obj_id = NULL;
            }
            else
            {
                p_obj_id = &p_media_info->track_info.current_obj_id;
            }
        } break;

        case (ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID):
        {
            p_obj_id = &p_media_info->track_info.next_obj_id;
        } break;

        case (ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID):
        {
            p_obj_id = &p_media_info->track_info.group_obj_id;
        } break;

        case (ACC_MC_CHAR_TYPE_PARENT_GROUP_OBJ_ID):
        {
            p_obj_id = &p_media_info->track_info.parent_obj_id;
        } break;

        // case (ACC_MC_CHAR_TYPE_SEARCH_RESULT_OBJ_ID):
        default:
        {
            p_obj_id = &p_media_info->results_obj_id;
        } break;
    }

    return (p_obj_id);
}

/**
 ****************************************************************************************
 * @brief Check validity of Search Control Point items
 *
 * @param[in] param_len     Length of parameter value
 * @param[in] p_param       Pointer to parameter value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_check_search_items(uint8_t param_len, uint8_t* p_param)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    while (param_len)
    {
        // Length
        uint8_t item_len = *(p_param + ACC_MC_SEARCH_CP_ITEM_LEN_POS);
        // Type
        uint8_t type = *(p_param + ACC_MC_SEARCH_CP_TYPE_POS);

        if ((item_len < ACC_MC_SEARCH_CP_ITEM_LEN_MIN)
                || ((item_len + 1) > param_len)
                || (type < ACC_MC_SEARCH_TYPE_MIN)
                || (type >= ACC_MC_SEARCH_TYPE_MAX))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        if (type < ACC_MC_SEARCH_ONLY_TRACKS)
        {
            if (item_len == ACC_MC_SEARCH_CP_ITEM_LEN_MIN)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }
        else
        {
            if (item_len != ACC_MC_SEARCH_CP_ITEM_LEN_MIN)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }

        param_len -= (item_len + 1);
        p_param += (item_len + 1);
    }

    return (status);
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for a Client Characteristic Configuration
 * descriptor
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] cli_cfg_bf        Client configuration bit field
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_prepare_buf_cfg(co_buf_t** pp_buf, uint16_t cli_cfg_bf, uint8_t char_type)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, PRF_CCC_DESC_LEN, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Value
        uint16_t value = ((cli_cfg_bf & CO_BIT(char_type)) != 0)
                                                    ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;

        // Fill the buffer
        co_write16p(p_data, co_htobs(value));
    }

    return (status);
}

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for either Media Player Icon Object ID or Current
 * Track Segments Object ID or Current Track Object ID or Next Track Object ID or Current
 * Group Object ID or Parent Group Object ID or Search Results Object ID characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_prepare_buf_obj_id(co_buf_t** pp_buf, acc_mcs_media_t* p_media_info,
                                             uint8_t char_type)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN,
                                   ACC_MC_OBJ_ID_LEN, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to Object ID value
        acc_mc_object_id_t* p_obj_id = acc_mcs_get_obj_id(p_media_info, char_type);
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        if (p_obj_id != NULL)
        {
            // Copy the value in the buffer
            memcpy(p_data, &p_obj_id->obj_id[0], ACC_MC_OBJ_ID_LEN);
        }
        else
        {
            co_buf_tail_release(*pp_buf, ACC_MC_OBJ_ID_LEN);
        }
    }

    return (status);
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for either Media Player Name or Media Player
 * Icon URL or Track Title characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_media_info     Pointer to Media information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_prepare_buf_str(co_buf_t** pp_buf, uint16_t len, uint8_t* p_val)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, len, GATT_BUFFER_TAIL_LEN);

    if ((status == CO_ERROR_NO_ERROR)
            && (len != 0))
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Copy the value in the buffer
        memcpy(p_data, p_val, len);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Media Control Point characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] opcode            Operation code
 * @param[in] result            Result
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_prepare_buf_media_cp(co_buf_t** pp_buf,
                                               uint8_t opcode, uint8_t result)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN,
                                   ACC_MC_CP_POS_NTF_LEN, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to Data part of the buffer
        uint8_t *p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *(p_data + ACC_MC_CP_POS_NTF_OPCODE_POS) = opcode;
        *(p_data + ACC_MC_CP_POS_NTF_RESULT_POS) = result;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for either Track Duration or Track Position or
 * Playback Speed or Seeking Speed or Playing Order or Playing Order Supported or Media
 * State or Media Control Point Opcodes Supported or Content Control ID characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_prepare_buf(co_buf_t** pp_buf,
                                      acc_mcs_media_t* p_media_info, uint8_t char_type)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN,
                                   ACC_MC_TRACK_DURATION_LEN, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to Data part of the buffer
        uint8_t *p_data = co_buf_data(*pp_buf);

        switch (char_type)
        {
            case (ACC_MC_CHAR_TYPE_TRACK_CHANGED):
            {
                co_buf_tail_release(*pp_buf, ACC_MC_TRACK_DURATION_LEN);
            } break;

            case (ACC_MC_CHAR_TYPE_TRACK_DURATION):
            {
                co_write32p(p_data, co_htobl(p_media_info->track_info.track_dur));
            } break;

            case (ACC_MC_CHAR_TYPE_TRACK_POSITION):
            {
                co_write32p(p_data, co_htobl(p_media_info->track_info.track_pos));
            } break;

            case (ACC_MC_CHAR_TYPE_PLAYBACK_SPEED):
            {
                *p_data = p_media_info->playback_speed;
                co_buf_tail_release(*pp_buf, ACC_MC_TRACK_DURATION_LEN - ACC_MC_PLAYBACK_SPEED_LEN);
            } break;

            case (ACC_MC_CHAR_TYPE_SEEKING_SPEED):
            {
                *p_data = p_media_info->seeking_speed;
                co_buf_tail_release(*pp_buf, ACC_MC_TRACK_DURATION_LEN - ACC_MC_SEEKING_SPEED_LEN);
            } break;

            case (ACC_MC_CHAR_TYPE_PLAYING_ORDER):
            {
                *p_data = p_media_info->play_order;
                co_buf_tail_release(*pp_buf, ACC_MC_TRACK_DURATION_LEN - ACC_MC_PLAYING_ORDER_LEN);
            } break;

            case (ACC_MC_CHAR_TYPE_PLAYING_ORDER_SUPP):
            {
                co_write16p(p_data, co_htobs(p_media_info->playing_order_supp_bf));
                co_buf_tail_release(*pp_buf, ACC_MC_TRACK_DURATION_LEN - ACC_MC_PLAYING_ORDER_SUPP_LEN);
            } break;

            case (ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP):
            {
                co_write32p(p_data, co_htobl(p_media_info->opcodes_supp_bf));
            } break;

            case (ACC_MC_CHAR_TYPE_MEDIA_STATE):
            {
                *p_data = p_media_info->state;
                co_buf_tail_release(*pp_buf, ACC_MC_TRACK_DURATION_LEN - GATT_CCID_LEN);
            } break;

            #if (GAF_ACC_OTS)
            case (ACC_MC_CHAR_TYPE_SEARCH_CP):
            {
                *p_data = p_media_info->result;
                co_buf_tail_release(*pp_buf, ACC_MC_TRACK_DURATION_LEN - ACC_MC_SEARCH_CP_RESULT_LEN);
            } break;
            #endif //(GAF_ACC_OTS)

            case (ACC_MC_CHAR_TYPE_CCID):
            {
                *p_data = p_media_info->ccid;
                co_buf_tail_release(*pp_buf, ACC_MC_TRACK_DURATION_LEN - GATT_CCID_LEN);
            } break;

            default:
            {

            } break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Get bit field indicating Client device to which notification can be sent for
 * a given characteristic
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type     Characteristic type
 * @param[in] ntf_policy        Notification policy
 * @param[in] con_lid           Connection local index
 *
 * @return Connection local index bit field
 ****************************************************************************************
 */
__STATIC uint32_t acc_mcs_get_con_lid_bf(acc_mcs_media_t* p_media_info, uint8_t char_type,
                                        uint8_t ntf_policy, uint8_t con_lid)
{
    // Connection local index bit field
    uint32_t conlid_bf = 0;

    if (ntf_policy == PRF_EVT_POLICY_SINGLE)
    {
        if (p_media_info->cli_cfg_bf[con_lid] & CO_BIT(char_type))
        {
            conlid_bf |= CO_BIT(con_lid);
        }
    }
    else
    {
        // Connection local index
        uint8_t con_lid_loop;

        for (con_lid_loop = 0; con_lid_loop < BLE_CONNECTION_MAX; con_lid_loop++)
        {
            // Check that connection is well established
            if (gapc_get_conhdl(con_lid_loop) == GAP_INVALID_CONHDL)
            {
                continue;
            }

            // Check that sending of notification is enabled for the characteristic
             if (p_media_info->cli_cfg_bf[con_lid_loop] & CO_BIT(char_type))
             {
                 conlid_bf |= CO_BIT(con_lid_loop);
             }
        }

        if (ntf_policy == PRF_EVT_POLICY_ALL_BUT)
        {
            conlid_bf &= ~CO_BIT(con_lid);
        }
    }

    return (conlid_bf);
}

/**
 ****************************************************************************************
 * @brief Check content of notification queue
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] sent              Indicate if function is called after indication that a
 * notification has been sent
 ****************************************************************************************
 */
__STATIC void acc_mcs_check_ntf_queue(acc_mcs_media_t* p_media_info, bool sent)
{
    if (sent)
    {
        // Clear the bit indicating that a notification is being sent
        SETB(p_media_info->status_bf, ACC_MCS_MEDIA_STATUS_SENDING_NTF, 0);
    }

    while (!GETB(p_media_info->status_bf, ACC_MCS_MEDIA_STATUS_SENDING_NTF)
                && co_list_pick(&p_media_info->queue_ntf))
    {
        // Extract the first buffer from the list
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_media_info->queue_ntf);
        // Pointer to Buffer metadata structure
        acc_mcs_buf_metadata_ntf_t* p_metadata = (acc_mcs_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
        // Connection local index bit field
        uint32_t conlid_bf = acc_mcs_get_con_lid_bf(p_media_info, p_metadata->char_type,
                                                    p_metadata->ntf_policy, p_metadata->con_lid);

        // Check if notification must be sent to at least one Client device
        if (conlid_bf != 0)
        {
            // Dummy value
            uint16_t dummy = 0;

            // Prepare dummy value
            SETF(dummy, ACC_MCS_GATT_DUMMY_NTF_MEDIA_LID, p_media_info->lid);

            // Send the notification
            if (gatt_srv_event_mtp_send(conlid_bf, p_mcs_env->user_lid, dummy,
                                        GATT_NOTIFY, p_metadata->hdl, p_buf, true) == GAP_ERR_NO_ERROR)
            {
                // Set the bit indicating that a notification is being sent
                SETB(p_media_info->status_bf, ACC_MCS_MEDIA_STATUS_SENDING_NTF, 1);
            }
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Insert a buffer at end of notification queue for a Media
 *
 * @param[in] p_media_info          Pointer to Media information structure
 * @param[in] p_buf                 Pointer to Buffer
 * @param[in] char_type         Characteristic type
 * @param[in] ntf_policy            Notification policy
 * @param[in] con_lid               Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_queue_ntf(acc_mcs_media_t* p_media_info, co_buf_t* p_buf,
                                uint8_t char_type, uint8_t ntf_policy, uint8_t con_lid)
{
    // Pointer to Buffer metadata structure
    acc_mcs_buf_metadata_ntf_t* p_metadata = (acc_mcs_buf_metadata_ntf_t*)co_buf_metadata(p_buf);

    // Fill the Buffer metadata structure
    p_metadata->media_lid = p_media_info->lid;
    p_metadata->ntf_policy = ntf_policy;
    p_metadata->char_type = char_type;
    p_metadata->con_lid = con_lid;
    p_metadata->hdl = p_media_info->shdl + p_media_info->offset[char_type]
                                         + PRF_ATT_OFFSET_CHAR_VAL;;

    // Insert the buffer in the notification queue
    co_list_push_back(&p_media_info->queue_ntf, &p_buf->hdr);
}

/**
 ****************************************************************************************
 * @brief Send notification for either Track Duration or Track Position or Playback Speed
 * or Seeking Speed or Playing Order or Media State or Media Control Point Opcodes Supported
 * characteristic
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type         Characteristic type
 * @param[in] con_lid           Connection local index of connection to which notification
 * cannot be sent. GAP_INVALID_CONIDX indicates that the notification can be sent to all
 * Client devices
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_send_ntf(acc_mcs_media_t* p_media_info, uint8_t char_type, uint8_t con_lid)
{
    // Check if sending of notification is supported for the characteristic
    if (p_media_info->ntf_supp_bf & CO_BIT(char_type))
    {
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Status
        uint16_t status = acc_mcs_prepare_buf(&p_buf, p_media_info, char_type);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Notification policy
            uint8_t ntf_policy = (con_lid == GAP_INVALID_CONIDX)
                                            ? PRF_EVT_POLICY_ALL : PRF_EVT_POLICY_SINGLE;

            // Insert the buffer in the notification queue
            acc_mcs_queue_ntf(p_media_info, p_buf, char_type, ntf_policy, con_lid);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send notification for either Media Player Name or Track Title characteristic
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type         Characteristic type
 * @param[in] len               Length of value
 * @param[in] p_val             Pointer to value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_send_ntf_str(acc_mcs_media_t* p_media_info, uint8_t char_type,
                                   uint16_t len, uint8_t *p_val)
{
    // Check if sending of notification is supported for the characteristic
    if (p_media_info->ntf_supp_bf & CO_BIT(char_type))
    {
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Status
        uint16_t status = acc_mcs_prepare_buf_str(&p_buf, len, p_val);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Insert the buffer in the notification queue
            acc_mcs_queue_ntf(p_media_info, p_buf, char_type, PRF_EVT_POLICY_ALL, 0);
        }
    }
}

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Send notification for either Media Player Icon Object ID or Current
 * Track Segments Object ID or Current Track Object ID or Next Track Object ID or Current
 * Group Object ID or Parent Group Object ID or Search Results Object ID characteristic
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type         Characteristic type
 * @param[in] con_lid           Connection local index of connection to which notification
 * cannot be sent. GAP_INVALID_CONIDX indicates that the notification can be sent to all
 * Client devices
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_send_ntf_obj_id(acc_mcs_media_t* p_media_info, uint8_t char_type,
                                      uint8_t con_lid)
{
    // Check if sending of notification is supported for the characteristic
    if (p_media_info->ntf_supp_bf & CO_BIT(char_type))
    {
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Status
        uint16_t status = acc_mcs_prepare_buf_obj_id(&p_buf, p_media_info, char_type);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Notification policy
            uint8_t ntf_policy;

            if (char_type == ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID)
            {
                // Sanity check
                ASSERT_INFO(con_lid != GAP_INVALID_CONIDX, con_lid, 0);

                ntf_policy = PRF_EVT_POLICY_SINGLE;
            }
            else
            {
                ntf_policy = (con_lid == GAP_INVALID_CONIDX)
                                        ? PRF_EVT_POLICY_ALL : PRF_EVT_POLICY_ALL_BUT;
            }

            // Insert the buffer in the notification queue
            acc_mcs_queue_ntf(p_media_info, p_buf, char_type, ntf_policy, con_lid);
        }
    }
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Send a notification for Media Control Point characteristic
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] con_lid           Connection local index
 * @param[in] opcode            Operation code
 * @param[in] result            Result
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_send_ntf_cp_rsp(acc_mcs_media_t* p_media_info, uint8_t con_lid,
                                      uint8_t opcode, uint8_t result)
{
    // Pointer to Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status = acc_mcs_prepare_buf_media_cp(&p_buf, opcode, result);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Insert the buffer in the notification queue
        acc_mcs_queue_ntf(p_media_info, p_buf,
                          ACC_MC_CHAR_TYPE_MEDIA_CP, PRF_EVT_POLICY_SINGLE, con_lid);
    }
}

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Set value of either Media Player Icon Object ID or Current
 * Track Segments Object ID or Current Track Object ID or Next Track Object ID or Current
 * Group Object ID or Parent Group Object ID or Search Results Object ID characteristic
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type         Characteristic type
 * @param[in] p_obj_id          Pointer to Object ID value
 * @param[in] con_lid           Connection local index for connection on which a notification
 * should not be sent. GAP_INVALID_CONIDX indicates that a notification can be sent to all
 * Client device
 ****************************************************************************************
 */
__STATIC void acc_mcs_set_obj_id(acc_mcs_media_t* p_media_info, uint8_t char_type,
                                 acc_mc_object_id_t* p_obj_id, uint8_t con_lid)
{
    // Object ID value
    acc_mc_object_id_t obj_id;
    // Pointer to Object ID value to update
    acc_mc_object_id_t *p_curr_obj_id = acc_mcs_get_obj_id(p_media_info, char_type);

    if (p_curr_obj_id != NULL)
    {
        if (p_obj_id != NULL)
        {
            memcpy(&obj_id, p_obj_id, sizeof(acc_mc_object_id_t));
        }
        else
        {
            memset(&obj_id, 0, sizeof(acc_mc_object_id_t));
        }

        if (char_type != ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID)
        {
            // Check if Object ID value has been updated or it's a Search Result Object ID
            if (memcmp(p_curr_obj_id, &obj_id, sizeof(acc_mc_object_id_t))
                    || (char_type == ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID))
            {
                // Keep the new value
                memcpy(p_curr_obj_id, &obj_id, sizeof(acc_mc_object_id_t));

                // Send notification of the indicated characteristic
                acc_mcs_send_ntf_obj_id(p_media_info, char_type, con_lid);
            }
        }
        else
        {
            // Keep the new value
            memcpy(p_curr_obj_id, &obj_id, sizeof(acc_mc_object_id_t));
        }
    }
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Set Inactive state for a Media
 *
 * @param[in] p_media_info      Pointer to Media information structure
 ****************************************************************************************
 */
__STATIC void acc_mcs_set_inactive(acc_mcs_media_t* p_media_info)
{
    // Go to Pause state
    p_media_info->state = ACC_MC_MEDIA_STATE_INACTIVE;

    // Send notification for the Media State characteristic
    acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_MEDIA_STATE, GAP_INVALID_CONIDX);
}

/**
 ****************************************************************************************
 * @brief Handle write of a Client Characteristic Configuration descriptor
 *
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_cli_cfg_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    if (co_buf_data_len(p_buf) == PRF_CCC_DESC_LEN)
    {
        // Pointer to Buffer metadata structure
        acc_mcs_buf_metadata_wr_t* p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);
        // Pointer to Media information structure
        acc_mcs_media_t* p_media_info = p_metadata->p_media_info;
        // Connection local index
        uint8_t con_lid = p_metadata->con_lid;
        // Keep current client configuration
        uint8_t cur_cli_cfg = p_media_info->cli_cfg_bf[con_lid];
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract the written configuration
        uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            // Disable sending of notifications for this connection
            p_media_info->cli_cfg_bf[con_lid] &= ~CO_BIT(p_metadata->type);
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            // Enable sending of notifications for this connection
            p_media_info->cli_cfg_bf[con_lid] |= CO_BIT(p_metadata->type);
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if ((status == GAP_ERR_NO_ERROR)
                && (cur_cli_cfg != p_media_info->cli_cfg_bf[con_lid]))
        {
            // Pointer to set of callback functions for communication with upper layer
            const acc_mcs_cb_t* p_cb = p_mcs_env->p_cb;

            // Inform upper layers about the new client configuration
            p_cb->cb_bond_data(p_media_info->lid, con_lid, p_media_info->cli_cfg_bf[con_lid]);
        }
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Media Control Point characteristic
 *
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_media_cp_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Data length
    uint16_t data_len = co_buf_data_len(p_buf);

    // Check length
    if (data_len >= ACC_MC_CP_POS_WR_LEN_MIN)
    {
        // Pointer to Buffer metadata structure
        acc_mcs_buf_metadata_wr_t* p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Opcode to return in the result if an error is detected
        uint8_t opcode = *(p_data + ACC_MC_CP_POS_WR_OPCODE_POS);

        // Check operation code
        if (((opcode >= ACC_MC_OPCODE_PLAY) && (opcode <= ACC_MC_OPCODE_STOP))
                || (opcode == ACC_MC_OPCODE_MOVE_RELATIVE)
                || ((opcode >= ACC_MC_OPCODE_PREV_SEG) && (opcode <= ACC_MC_OPCODE_GOTO_SEG))
                || ((opcode >= ACC_MC_OPCODE_PREV_TRACK) && (opcode <= ACC_MC_OPCODE_GOTO_TRACK))
                || ((opcode >= ACC_MC_OPCODE_PREV_GROUP) && (opcode <= ACC_MC_OPCODE_GOTO_GROUP)))
        {
            if ((opcode == ACC_MC_OPCODE_MOVE_RELATIVE)
                    || (opcode == ACC_MC_OPCODE_GOTO_SEG)
                    || (opcode == ACC_MC_OPCODE_GOTO_TRACK)
                    || (opcode == ACC_MC_OPCODE_GOTO_GROUP))
            {
                if (data_len != ACC_MC_CP_POS_WR_LEN_MAX)
                {
                    status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
                }
            }
            else
            {
                if (data_len != ACC_MC_CP_POS_WR_LEN_MIN)
                {
                    status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
                }
            }

            if (status == GAF_ERR_NO_ERROR)
            {
                // Pointer to Media information structure
                acc_mcs_media_t* p_media_info = p_metadata->p_media_info;
                // Result
                uint8_t result = ACC_MC_MEDIA_CP_RESULT_SUCCESS;

                do
                {
                    // Pointer to set of callback functions for communication with upper layer
                    const acc_mcs_cb_t* p_cb = p_mcs_env->p_cb;
                    // Value
                    uint32_t val = 0;

                    if (opcode <= ACC_MC_OPCODE_GOTO_SEG)
                    {
                        if (p_media_info->state == ACC_MC_MEDIA_STATE_INACTIVE)
                        {
                            result = ACC_MC_MEDIA_CP_RESULT_PLAYER_INACTIVE;
                            break;
                        }
                        else
                        {
                            if (opcode == ACC_MC_OPCODE_PLAY)
                            {
                                if (p_media_info->state == ACC_MC_MEDIA_STATE_PLAYING)
                                {
                                    break;
                                }
                            }
                            else if (opcode == ACC_MC_OPCODE_PAUSE)
                            {
                                if (p_media_info->state == ACC_MC_MEDIA_STATE_PAUSED)
                                {
                                    break;
                                }
                            }
                        }
                    }

                    // Inform the upper layer about the written value
                    p_cb->cb_control_req(p_media_info->lid, p_metadata->con_lid, opcode, val);

                    // Keep in mind that a confirmation is expected
                    p_metadata->wait_cfm = true;
                } while (0);

                if ((p_metadata->wait_cfm == false)
                        || (result != ACC_MC_MEDIA_CP_RESULT_SUCCESS))
                {
                    acc_mcs_send_ntf_cp_rsp(p_media_info, p_metadata->con_lid,
                                            opcode, result);
                }
            }
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    return (status);
}

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Handle write of Search Control Point characteristic
 *
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_search_cp_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Data length
    uint16_t data_len = co_buf_data_len(p_buf);

    // Check length
    if (data_len >= ACC_MC_SEARCH_CP_LEN_MIN)
    {
        // Pointer to Buffer data part
        uint8_t* p_data = co_buf_data(p_buf);

        // Check validity of provided items
        status = acc_mcs_check_search_items(data_len, p_data);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to Buffer metadata structure
            acc_mcs_buf_metadata_wr_t* p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);
            // Pointer to Media information structure
            acc_mcs_media_t* p_media_info = p_metadata->p_media_info;
            // Pointer to set of callback functions for communication with upper layer
            const acc_mcs_cb_t* p_cb = p_mcs_env->p_cb;

            // Inform the upper layer about the written value
            p_cb->cb_search_req(p_media_info->lid, p_metadata->con_lid, data_len, p_data);

            // Keep in mind that a confirmation is expected
            p_metadata->wait_cfm = true;
        }
        else
        {
            status = ATT_ERR_INVALID_PDU;
        }
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of either Current Track Object ID or Next Track Object ID or
 * Current Group Object ID characteristic
 *
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_obj_id_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check length
    if (co_buf_data_len(p_buf) == ACC_MC_OBJ_ID_LEN)
    {
        // Pointer to Object ID value
        acc_mc_object_id_t* p_obj_id = (acc_mc_object_id_t*)co_buf_data(p_buf);

        // Check if written Object ID is valid
        if (acc_mcs_is_object_id_valid(p_obj_id))
        {
            do
            {
                // Pointer to Buffer metadata structure
                acc_mcs_buf_metadata_wr_t* p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);
                // Pointer to Media information structure
                acc_mcs_media_t* p_media_info = p_metadata->p_media_info;
                // Pointer to set of callback functions for communication with upper layer
                const acc_mcs_cb_t* p_cb = p_mcs_env->p_cb;
                // Pointer to Object ID value to update
                acc_mc_object_id_t *p_curr_obj_id = acc_mcs_get_obj_id(p_media_info, p_metadata->type);

                if (p_curr_obj_id != NULL)
                {
                    // Check if Object ID value has been updated
                    if (!memcmp(p_curr_obj_id, p_obj_id, sizeof(acc_mc_object_id_t)))
                    {
                        // Object ID is not being modified
                        break;
                    }
                }

                // Inform the upper layer about the written value
                p_cb->cb_set_object_id_req(p_media_info->lid, p_metadata->con_lid,
                                           p_metadata->type, p_obj_id);

                // Keep in mind that a confirmation is expected
                p_metadata->wait_cfm = true;
            } while (0);
        }
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    return (status);
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Handle write of either Track Position or Playback Speed or Playing Order characteristic
 *
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcs_val_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Pointer to Buffer metadata structure
    acc_mcs_buf_metadata_wr_t* p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);
    // Pointer to Media information structure
    acc_mcs_media_t* p_media_info = p_metadata->p_media_info;
    // Data length
    uint16_t data_len = co_buf_data_len(p_buf);
    // Pointer to Buffer data part
    uint8_t* p_data = co_buf_data(p_buf);
    // Value
    uint32_t val;

    switch (p_metadata->type)
    {
        case (ACC_MC_CHAR_TYPE_TRACK_POSITION):
        {
            if (data_len == ACC_MC_TRACK_POSITION_LEN)
            {
                val = co_btohl(co_read32p(p_data));
            }
            else
            {
                status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
            }
        } break;

        case (ACC_MC_CHAR_TYPE_PLAYBACK_SPEED):
        {
            if (data_len == ACC_MC_PLAYBACK_SPEED_LEN)
            {
                val = *p_data;
            }
            else
            {
                status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
            }
        } break;

        //case (ACC_MC_CHAR_TYPE_PLAYING_ORDER):
        default:
        {
            if (data_len == ACC_MC_PLAYING_ORDER_LEN)
            {
                val = *p_data;

                // Check the value
                if ((val < ACC_MC_PLAY_ORDER_MIN)
                        || (val >= ACC_MC_PLAY_ORDER_MAX))
                {
                    status = PRF_APP_ERROR;
                }
                else
                {
                    // Check if the Playing Order Supported characteristic is supported
                    if (p_media_info->offset[ACC_MC_CHAR_TYPE_PLAYING_ORDER] != 0)
                    {
                        // Check if the playing order is supported
                        if ((p_media_info->playing_order_supp_bf & CO_BIT(val - 1)) == 0)
                        {
                            status = PRF_APP_ERROR;
                            break;
                        }
                    }
                }
            }
            else
            {
                status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
            }
        } break;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to set of callback functions for communication with upper layer
        const acc_mcs_cb_t* p_cb = p_mcs_env->p_cb;

        // Inform the upper layer about the written value
        p_cb->cb_set_req(p_media_info->lid, p_metadata->con_lid, p_metadata->type, val);

        // Keep in mind that a confirmation is expected
        p_metadata->wait_cfm = true;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check content of write queue
 *
 * @param[in] p_media_info     Pointer to Media information structure
 ****************************************************************************************
 */
__STATIC void acc_mcs_check_wr_queue(acc_mcs_media_t* p_media_info)
{
    // Get first buffer in the write queue
    co_buf_t* p_buf = (co_buf_t*)co_list_pick(&p_media_info->queue_wr);

    while (p_buf)
    {
        // Status
        uint16_t status;
        // Pointer to Buffer metadata structure
        acc_mcs_buf_metadata_wr_t* p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);

        if (p_metadata->wait_cfm)
        {
            // Wait for confirmation from upper layer
            break;
        }

        if (p_metadata->desc)
        {
            // Client Characteristic Configuration descriptor written
            status = acc_mcs_cli_cfg_written(p_buf);
        }
        else
        {
            switch (p_metadata->type)
            {
                case (ACC_MC_CHAR_TYPE_MEDIA_CP):
                {
                    status = acc_mcs_media_cp_written(p_buf);
                } break;

                #if (GAF_ACC_OTS)
                case (ACC_MC_CHAR_TYPE_SEARCH_CP):
                {
                    status = acc_mcs_search_cp_written(p_buf);
                } break;
                #endif //(GAF_ACC_OTS)

                case (ACC_MC_CHAR_TYPE_TRACK_POSITION):
                case (ACC_MC_CHAR_TYPE_PLAYBACK_SPEED):
                case (ACC_MC_CHAR_TYPE_PLAYING_ORDER):
                {
                    status = acc_mcs_val_written(p_buf);
                } break;

                #if (GAF_ACC_OTS)
                case (ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID):
                case (ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID):
                case (ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID):
                {
                    status = acc_mcs_obj_id_written(p_buf);
                } break;
                #endif //(GAF_ACC_OTS)

                default:
                {
                    status = ATT_ERR_APP_ERROR;
                } break;
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (p_metadata->wait_cfm == false))
        {
            // Remove the buffer from the write queue
            co_list_pop_front(&p_media_info->queue_wr);

            // Release the buffer
            co_buf_release(p_buf);

            // Inform GATT about handling
            gatt_srv_att_val_set_cfm(p_metadata->con_lid, p_mcs_env->user_lid,
                                     p_metadata->token, status);

            // Check if notification can be sent
            acc_mcs_check_ntf_queue(p_media_info, false);

            // Get next buffer in the write queue
            p_buf = (co_buf_t*)co_list_pick(&p_media_info->queue_wr);
        }
        else
        {
            break;
        }
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when a notification has been sent
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void acc_mcs_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid,
                                         uint16_t dummy, uint16_t status)
{
    // Media Set local index
    uint8_t media_lid = GETF(dummy, ACC_MCS_GATT_DUMMY_NTF_MEDIA_LID);
    // Pointer to Media information structure
    acc_mcs_media_t* p_media_info = &p_mcs_env->media_info[media_lid];

    // Check notification queue
    acc_mcs_check_ntf_queue(p_media_info, true);
}

/**
 ****************************************************************************************
 * @brief Callback function called when peer client wants to read value of an attribute
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] token         Procedure token that must be returned in confirmation function
 * @param[in] hdl           Attribute handle
 * @param[in] offset        Data offset
 * @param[in] max_length    Maximum data length to return
 ****************************************************************************************
 */
__STATIC void acc_mcs_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                           uint16_t hdl, uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Pointer to Buffer
    co_buf_t* p_buf = NULL;
    // Media local index
    uint8_t media_lid;
    // Indicate if confirmation can be sent now to GATT
    bool gatt_cfm = true;

    // Loop over the Media Control Service instance
    for (media_lid = 0; media_lid < p_mcs_env->nb_medias; media_lid++)
    {
        // Pointer to Media information service
        acc_mcs_media_t* p_media_info = &p_mcs_env->media_info[media_lid];
        // Characteristic type or notification-capable characteristic type
        uint8_t type;
        // Indicate if attribute is a descriptor or not
        bool desc;

        // Check if attribute belongs to this service
        if ((p_media_info == NULL)
                || (hdl < p_media_info->shdl)
                || (hdl > p_media_info->ehdl))
        {
            continue;
        }

        // Look for read attribute
        status = acc_mcs_find_attribute(p_media_info, hdl, &type, &desc);

        if (status == GAF_ERR_NO_ERROR)
        {
            if (desc)
            {
                // Prepare buffer containing the requested value
                status = acc_mcs_prepare_buf_cfg(&p_buf, p_media_info->cli_cfg_bf[con_lid],
                                                 type);
            }
            else
            {
                // Pointer to set of callback functions for communication with upper layer
                const acc_mcs_cb_t* p_cb = p_mcs_env->p_cb;

                if ((type == ACC_MC_CHAR_TYPE_PLAYER_NAME)
                        || (type == ACC_MC_CHAR_TYPE_PLAYER_ICON_URL)
                        || (type == ACC_MC_CHAR_TYPE_TRACK_TITLE))
                {
                    // Request needed value from the upper layer
                    p_cb->cb_get_req(media_lid, con_lid, type, token, offset, max_length);
                    gatt_cfm = false;
                }
                else if (type == ACC_MC_CHAR_TYPE_TRACK_POSITION)
                {
                    // Request needed value from the upper layer
                    p_cb->cb_get_position_req(media_lid, con_lid, token);
                    gatt_cfm = false;
                }
                #if (GAF_ACC_OTS)
                else if ((type == ACC_MC_CHAR_TYPE_PLAYER_ICON_OBJ_ID)
                            || (type == ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID)
                            || (type == ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID)
                            || ((type >= ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID)
                                    && (type <= ACC_MC_CHAR_TYPE_PARENT_GROUP_OBJ_ID)))
                {
                    // Prepare buffer containing the requested value
                    status = acc_mcs_prepare_buf_obj_id(&p_buf, p_media_info, type);
                }
                #endif //(GAF_ACC_OTS)
                else
                {
                    // Prepare buffer containing the requested value
                    status = acc_mcs_prepare_buf(&p_buf, p_media_info, type);
                }
            }
        }

        break;
    }

    if (gatt_cfm)
    {
        // Provide the prepared buffer to GATT
        gatt_srv_att_read_get_cfm(con_lid, user_lid, token, status,
                                  (p_buf != NULL) ? p_buf->data_len : 0, p_buf);

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when an attribute has been written by a peer client device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] token         Procedure token that must be returned in confirmation function
 * @param[in] hdl           Attribute handle
 * @param[in] offset        Data offset
 * @param[in] p_data        Pointer to buffer that contains data to write starting from offset
 ****************************************************************************************
 */
__STATIC void acc_mcs_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                          uint16_t hdl, uint16_t offset, co_buf_t* p_buf)
{
    // Media local index
    uint8_t media_lid;

    // Loop over the Media Control Service instance
    for (media_lid = 0; media_lid < p_mcs_env->nb_medias; media_lid++)
    {
        // Pointer to Media information service
        acc_mcs_media_t* p_media_info = &p_mcs_env->media_info[media_lid];
        // Characteristic type or notification-capable characteristic type
        uint8_t type;
        // Indicate if attribute is a descriptor or not
        bool desc;

        // Check if attribute belongs to this service
        if ((p_media_info == NULL)
                || (hdl < p_media_info->shdl)
                || (hdl > p_media_info->ehdl))
        {
            continue;
        }

        // Look for read attribute
        if (acc_mcs_find_attribute(p_media_info, hdl, &type, &desc) == GAF_ERR_NO_ERROR)
        {
            // Pointer to Buffer metadata structure
            acc_mcs_buf_metadata_wr_t* p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);

            // Fill the Buffer metadata structure
            p_metadata->con_lid = con_lid;
            p_metadata->type = type;
            p_metadata->p_media_info = p_media_info;
            p_metadata->token = token;
            p_metadata->desc = desc;
            p_metadata->wait_cfm = false;

            // Insert the buffer in the write queue
            co_list_push_back(&p_media_info->queue_wr, &p_buf->hdr);

            // Acquire the buffer
            co_buf_acquire(p_buf);

            // Check write queue
            acc_mcs_check_wr_queue(p_media_info);
        }

        break;
    }
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t acc_mcs_gatt_cb = {
    .cb_event_sent = acc_mcs_gatt_cb_event_sent,
    .cb_att_read_get = acc_mcs_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = acc_mcs_gatt_cb_att_val_set,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void acc_mcs_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_mcs_env != NULL)
        {
            // Free the Environment structure
            ke_free(p_mcs_env);
        }
    }

    // Reset pointer to Environment structure
    p_mcs_env = NULL;
}

void acc_mcs_disconnect(uint8_t con_lid)
{
    if (p_mcs_env != NULL)
    {
        // Media local index
        uint8_t media_lid;

        for (media_lid = 0; media_lid < BLE_CONNECTION_MAX; media_lid++)
        {
            // Pointer to Media information structure
            acc_mcs_media_t* p_media_info = &p_mcs_env->media_info[media_lid];

            if (GETB(p_media_info->status_bf, ACC_MCS_MEDIA_STATUS_ADDED))
            {
                p_media_info->cli_cfg_bf[con_lid] = 0;
            }
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t acc_mcs_configure(uint8_t nb_mcs, const acc_mcs_cb_t* p_cb, uint16_t pref_mtu)
{
    // Status
    uint16_t status;

    if (p_mcs_env == NULL)
    {
        // Check provided parameters
        if ((nb_mcs != 0)
                && (p_cb != NULL)
                && (p_cb->cb_bond_data != NULL)
                #if (GAF_ACC_OTS)
                && (p_cb->cb_set_object_id_req != NULL)
                && (p_cb->cb_search_req != NULL)
                #endif //(GAF_ACC_OTS)
                && (p_cb->cb_control_req != NULL)
                && (p_cb->cb_get_req != NULL)
                && (p_cb->cb_get_position_req != NULL)
                && (p_cb->cb_set_req != NULL))
        {
            // Size of memory block to allocate for Environment structure
            uint16_t size = sizeof(acc_mcs_env_t) + (nb_mcs * sizeof(acc_mcs_media_t));

            // Allocate environment structure
            p_mcs_env = (acc_mcs_env_t*)ke_malloc(size, KE_MEM_ENV);

            if (p_mcs_env != NULL)
            {
                // Media local index
                uint8_t media_lid;

                // Initialize content of the allocated structure
                memset(p_mcs_env, 0, size);

                // Keep provided parameters
                p_mcs_env->p_cb = p_cb;
                p_mcs_env->nb_medias = nb_mcs;

                for (media_lid = 0; media_lid < nb_mcs; media_lid++)
                {
                    // Pointer to Media information structure
                    acc_mcs_media_t* p_media_info = &p_mcs_env->media_info[media_lid];

                    // Set local index
                    p_media_info->lid = media_lid;
                }

                // Register as GATT User
                status = gatt_user_srv_register(co_max(L2CAP_COC_MTU_MIN, pref_mtu), 0,
                                                &acc_mcs_gatt_cb, &p_mcs_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated structure
                    ke_free(p_mcs_env);
                    p_mcs_env = NULL;
                }
            }
            else
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t acc_mcs_add(uint32_t cfg_bf, uint32_t playing_order_supp_bf, uint16_t ots_shdl,
                     uint16_t ots_ehdl, uint8_t ccid, acc_mc_object_id_t* p_icon_obj_id,
                     uint8_t nb_att_rsvd, uint8_t* p_media_lid)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Media information structure
        acc_mcs_media_t* p_media_info = NULL;

        if (p_mcs_env == NULL)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check provided parameter
        if (p_media_lid == NULL)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Check if Playing Order Supported characteristic is supported
        if (GETB(cfg_bf, ACC_MCS_CFG_PLAYING_ORDER_SUPP_SUPP))
        {
            // Mask the Supported Playing Order bit field value
            playing_order_supp_bf &= ACC_MC_PLAY_ORDER_SUPP_MASK;

            if (playing_order_supp_bf == 0)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }

        #if (GAF_ACC_OTS)
        // Check if Media Player Icon Object ID is supported
        if (GETB(cfg_bf, ACC_MCS_CFG_PLAYER_ICON_OBJ_ID_SUPP))
        {
            if (p_icon_obj_id == NULL)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }
        #endif //(GAF_ACC_OTS)

        // Check handles for the included Object Transfer Service
        if ((ots_shdl != GATT_INVALID_HDL)
                && (ots_ehdl != GATT_INVALID_HDL))
        {
            if (ots_shdl >= ots_ehdl)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }

        // If Generic Media Control Service is being added, check it has not been already added
        if (GETB(cfg_bf, ACC_MCS_CFG_GENERIC))
        {
            if (GETB(p_mcs_env->status_bf, ACC_MCS_STATUS_GENERIC_ADDED))
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
                break;
            }
        }

        // Check if a new instance can be added
        for ((*p_media_lid) = 0; (*p_media_lid) < p_mcs_env->nb_medias; (*p_media_lid)++)
        {
            p_media_info = &p_mcs_env->media_info[(*p_media_lid)];

            if (!GETB(p_media_info->status_bf, ACC_MCS_MEDIA_STATUS_ADDED))
            {
                break;
            }
        }

        if ((*p_media_lid) == p_mcs_env->nb_medias)
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
            break;
        }

        // Add the service in the database
        status = acc_mcs_add_svc(p_media_info, cfg_bf, nb_att_rsvd, ots_shdl, ots_ehdl);

        if (status == GAF_ERR_NO_ERROR)
        {
            SETB(p_media_info->status_bf, ACC_MCS_MEDIA_STATUS_ADDED, 1);

            // Keep in mind that Generic Media Control Service has been added
            if (GETB(cfg_bf, ACC_MCS_CFG_GENERIC))
            {
                SETB(p_mcs_env->status_bf, ACC_MCS_STATUS_GENERIC_ADDED, 1);
            }

            // Keep provided parameters
            p_media_info->playing_order_supp_bf = playing_order_supp_bf;
            p_media_info->play_order = ACC_MC_PLAY_ORDER_SINGLE_ONCE;
            p_media_info->ccid = ccid;
            p_media_info->lid = (*p_media_lid);

            #if (GAF_ACC_OTS)
            if (p_icon_obj_id != NULL)
            {
                memcpy(&p_media_info->icon_obj_id, p_icon_obj_id, sizeof(acc_mc_object_id_t));
            }
            #endif //(GAF_ACC_OTS)
        }
    } while (0);

    return (status);
}

uint16_t acc_mcs_enable(void)
{
    return (GAF_ERR_NO_ERROR);
}

uint16_t acc_mcs_restore_bond_data(uint8_t media_lid, uint8_t con_lid, uint32_t cli_cfg_bf)
{
    // Pointer to Media information structure
    acc_mcs_media_t* p_media_info;
    // Status
    uint16_t status = acc_mcs_get_media(media_lid, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check that provided connection is valid
        if (con_lid < BLE_CONNECTION_MAX)
        {
            if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
            {
                // Mask the provided bit field
                cli_cfg_bf &= p_media_info->ntf_supp_bf;

                // Keep the provided bit field
                p_media_info->cli_cfg_bf[con_lid] = cli_cfg_bf;
            }
            else
            {
                status = GAF_ERR_INVALID_CONNECTION;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_mcs_set(uint8_t media_lid, uint8_t char_type, uint32_t val)
{
    // Pointer to Media information structure
    acc_mcs_media_t* p_media_info;
    // Status
    uint16_t status = acc_mcs_get_media(media_lid, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        do
        {
            // Check provided characteristic type
            if ((char_type != ACC_MC_CHAR_TYPE_TRACK_POSITION)
                    && (char_type != ACC_MC_CHAR_TYPE_PLAYBACK_SPEED)
                    && (char_type != ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP)
                    && (char_type != ACC_MC_CHAR_TYPE_PLAYING_ORDER))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            // Check if indicated characteristic is supported
            if (p_media_info->offset[char_type] == 0)
            {
                status = GAF_ERR_LOCAL_NOT_SUPPORT;
                break;
            }

            switch (char_type)
            {
                case (ACC_MC_CHAR_TYPE_TRACK_POSITION):
                {
                    int32_t track_pos = (int32_t)val;

                    // Check that Media is not inactive
                    if (p_media_info->state == ACC_MC_MEDIA_STATE_INACTIVE)
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                        break;
                    }

                    if (p_media_info->track_info.track_pos != track_pos)
                    {
                        // Keep the provided track position
                        p_media_info->track_info.track_pos = track_pos;

                        // Send notification for the Track Position characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_TRACK_POSITION,
                                         GAP_INVALID_CONIDX);
                    }
                } break;

                case (ACC_MC_CHAR_TYPE_PLAYBACK_SPEED):
                {
                    int8_t playback_speed = (int8_t)val;

                    if (playback_speed != p_media_info->playback_speed)
                    {
                        // Keep the provided value
                        p_media_info->playback_speed = playback_speed;

                        // Send notification for the Playback Speed characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_PLAYBACK_SPEED,
                                         GAP_INVALID_CONIDX);
                    }
                } break;

                case (ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP):
                {
                    uint32_t opcodes_supp_bf = val & ACC_MC_MEDIA_CP_OPCODES_SUPP_MASK;

                    // Check provided value
                    if (opcodes_supp_bf == 0)
                    {
                        status = GAF_ERR_INVALID_PARAM;
                        break;
                    }

                    if (p_media_info->opcodes_supp_bf != opcodes_supp_bf)
                    {
                        // Keep the provided value
                        p_media_info->opcodes_supp_bf = opcodes_supp_bf;

                        // Send notification for the Media Control Point Opcodes Supported
                        // characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP,
                                         GAP_INVALID_CONIDX);
                    }
                } break;

                // case (ACC_MC_CHAR_TYPE_PLAYING_ORDER):
                default:
                {
                    uint8_t play_order = (uint8_t)val;

                    // Check provided value
                    if ((play_order < ACC_MC_PLAY_ORDER_MIN)
                            || (play_order >= ACC_MC_PLAY_ORDER_MAX))
                    {
                        status = GAF_ERR_INVALID_PARAM;
                        break;
                    }

                    // Check if the Playing Order Supported characteristic is supported
                    if (p_media_info->offset[ACC_MC_CHAR_TYPE_PLAYING_ORDER] != 0)
                    {
                        // Check if the playing order is supported
                        if ((p_media_info->playing_order_supp_bf & CO_BIT(play_order - 1)) == 0)
                        {
                            status = GAF_ERR_LOCAL_NOT_SUPPORT;
                            break;
                        }
                    }

                    if (p_media_info->play_order != play_order)
                    {
                        // Keep the provided value
                        p_media_info->play_order = play_order;

                        // Send notification for the Playing Order characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_PLAYING_ORDER,
                                         GAP_INVALID_CONIDX);
                    }
                } break;
            }
        } while (0);

        // Check if notification can be sent
        acc_mcs_check_ntf_queue(p_media_info, false);
    }

    return (status);
}

#if (GAF_ACC_OTS)
uint16_t acc_mcs_set_object_id(uint8_t media_lid, acc_mc_object_id_t* p_obj_id)
{
    // Pointer to Media information structure
    acc_mcs_media_t* p_media_info;
    // Status
    uint16_t status = acc_mcs_get_media(media_lid, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (acc_mcs_is_object_id_valid(p_obj_id))
        {
            // Check if characteristic is supported
            if (p_media_info->offset[ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID] != 0)
            {
                // Update Next Track Object ID characteristic value
                acc_mcs_set_obj_id(p_media_info, ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID,
                                   p_obj_id, GAP_INVALID_CONIDX);

                // Check if notification can be sent
                acc_mcs_check_ntf_queue(p_media_info, false);
            }
            else
            {
                status = GAF_ERR_LOCAL_NOT_SUPPORT;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}
#endif //(GAF_ACC_OTS)

uint16_t acc_mcs_set_player_name(uint8_t media_lid, uint8_t name_len, uint8_t* p_name)
{
    // Pointer to Media information structure
    acc_mcs_media_t* p_media_info;
    // Status
    uint16_t status = acc_mcs_get_media(media_lid, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (!((name_len != 0) && (p_name == NULL)))
        {
            // Check if sending of notifications is supported of the Media Player Name characteristic
            if (p_media_info->ntf_supp_bf & CO_BIT(ACC_MC_CHAR_TYPE_PLAYER_NAME))
            {
                // Send notification for the Media Player Name characteristic
                acc_mcs_send_ntf_str(p_media_info, ACC_MC_CHAR_TYPE_PLAYER_NAME, name_len, p_name);

                // Check if notification can be sent
                acc_mcs_check_ntf_queue(p_media_info, false);
            }
            else
            {
                status = GAF_ERR_LOCAL_NOT_SUPPORT;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_mcs_action(uint8_t media_lid, uint8_t action, int32_t track_pos,
                        int8_t seeking_speed)
{
    // Pointer to Media information structure
    acc_mcs_media_t* p_media_info;
    // Status
    uint16_t status = acc_mcs_get_media(media_lid, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameter
        if ((action >= ACC_MCS_ACTION_PLAY)
                && (action <= ACC_MCS_ACTION_INACTIVE))
        {
            // Current Media State
            uint8_t cur_state = p_media_info->state;

            if (cur_state != ACC_MC_MEDIA_STATE_INACTIVE)
            {
                if (action == ACC_MCS_ACTION_INACTIVE)
                {
                    // Jump to Inactive state
                    acc_mcs_set_inactive(p_media_info);
                }
                else
                {
                    // Current Track Position
                    int32_t cur_track_pos = p_media_info->track_info.track_pos;
                    // Current Seeking Speed
                    int8_t cur_seeking_speed = p_media_info->seeking_speed;

                    if (action == ACC_MCS_ACTION_PLAY)
                    {
                        // Go to Playing state
                        p_media_info->state = ACC_MC_MEDIA_STATE_PLAYING;
                    }
                    else if (action == ACC_MCS_ACTION_PAUSE)
                    {
                        // Go to Paused state
                        p_media_info->state = ACC_MC_MEDIA_STATE_PAUSED;

                        // Keep provided track position
                        p_media_info->track_info.track_pos = track_pos;
                    }
                    else if (action == ACC_MCS_ACTION_STOP)
                    {
                        // Go to Paused state
                        p_media_info->state = ACC_MC_MEDIA_STATE_PAUSED;

                        // Come back to the beginning of the current track
                        p_media_info->track_info.track_pos = 0;
                    }
                    else // if (action == ACC_MCS_ACTION_SEEK)
                    {
                        // Go to Seeking state
                        p_media_info->state = ACC_MC_MEDIA_STATE_SEEKING;

                        // Keep provided Seeking Speed
                        p_media_info->seeking_speed = seeking_speed;
                    }

                    if (cur_state != p_media_info->state)
                    {
                        // Send notification for the Media State characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_MEDIA_STATE,
                                         GAP_INVALID_CONIDX);
                    }

                    if (cur_track_pos != p_media_info->track_info.track_pos)
                    {
                        // Send notification for the Track Position characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_TRACK_POSITION,
                                         GAP_INVALID_CONIDX);
                    }

                    if (cur_seeking_speed != p_media_info->seeking_speed)
                    {
                        // Send notification for the Seeking Speed characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_SEEKING_SPEED,
                                         GAP_INVALID_CONIDX);
                    }
                }

                // Check if notification can be sent
                acc_mcs_check_ntf_queue(p_media_info, false);
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_mcs_track_change(uint8_t media_lid, int32_t track_dur,
                              acc_mc_object_id_t* p_segments_obj_id, acc_mc_object_id_t* p_current_obj_id,
                              acc_mc_object_id_t* p_next_obj_id, acc_mc_object_id_t* p_group_obj_id,
                              acc_mc_object_id_t* p_parent_obj_id,
                              uint16_t title_len, uint8_t* p_title)
{
    // Pointer to Media information structure
    acc_mcs_media_t* p_media_info;
    // Status
    uint16_t status = acc_mcs_get_media(media_lid, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (!((title_len != 0) && (p_title == NULL))
                && !((track_dur < 0) && (track_dur != ACC_MC_TRACK_DUR_UNKNOWN)))
        {
            #if (GAF_ACC_OTS)
            // Check if Current Track Object ID characteristic is supported
            if (p_media_info->offset[ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID] != 0)
            {
                // An Object ID must be provided at least for Current Track Segments Object ID
                // and Current Track Object ID
                if ((p_segments_obj_id == NULL)
                        || (p_current_obj_id == NULL)
                        || !acc_mcs_is_object_id_valid(p_segments_obj_id)
                        || !acc_mcs_is_object_id_valid(p_current_obj_id)
                        || ((p_next_obj_id != NULL) && !acc_mcs_is_object_id_valid(p_next_obj_id))
                        || ((p_group_obj_id != NULL) && !acc_mcs_is_object_id_valid(p_group_obj_id))
                        || ((p_parent_obj_id != NULL) && !acc_mcs_is_object_id_valid(p_parent_obj_id)))
                {
                    status = GAF_ERR_INVALID_PARAM;
                }
            }
            #endif //(GAF_ACC_OTS)

            if (status == GAF_ERR_NO_ERROR)
            {
                // Send notification for the Track Changed characteristic
                acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_TRACK_CHANGED, GAP_INVALID_CONIDX);

                // Send notification for the Track Title characteristic
                acc_mcs_send_ntf_str(p_media_info, ACC_MC_CHAR_TYPE_TRACK_TITLE, title_len, p_title);

                // Keep provided track duration value
                p_media_info->track_info.track_dur = track_dur;

                // Send notification for the Track Duration characteristic
                acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_TRACK_DURATION, GAP_INVALID_CONIDX);

                // Reset track position
                p_media_info->track_info.track_pos = 0;

                // Send notification for the Track Position characteristic
                acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_TRACK_POSITION, GAP_INVALID_CONIDX);

                // Go to Pause state
                p_media_info->state = ACC_MC_MEDIA_STATE_PAUSED;

                // Send notification for the Media State characteristic
                acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_MEDIA_STATE, GAP_INVALID_CONIDX);

                #if (GAF_ACC_OTS)
                // Check if Current Track Object ID characteristic is supported
                if (p_media_info->offset[ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID] != 0)
                {
                    // Update Current Track Segments Object ID characteristic value
                    acc_mcs_set_obj_id(p_media_info, ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID,
                                       p_segments_obj_id, GAP_INVALID_CONIDX);

                    // Update Current Track Object ID characteristic value
                    acc_mcs_set_obj_id(p_media_info, ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID,
                                       p_current_obj_id, GAP_INVALID_CONIDX);

                    // Update Next Track Object ID characteristic value
                    acc_mcs_set_obj_id(p_media_info, ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID,
                                       p_next_obj_id, GAP_INVALID_CONIDX);

                    // Update Current Group Object ID characteristic value
                    acc_mcs_set_obj_id(p_media_info, ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID,
                                       p_group_obj_id, GAP_INVALID_CONIDX);

                    // Update Parent Group Object ID characteristic value
                    acc_mcs_set_obj_id(p_media_info, ACC_MC_CHAR_TYPE_PARENT_GROUP_OBJ_ID,
                                       p_parent_obj_id, GAP_INVALID_CONIDX);
                }
                #endif //(GAF_ACC_OTS)

                // Check if notification can be sent
                acc_mcs_check_ntf_queue(p_media_info, false);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

void acc_mcs_cfm_set(uint16_t status, uint8_t media_lid, uint32_t val)
{
    do
    {
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Pointer to Buffer metadata structure
        acc_mcs_buf_metadata_wr_t* p_metadata;
        // Pointer to Media information structure
        acc_mcs_media_t* p_media_info;

        if (acc_mcs_get_media(media_lid, &p_media_info) != GAF_ERR_NO_ERROR)
        {
            break;
        }

        // Get first buffer in the write queue
        p_buf = (co_buf_t*)co_list_pick(&p_media_info->queue_wr);

        if (p_buf == NULL)
        {
            break;
        }

        // Get Buffer metadata structure
        p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);

        // Check if confirmation is expected
        if (p_metadata->wait_cfm == false)
        {
            break;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to Buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Indicate if type is valid
            bool is_type_valid = true;

            switch (p_metadata->type)
            {
                case (ACC_MC_CHAR_TYPE_TRACK_POSITION):
                {
                    // Track position
                    int32_t track_pos = (int32_t)val;

                    if (p_media_info->track_info.track_pos != track_pos)
                    {
                        // Keep the provided track position
                        p_media_info->track_info.track_pos = track_pos;

                        // Send notification for the Track Position characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_TRACK_POSITION,
                                         GAP_INVALID_CONIDX);
                    }
                } break;

                case (ACC_MC_CHAR_TYPE_PLAYBACK_SPEED):
                {
                    int8_t playback_speed = (int8_t)val;

                    if (playback_speed != p_media_info->playback_speed)
                    {
                        // Keep the provided value
                        p_media_info->playback_speed = playback_speed;

                        // Send notification for the Playback Speed characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_PLAYBACK_SPEED,
                                         GAP_INVALID_CONIDX);
                    }
                } break;

                case (ACC_MC_CHAR_TYPE_PLAYING_ORDER):
                {
                    uint8_t play_order = (*p_data);

                    if (p_media_info->play_order != play_order)
                    {
                        // Keep the provided value
                        p_media_info->play_order = play_order;

                        // Send notification for the Playing Order characteristic
                        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_PLAYING_ORDER,
                                         GAP_INVALID_CONIDX);
                    }
                } break;

                #if (GAF_ACC_OTS)
                case (ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID):
                case (ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID):
                case (ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID):
                {
                    // Update characteristic value
                    acc_mcs_set_obj_id(p_media_info, p_metadata->type,
                                       (acc_mc_object_id_t*)p_data, p_metadata->con_lid);
                } break;
                #endif //(GAF_ACC_OTS)

                default:
                {
                    is_type_valid = false;
                } break;
            }

            if (!is_type_valid)
            {
                break;
            }
        }

        // Remove the Buffer from the write queue
        co_list_pop_front(&p_media_info->queue_wr);

        // Release the buffer
        co_buf_release(p_buf);

        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(p_metadata->con_lid, p_mcs_env->user_lid,
                                 p_metadata->token, status);

        // Check if notification can be sent
        acc_mcs_check_ntf_queue(p_media_info, false);

        // Check content of write queue
        acc_mcs_check_wr_queue(p_media_info);
    } while (0);
}

void acc_mcs_cfm_control(uint8_t media_lid, uint8_t result,
                         uint8_t action, int32_t track_pos, int8_t seeking_speed)
{
    do
    {
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Pointer to Buffer metadata structure
        acc_mcs_buf_metadata_wr_t* p_metadata;
        // Pointer to Media information structure
        acc_mcs_media_t* p_media_info;

        if (acc_mcs_get_media(media_lid, &p_media_info) != GAF_ERR_NO_ERROR)
        {
            break;
        }

        // Get first buffer in the write queue
        p_buf = (co_buf_t*)co_list_pick(&p_media_info->queue_wr);

        if (p_buf == NULL)
        {
            break;
        }

        // Get Buffer metadata structure
        p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);

        // Check if confirmation is expected
        if ((p_metadata->wait_cfm == false)
                || (p_metadata->type != ACC_MC_CHAR_TYPE_MEDIA_CP))
        {
            break;
        }

        if ((result < ACC_MC_MEDIA_CP_RESULT_MIN)
                || (result >= ACC_MC_MEDIA_CP_RESULT_MAX))
        {
            break;
        }

        if (result == ACC_MC_MEDIA_CP_RESULT_SUCCESS)
        {
            // Operation code
            uint8_t opcode = (*co_buf_data(p_buf));
            // Current Media State
            uint8_t cur_state = p_media_info->state;
            // Current Track Position
            int32_t cur_track_pos = p_media_info->track_info.track_pos;
            // Current Seeking Speed
            int8_t cur_seeking_speed = p_media_info->seeking_speed;

            if (opcode == ACC_MC_OPCODE_PLAY)
            {
                // Go to Playing state
                p_media_info->state = ACC_MC_MEDIA_STATE_PLAYING;
            }
            else if (opcode == ACC_MC_OPCODE_PAUSE)
            {
                // Go to Paused state
                p_media_info->state = ACC_MC_MEDIA_STATE_PAUSED;
            }
            else if ((opcode == ACC_MC_OPCODE_FAST_RW)
                        || (opcode == ACC_MC_OPCODE_FAST_FW))
            {
                // Go to Seeking state
                p_media_info->state = ACC_MC_MEDIA_STATE_SEEKING;

                // Keep provided Seeking Speed value
                p_media_info->seeking_speed = seeking_speed;
            }
            else if (opcode == ACC_MC_OPCODE_STOP)
            {
                // Go to Paused state
                p_media_info->state = ACC_MC_MEDIA_STATE_PAUSED;

                // Go back to beginning of the track
                p_media_info->track_info.track_pos = 0;
            }
            else if ((opcode >= ACC_MC_OPCODE_PREV_SEG)
                        && (opcode <= ACC_MC_OPCODE_GOTO_SEG))
            {
                // If current state is Seeking, go to Paused State
                if (p_media_info->state == ACC_MC_MEDIA_STATE_SEEKING)
                {
                    p_media_info->state = ACC_MC_MEDIA_STATE_PAUSED;
                }

                // Update track position
                p_media_info->track_info.track_pos = track_pos;
            }
            else if (opcode != ACC_MC_OPCODE_MOVE_RELATIVE)
            {
                if (action == ACC_MCS_ACTION_NO_ACTION)
                {
                    // Go back to beginning of the track
                    p_media_info->track_info.track_pos = 0;
                    p_media_info->state = ACC_MC_MEDIA_STATE_PAUSED;
                }
                else if (action == ACC_MCS_ACTION_INACTIVE)
                {
                    // Jump to Inactive state
                    acc_mcs_set_inactive(p_media_info);
                }
                else if (action != ACC_MCS_ACTION_CHANGE_TRACK)
                {
                    break;
                }
            }

            if (cur_state != p_media_info->state)
            {
                // Send notification for the Media State characteristic
                acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_MEDIA_STATE,
                                 GAP_INVALID_CONIDX);
            }

            if (cur_track_pos != p_media_info->track_info.track_pos)
            {
                // Send notification for the Track Position characteristic
                acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_TRACK_POSITION,
                                 GAP_INVALID_CONIDX);
            }

            if (cur_seeking_speed != p_media_info->seeking_speed)
            {
                // Send notification for the Seeking Speed characteristic
                acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_SEEKING_SPEED,
                                 GAP_INVALID_CONIDX);
            }

            // Send notification for the Media Control Point characteristic
            acc_mcs_send_ntf_cp_rsp(p_media_info, p_metadata->con_lid,
                                    opcode, result);
        }

        // Remove the Buffer from the write queue
        co_list_pop_front(&p_media_info->queue_wr);

        // Release the buffer
        co_buf_release(p_buf);

        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(p_metadata->con_lid, p_mcs_env->user_lid,
                                 p_metadata->token, CO_ERROR_NO_ERROR);

        // Check if notification can be sent
        acc_mcs_check_ntf_queue(p_media_info, false);

        // Check content of write queue
        acc_mcs_check_wr_queue(p_media_info);
    } while (0);
}

#if (GAF_ACC_OTS)
void acc_mcs_cfm_search(uint16_t status, uint8_t media_lid, acc_mc_object_id_t* p_obj_id)
{
    do
    {
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Pointer to Buffer metadata structure
        acc_mcs_buf_metadata_wr_t* p_metadata;
        // Pointer to Media information structure
        acc_mcs_media_t* p_media_info;

        if (acc_mcs_get_media(media_lid, &p_media_info) != GAF_ERR_NO_ERROR)
        {
            break;
        }

        // Get first buffer in the write queue
        p_buf = (co_buf_t*)co_list_pick(&p_media_info->queue_wr);

        if (p_buf == NULL)
        {
            break;
        }

        // Get Buffer metadata structure
        p_metadata = (acc_mcs_buf_metadata_wr_t*)co_buf_metadata(p_buf);

        // Check if confirmation is expected
        if ((p_metadata->wait_cfm == false)
                || (p_metadata->type != ACC_MC_CHAR_TYPE_SEARCH_CP))
        {
            break;
        }

        // Check that provided Object ID value is valid
        if (!acc_mcs_is_object_id_valid(p_obj_id))
        {
            break;
        }

        // Update Search Results Object ID characteristic value
        acc_mcs_set_obj_id(p_media_info, ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID,
                           p_obj_id, p_metadata->con_lid);

        // Keep Result Code
        p_media_info->result = (status == GAF_ERR_NO_ERROR) ?
                ACC_MC_SEARCH_CP_RESULT_SUCCESS : ACC_MC_SEARCH_CP_RESULT_FAILURE;

        // Send notification for the Search Control Point characteristic
        acc_mcs_send_ntf(p_media_info, ACC_MC_CHAR_TYPE_SEARCH_CP,
                         p_metadata->con_lid);

        // Remove the Buffer from the write queue
        co_list_pop_front(&p_media_info->queue_wr);

        // Release the buffer
        co_buf_release(p_buf);

        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(p_metadata->con_lid, p_mcs_env->user_lid,
                                 p_metadata->token, status);

        // Check if notification can be sent
        acc_mcs_check_ntf_queue(p_media_info, false);

        // Check content of write queue
        acc_mcs_check_wr_queue(p_media_info);
    } while (0);
}
#endif //(GAF_ACC_OTS)

void acc_mcs_cfm_get(uint16_t status, uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                     uint16_t token, uint16_t length, uint8_t* p_val)
{
    do
    {
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Pointer to Media information structure
        acc_mcs_media_t* p_media_info;

        if (acc_mcs_get_media(media_lid, &p_media_info) != GAF_ERR_NO_ERROR)
        {
            break;
        }

        if ((char_type != ACC_MC_CHAR_TYPE_PLAYER_NAME)
                && (char_type != ACC_MC_CHAR_TYPE_PLAYER_ICON_URL)
                && (char_type != ACC_MC_CHAR_TYPE_TRACK_TITLE))
        {
            break;
        }

        // Prepare a buffer containing the provided value
        acc_mcs_prepare_buf_str(&p_buf, length, p_val);

        // Provide the prepared buffer to GATT
        gatt_srv_att_read_get_cfm(con_lid, p_mcs_env->user_lid, token,
                                  status, (p_buf != NULL) ? p_buf->data_len : 0, p_buf);

        // Release the buffer
        co_buf_release(p_buf);
    } while (0);
}

void acc_mcs_cfm_get_position(uint16_t status, uint8_t media_lid, uint8_t con_lid, uint16_t token,
                              int32_t track_pos)
{
    do
    {
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Pointer to Media information structure
        acc_mcs_media_t* p_media_info;

        if (acc_mcs_get_media(media_lid, &p_media_info) != GAF_ERR_NO_ERROR)
        {
            break;
        }

        // Keep the provided position
        p_media_info->track_info.track_pos = track_pos;

        // Prepare a buffer containing value for Track Position characteristic
        acc_mcs_prepare_buf(&p_buf, p_media_info, ACC_MC_CHAR_TYPE_TRACK_POSITION);

        // Provide the prepared buffer to GATT
        gatt_srv_att_read_get_cfm(con_lid, p_mcs_env->user_lid, token,
                                  status, (p_buf != NULL) ? p_buf->data_len : 0, p_buf);

        // Release the buffer
        co_buf_release(p_buf);
    } while (0);
}

#endif //(GAF_ACC_MCS)

/// @} ACC_MCS
