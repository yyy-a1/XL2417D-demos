/**
 ****************************************************************************************
 *
 * @file acc_mcc.c
 *
 * @brief Audio Content Control - Media Control Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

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

#include "acc_mcc.h"         // Media Control Client Definitions

#if (GAF_ACC_MCC)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions
#include "co_endian.h"       // Common Endianess Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// State values for a connection
enum acc_mcc_con_state
{
    /// Discovering
    ACC_MCC_CON_STATE_DISCOVERING = 0,
    /// Idle
    ACC_MCC_CON_STATE_IDLE,
};

/// Discovery state values
enum acc_mcc_disc_state
{
    /// Discovering Generic Media Control Service
    ACC_MCC_DISC_STATE_SEEK_GMCS = 0,
    /// Discovering Media Control Service instances
    ACC_MCC_DISC_STATE_SEEK_MCS,
};

/// Bearer status bit field meaning
enum acc_mcc_bearer_status_bf
{
    /// Indicate if sending of notifications for Media Control Point characteristic is enabled
    ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_POS = 0,
    ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_POS),

    /// Indicate if sending of notifications for Media Control Point characteristic is being
    /// enabled or disabled
    ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_ENABLING_POS = 1,
    ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_ENABLING_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_ENABLING_POS),

    /// Indicate if notification for Media Control Point characteristic is expected
    ACC_MCC_MEDIA_STATUS_WAIT_MEDIA_CP_NTF_POS = 2,
    ACC_MCC_MEDIA_STATUS_WAIT_MEDIA_CP_NTF_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_WAIT_MEDIA_CP_NTF_POS),

    /// Indicate if notification for Media Control Point characteristic has been received
    ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_RX_POS = 3,
    ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_RX_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_RX_POS),

    /// Indicate if complete event for write operation on Media Control Point characteristic
    /// has been received
    ACC_MCC_MEDIA_STATUS_MEDIA_CP_CMP_EVT_RX_POS = 4,
    ACC_MCC_MEDIA_STATUS_MEDIA_CP_CMP_EVT_RX_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_MEDIA_CP_CMP_EVT_RX_POS),

    /// Indicate if an error has been detected in a received read value
    ACC_MCC_MEDIA_STATUS_READ_ERROR_POS = 5,
    ACC_MCC_MEDIA_STATUS_READ_ERROR_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_READ_ERROR_POS),

    /// Indicate if sending of notifications for Search Control Point characteristic is enabled
    ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_POS = 6,
    ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_POS),

    /// Indicate if sending of notifications for Search Control Point characteristic is being
    /// enabled or disabled
    ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_ENABLING_POS = 7,
    ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_ENABLING_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_ENABLING_POS),

    /// Indicate if notification for Search Control Point characteristic is expected
    ACC_MCC_MEDIA_STATUS_WAIT_SEARCH_CP_NTF_POS = 8,
    ACC_MCC_MEDIA_STATUS_WAIT_SEARCH_CP_NTF_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_WAIT_SEARCH_CP_NTF_POS),

    /// Indicate if notification for Search Control Point characteristic has been received
    ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_RX_POS = 9,
    ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_RX_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_RX_POS),

    /// Indicate if complete event for write operation on Search Control Point characteristic
    /// has been received
    ACC_MCC_MEDIA_STATUS_SEARCH_CP_CMP_EVT_RX_POS = 10,
    ACC_MCC_MEDIA_STATUS_SEARCH_CP_CMP_EVT_RX_BIT = CO_BIT(ACC_MCC_MEDIA_STATUS_SEARCH_CP_CMP_EVT_RX_POS),
};

/// Connection status bit field meaning
enum acc_mcc_con_status_bf
{
    /// State
    ACC_MCC_CON_STATUS_STATE_LSB = 0,
    ACC_MCC_CON_STATUS_STATE_MASK = 0x03,

    /// Indicate if a discovery error has been detected for the latest discovered service instance
    ACC_MCC_CON_STATUS_DISC_ERR_POS = 2,
    ACC_MCC_CON_STATUS_DISC_ERR_BIT = CO_BIT(ACC_MCC_CON_STATUS_DISC_ERR_POS),

    /// Discovery state
    ACC_MCC_CON_STATUS_DISC_STATE_LSB = 4,
    ACC_MCC_CON_STATUS_DISC_STATE_MASK = 0xF0,
};

/// Dummy value provided to GATT for a procedure
enum acc_mcc_gatt_dummy
{
    /// Bearer local index
    ACC_MCC_GATT_DUMMY_MEDIA_LID_LSB = 0,
    ACC_MCC_GATT_DUMMY_MEDIA_LID_MASK = 0x007F,

    /// Local read
    ACC_MCC_GATT_DUMMY_LOCAL_READ_POS = 7,
    ACC_MCC_GATT_DUMMY_LOCAL_READ_BIT = 0x0080,

    /// Characteristic type or notification-capable characteristic type
    ACC_MCC_GATT_DUMMY_TYPE_LSB = 8,
    ACC_MCC_GATT_DUMMY_TYPE_MASK = 0x1F00,

    /// Command code
    ACC_MCC_GATT_DUMMY_CMD_CODE_LSB = 13,
    ACC_MCC_GATT_DUMMY_CMD_CODE_MASK = 0xE000,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Media information structure
typedef struct acc_mcc_media
{
    /// Media local index
    uint8_t lid;
    /// Status bit field
    uint16_t status_bf;
    /// Operation call for which Media Control Point characteristic has been written
    uint8_t opcode;
    /// Result received in Media Control Point characteristic notification
    uint8_t media_cp_result;
    #if (GAF_ACC_OTC)
    /// Result received in Search Control Point characteristic notification
    uint8_t search_cp_result;
    #endif //(GAF_ACC_OTC)
    /// Descriptor busy bit field
    uint16_t desc_busy_bf;
    /// Characteristic busy bit field
    uint32_t char_busy_bf;
    /// Content description structures
    acc_mcc_mcs_info_t mcs_info;
} acc_mcc_media_t;

/// Connection information structure
typedef struct acc_mcc_con
{
    /// Connection local index
    uint8_t con_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Number of instances of the (Generic) Media Control Service
    uint8_t nb_media;
    /// Maximum number of Media Control Service instance to discover
    uint8_t nb_mcs_max;
    /// Pointer to Media information structures
    acc_mcc_media_t* p_media_info;
} acc_mcc_con_t;

/// Media Control Client environment structure
typedef struct acc_mcc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const acc_mcc_cb_t* p_cb;
    /// Pointer to Connection information structures
    acc_mcc_con_t* p_con_info[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
} acc_mcc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Media Control Client environment
__STATIC acc_mcc_env_t* p_mcc_env;

/// State machine used to retrieve Media Control Service characteristics information
__STATIC const prf_char_def_t acc_mcc_mcs_char[ACC_MC_CHAR_TYPE_MAX] =
{
    /// Media Player Name characteristic
    [ACC_MC_CHAR_TYPE_PLAYER_NAME]
                     = {GATT_CHAR_MCS_PLAYER_NAME, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Media Player Icon Object ID characteristic
    [ACC_MC_CHAR_TYPE_PLAYER_ICON_OBJ_ID]
                     = {GATT_CHAR_MCS_PLAYER_ICON_OBJ_ID, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Media Player Icon URL characteristic
    [ACC_MC_CHAR_TYPE_PLAYER_ICON_URL]
                     = {GATT_CHAR_MCS_PLAYER_ICON_URL, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Track Changed characteristic
    [ACC_MC_CHAR_TYPE_TRACK_CHANGED]
                     = {GATT_CHAR_MCS_TRACK_CHANGED, ATT_REQ(PRES, MAND), PROP(N)},
    /// Track Title characteristic
    [ACC_MC_CHAR_TYPE_TRACK_TITLE]
                     = {GATT_CHAR_MCS_TRACK_TITLE, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Track Duration characteristic
    [ACC_MC_CHAR_TYPE_TRACK_DURATION]
                     = {GATT_CHAR_MCS_TRACK_DURATION, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Track Position characteristic
    [ACC_MC_CHAR_TYPE_TRACK_POSITION]
                     = {GATT_CHAR_MCS_TRACK_POSITION, ATT_REQ(PRES, MAND), PROP(RD) | PROP(WR) | PROP(WC)},
    /// Playback Speed characteristic
    [ACC_MC_CHAR_TYPE_PLAYBACK_SPEED]
                     = {GATT_CHAR_MCS_PLAYBACK_SPEED, ATT_REQ(PRES, OPT), PROP(RD) | PROP(WR) | PROP(WC)},
    /// Seeking Speed characteristic
    [ACC_MC_CHAR_TYPE_SEEKING_SPEED]
                     = {GATT_CHAR_MCS_SEEKING_SPEED, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Current Track Segments Object ID characteristic
    [ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID]
                     = {GATT_CHAR_MCS_CUR_TRACK_SEG_OBJ_ID, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Current Track Object ID characteristic
    [ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID]
                     = {GATT_CHAR_MCS_CUR_TRACK_OBJ_ID, ATT_REQ(PRES, OPT), PROP(RD) | PROP(WR) | PROP(WC)},
    /// Next Track Object ID characteristic
    [ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID]
                     = {GATT_CHAR_MCS_NEXT_TRACK_OBJ_ID, ATT_REQ(PRES, OPT), PROP(RD) | PROP(WC) | PROP(WR)},
    /// Current Group Object ID characteristic
    [ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID]
                     = {GATT_CHAR_MCS_CUR_GROUP_OBJ_ID, ATT_REQ(PRES, OPT), PROP(RD) | PROP(WC) | PROP(WR)},
    /// Parent Group Object ID characteristic
    [ACC_MC_CHAR_TYPE_PARENT_GROUP_OBJ_ID]
                     = {GATT_CHAR_MCS_PARENT_GROUP_OBJ_ID, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Playing Order characteristic
    [ACC_MC_CHAR_TYPE_PLAYING_ORDER]
                     = {GATT_CHAR_MCS_PLAYING_ORDER, ATT_REQ(PRES, OPT), PROP(RD) | PROP(WC) | PROP(WR)},
    /// Playing Order Supported characteristic
    [ACC_MC_CHAR_TYPE_PLAYING_ORDER_SUPP]
                     = {GATT_CHAR_MCS_PLAYING_ORDER_SUPP, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Media State characteristic
    [ACC_MC_CHAR_TYPE_MEDIA_STATE]
                  = {GATT_CHAR_MCS_MEDIA_STATE, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Media Control Point characteristic
    [ACC_MC_CHAR_TYPE_MEDIA_CP]
                  = {GATT_CHAR_MCS_MEDIA_CP, ATT_REQ(PRES, OPT), PROP(WC) | PROP(WR) | PROP(N)},
    /// Media Control Point Opcodes Supported characteristic
    [ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP]
                  = {GATT_CHAR_MCS_MEDIA_CP_OPCODES_SUPP, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Search Results Object ID characteristic
    [ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID]
                  = {GATT_CHAR_MCS_SEARCH_RESULTS_OBJ_ID, ATT_REQ(PRES, OPT), PROP(RD) | PROP(N)},
    /// Search Control Point characteristic
    [ACC_MC_CHAR_TYPE_SEARCH_CP]
                  = {GATT_CHAR_MCS_SEARCH_CP, ATT_REQ(PRES, OPT), PROP(WR) | PROP(WC) | PROP(N)},
    /// Content Control ID characteristic
    [ACC_MC_CHAR_TYPE_CCID]
                  = {GATT_CHAR_CCID, ATT_REQ(PRES, MAND), PROP(RD)},
};

/// State machine used to retrieve Media Control Service descriptors information
__STATIC const prf_desc_def_t acc_mcc_mcs_desc[ACC_MC_DESC_TYPE_MAX] =
{
    /// Client Characteristic Configuration descriptor for Media Player Name characteristic
    [ACC_MC_DESC_TYPE_CCC_PLAYER_NAME]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_PLAYER_NAME},
    /// Client Characteristic Configuration descriptor for Track Changed characteristic
    [ACC_MC_DESC_TYPE_CCC_TRACK_CHANGED]
              = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_MC_CHAR_TYPE_TRACK_CHANGED},
    /// Client Characteristic Configuration descriptor for Track Title characteristic
    [ACC_MC_DESC_TYPE_CCC_TRACK_TITLE]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_TRACK_TITLE},
    /// Client Characteristic Configuration descriptor for Track Duration characteristic
    [ACC_MC_DESC_TYPE_CCC_TRACK_DURATION]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_TRACK_DURATION},
    /// Client Characteristic Configuration descriptor for Track Position characteristic
    [ACC_MC_DESC_TYPE_CCC_TRACK_POSITION]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_TRACK_POSITION},
    /// Client Characteristic Configuration descriptor for Playback Speed characteristic
    [ACC_MC_DESC_TYPE_CCC_PLAYBACK_SPEED]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_PLAYBACK_SPEED},
    /// Client Characteristic Configuration descriptor for Seeking Speed characteristic
    [ACC_MC_DESC_TYPE_CCC_SEEKING_SPEED]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_SEEKING_SPEED},
    /// Client Characteristic Configuration descriptor for Current Track Object ID characteristic
    [ACC_MC_DESC_TYPE_CCC_CUR_TRACK_OBJ_ID]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID},
    /// Client Characteristic Configuration descriptor for Next Track Object ID characteristic
    [ACC_MC_DESC_TYPE_CCC_NEXT_TRACK_OBJ_ID]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID},
    /// Client Characteristic Configuration descriptor for Current Group Object ID characteristic
    [ACC_MC_DESC_TYPE_CCC_CUR_GROUP_OBJ_ID]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID},
    /// Client Characteristic Configuration descriptor for Parent Group Object ID characteristic
    [ACC_MC_DESC_TYPE_CCC_PARENT_GROUP_OBJ_ID]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_PARENT_GROUP_OBJ_ID},
    /// Client Characteristic Configuration descriptor for Playing Order characteristic
    [ACC_MC_DESC_TYPE_CCC_PLAYING_ORDER]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_PLAYING_ORDER},
    /// Client Characteristic Configuration descriptor for Media State characteristic
    [ACC_MC_DESC_TYPE_CCC_MEDIA_STATE]
                 = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_MC_CHAR_TYPE_MEDIA_STATE},
    /// Client Characteristic Configuration descriptor for Media Control Point characteristic
    [ACC_MC_DESC_TYPE_CCC_MEDIA_CP]
              = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_MC_CHAR_TYPE_MEDIA_CP},
    /// Client Characteristic Configuration descriptor for Media Control Point Opcodes Supported characteristic
    [ACC_MC_DESC_TYPE_CCC_MEDIA_CP_OPCODES_SUPP]
            = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP},
    /// Client Characteristic Configuration descriptor for Search Results Object ID characteristic
    [ACC_MC_DESC_TYPE_CCC_SEARCH_RESULTS_OBJ_ID]
            = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID},
    /// Client Characteristic Configuration descriptor for Search Control Point characteristic
    [ACC_MC_DESC_TYPE_CCC_SEARCH_CP]
              = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), ACC_MC_CHAR_TYPE_SEARCH_CP},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Free environment allocated for a Connection
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
__STATIC void acc_mcc_con_env_free(uint8_t con_lid)
{
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];

    if (p_con_info != NULL)
    {
        if (p_con_info->p_media_info != NULL)
        {
            // Free the Media information structures
            ke_free(p_con_info->p_media_info);
        }

        // Free the Connection information
        ke_free(p_con_info);
        p_mcc_env->p_con_info[con_lid] = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief Get pointer to Connection information structure for a given connection and
 * pointer to a Media information structure.
 *
 * @param[in] con_lid            Connection local index
 * @param[in] media_lid          Bearer local index
 * @param[out] pp_con_info       Pointer at which pointer to found Connection information
 * structure will be returned
 * @param[out] pp_media_info     Pointer at which pointer to found Media information
 * structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcc_get_con_env(uint8_t con_lid, uint8_t media_lid,
                                      acc_mcc_con_t** pp_con_info, acc_mcc_media_t** pp_media_info)
{
    // Status
    uint16_t status;

    if (p_mcc_env != NULL)
    {
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Pointer to Connection information structure
            acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];

            if (p_con_info != NULL)
            {
                // Check state for the connection
                if (GETF(p_con_info->status_bf, ACC_MCC_CON_STATUS_STATE) == ACC_MCC_CON_STATE_IDLE)
                {
                    // Return the found Connection information structure
                    *pp_con_info = p_con_info;

                    if (media_lid < p_con_info->nb_media)
                    {
                        // Return the found Media information structure
                        *pp_media_info = &p_con_info->p_media_info[media_lid];
                        status = GAF_ERR_NO_ERROR;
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
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Get handle of characteristic value attribute and check if it can be read or written
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] char_type         Characteristic type
 * @param[out] p_hdl            Pointer at which handle will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcc_get_char_hdl(acc_mcc_media_t* p_media_info, uint8_t char_type,
                                       uint16_t* p_hdl)
{
    // Status
    uint16_t status;

    // Get required attribute handle
    *p_hdl = p_media_info->mcs_info.char_info[char_type].val_hdl;

    // Check if indicated characteristic is supported
    if (*p_hdl != GATT_INVALID_HDL)
    {
        // Check if indicated characteristic can be used
        if ((p_media_info->char_busy_bf & CO_BIT(char_type)) == 0)
        {
            status = GAF_ERR_NO_ERROR;
        }
        else
        {
            status = GAF_ERR_BUSY;
        }
    }
    else
    {
        status = GAF_ERR_PEER_NOT_SUPPORT;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Get handle of descriptor attribute and check if it can be read or written
 *
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] desc_type         Descriptor type
 * @param[out] p_hdl            Pointer at which handle will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcc_get_desc_hdl(acc_mcc_media_t* p_media_info, uint8_t desc_type,
                                       uint16_t* p_hdl)
{
    // Status
    uint16_t status;

    // Get required attribute handle
    *p_hdl = p_media_info->mcs_info.desc_info[desc_type].desc_hdl;

    // Check if indicated descriptor is supported
    if (*p_hdl != GATT_INVALID_HDL)
    {
        // Check if indicated descriptor can be used
        if ((p_media_info->desc_busy_bf & CO_BIT(desc_type)) == 0)
        {
            status = GAF_ERR_NO_ERROR;
        }
        else
        {
            status = GAF_ERR_BUSY;
        }
    }
    else
    {
        status = GAF_ERR_PEER_NOT_SUPPORT;
    }

    return (status);
}

#if (GAF_ACC_OTC)
/**
 ****************************************************************************************
 * @brief Check validity of Search Control Point items provided by upper layer
 *
 * @param[in] param_len     Length of parameter value
 * @param[in] p_param       Pointer to parameter value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcc_check_search_items(uint8_t param_len, uint8_t* p_param)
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
#endif //(GAF_ACC_OTC)

/**
 ****************************************************************************************
 * @brief Check content of (Generic) Media Control Service
 *
 * @param[in] p_mcs_info   Pointer to Content description structures
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcc_check_svc(acc_mcc_mcs_info_t* p_mcs_info)
{
    // Check validity of found characteristics
    uint16_t status;

    do
    {
        #if (GAF_ACC_OTC)
        // Characteristic type
        uint8_t char_type;
        #endif //(GAF_ACC_OTC)

        // Check characteristics
        status = prf_check_svc_validity(ACC_MC_CHAR_TYPE_MAX,
                                        &p_mcs_info->char_info[0], &acc_mcc_mcs_char[0],
                                        ACC_MC_DESC_TYPE_MAX,
                                        &p_mcs_info->desc_info[0], &acc_mcc_mcs_desc[0]);

        if (status != GAF_ERR_NO_ERROR)
        {
            break;
        }

        #if (GAF_ACC_OTC)
        // Presence status for Current Track Segments Object ID, Current Track Object ID, Next Track
        // Object ID, Current Group Object ID and Parent Group Object ID characteristic should be the
        // same
        for (char_type = ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID;
             char_type < ACC_MC_CHAR_TYPE_PLAYING_ORDER; char_type++)
        {
            if ((p_mcs_info->char_info[char_type].val_hdl == 0)
                    != (p_mcs_info->char_info[ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID].val_hdl == 0))
            {
                status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                break;
            }
        }

        if (status != GAF_ERR_NO_ERROR)
        {
            break;
        }
        #endif //(GAF_ACC_OTC)

        // Presence status for Media Control Point Opcodes Supported and Media Control Point
        // characteristics should be the same
        if ((p_mcs_info->char_info[ACC_MC_CHAR_TYPE_MEDIA_CP].val_hdl == 0)
                != (p_mcs_info->char_info[ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP].val_hdl == 0))
        {
            status = PRF_ERR_STOP_DISC_CHAR_MISSING;
            break;
        }

        #if (GAF_ACC_OTC)
        // Presence status for Search Control Point and Search Results Object ID characteristics
        // should be the same
        if ((p_mcs_info->char_info[ACC_MC_CHAR_TYPE_SEARCH_CP].val_hdl == 0)
                != (p_mcs_info->char_info[ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID].val_hdl == 0))
        {
            status = PRF_ERR_STOP_DISC_CHAR_MISSING;
            break;
        }
        #endif //(GAF_ACC_OTC)
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Continue write Media Control Point characteristic procedure
 *
 * @param[in] p_con_info        Pointer to Connection information structure
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] status            Status
 ****************************************************************************************
 */
__STATIC void acc_mcc_continue_wr_media_cp(acc_mcc_con_t* p_con_info, acc_mcc_media_t* p_media_info,
                                           uint16_t status)
{
    // Indicate if procedure is finished
    bool finished = false;

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if complete event has been received for write
        if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_CMP_EVT_RX))
        {
            // Check if reception of notification is expected
            if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_WAIT_MEDIA_CP_NTF))
            {
                if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_RX))
                {
                    finished = true;
                }
            }
            else
            {
                finished = true;
            }
        }
    }

    if ((finished == true)
            || (status != GAF_ERR_NO_ERROR))
    {
        // Pointer to set of callback functions for communication with upper layer
        const acc_mcc_cb_t* p_cb = p_mcc_env->p_cb;

        // Use of characteristic and descriptor attributes is no more busy
        p_media_info->char_busy_bf &= ~CO_BIT(ACC_MC_CHAR_TYPE_MEDIA_CP);
        p_media_info->desc_busy_bf &= ~CO_BIT(ACC_MC_CHAR_TYPE_MEDIA_CP);

        // Notification is no more expected
        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_WAIT_MEDIA_CP_NTF, 0);
        // Reset notification and complete event RX bit fields
        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_RX, 0);
        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_CMP_EVT_RX, 0);

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(ACC_MCC_CONTROL, status, p_con_info->con_lid, p_media_info->lid,
                         p_media_info->opcode, p_media_info->media_cp_result);
    }
}

#if (GAF_ACC_OTC)
/**
 ****************************************************************************************
 * @brief Continue write Search Control Point characteristic procedure
 *
 * @param[in] p_con_info        Pointer to Connection information structure
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] status            Status
 ****************************************************************************************
 */
__STATIC void acc_mcc_continue_wr_search_cp(acc_mcc_con_t* p_con_info, acc_mcc_media_t* p_media_info,
                                            uint16_t status)
{
    // Indicate if procedure is finished
    bool finished = false;

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check if complete event has been received for write
        if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_CMP_EVT_RX))
        {
            // Check if reception of notification is expected
            if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_WAIT_SEARCH_CP_NTF))
            {
                if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_RX))
                {
                    finished = true;
                }
            }
            else
            {
                finished = true;
            }
        }
    }

    if ((finished == true)
            || (status != GAF_ERR_NO_ERROR))
    {
        // Pointer to set of callback functions for communication with upper layer
        const acc_mcc_cb_t* p_cb = p_mcc_env->p_cb;

        // Use of characteristic and descriptor attributes is no more busy
        p_media_info->char_busy_bf &= ~CO_BIT(ACC_MC_CHAR_TYPE_SEARCH_CP);
        p_media_info->desc_busy_bf &= ~CO_BIT(ACC_MC_CHAR_TYPE_SEARCH_CP);

        // Notification is no more expected
        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_WAIT_SEARCH_CP_NTF, 0);
        // Reset notification and complete event RX bit fields
        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_RX, 0);
        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_CMP_EVT_RX, 0);

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(ACC_MCC_SEARCH, status, p_con_info->con_lid, p_media_info->lid,
                         ACC_MC_CHAR_TYPE_SEARCH_CP, p_media_info->search_cp_result);
    }
}
#endif //(GAF_ACC_OTC)

/**
 ****************************************************************************************
 * @brief Continue discovery procedure
 *
 * @param[in] p_con_info        Pointer to Connection information structure
 * @param[in] status            Status
 ****************************************************************************************
 */
__STATIC void acc_mcc_continue_discovery(acc_mcc_con_t* p_con_info, uint16_t status)
{
    // Connection local index
    uint8_t con_lid = p_con_info->con_lid;
    // Indicate if procedure is finished
    bool finished = false;
    // Get current discovery state
    uint8_t state = GETF(p_con_info->status_bf, ACC_MCC_CON_STATUS_DISC_STATE);

    if (state == ACC_MCC_DISC_STATE_SEEK_GMCS)
    {
        if (p_con_info->nb_mcs_max != p_con_info->nb_media)
        {
            // UUID
            uint16_t uuid = GATT_SVC_MEDIA_CONTROL;

            // Seek for instances of the Media Control Service
            status = gatt_cli_discover_svc(con_lid, p_mcc_env->user_lid, 0,
                                           GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true, GATT_MIN_HDL,
                                           GATT_MAX_HDL, GATT_UUID_16, (uint8_t*)&uuid);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Update state
                SETF(p_con_info->status_bf, ACC_MCC_CON_STATUS_DISC_STATE,
                     ACC_MCC_DISC_STATE_SEEK_MCS);
            }
        }
        else
        {
            // Procedure is finished
            finished = true;
        }
    }
    else // if (state == ACC_MCC_DISC_STATE_SEEK_MCS)
    {
        if (status != GAF_ERR_NO_ERROR)
        {
            if (p_con_info->nb_media != 0)
            {
                // Generic Media Control Service has been discovered
                status = GAF_ERR_NO_ERROR;
            }
        }

        finished = true;
    }

    if ((finished == true)
            || (status != GAF_ERR_NO_ERROR))
    {
        // Pointer to set of callback functions for communication with upper layer
        const acc_mcc_cb_t* p_cb = p_mcc_env->p_cb;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Media local index
            uint8_t media_lid;

            // Go to IDLE state for the connection
            SETF(p_con_info->status_bf, ACC_MCC_CON_STATUS_STATE, ACC_MCC_CON_STATE_IDLE);

            // Register for reception of events for each Media Control Service instance
            for (media_lid = 0; media_lid < p_con_info->nb_media; media_lid++)
            {
                // Pointer to Media information structures
                acc_mcc_media_t* p_media_info = &p_con_info->p_media_info[media_lid];

                // Register for reception of events
                status = gatt_cli_event_register(con_lid, p_mcc_env->user_lid,
                                                 p_media_info->mcs_info.svc_info.shdl,
                                                 p_media_info->mcs_info.svc_info.ehdl);

                if (status != GAP_ERR_NO_ERROR)
                {
                    break;
                }
            }

            if ((status != GAP_ERR_NO_ERROR)
                    && (media_lid != 0))
            {
                // Last local index
                uint8_t last_lid = media_lid - 1;

                for (media_lid = 0; media_lid < last_lid; media_lid++)
                {
                    // Pointer to Media information structures
                    acc_mcc_media_t* p_media_info = &p_con_info->p_media_info[media_lid];

                    gatt_cli_event_unregister(con_lid, p_mcc_env->user_lid,
                                              p_media_info->mcs_info.svc_info.shdl,
                                              p_media_info->mcs_info.svc_info.ehdl);
                }
            }
        }
        else
        {
            // Free the allocated Connection information structure
            acc_mcc_con_env_free(con_lid);
        }

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(ACC_MCC_DISCOVER, status, con_lid, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Extract received Client Characteristic Configuration descriptor value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] p_buf             Pointer to buffer containing the received value
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcc_extract_cli_cfg(uint8_t con_lid, acc_mcc_media_t* p_media_info,
                                          co_buf_t* p_buf, uint8_t char_type)
{
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    // Check length of written data
    if (co_buf_data_len(p_buf) == PRF_CCC_DESC_LEN)
    {
        // Pointer to Data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract the value
        uint16_t cli_cfg = co_btohs(co_read16p(p_data));

        if ((cli_cfg == PRF_CLI_STOP_NTFIND)
                || (cli_cfg == PRF_CLI_START_NTF))
        {
            // Pointer to set of callback for communication with upper layer
            const acc_mcc_cb_t* p_cb = p_mcc_env->p_cb;

            // Inform upper layers about the new client configuration
            p_cb->cb_cfg(con_lid, p_media_info->lid, char_type,
                         (cli_cfg != PRF_CLI_STOP_NTFIND));

            status = GAF_ERR_NO_ERROR;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Extract received characteristic value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_media_info      Pointer to Media information structure
 * @param[in] p_buf             Pointer to buffer containing the received value
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_mcc_extract_val(uint8_t con_lid, acc_mcc_media_t* p_media_info,
                                      co_buf_t* p_buf, uint8_t char_type)
{
    // Pointer to set of callback for communication with upper layer
    const acc_mcc_cb_t* p_cb = p_mcc_env->p_cb;
    // Pointer to Data part
    uint8_t* p_data = co_buf_data(p_buf);
    // Data length
    uint16_t length = co_buf_data_len(p_buf);
    // Status
    uint16_t status = GAF_ERR_INVALID_PARAM;

    switch (char_type)
    {
        case (ACC_MC_CHAR_TYPE_PLAYER_NAME):
        case (ACC_MC_CHAR_TYPE_PLAYER_ICON_URL):
        case (ACC_MC_CHAR_TYPE_TRACK_TITLE):
        {
            // Forward the value to the upper layer
            p_cb->cb_value_long(con_lid, p_media_info->lid, char_type, length,
                                (length != 0) ? p_data : NULL);
            status = GAF_ERR_NO_ERROR;
        } break;

        #if (GAF_ACC_OTC)
        case (ACC_MC_CHAR_TYPE_PLAYER_ICON_OBJ_ID):
        case (ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID):
        case (ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID):
        case (ACC_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID):
        case (ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID):
        case (ACC_MC_CHAR_TYPE_PARENT_GROUP_OBJ_ID):
        case (ACC_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID):
        {
            if ((length == 0)
                    || (length == ACC_MC_OBJ_ID_LEN))
            {
                // Forward the received Object ID to the upper layer
                p_cb->cb_object_id(con_lid, p_media_info->lid, char_type,
                                   (length != 0) ? (acc_mc_object_id_t*)p_data : NULL);
                status = GAF_ERR_NO_ERROR;
            }
        } break;
        #endif //(GAF_ACC_OTC)

        case (ACC_MC_CHAR_TYPE_TRACK_CHANGED):
        {
            if (length == ACC_MC_TRACK_CHANGED_LEN)
            {
                // Inform the upper layer about the changed track
                p_cb->cb_track_changed(con_lid, p_media_info->lid);
                status = GAF_ERR_NO_ERROR;
            }
        } break;

        case (ACC_MC_CHAR_TYPE_TRACK_DURATION):
        case (ACC_MC_CHAR_TYPE_TRACK_POSITION):
        case (ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP):
        {
            if (length == sizeof(uint32_t))
            {
                // Value
                uint32_t val = co_btohl(co_read32p(p_data));

                if (char_type == ACC_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP)
                {
                    if ((val & ~ACC_MC_MEDIA_CP_OPCODES_SUPP_MASK) != 0)
                    {
                        break;
                    }
                }
                else if (char_type == ACC_MC_CHAR_TYPE_TRACK_DURATION)
                {
                    if ((((int32_t)val) < 0)
                            && (val != ACC_MC_TRACK_DUR_UNKNOWN))
                    {
                        break;
                    }
                }

                // Forward the value to the upper layer
                p_cb->cb_value(con_lid, p_media_info->lid, char_type, val);
                status = GAF_ERR_NO_ERROR;
            }
        } break;

        case (ACC_MC_CHAR_TYPE_PLAYBACK_SPEED):
        case (ACC_MC_CHAR_TYPE_SEEKING_SPEED):
        case (ACC_MC_CHAR_TYPE_PLAYING_ORDER):
        case (ACC_MC_CHAR_TYPE_MEDIA_STATE):
        case (ACC_MC_CHAR_TYPE_CCID):
        {
            if (length == sizeof(uint8_t))
            {
                // Value
                uint8_t val = *p_data;

                if (char_type == ACC_MC_CHAR_TYPE_PLAYING_ORDER)
                {
                    if ((val < ACC_MC_PLAY_ORDER_MIN)
                            || (val >= ACC_MC_PLAY_ORDER_MAX))
                    {
                        break;
                    }
                }
                else if (char_type == ACC_MC_CHAR_TYPE_MEDIA_STATE)
                {
                    if (val >= ACC_MC_MEDIA_STATE_MAX)
                    {
                        break;
                    }
                }

                // Forward the value to the upper layer
                p_cb->cb_value(con_lid, p_media_info->lid, char_type, val);
                status = GAF_ERR_NO_ERROR;
            }
        } break;

        case (ACC_MC_CHAR_TYPE_PLAYING_ORDER_SUPP):
        {
            if (length == sizeof(uint16_t))
            {
                // Value
                uint16_t val = co_btohs(co_read16p(p_data));

                if ((val & ~ACC_MC_PLAY_ORDER_SUPP_MASK) != 0)
                {
                    break;
                }

                // Forward the value to the upper layer
                p_cb->cb_value(con_lid, p_media_info->lid, char_type, val);
                status = GAF_ERR_NO_ERROR;
            }
        } break;

        #if (GAF_ACC_OTC)
        case (ACC_MC_CHAR_TYPE_SEARCH_CP):
        {
            // Check if this notification is expected and has not been already received
            if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_WAIT_SEARCH_CP_NTF)
                    && !GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_RX))
            {
                // Pointer to Connection information structure
                acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];

                if (length == ACC_MC_SEARCH_CP_RESULT_LEN)
                {
                    // Extract parameter
                    uint8_t result = *p_data;

                    if ((result >= ACC_MC_SEARCH_CP_RESULT_MIN)
                            && (result < ACC_MC_SEARCH_CP_RESULT_MAX))
                    {
                        // Notification has been received
                        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_RX, 1);

                        // Keep received result
                        p_media_info->search_cp_result = result;
                        status = GAF_ERR_NO_ERROR;

                        // Continue write control point procedure
                        acc_mcc_continue_wr_search_cp(p_con_info, p_media_info, status);
                    }
                }
            }
        } break;
        #endif //(GAF_ACC_OTC)

        // case (ACC_MC_CHAR_TYPE_MEDIA_CP):
        default:
        {
            // Check if this notification is expected and has not been already received
            if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_WAIT_MEDIA_CP_NTF)
                    && !GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_RX))
            {
                // Pointer to Connection information structure
                acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];

                if (length == ACC_MC_CP_POS_NTF_LEN)
                {
                    // Extract parameters
                    uint8_t opcode = *(p_data + ACC_MC_CP_POS_NTF_OPCODE_POS);
                    uint8_t result = *(p_data + ACC_MC_CP_POS_NTF_RESULT_POS);

                    if ((opcode == p_media_info->opcode)
                            && ((result >= ACC_MC_MEDIA_CP_RESULT_MIN)
                                    && (result < ACC_MC_MEDIA_CP_RESULT_MAX)))
                    {
                        // Notification has been received
                        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_RX, 1);

                        // Keep received result
                        p_media_info->media_cp_result = result;
                        status = GAF_ERR_NO_ERROR;

                        // Continue write control point procedure
                        acc_mcc_continue_wr_media_cp(p_con_info, p_media_info, status);
                    }
                }
            }
        } break;
    }

    return (status);
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
****************************************************************************************
* @brief Callback function called when a discovery procedure has been completed
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] dummy         Dummy value
* @param[in] status        Procedure status
****************************************************************************************
*/
__STATIC void acc_mcc_cb_gatt_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                           uint16_t status)
{
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];

    // Continue the Discovery procedure
    acc_mcc_continue_discovery(p_con_info, status);
}

/**
****************************************************************************************
* @brief Callback function called when a read procedure has been completed
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] dummy         Dummy value
* @param[in] status        Procedure status
****************************************************************************************
*/
__STATIC void acc_mcc_cb_gatt_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    if (!GETB(dummy, ACC_MCC_GATT_DUMMY_LOCAL_READ))
    {
        // Command code index
        uint8_t cmd_code_idx = GETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE);
        // Bearer local index
        uint8_t media_lid = GETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID);
        // Characteristic type
        uint8_t type = GETF(dummy, ACC_MCC_GATT_DUMMY_TYPE);
        // Pointer to set of callback for communication with upper layer
        const acc_mcc_cb_t* p_cb = p_mcc_env->p_cb;
        // Pointer to Connection information structure
        acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];
        // Pointer to Media information structure
        acc_mcc_media_t* p_media_info = &p_con_info->p_media_info[media_lid];

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if a read error has been detected
            if (GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_READ_ERROR))
            {
                status = GAF_ERR_READ_ERROR;
            }
        }

        // Clear read error bit
        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_READ_ERROR, 0);

        if (cmd_code_idx == GAF_CODE_IDX(ACC_MCC_GET_CFG))
        {
            // Use of descriptor attribute is no more busy
            p_media_info->desc_busy_bf &= ~CO_BIT(type);
        }
        else // if (cmd_code == ACC_MCC_GET)
        {
            // Use of characteristic value attribute is no more busy
            p_media_info->char_busy_bf &= ~CO_BIT(type);
        }

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(GAF_CODE(ACC, MCC, cmd_code_idx), status, con_lid, media_lid, type, 0);
    }
}

/**
****************************************************************************************
* @brief Callback function called when a write procedure has been completed
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] dummy         Dummy value
* @param[in] status        Procedure status
****************************************************************************************
*/
__STATIC void acc_mcc_cb_gatt_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    do
    {
        // Bearer local index
        uint8_t media_lid = GETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID);
        // Command code index
        uint8_t cmd_code_idx = GETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE);
        // Type
        uint8_t type = GETF(dummy, ACC_MCC_GATT_DUMMY_TYPE);
        // Pointer to Connection information structure
        acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];
        // Pointer to Media information structure
        acc_mcc_media_t* p_media_info = &p_con_info->p_media_info[media_lid];
        // Pointer to set of callback for communication with upper layer
        const acc_mcc_cb_t* p_cb = p_mcc_env->p_cb;

        if (cmd_code_idx == GAF_CODE_IDX(ACC_MCC_SET_CFG))
        {
            // Use of descriptor attribute is no more busy
            p_media_info->desc_busy_bf &= ~CO_BIT(type);

            if (status == GAF_ERR_NO_ERROR)
            {
                if (type == ACC_MC_CHAR_TYPE_MEDIA_CP)
                {
                    // Retrieve if sending of notification has been enabled or not for Media
                    // Control Point characteristic
                    uint8_t enabled = GETB(p_media_info->status_bf,
                                           ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_ENABLING);

                    // Update status
                    SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF, enabled);
                }
                #if (GAF_ACC_OTC)
                else if (type == ACC_MC_CHAR_TYPE_SEARCH_CP)
                {
                    // Retrieve if sending of notification has been enabled or not for Search
                    // Control Point characteristic
                    uint8_t enabled = GETB(p_media_info->status_bf,
                                           ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_ENABLING);

                    // Update status
                    SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF, enabled);
                }
                #endif //(GAF_ACC_OTC)
            }
        }
        else
        {
            // Use of characteristic value attribute is no more busy
            p_media_info->char_busy_bf &= ~CO_BIT(type);

            if (type == ACC_MC_CHAR_TYPE_MEDIA_CP)
            {
                // Command complete event has been received
                SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_CMP_EVT_RX, 1);

                // Continue write control point procedure
                acc_mcc_continue_wr_media_cp(p_con_info, p_media_info, status);
                break;
            }
            #if (GAF_ACC_OTC)
            else if (type == ACC_MC_CHAR_TYPE_SEARCH_CP)
            {
                // Command complete event has been received
                SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_CMP_EVT_RX, 1);

                // Continue write control point procedure
                acc_mcc_continue_wr_search_cp(p_con_info, p_media_info, status);
                break;
            }
            #endif //(GAF_ACC_OTC)
        }

        // Inform upper layer about command completion
        p_cb->cb_cmp_evt(GAF_CODE(ACC, MCC, cmd_code_idx), status, con_lid, media_lid, type, 0);
    } while (0);
}

/**
****************************************************************************************
* @brief Callback function called when content of a full service has been discovered in a peer
* device database
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] dummy         Dummy value
* @param[in] hdl           First handle value of provided list of attributes
* @param[in] disc_info     Discovery information
* @param[in] nb_att        Number of attributes
* @param[in] p_atts        Pointer to attribute information
****************************************************************************************
*/
__STATIC void acc_mcc_cb_gatt_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                  uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    do
    {
        // Pointer to Connection information structure
        acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];
        // Pointer to Media information structure
        acc_mcc_media_t* p_media_info = &p_con_info->p_media_info[p_con_info->nb_media];
        // Pointer to set of callback for communication with upper layer
        const acc_mcc_cb_t* p_cb = p_mcc_env->p_cb;
        #if (GAF_ACC_OTC)
        // Counter
        uint8_t cnt;
        #endif //(GAF_ACC_OTC)

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_START))
        {
            // Clear discovery error bit
            SETB(p_con_info->status_bf, ACC_MCC_CON_STATUS_DISC_ERR, 0);

            // Check if Media Control Service instances are being discovered
            if (GETF(p_con_info->status_bf, ACC_MCC_CON_STATUS_DISC_STATE)
                                                        == ACC_MCC_DISC_STATE_SEEK_MCS)
            {
                // A new service instance has been discovered
                if (p_con_info->nb_media != 0)
                {
                    if ((p_con_info->nb_mcs_max != 0)
                            && (p_con_info->nb_media == p_con_info->nb_mcs_max))
                    {
                        // Ignore the new service
                        SETB(p_con_info->status_bf, ACC_MCC_CON_STATUS_DISC_ERR, 1);
                        break;
                    }

                    // Need to stored information for one more instance
                    p_media_info = ke_malloc((p_con_info->nb_media + 1) * sizeof(acc_mcc_media_t),
                                              KE_MEM_ENV);

                    if (p_media_info != NULL)
                    {
                        // Copy information about the previously discovered services
                        memcpy(p_media_info, p_con_info->p_media_info,
                               p_con_info->nb_media * sizeof(acc_mcc_media_t));

                        // Replace the Media information structures
                        ke_free(p_con_info->p_media_info);
                        p_con_info->p_media_info = p_media_info;

                        // Get structure for the newly discovered service
                        p_media_info = &p_con_info->p_media_info[p_con_info->nb_media];

                        // Initialize information structure
                        memset(p_media_info, 0, sizeof(acc_mcc_media_t));
                        p_media_info->lid = p_con_info->nb_media;
                    }
                    else
                    {
                        SETB(p_con_info->status_bf, ACC_MCC_CON_STATUS_DISC_ERR, 1);
                        break;
                    }
                }
            }

            // Keep start handle of the service
            p_media_info->mcs_info.svc_info.shdl = hdl;
        }

        if (GETB(p_con_info->status_bf, ACC_MCC_CON_STATUS_DISC_ERR))
        {
            break;
        }

        // Extract service content information
        prf_extract_svc_info(hdl, nb_att, p_atts,
                             ACC_MC_CHAR_TYPE_MAX, &acc_mcc_mcs_char[0], &p_media_info->mcs_info.char_info[0],
                             ACC_MC_DESC_TYPE_MAX, &acc_mcc_mcs_desc[0], &p_media_info->mcs_info.desc_info[0]);

        #if (GAF_ACC_OTC)
        // Seek for included Object Transfer Service
        for (cnt = 0; cnt < nb_att; cnt++)
        {
            gatt_svc_att_t *p_att = (gatt_svc_att_t *)&p_atts[cnt];

            if (p_att->att_type == GATT_ATT_INCL_SVC)
            {
                // If required, call callback function for discovery of included services
                if (p_att->info.svc.start_hdl < p_att->info.svc.end_hdl)
                {
                    // Inform upper layer about the found service instance
                    p_cb->cb_included_svc(con_lid, p_att->info.svc.start_hdl, p_att->info.svc.end_hdl);
                }
            }
        }
        #endif //(GAF_ACC_OTC)

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_END))
        {
            // Status
            uint16_t status;

            // Update service end handle
            p_media_info->mcs_info.svc_info.ehdl = hdl + nb_att - 1;

            // Check service content
            status = acc_mcc_check_svc(&p_media_info->mcs_info);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Update number of discovered instances
                p_con_info->nb_media++;

                if (GETF(p_con_info->status_bf, ACC_MCC_CON_STATUS_DISC_STATE)
                                                      == ACC_MCC_DISC_STATE_SEEK_GMCS)
                {
                    p_media_info->mcs_info.uuid = GATT_SVC_GENERIC_MEDIA_CONTROL;
                }
                else
                {
                    p_media_info->mcs_info.uuid = GATT_SVC_MEDIA_CONTROL;
                }

                // Inform upper layer about the found service instance
                p_cb->cb_bond_data(con_lid, p_media_info->lid, &p_media_info->mcs_info);
            }
        }
    } while (0);
}

/**
****************************************************************************************
* @brief Callback function called during a read procedure when attribute value has been
* received
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] dummy         Dummy value
* @param[in] hdl           Handle for which value has been received
* @param[in] offset        Data offset value
* @param[in] p_buf         Pointer to buffer containing the received PDU
****************************************************************************************
*/
__STATIC void acc_mcc_cb_gatt_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                      uint16_t offset, co_buf_t* p_buf)
{
    // Bearer local index
    uint8_t media_lid = GETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID);
    // Command code index
    uint16_t cmd_code_idx = GETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE);
    // Type
    uint8_t type = GETF(dummy, ACC_MCC_GATT_DUMMY_TYPE);
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];
    // Pointer to Media information structure
    acc_mcc_media_t* p_media_info = &p_con_info->p_media_info[media_lid];
    // Status
    uint16_t status;

    if (cmd_code_idx == GAF_CODE_IDX(ACC_MCC_GET_CFG))
    {
        // Extract the received value
        status = acc_mcc_extract_cli_cfg(con_lid, p_media_info, p_buf, type);
    }
    else // if (cmd_code_idx == GAF_CODE_IDX(ACC_MCC_GET))
    {
        // Extract the received value
        status = acc_mcc_extract_val(con_lid, p_media_info, p_buf, type);
    }

    if ((status != GAF_ERR_NO_ERROR)
            && !GETB(dummy, ACC_MCC_GATT_DUMMY_LOCAL_READ))
    {
        // Keep in mind that an error has been detected
        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_READ_ERROR, 1);
    }
}

/**
****************************************************************************************
* @brief Callback function called upon reception of a notification or an indication
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] token         Token
* @param[in] event_type    Event type
* @param[in] complete      Indicate if received value is complete
* @param[in] hdl           Handle for which event has been received
* @param[in] p_buf         Pointer to buffer containing the received PDU
****************************************************************************************
*/
__STATIC void acc_mcc_cb_gatt_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                          uint8_t event_type, bool complete, uint16_t hdl,
                                          co_buf_t* p_buf)
{
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info = p_mcc_env->p_con_info[con_lid];

    // Check that a notification has well been received
    if (event_type == GATT_NOTIFY)
    {
        // Bearer local index
        uint8_t media_lid;

        for (media_lid = 0; media_lid < p_con_info->nb_media; media_lid++)
        {
            // Pointer to Media information structure
            acc_mcc_media_t* p_media_info = &p_con_info->p_media_info[media_lid];

            if ((hdl >= p_media_info->mcs_info.svc_info.shdl)
                    && (hdl <= p_media_info->mcs_info.svc_info.ehdl))
            {
                // Characteristic type
                uint8_t char_type;

                for (char_type = 0; char_type < ACC_MC_CHAR_TYPE_MAX; char_type++)
                {
                    if ((char_type == ACC_MC_CHAR_TYPE_PLAYER_ICON_OBJ_ID)
                            || (char_type == ACC_MC_CHAR_TYPE_PLAYER_ICON_URL)
                            || (char_type == ACC_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID)
                            || (char_type == ACC_MC_CHAR_TYPE_PLAYING_ORDER_SUPP)
                            || (char_type == ACC_MC_CHAR_TYPE_CCID))
                    {
                        continue;
                    }

                    if (hdl == p_media_info->mcs_info.char_info[char_type].val_hdl)
                    {
                        // Check if complete value has been received
                        if (complete == true)
                        {
                            // Extract the received value
                            acc_mcc_extract_val(p_con_info->con_lid, p_media_info,
                                                p_buf, char_type);
                        }
                        else
                        {
                            // Dummy value
                            uint16_t dummy = 0;

                            // Set dummy value
                            SETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID, media_lid);
                            SETF(dummy, ACC_MCC_GATT_DUMMY_TYPE, char_type);
                            SETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE, GAF_CODE_IDX(ACC_MCC_GET));
                            SETB(dummy, ACC_MCC_GATT_DUMMY_LOCAL_READ, 1);

                            // Inform GATT that an attribute needs to be read
                            gatt_cli_read(con_lid, p_mcc_env->user_lid, dummy, hdl, 0, 0);
                        }
                        break;
                    }
                }

                break;
            }
        }
    }

    // Confirm received value to GATT
    gatt_cli_att_event_cfm(con_lid, user_lid, token);
}

/**
****************************************************************************************
* @brief Callback function called by GATT when it is notified about a service changed for
* a range of attributes handles or when an attribute transaction is ended due to an out of
* synchronization error
*
* @param[in] con_lid       Connection local index
* @param[in] user_lid      User local index
* @param[in] out_of_sync   Indicate if synchronization has been lost
* @param[in] shdl          Start handle
* @param[in] ehdl          End handle
****************************************************************************************
*/
__STATIC void acc_mcc_cb_gatt_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                          uint16_t shdl, uint16_t ehdl)
{
    // TODO [LT]
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t acc_mcc_cb_gatt = {
    .cb_discover_cmp = acc_mcc_cb_gatt_discover_cmp,
    .cb_read_cmp = acc_mcc_cb_gatt_read_cmp,
    .cb_write_cmp = acc_mcc_cb_gatt_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = acc_mcc_cb_gatt_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = acc_mcc_cb_gatt_att_val,
    .cb_att_val_evt = acc_mcc_cb_gatt_att_val_evt,
    .cb_svc_changed = acc_mcc_cb_gatt_svc_changed,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void acc_mcc_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_mcc_env != NULL)
        {
            // Connection local index
            uint8_t con_lid;

            for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
            {
                // Free the Connection information structure
                acc_mcc_con_env_free(con_lid);
            }

            // Free the environment
            ke_free(p_mcc_env);
        }
    }

    // Reset pointer to environment
    p_mcc_env = NULL;
}

void acc_mcc_disconnect(uint8_t con_lid)
{
    if (p_mcc_env)
    {
        // Free the Connection information structure
        acc_mcc_con_env_free(con_lid);
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t acc_mcc_configure(const acc_mcc_cb_t* p_cb, uint16_t pref_mtu)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Media Control Client block is not already configured
    if (p_mcc_env == NULL)
    {
        // Check provided callback function
        if ((p_cb != NULL)
                && (p_cb->cb_cmp_evt != NULL)
                && (p_cb->cb_cfg != NULL)
                #if (GAF_ACC_OTC)
                && (p_cb->cb_object_id != NULL)
                #endif //(GAF_ACC_OTC)
                && (p_cb->cb_track_changed != NULL)
                && (p_cb->cb_value_long != NULL)
                && (p_cb->cb_value != NULL)
                && (p_cb->cb_bond_data != NULL)
                && (p_cb->cb_included_svc != NULL)
                && (p_cb->cb_svc_changed != NULL))
        {
            p_mcc_env = (acc_mcc_env_t*)ke_malloc(sizeof(acc_mcc_env_t), KE_MEM_ENV);

            if (p_mcc_env != NULL)
            {
                // Initialize Environment structure
                memset(p_mcc_env, 0, sizeof(acc_mcc_env_t));

                // Keep pointer to set of callback functions
                p_mcc_env->p_cb = p_cb;

                // Register as GATT User Client
                status = gatt_user_cli_register(co_max(L2CAP_COC_MTU_MIN, pref_mtu), 0,
                                                &acc_mcc_cb_gatt, &p_mcc_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_mcc_env);
                    p_mcc_env = NULL;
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

uint16_t acc_mcc_restore_bond_data(uint8_t con_lid, uint8_t nb_media, acc_mcc_mcs_info_t* p_mcs_info)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    if (p_mcc_env != NULL)
    {
        // Check provided parameters
        if ((con_lid < BLE_CONNECTION_MAX)
                && (nb_media != 0)
                && (p_mcs_info != NULL))
        {
            // Pointer to Connection information structure
            acc_mcc_con_t* p_con_info = NULL;
            // Pointer to Media information structure
            acc_mcc_media_t* p_media_info = NULL;

            do
            {
                // Bearer local index
                uint8_t media_lid;

                if (p_mcc_env->p_con_info[con_lid] != NULL)
                {
                    // Module is not already used for the connection
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAF_ERR_INVALID_CONNECTION;
                    break;
                }

                // Check content of provided services
                for (media_lid = 0; media_lid < nb_media; media_lid++)
                {
                    status = acc_mcc_check_svc(&p_mcs_info[media_lid]);

                    if (status != GAF_ERR_NO_ERROR)
                    {
                        break;
                    }
                }

                if (status != GAF_ERR_NO_ERROR)
                {
                    break;
                }

                // Allocate Connection information structure
                p_con_info = (acc_mcc_con_t*)ke_malloc(sizeof(acc_mcc_con_t), KE_MEM_ENV);
                // Allocate memory for one Media information structures
                p_media_info
                    = (acc_mcc_media_t*)ke_malloc(nb_media * sizeof(acc_mcc_media_t), KE_MEM_ENV);

                if ((p_con_info == NULL)
                        || (p_media_info == NULL))
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }

                // Fill the Connection information structure
                p_con_info->con_lid = con_lid;
                p_con_info->nb_media = nb_media;
                p_con_info->status_bf = 0;
                p_con_info->p_media_info = p_media_info;

                // Go to IDLE state for the connection
                SETF(p_con_info->status_bf, ACC_MCC_CON_STATUS_STATE, ACC_MCC_CON_STATE_IDLE);

                // Fill the Media information structures
                for (media_lid = 0; media_lid < p_con_info->nb_media; media_lid++)
                {
                    p_media_info = &p_con_info->p_media_info[media_lid];

                    // Keep provided service content
                    memcpy(&p_media_info->mcs_info, &p_mcs_info[media_lid], sizeof(acc_mcc_mcs_info_t));

                    // Register for reception of events
                    status = gatt_cli_event_register(con_lid, p_mcc_env->user_lid,
                                                     p_media_info->mcs_info.svc_info.shdl,
                                                     p_media_info->mcs_info.svc_info.ehdl);

                    if ((status != GAP_ERR_NO_ERROR)
                            && (media_lid != 0))
                    {
                        // Last local index
                        uint8_t last_lid = media_lid - 1;

                        for (media_lid = 0; media_lid < last_lid; media_lid++)
                        {
                            gatt_cli_event_unregister(con_lid, p_mcc_env->user_lid,
                                                      p_media_info->mcs_info.svc_info.shdl,
                                                      p_media_info->mcs_info.svc_info.ehdl);
                        }

                        break;
                    }
                }
            } while (0);

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the allocated structure
                if (p_con_info != NULL)
                {
                    ke_free(p_con_info);
                }

                if (p_media_info != NULL)
                {
                    ke_free(p_media_info);
                }
            }
            else
            {
                p_mcc_env->p_con_info[con_lid] = p_con_info;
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

uint16_t acc_mcc_discover(uint8_t con_lid, uint8_t nb_mcs_max)
{
    // Status
    uint16_t status;

    if (p_mcc_env != NULL)
    {
        // Check provided parameters
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Pointer to Connection information structure
            acc_mcc_con_t* p_con_info = NULL;
            // Pointer to Media information structure
            acc_mcc_media_t* p_media_info = NULL;

            do
            {
                // Service UUID
                uint16_t svc_uuid = GATT_SVC_GENERIC_MEDIA_CONTROL;

                if (p_mcc_env->p_con_info[con_lid] != NULL)
                {
                    // Module is already used for the connection
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAF_ERR_INVALID_CONNECTION;
                    break;
                }

                // Allocate Connection information structure
                p_con_info = (acc_mcc_con_t*)ke_malloc(sizeof(acc_mcc_con_t), KE_MEM_ENV);
                // Allocate memory for one Media information structure
                p_media_info = (acc_mcc_media_t*)ke_malloc(sizeof(acc_mcc_media_t), KE_MEM_ENV);

                if ((p_con_info == NULL)
                        || (p_media_info == NULL))
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }

                // Start the discovery
                status = gatt_cli_discover_svc(con_lid, p_mcc_env->user_lid, 0,
                                               GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true, GATT_MIN_HDL,
                                               GATT_MAX_HDL, GATT_UUID_16, (uint8_t*)&svc_uuid);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Keep address of Connection information
                    p_mcc_env->p_con_info[con_lid] = p_con_info;

                    // Initialize Media information structure
                    memset(p_media_info, 0, sizeof(acc_mcc_media_t));

                    // Fill the Connection information structure
                    p_con_info->con_lid = con_lid;
                    p_con_info->nb_mcs_max = nb_mcs_max;
                    p_con_info->nb_media = 0;
                    p_con_info->status_bf = 0;
                    p_con_info->p_media_info = p_media_info;
                }
            } while (0);

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the allocated structures
                if (p_con_info != NULL)
                {
                    ke_free(p_con_info);
                }

                if (p_media_info != NULL)
                {
                    ke_free(p_media_info);
                }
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

uint16_t acc_mcc_get(uint8_t con_lid, uint8_t media_lid, uint8_t char_type)
{
    // Pointer to Media information structure
    acc_mcc_media_t* p_media_info;
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info;
    // Status
    uint16_t status = acc_mcc_get_con_env(con_lid, media_lid, &p_con_info, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type < ACC_MC_CHAR_TYPE_MAX)
                && (char_type != ACC_MC_CHAR_TYPE_TRACK_CHANGED)
                && (char_type != ACC_MC_CHAR_TYPE_MEDIA_CP)
                #if (GAF_ACC_OTC)
                && (char_type != ACC_MC_CHAR_TYPE_SEARCH_CP)
                #endif //(GAF_ACC_OTC)
                )
        {
            // Handle
            uint16_t hdl;

            // Get attribute handle to be written
            status = acc_mcc_get_char_hdl(p_media_info, char_type, &hdl);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Dummy value
                uint16_t dummy = 0;

                // Set dummy value
                SETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID, media_lid);
                SETF(dummy, ACC_MCC_GATT_DUMMY_TYPE, char_type);
                SETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE, GAF_CODE_IDX(ACC_MCC_GET));

                // Inform GATT that an attribute needs to be read
                status = gatt_cli_read(con_lid, p_mcc_env->user_lid, dummy, hdl, 0, 0);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Use of characteristic value attribute is busy
                    p_media_info->char_busy_bf |= CO_BIT(char_type);
                }
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_mcc_set_cfg(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                         uint8_t enable)
{
    // Pointer to Media information structure
    acc_mcc_media_t* p_media_info;
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info;
    // Status
    uint16_t status = acc_mcc_get_con_env(con_lid, media_lid, &p_con_info, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (char_type < ACC_MC_NTF_CHAR_TYPE_MAX)
        {
            // Handle
            uint16_t hdl;

            // Get attribute handle to be written
            status = acc_mcc_get_desc_hdl(p_media_info, char_type, &hdl);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Dummy value
                uint16_t dummy = 0;
                // Client configuration
                uint16_t cli_cfg = co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND);

                // Set dummy value
                SETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID, media_lid);
                SETF(dummy, ACC_MCC_GATT_DUMMY_TYPE, char_type);
                SETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE, GAF_CODE_IDX(ACC_MCC_SET_CFG));

                // Inform GATT that an attribute needs to be written
                status = prf_gatt_write(p_con_info->con_lid, p_mcc_env->user_lid, dummy, GATT_WRITE,
                                        hdl, sizeof(uint16_t), (uint8_t *)&cli_cfg);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Use of descriptor attribute is busy
                    p_media_info->desc_busy_bf |= CO_BIT(char_type);

                    if (char_type == ACC_MC_CHAR_TYPE_MEDIA_CP)
                    {
                        // Keep in mind if sending of notifications is being enabled or disabled
                        SETB(p_media_info->status_bf,
                             ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF_ENABLING, enable);
                    }
                    #if (GAF_ACC_OTC)
                    else if (char_type == ACC_MC_CHAR_TYPE_SEARCH_CP)
                    {
                        // Keep in mind if sending of notifications is being enabled or disabled
                        SETB(p_media_info->status_bf,
                             ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF_ENABLING, enable);
                    }
                    #endif //(GAF_ACC_OTC)
                }
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_mcc_get_cfg(uint8_t con_lid, uint8_t media_lid, uint8_t char_type)
{
    // Pointer to Media information structure
    acc_mcc_media_t* p_media_info;
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info;
    // Status
    uint16_t status = acc_mcc_get_con_env(con_lid, media_lid, &p_con_info, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (char_type < ACC_MC_NTF_CHAR_TYPE_MAX)
        {
            // Handle
            uint16_t hdl;

            // Get attribute handle to be written
            status = acc_mcc_get_desc_hdl(p_media_info, char_type, &hdl);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Dummy value
                uint16_t dummy = 0;

                // Set dummy value
                SETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID, media_lid);
                SETF(dummy, ACC_MCC_GATT_DUMMY_TYPE, char_type);
                SETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE, GAF_CODE_IDX(ACC_MCC_GET_CFG));

                // Inform GATT that an attribute needs to be read
                status = gatt_cli_read(con_lid, p_mcc_env->user_lid, dummy, hdl, 0, 0);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Use of descriptor attribute is busy
                    p_media_info->desc_busy_bf |= CO_BIT(char_type);
                }
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_mcc_set(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                     uint8_t reliable, uint32_t val)
{
    // Pointer to Media information structure
    acc_mcc_media_t* p_media_info;
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info;
    // Status
    uint16_t status = acc_mcc_get_con_env(con_lid, media_lid, &p_con_info, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type == ACC_MC_CHAR_TYPE_TRACK_POSITION)
                || (char_type == ACC_MC_CHAR_TYPE_PLAYBACK_SPEED)
                || ((char_type == ACC_MC_CHAR_TYPE_PLAYING_ORDER)
                        && (val >= ACC_MC_PLAY_ORDER_MIN)
                        && (val < ACC_MC_PLAY_ORDER_MAX)))
        {
            // Handle
            uint16_t hdl;

            // Get attribute handle to be written
            status = acc_mcc_get_char_hdl(p_media_info, char_type, &hdl);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Dummy value
                uint16_t dummy = 0;
                // Size
                uint16_t size;

                // Set dummy value
                SETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID, media_lid);
                SETF(dummy, ACC_MCC_GATT_DUMMY_TYPE, char_type);
                SETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE, GAF_CODE_IDX(ACC_MCC_SET));

                if (char_type == ACC_MC_CHAR_TYPE_TRACK_POSITION)
                {
                    size = sizeof(uint32_t);
                    val = co_htobl(val);
                }
                else
                {
                    size = sizeof(uint8_t);
                }

                // Inform GATT that an attribute needs to be written
                status = prf_gatt_write(p_con_info->con_lid, p_mcc_env->user_lid, dummy,
                                        (reliable) ? GATT_WRITE : GATT_WRITE_NO_RESP,
                                        hdl, size, (uint8_t*)&val);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Use of characteristic attribute is busy
                    p_media_info->char_busy_bf |= CO_BIT(char_type);
                }
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

#if (GAF_ACC_OTC)
uint16_t acc_mcc_set_object_id(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                               uint8_t reliable, acc_mc_object_id_t* p_obj_id)
{
    // Pointer to Media information structure
    acc_mcc_media_t* p_media_info;
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info;
    // Status
    uint16_t status = acc_mcc_get_con_env(con_lid, media_lid, &p_con_info, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type >= ACC_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID)
               && (char_type <= ACC_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID)
               && (p_obj_id != NULL))
        {
            // Handle
            uint16_t hdl;

            // Get attribute handle to be written
            status = acc_mcc_get_char_hdl(p_media_info, char_type, &hdl);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Dummy value
                uint16_t dummy = 0;

                // Set dummy value
                SETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID, media_lid);
                SETF(dummy, ACC_MCC_GATT_DUMMY_TYPE, char_type);
                SETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE, GAF_CODE_IDX(ACC_MCC_SET_OBJECT_ID));

                // Inform GATT that an attribute needs to be written
                status = prf_gatt_write(p_con_info->con_lid, p_mcc_env->user_lid, dummy,
                                        (reliable) ? GATT_WRITE : GATT_WRITE_NO_RESP,
                                        hdl, sizeof(acc_mc_object_id_t), &p_obj_id->obj_id[0]);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Use of characteristic attribute is busy
                    p_media_info->char_busy_bf |= CO_BIT(char_type);
                }
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}
#endif //(GAF_ACC_OTC)

uint16_t acc_mcc_control(uint8_t con_lid, uint8_t media_lid, uint8_t opcode,
                         uint8_t reliable, uint32_t val)
{
    // Pointer to Media information structure
    acc_mcc_media_t* p_media_info;
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info;
    // Status
    uint16_t status = acc_mcc_get_con_env(con_lid, media_lid, &p_con_info, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (((opcode >= ACC_MC_OPCODE_PLAY)
                    && (opcode <= ACC_MC_OPCODE_STOP))
                || (opcode == ACC_MC_OPCODE_MOVE_RELATIVE)
                || ((opcode >= ACC_MC_OPCODE_PREV_SEG)
                        && (opcode <= ACC_MC_OPCODE_GOTO_SEG))
                || ((opcode >= ACC_MC_OPCODE_PREV_TRACK)
                                        && (opcode <= ACC_MC_OPCODE_GOTO_TRACK))
                || ((opcode >= ACC_MC_OPCODE_PREV_GROUP)
                                        && (opcode <= ACC_MC_OPCODE_GOTO_GROUP)))
        {
            // Handle
            uint16_t hdl;

            // Get attribute handle to be written
            status = acc_mcc_get_char_hdl(p_media_info, ACC_MC_CHAR_TYPE_MEDIA_CP, &hdl);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Check that sending of notification is not being enabled or disabled
                if ((p_media_info->desc_busy_bf & CO_BIT(ACC_MC_CHAR_TYPE_MEDIA_CP)) == 0)
                {
                    // Buffer
                    uint8_t buf[ACC_MC_CP_POS_WR_LEN_MAX];
                    // Size
                    uint16_t size;
                    // Dummy value
                    uint16_t dummy = 0;

                    // Fill the buffer
                    buf[ACC_MC_CP_POS_WR_OPCODE_POS] = opcode;

                    if ((opcode == ACC_MC_OPCODE_MOVE_RELATIVE)
                            || (opcode == ACC_MC_OPCODE_GOTO_SEG)
                            || (opcode == ACC_MC_OPCODE_GOTO_TRACK)
                            || (opcode == ACC_MC_OPCODE_GOTO_GROUP))
                    {
                        size = ACC_MC_CP_POS_WR_LEN_MAX;
                        co_write32p(&buf[ACC_MC_CP_POS_WR_PARAM_POS], co_htobl(val));
                    }
                    else
                    {
                        size = ACC_MC_CP_POS_WR_LEN_MIN;
                    }

                    // Set dummy value
                    SETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID, media_lid);
                    SETF(dummy, ACC_MCC_GATT_DUMMY_TYPE, ACC_MC_CHAR_TYPE_MEDIA_CP);
                    SETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE, GAF_CODE_IDX(ACC_MCC_CONTROL));

                    // Inform GATT that an attribute needs to be written
                    status = prf_gatt_write(p_con_info->con_lid, p_mcc_env->user_lid, dummy,
                                            (reliable) ? GATT_WRITE : GATT_WRITE_NO_RESP,
                                            hdl, size, &buf[0]);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Keep in mind if notification is expected
                        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_WAIT_MEDIA_CP_NTF,
                             GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_MEDIA_CP_NTF));

                        // Use of characteristic attribute is busy
                        p_media_info->char_busy_bf |= CO_BIT(ACC_MC_CHAR_TYPE_MEDIA_CP);
                        // Use of descriptor attribute is busy
                        p_media_info->desc_busy_bf |= CO_BIT(ACC_MC_CHAR_TYPE_MEDIA_CP);
                        // Keep opcode
                        p_media_info->opcode = opcode;
                    }
                }
                else
                {
                    status = GAF_ERR_BUSY;
                }
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

#if (GAF_ACC_OTC)
uint16_t acc_mcc_search(uint8_t con_lid, uint8_t media_lid, uint8_t reliable,
                        uint8_t param_len, uint8_t* p_param)
{
    // Pointer to Media information structure
    acc_mcc_media_t* p_media_info;
    // Pointer to Connection information structure
    acc_mcc_con_t* p_con_info;
    // Status
    uint16_t status = acc_mcc_get_con_env(con_lid, media_lid, &p_con_info, &p_media_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((param_len >= ACC_MC_SEARCH_CP_LEN_MIN)
                && (param_len <= ACC_MC_SEARCH_CP_LEN_MAX)
                && (p_param != NULL))
        {
            status = acc_mcc_check_search_items(param_len, p_param);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Handle
                uint16_t hdl;

                // Get attribute handle to be written
                status = acc_mcc_get_char_hdl(p_media_info, ACC_MC_CHAR_TYPE_SEARCH_CP, &hdl);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Dummy value
                    uint16_t dummy = 0;

                    // Set dummy value
                    SETF(dummy, ACC_MCC_GATT_DUMMY_MEDIA_LID, media_lid);
                    SETF(dummy, ACC_MCC_GATT_DUMMY_TYPE, ACC_MC_CHAR_TYPE_SEARCH_CP);
                    SETF(dummy, ACC_MCC_GATT_DUMMY_CMD_CODE, GAF_CODE_IDX(ACC_MCC_SEARCH));

                    // Inform GATT that an attribute needs to be written
                    status = prf_gatt_write(p_con_info->con_lid, p_mcc_env->user_lid, dummy,
                                            (reliable) ? GATT_WRITE : GATT_WRITE_NO_RESP,
                                            hdl, param_len, p_param);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Keep in mind if notification is expected
                        SETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_WAIT_SEARCH_CP_NTF,
                             GETB(p_media_info->status_bf, ACC_MCC_MEDIA_STATUS_SEARCH_CP_NTF));

                        // Use of characteristic attribute is busy
                        p_media_info->char_busy_bf |= CO_BIT(ACC_MC_CHAR_TYPE_SEARCH_CP);
                    }
                }
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}
#endif //(GAF_ACC_OTC)

#endif //(GAF_ACC_MCC)

/// @} ACC_MCC
