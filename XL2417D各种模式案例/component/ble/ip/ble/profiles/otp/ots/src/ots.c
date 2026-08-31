/**
 ****************************************************************************************
 *
 * @file ots.c
 *
 * @brief OTS Object Transfer Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup OTS Object Transfer Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

#if (BLE_OT_SERVER)

#include "ots.h"                // OTS Definitions
#include "gatt.h"               // GATT Definitions
#include "prf_utils.h"          // Profile Utilities Definitions
#include "ke_mem.h"             // Kernel Memory Definitions
#include "co_list.h"            // Common List Definitions
#include "co_time.h"            // Common Timer Definitions
#include "co_endian.h"          // Common Endiannes Definitions
#include <string.h>             // String Library

#include "ots_msg.h"            // Kernel Message API Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Mask for Client Configuration bit field value
#define OTS_CLI_CFG_BF_MASK          (OTS_CLI_CFG_OACP_BIT        \
                                       | OTS_CLI_CFG_OLCP_BIT     \
                                       | OTS_CLI_CFG_CHANGED_BIT)

/// Maximum number of object supported on Server device
#define OTS_OBJECT_MAX_NB            (5)

/// Invalid Object local index
#define OTS_OBJECT_INVALID_LID       (0xFF)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Index of attributes for Object Transfer Service
enum ots_att
{
    /// Object Transfer Service Declaration
    OTS_ATT_SVC,

    /// OTS Feature Characteristic Declaration
    OTS_ATT_FEATURE_CHAR,
    /// OTS Feature Characteristic Value
    OTS_ATT_FEATURE_VAL,

    /// Object Name Characteristic Declaration
    OTS_ATT_NAME_CHAR,
    /// Size Characteristic Value
    OTS_ATT_NAME_VAL,

    /// Object Type Characteristic Declaration
    OTS_ATT_TYPE_CHAR,
    /// Object Type Characteristic Value
    OTS_ATT_TYPE_VAL,

    /// Object Size Characteristic Declaration
    OTS_ATT_SIZE_CHAR,
    /// Object Size Characteristic Value
    OTS_ATT_SIZE_VAL,

    /// Object Properties Characteristic Declaration
    OTS_ATT_PROPERTIES_CHAR,
    /// Object Properties Characteristic Value
    OTS_ATT_PROPERTIES_VAL,

    /// Object Action Control Point Characteristic Declaration
    OTS_ATT_OACP_CHAR,
    /// Object Action Control Point Characteristic Value
    OTS_ATT_OACP_VAL,
    /// Object Action Control Point Client Characteristic Configuration Descriptor
    OTS_ATT_OACP_CFG,

    /// Minimum number of attributes in the service
    OTS_ATT_MIN_NB,

    /// Object First-Created Characteristic Declaration
    OTS_ATT_FIRST_CREATED_CHAR = OTS_ATT_MIN_NB,
    /// Object First-Created Characteristic Value
    OTS_ATT_FIRST_CREATED_VAL,

    /// Object Last-Modified Characteristic Declaration
    OTS_ATT_LAST_MODIFIED_CHAR,
    /// Object Last-Modified Characteristic Value
    OTS_ATT_LAST_MODIFIED_VAL,

    /// Object ID Characteristic Declaration
    OTS_ATT_ID_CHAR,
    /// Object ID Characteristic Value
    OTS_ATT_ID_VAL,

    /// Object List Control Point Characteristic Declaration
    OTS_ATT_OLCP_CHAR,
    /// Object List Control Point Characteristic Value
    OTS_ATT_OLCP_VAL,
    /// Object List Control Point Client Characteristic Configuration Descriptor
    OTS_ATT_OLCP_CFG,

    /// Object List Filter Characteristic Declaration - First instance
    OTS_ATT_LIST_FILTER_CHAR0,
    /// Object List Filter Characteristic Value - First instance
    OTS_ATT_LIST_FILTER_VAL0,
    /// Object List Filter Characteristic Declaration - Second instance
    OTS_ATT_LIST_FILTER_CHAR1,
    /// Object List Filter Characteristic Value - Second instance
    OTS_ATT_LIST_FILTER_VAL1,
    /// Object List Filter Characteristic Declaration - Third instance
    OTS_ATT_LIST_FILTER_CHAR2,
    /// Object List Filter Characteristic Value - Third instance
    OTS_ATT_LIST_FILTER_VAL2,

    /// Object Changed Characteristic Declaration
    OTS_ATT_CHANGED_CHAR,
    /// Object Changed Characteristic Value
    OTS_ATT_CHANGED_VAL,
    /// Object Changed Characteristic Configuration Descriptor
    OTS_ATT_CHANGED_CFG,

    OTS_ATT_MAX_NB,
};

/// Object Transfer status bit field meaning
enum ots_transfer_status_bf
{
    /// Indicate if Object Transfer Service is used or not
    OTS_TRANSFER_STATUS_ADDED_POS = 0,
    OTS_TRANSFER_STATUS_ADDED_BIT = CO_BIT(OTS_TRANSFER_STATUS_ADDED_POS),

    /// Indicate if an indication is being sent
    OTS_TRANSFER_STATUS_SENDING_IND_POS = 1,
    OTS_TRANSFER_STATUS_SENDING_IND_BIT = CO_BIT(OTS_TRANSFER_STATUS_SENDING_IND_POS),
};

/// Object status bit field meaning
enum ots_object_status_bf
{
    /// Indicate if Object is added (==1) or not
    OTS_OBJECT_STATUS_ADDED_POS = 0,
    OTS_OBJECT_STATUS_ADDED_BIT = CO_BIT(OTS_OBJECT_STATUS_ADDED_POS),

    /// Indicate if UUID is 128 bit (==1) or 16 bit
    OTS_OBJECT_STATUS_TYPE_POS = 1,
    OTS_OBJECT_STATUS_TYPE_BIT = CO_BIT(OTS_OBJECT_STATUS_TYPE_POS),
};

/// Dummy value provided to GATT for sending of indications
enum ots_gatt_dummy
{
    /// Transfer local index
    OTS_GATT_DUMMY_TRANSFER_LID_LSB = 0,
    OTS_GATT_DUMMY_TRANSFER_LID_MASK = 0x00FF,
};

/// Dummy value provided to L2CAP for a procedure
enum ots_l2cap_dummy
{
    /// Transfer local index
    OTS_L2CAP_DUMMY_TRANSFER_LID_LSB = 0,
    OTS_L2CAP_DUMMY_TRANSFER_LID_MASK = 0x00FF,
};

/// Content of OTS token
enum ots_token_bf
{
    /// GATT procedure token
    OTS_TOKEN_GATT_TOKEN_MASK = 0x0000FFFF,
    OTS_TOKEN_GATT_TOKEN_LSB  = 0,
    /// First part of name filter
    OTS_TOKEN_FIRST_PART_MASK = 0x00FF0000,
    OTS_TOKEN_FIRST_PART_LSB  = 16,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure
typedef struct ots_buf_metadata
{
    /// Transfer local index
    uint8_t transfer_lid;
    /// Indication-capable characteristic type (@see enum otp_ind_char_type)
    uint8_t ind_char_type;
    /// Characteristic type (@see enum otp_char_type)
    uint8_t char_type;
    /// Indication policy
    uint8_t ind_policy;
    /// Connection local index
    uint8_t con_lid;
} ots_buf_metadata_t;

/// Object Metadata structure
typedef struct ots_object
{
    /// Object ID
    ot_object_id_t object_id;
    /// Current Size field represents the actual number of octets of the object
    uint32_t current_size;
    /// Allocated Size field represents the number of octets allocated for the object
    uint32_t allocated_size;
    /// First-Created time
    prf_date_time_t first_created_time;
    /// Last-Modified time
    prf_date_time_t last_modified_time;
    /// Object Properties field (@see enum otp_prop_bf)
    uint32_t properties;
    /// Status bit field (@see enum ots_object_status_bf)
    uint8_t status_bf;
    /// UUID
    union
    {
        /// 16-bit UUID
        uint16_t uuid;
        /// 128-bit UUID
        uint8_t long_uuid[GATT_UUID_128_LEN];
    } uuid;
    /// Number of clients who are using this object
    uint8_t nb_clients;
} ots_object_t;

/// Object Transfer information structure
typedef struct ots_transfer
{
    /// Indication queue
    co_list_t ind_queue;
    /// Start handle
    uint16_t shdl;
    /// End handle
    uint16_t ehdl;
    /// Offset of characteristic value in the service
    uint8_t offset[OTP_CHAR_TYPE_MAX];
    /// Transfer local index
    uint8_t transfer_lid;
    /// Status bit field (@see enum ots_transfer_status_bf)
    uint8_t status_bf;
    /// Configuration bit field (@see enum ots_add_cfg_bf)
    uint16_t cfg_bf;
    /// Object Action Control Point features (@see enum otp_oacp_feat_bf)
    uint32_t oacp_features;
    /// Object List Control Point features (@see enum otp_olcp_feat_bf)
    uint32_t olcp_features;
    /// Client configuration for each connection (@see enum ots_cli_cfg_bf)
    uint8_t cli_cfg_bf[BLE_CONNECTION_MAX];
    /// Current object local index exposed to a specific Client device
    uint8_t object_lids[BLE_CONNECTION_MAX];
} ots_transfer_t;

/// Object Transfer Service Object Action Control Point related information
typedef struct ots_oacp_info
{
    /// Object Action Control Point opcode
    uint8_t opcode;
    /// Object Action Control Point Read/Write data length
    uint16_t length;
    /// Object Action Control Point Read/Write timer
    co_time_timer_t timer;
} ots_oacp_info_t;

/// Object Transfer Service Server role environment structure
typedef struct ots_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const ots_cb_t* p_cb;
    /// GATT User local index
    uint8_t user_lid;
    /// Maximum number of current objects in the list
    uint8_t nb_objects_max;
    /// Number of current exposed objects
    uint8_t nb_curr_objects;
    /// Number of objects define by upper layer
    uint8_t nb_tot_objects;
    /// Pointer to Current Object metadata list
    ots_object_t *p_objects;
    /// Channel identifier of COC channel for each connecion
    uint8_t chan_lid[BLE_CONNECTION_MAX];
    /// List of received Object content buffer for each connection
    co_list_t rx_buf_queue[BLE_CONNECTION_MAX];
    /// Object Action Control Point information for each connection
    ots_oacp_info_t oacp_info[BLE_CONNECTION_MAX];
    /// Number of instances of the Object Transfer Service
    uint8_t nb_transfers;
    /// Object Transfer information
    ots_transfer_t transfer_info[__ARRAY_EMPTY];
} ots_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Object Transfer Service description
__STATIC const gatt_att16_desc_t ots_att[OTS_ATT_MAX_NB] =
{
    /// Object Transfer Service Declaration
    [OTS_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// OTS Feature Characteristic Declaration
    [OTS_ATT_FEATURE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), OPT(NO_OFFSET)},
    /// OTS Feature Characteristic Value
    [OTS_ATT_FEATURE_VAL] = {GATT_CHAR_OTS_FEATURE, PROP(RD), OPT(NO_OFFSET)},

    /// Object Name Characteristic Declaration
    [OTS_ATT_NAME_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object Name Characteristic Value
    [OTS_ATT_NAME_VAL] = {GATT_CHAR_OTS_OBJECT_NAME, PROP(RD), OTP_NAME_LEN_MAX},

    /// Object Type Characteristic Declaration
    [OTS_ATT_TYPE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object Type Characteristic Value
    [OTS_ATT_TYPE_VAL] = {GATT_CHAR_OTS_OBJECT_TYPE, PROP(RD), OPT(NO_OFFSET)},

    /// Object Size Characteristic Declaration
    [OTS_ATT_SIZE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object Size Characteristic Value
    [OTS_ATT_SIZE_VAL] = {GATT_CHAR_OTS_OBJECT_SIZE, PROP(RD), OPT(NO_OFFSET)},

    /// Object Properties Characteristic Declaration
    [OTS_ATT_PROPERTIES_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object Properties Characteristic Value
    [OTS_ATT_PROPERTIES_VAL] = {GATT_CHAR_OTS_OBJECT_PROPERTIES, PROP(RD), OPT(NO_OFFSET) | OTP_PROPERTIES_LEN},

    /// Object Action Control Point Characteristic Declaration
    [OTS_ATT_OACP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object Action Control Point Characteristic Value
    [OTS_ATT_OACP_VAL] = {GATT_CHAR_OTS_OACP, PROP(WR) | PROP(I), OPT(NO_OFFSET) | OTP_OACP_LEN},
    /// Object Action Control Point Characteristic Client Characteristic Configuration Descriptor
    [OTS_ATT_OACP_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET)},

    /// Object First-Created Characteristic Declaration
    [OTS_ATT_FIRST_CREATED_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object First-Created Characteristic Value
    [OTS_ATT_FIRST_CREATED_VAL] = {GATT_CHAR_OTS_OBJECT_FIRST_CRAETED, PROP(RD), OPT(NO_OFFSET) | OTP_TIME_LEN},

    /// Object Last-Modified Characteristic Declaration
    [OTS_ATT_LAST_MODIFIED_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object Last-Modified Characteristic Value
    [OTS_ATT_LAST_MODIFIED_VAL] = {GATT_CHAR_OTS_OBJECT_LAST_MODIFIED, PROP(RD), OPT(NO_OFFSET) | OTP_TIME_LEN},

    /// Object ID Characteristic Declaration
    [OTS_ATT_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object ID Characteristic Value
    [OTS_ATT_ID_VAL] = {GATT_CHAR_OTS_OBJECT_ID, PROP(RD), OPT(NO_OFFSET)},

    /// Object List Control Point Characteristic Declaration
    [OTS_ATT_OLCP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object List Control Point Characteristic Value
    [OTS_ATT_OLCP_VAL] = {GATT_CHAR_OTS_OLCP, PROP(WR) | PROP(I), OPT(NO_OFFSET) | OTP_OLCP_LEN},
    /// Object List Control Point Characteristic Client Characteristic Configuration Descriptor
    [OTS_ATT_OLCP_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET)},

    /// Object List Filter Characteristic Declaration - First instance
    [OTS_ATT_LIST_FILTER_CHAR0] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object List Filter Characteristic Value - First instance
    [OTS_ATT_LIST_FILTER_VAL0] = {GATT_CHAR_OTS_OBJECT_LIST_FILTER, PROP(RD) | PROP(WR), (OTP_NAME_LEN_MAX + OTP_FILTER_LEN_VALUE)},
    /// Object List Filter Characteristic Declaration - Second instance
    [OTS_ATT_LIST_FILTER_CHAR1] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object List Filter Characteristic Value - Second instance
    [OTS_ATT_LIST_FILTER_VAL1] = {GATT_CHAR_OTS_OBJECT_LIST_FILTER, PROP(RD) | PROP(WR), (OTP_NAME_LEN_MAX + OTP_FILTER_LEN_VALUE)},
    /// Object List Filter Characteristic Declaration - Third instance
    [OTS_ATT_LIST_FILTER_CHAR2] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object List Filter Characteristic Value - Third instance
    [OTS_ATT_LIST_FILTER_VAL2] = {GATT_CHAR_OTS_OBJECT_LIST_FILTER, PROP(RD) | PROP(WR), (OTP_NAME_LEN_MAX + OTP_FILTER_LEN_VALUE)},

    /// Object Changed Characteristic Declaration
    [OTS_ATT_CHANGED_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Object Changed Characteristic Value
    [OTS_ATT_CHANGED_VAL] = {GATT_CHAR_OTS_OBJECT_CHANGED, PROP(I), OPT(NO_OFFSET)},
    /// Object Changed Characteristic Client Characteristic Configuration Descriptor
    [OTS_ATT_CHANGED_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET)},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Release the SDU reception queue for an Object Transfer Channel
 *
 * @param[in] con_lid          Connection local index
 * @param[in] p_ots_env        Pointer to Object Transfer Service Server role environment
 ****************************************************************************************
 */
__STATIC void ots_coc_release_rx_queue(uint8_t con_lid, ots_env_t* p_ots_env)
{
    // Get the first buffer in the reception queue
    co_buf_t* p_buf = (co_buf_t*)co_list_pick(&(p_ots_env->rx_buf_queue[con_lid]));

    while (p_buf != NULL)
    {
        // Pointer to Buffer Metadata structure
        ots_buf_metadata_t* p_metadata = (ots_buf_metadata_t*)co_buf_metadata(p_buf);

        if (p_metadata->con_lid == con_lid)
        {
            // Remove SDU from the reception queue
            co_list_extract(&(p_ots_env->rx_buf_queue[con_lid]), &(p_buf->hdr));
            // Release SDU buffer
            co_buf_release(p_buf);
        }

        // Check the next SDU
        p_buf = (co_buf_t*)p_buf->hdr.next;
    }
}

/**
 ****************************************************************************************
 * @brief Do a clean-up for the COC channel information
 *
 * @param[in] con_lid               Connection local index
 * @param[in] p_ots_env             Pointer to Object Transfer Service Server role environment
 ****************************************************************************************
 */
__STATIC void ots_chan_info_cleanup(uint8_t con_lid, ots_env_t* p_ots_env)
{
    // Channel local index
    uint8_t chan_lid = p_ots_env->chan_lid[con_lid];

    // Force termination of established COC channels
    if (chan_lid != L2CAP_INVALID_CHAN_LID)
    {
        l2cap_coc_terminate(con_lid, 0, chan_lid);
    }

    // Release SDU buffer in the reception queue
    ots_coc_release_rx_queue(con_lid, p_ots_env);
}

/**
 ****************************************************************************************
 * @brief Do a clean-up for the Object Action Control Point information
 *
 * @param[in] con_lid               Connection local index
 * @param[in] p_ots_env             Pointer to Object Transfer Service Server role environment
 ****************************************************************************************
 */
__STATIC void ots_oacp_info_cleanup(uint8_t con_lid, ots_env_t* p_ots_env)
{
    // Clean-up of timer
    co_time_timer_stop(&(p_ots_env->oacp_info[con_lid].timer));
    p_ots_env->oacp_info[con_lid].length = 0;
    p_ots_env->oacp_info[con_lid].opcode = 0;
}

/**
 ****************************************************************************************
 * @brief Function to called once timer expires
 *
 * @param[in] con_lid Connection local index
 ****************************************************************************************
 */
__STATIC void ots_oacp_timer_handler(uint32_t con_lid)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    if (p_ots_env != NULL)
    {
        ots_chan_info_cleanup(con_lid, p_ots_env);
    }
}

/**
 ****************************************************************************************
 * @brief Add an instance of the Object Transfer service in the database
 *
 * @param[in] p_transfer_info        Pointer to Object Transfer information structure
 * @param[in] nb_att_rsvd            Number of attributes reserved for the service
 * @param[out] p_start_handle        Pointer at which start handle is returned
 * @param[out] p_end_handle          Pointer at which end handle is returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_transfer_add(ots_transfer_t* p_transfer_info, uint8_t nb_att_rsvd,
                                   uint16_t* p_start_handle, uint16_t* p_end_handle)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
    // Status
    uint16_t status;
    // Number of attributes in the service
    uint8_t nb_atts = OTS_ATT_MIN_NB;
    // List of attribute information
    gatt_att16_desc_t att[OTS_ATT_MAX_NB];

    // Copy information about attributes for mandatory characteristics
    memcpy(&att[OTS_ATT_SVC], &ots_att[OTS_ATT_SVC],
           OTS_ATT_MIN_NB * sizeof(gatt_att16_desc_t));

    // Keep offset of Object Feature characteristic value
    p_transfer_info->offset[OTP_CHAR_TYPE_FEATURE] = OTS_ATT_FEATURE_VAL;
    // Keep offset of Object Name characteristic value
    p_transfer_info->offset[OTP_CHAR_TYPE_NAME] = OTS_ATT_NAME_VAL;

    // Check if Write of Object Name characteristic is supported
    if (GETB(p_transfer_info->oacp_features, OTP_OACP_FEAT_CREATE_SUPP)
            || GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_NAME_WRITE))
    {
        att[OTS_ATT_NAME_VAL].info |= PROP(WR);
    }

    // Keep offset of Object Type characteristic value
    p_transfer_info->offset[OTP_CHAR_TYPE_TYPE] = OTS_ATT_TYPE_VAL;
    // Keep offset of Object Size characteristic value
    p_transfer_info->offset[OTP_CHAR_TYPE_SIZE] = OTS_ATT_SIZE_VAL;

    // Keep offset of Object Properties characteristic value
    p_transfer_info->offset[OTP_CHAR_TYPE_PROPERTIES] = OTS_ATT_PROPERTIES_VAL;

    // Check if Write of Object Properties characteristic is supported
    if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_PROPERTIES_WRITE))
    {
        att[OTS_ATT_PROPERTIES_VAL].info |= PROP(WR);
    }

    // Keep offset of Object Action Control Point characteristic value
    p_transfer_info->offset[OTP_CHAR_TYPE_OACP] = OTS_ATT_OACP_VAL;

    // Check if Object First-Created characteristic is supported
    if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_FIRST_CREATED))
    {
        // Keep offset of Object First-Created characteristic value
        p_transfer_info->offset[OTP_CHAR_TYPE_FIRST_CREATED] = nb_atts + 1;

        // Add attributes for the Object First-Created characteristic
        memcpy(&att[nb_atts], &ots_att[OTS_ATT_FIRST_CREATED_CHAR], 2 * sizeof(gatt_att16_desc_t));

        // Check if Write of Object First-Created characteristic is supported
        if (GETB(p_transfer_info->oacp_features, OTP_OACP_FEAT_CREATE_SUPP)
                || GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_FIRST_CREATED_WRITE))
        {
            att[nb_atts + 1].info |= PROP(WR);
        }

        nb_atts += 2;
    }

    // Check if Object Last-Modified characteristic is supported
    if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LAST_MODIFIED))
    {
        // Keep offset of Object Last-Modified characteristic value
        p_transfer_info->offset[OTP_CHAR_TYPE_LAST_MODIFIED] = nb_atts + 1;

        // Add attributes for the Object Last-Modified characteristic
        memcpy(&att[nb_atts], &ots_att[OTS_ATT_LAST_MODIFIED_CHAR], 2 * sizeof(gatt_att16_desc_t));

        // Check if Write of Object Last-Modified characteristic is supported
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_ACCESS_CLOCK))
        {
            att[nb_atts + 1].info |= PROP(WR);
        }

        nb_atts += 2;
    }

    // Check if Server supports more than one object (thus Object ID is mandatory)
    if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_MORE_OBJECTS))
    {
        // Keep offset of Object ID characteristic value
        p_transfer_info->offset[OTP_CHAR_TYPE_ID] = nb_atts + 1;

        // Add attributes for the Object ID characteristic
        memcpy(&att[nb_atts], &ots_att[OTS_ATT_ID_CHAR], 2 * sizeof(gatt_att16_desc_t));
        nb_atts += 2;
    }

    // Check if Server supports more than one object (thus Object List Control Point is mandatory)
    if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_MORE_OBJECTS))
    {
        // Keep offset of Object List Control Point characteristic value
        p_transfer_info->offset[OTP_CHAR_TYPE_OLCP] = nb_atts + 1;

        // Add attributes for the Object List Control Point characteristic
        memcpy(&att[nb_atts], &ots_att[OTS_ATT_OLCP_CHAR], 3 * sizeof(gatt_att16_desc_t));
        nb_atts += 3;

        // Check if Object List Filter characteristic is supported
        if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LIST_FILTER))
        {
            // Keep offset of Object List Filter characteristic value - First instance
            p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER0] = nb_atts + 1;
            // Add attributes for the Object List Filter characteristic - First instance
            memcpy(&att[nb_atts], &ots_att[OTS_ATT_LIST_FILTER_CHAR0], 2 * sizeof(gatt_att16_desc_t));
            nb_atts += 2;

            // Keep offset of Object List Filter characteristic value - Second instance
            p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER1] = nb_atts + 1;
            // Add attributes for the Object List Filter characteristic - Second instance
            memcpy(&att[nb_atts], &ots_att[OTS_ATT_LIST_FILTER_CHAR1], 2 * sizeof(gatt_att16_desc_t));
            nb_atts += 2;

            // Keep offset of Object List Filter characteristic value - Third instance
            p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER2] = nb_atts + 1;
            // Add attributes for the Object List Filter characteristic - Third instance
            memcpy(&att[nb_atts], &ots_att[OTS_ATT_LIST_FILTER_CHAR2], 2 * sizeof(gatt_att16_desc_t));
            nb_atts += 2;
        }
    }

    // Check if Object Changed characteristic is supported
    if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_CHANGED))
    {
        // Keep offset of Object Changed characteristic value
        p_transfer_info->offset[OTP_CHAR_TYPE_CHANGED] = nb_atts + 1;

        // Add attributes for the Object Changed characteristic
        memcpy(&att[nb_atts], &ots_att[OTS_ATT_CHANGED_CHAR], 3 * sizeof(gatt_att16_desc_t));
        nb_atts += 3;
    }

    // Add the service in the database
    status = gatt_db_svc16_add(p_ots_env->user_lid, SVC_SEC_LVL(NO_AUTH), GATT_SVC_OBJECT_TRANSFER,
                               nb_atts, NULL, &att[0], co_max(nb_atts, nb_att_rsvd),
                               &p_transfer_info->shdl);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Compute service end handle
        p_transfer_info->ehdl = p_transfer_info->shdl + nb_atts;

        // Service added
        SETB(p_transfer_info->status_bf, OTS_TRANSFER_STATUS_ADDED, 1);

        // Get start handle to return
        *p_start_handle = p_transfer_info->shdl;
        // Get end handle to return
        *p_end_handle = p_transfer_info->ehdl;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Seek for a non-already added Object Transfer Service
 *
 * @param[out] p_transfer_lid        Pointer to Object Transfer local index
 *
 * @return Pointer to found available Object Transfer structure, else NULL
 ****************************************************************************************
 */
__STATIC ots_transfer_t* ots_seek_available_transfer(uint8_t* p_transfer_lid)
{
    // Pointer to found Object Transfer information structure
    ots_transfer_t* p_transfer_info_found = NULL;
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
    // Transfer local index
    uint8_t transfer_lid;

    for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
    {
        // Pointer to Object Transfer information structure
        ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        if (!GETB(p_transfer_info->status_bf, OTS_TRANSFER_STATUS_ADDED))
        {
            p_transfer_info_found = p_transfer_info;
            *p_transfer_lid = transfer_lid;

            break;
        }
    }

    return (p_transfer_info_found);
}

/**
 ****************************************************************************************
 * @brief Get information structure for a Object Transfer
 *
 * @param[in] transfer_lid           Transfer local index
 * @param[out] pp_transfer_info      Pointer at which found Transfer information structure
 * will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_get_transfer_info(uint8_t transfer_lid, ots_transfer_t **pp_transfer_info)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
    // Status
    uint16_t status;

    if (p_ots_env != NULL)
    {
        if (transfer_lid < p_ots_env->nb_transfers)
        {
            // Pointer to Transfer information structure
            ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

            if (GETB(p_transfer_info->status_bf, OTS_TRANSFER_STATUS_ADDED))
            {
                *pp_transfer_info = p_transfer_info ;
                status = GAP_ERR_NO_ERROR;
            }
            else
            {
                status = GAP_ERR_COMMAND_DISALLOWED;
            }
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }
    else
    {
        status = GAP_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Get object metadatat structure
 *
 * @param[in] object_lid             Objectlocal index
 * @param[out] pp_object             Pointer at which found object metadata structure
 *                                   will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_get_object(uint8_t object_lid, ots_object_t **pp_object)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Pointer to Environment structure
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        // Pointer to object metadata
        ots_object_t *p_object = NULL;

        // Check if environment variable exists and if Object LID is valid
        if ((p_ots_env == NULL) || (object_lid >= p_ots_env->nb_objects_max))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        p_object = &p_ots_env->p_objects[object_lid];

        // Object should have been added in the list
        if (!GETB(p_object->status_bf, OTS_OBJECT_STATUS_ADDED))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        if (pp_object != NULL)
        {
            // Get pointer to object metadata
            *pp_object = p_object;
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Object Changed characteristic
 *
 * @param[out] pp_buf           Pointer at which address of allocated buffer must be returned
 * @param[in] flags             Flags field (@see enum otp_changed_flags_bf)
 * @param[in] p_object_id       Pointer to Object ID
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_prepare_buf_changed(co_buf_t** pp_buf, uint8_t flags, const ot_object_id_t* p_object_id)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, OTP_CHANGED_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *p_data = flags;
        memcpy(p_data + OTP_CHANGED_POS_ID, &p_object_id->object_id[0], OTP_ID_LEN);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of OTS Feature characteristic
 *
 * @param[out] pp_buf           Pointer at which address of allocated buffer must be returned
 * @param[in] p_transfer_info   Pointer to Transfer information
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_prepare_buf_feature(co_buf_t** pp_buf, ots_transfer_t* p_transfer_info)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, OTP_FEATURE_LEN);;

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        co_write32p(p_data, co_htobl(p_transfer_info->oacp_features));
        co_write32p(p_data + OTP_FEATURE_POS_OLCP, co_htobl(p_transfer_info->olcp_features));
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value depending on characteristic type
 *
 * @param[out] pp_buf           Pointer at which address of allocated buffer must be returned
 * @param[in] object_lid        Object local index
 * @param[in] char_type         Characteristic type (@see enum otp_char_type)
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_prepare_buf(co_buf_t** pp_buf, uint8_t object_lid, uint8_t char_type)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to object metadata
        ots_object_t *p_object = NULL;
        // Maximum data length
        uint8_t data_len_max = GATT_UUID_128_LEN;
        // Pointer to buffer
        co_buf_t *p_buf = NULL;

        // Allocate buffer with maximum length
        status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, 0, data_len_max + GATT_BUFFER_TAIL_LEN);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Get pointer to buffer
        p_buf = *pp_buf;
        // Get pointer to object metadata
        status = ots_get_object(object_lid, &p_object);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        switch(char_type)
        {
            case (OTP_CHAR_TYPE_TYPE):
            {
                // UUID length
                uint8_t uuid_len = (GETB(p_object->status_bf, OTS_OBJECT_STATUS_TYPE)
                                   ? GATT_UUID_128_LEN : GATT_UUID_16_LEN);

                if (status == CO_ERROR_NO_ERROR)
                {
                    // Fill the buffer
                    memcpy(co_buf_tail(p_buf), p_object->uuid.long_uuid, uuid_len);
                    co_buf_tail_reserve(p_buf, uuid_len);
                }
            } break;

            case (OTP_CHAR_TYPE_SIZE):
            {
                if (status == CO_ERROR_NO_ERROR)
                {
                    // Fill the buffer
                    co_write32p(co_buf_tail(p_buf), co_htobl(p_object->current_size));
                    co_buf_tail_reserve(p_buf, OTP_SIZE_LEN_CURRENT);
                    co_write32p(co_buf_tail(p_buf), co_htobl(p_object->allocated_size));
                    co_buf_tail_reserve(p_buf, OTP_SIZE_LEN_ALLOCATED);
                }
            } break;

            case (OTP_CHAR_TYPE_FIRST_CREATED):
            {
                if (status == CO_ERROR_NO_ERROR)
                {
                    // Fill the buffer
                    prf_pack_date_time(p_buf, &p_object->first_created_time);
                }
            } break;

            case (OTP_CHAR_TYPE_LAST_MODIFIED):
            {
                if (status == CO_ERROR_NO_ERROR)
                {
                    // Fill the buffer
                    prf_pack_date_time(p_buf, &p_object->last_modified_time);
                }
            } break;

            case (OTP_CHAR_TYPE_ID):
            {
                if (status == CO_ERROR_NO_ERROR)
                {
                    // Fill the buffer
                    memcpy(co_buf_tail(p_buf), p_object->object_id.object_id, OTP_ID_LEN);
                    co_buf_tail_reserve(p_buf, OTP_ID_LEN);
                }
            } break;

            case (OTP_CHAR_TYPE_PROPERTIES):
            {
                if (status == CO_ERROR_NO_ERROR)
                {
                    // Fill the buffer
                    co_write32p(co_buf_tail(p_buf), co_htobl(p_object->properties));
                    co_buf_tail_reserve(p_buf, OTP_PROPERTIES_LEN);
                }
            } break;

            default:
            {
                status = GAP_ERR_UNEXPECTED;
            } break;
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of a Client Characteristic Configuration
 * descriptor
 *
 * @param[out] pp_buf           Pointer at which address of allocated buffer must be returned
 * @param[in] cli_cfg_bf        Client configuration bit field
 * @param[in] ind_char_type     Indication-capable characteristic type (@see enum otp_ind_char_type)
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_prepare_buf_cfg(co_buf_t** pp_buf, uint8_t cli_cfg_bf, uint8_t ind_char_type)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, PRF_CCC_DESC_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Value
        uint16_t value = ((cli_cfg_bf & CO_BIT(ind_char_type)) != 0)
                                                    ? PRF_CLI_START_IND : PRF_CLI_STOP_NTFIND;

        // Fill the buffer
        co_write16p(p_data, co_htobs(value));
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Object Name characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_cb              Pointer to Object Transfer Server callback functions
 * @param[in] p_transfer_info   Pointer to Object Transfer information
 * @param[in] token             Procedure token that must be returned in confirmation function
 * @param[in] p_buf             Pointer to buffer containing the received data
 ****************************************************************************************
 */
__STATIC void ots_name_written(uint8_t con_lid, const ots_cb_t* p_cb, ots_transfer_t* p_transfer_info,
                               uint16_t token, co_buf_t* p_buf)
{
    // Filter value
    uint8_t name_len = co_buf_data_len(p_buf);

    // Inform upper layers about Object Name setting
    p_cb->cb_set_name(con_lid, p_transfer_info->transfer_lid,
                      p_transfer_info->object_lids[con_lid], token,
                      name_len, (name_len ? co_buf_data(p_buf) : NULL));
}

/**
 ****************************************************************************************
 * @brief Handle write of Object First-Created/Last-Modified characteristic value
 *
 * @param[in] object_lid        Object local index
 * @param[in] char_type         Characteristic type (@see enum otp_char_type)
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_time_written(uint8_t object_lid, uint8_t char_type, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Pointer to object metadata
        ots_object_t *p_object = NULL;

        if (co_buf_data_len(p_buf) != OTP_TIME_LEN)
        {
            status = GATT_ERR_INVALID_ATT_LEN;
            break;
        }

        if ((char_type != OTP_CHAR_TYPE_FIRST_CREATED) && (char_type != OTP_CHAR_TYPE_LAST_MODIFIED))
        {
            status = GAP_ERR_UNEXPECTED;
            break;
        }

        // Get pointer to object metadata
        status = ots_get_object(object_lid, &p_object);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Unpack First-Created time
        if (char_type == OTP_CHAR_TYPE_FIRST_CREATED)
        {
            prf_unpack_date_time(p_buf, &(p_object->first_created_time));
        }
        // Unpack Last-Modified time
        else if (char_type == OTP_CHAR_TYPE_LAST_MODIFIED)
        {
            prf_unpack_date_time(p_buf, &(p_object->last_modified_time));
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Object Properties characteristic value
 *
 * @param[in] object_lid        Object local index
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_properties_written(uint8_t object_lid, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Pointer to Buffer data part
        uint8_t* p_data = NULL;
        // Pointer to object metadata
        ots_object_t *p_object = NULL;
        // Properties to write
        uint32_t properties = 0;

        if (co_buf_data_len(p_buf) != OTP_PROPERTIES_LEN)
        {
            status = GATT_ERR_INVALID_ATT_LEN;
            break;
        }

        // Get pointer to buffer data
        p_data = co_buf_data(p_buf);
        // Get pointer to object metadata
        status = ots_get_object(object_lid, &p_object);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        properties = co_btohl(co_read32p(p_data));

        // Check RFU value
        if (properties & OTP_PROP_RFU_MASK)
        {
            status = OTP_ERR_WRITE_REQUEST_REJECTED;
            break;
        }

        // Unpack Properties
        p_object->properties = properties;
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of a Client Characteristic Configuration descriptor
 *
 * @param[in] p_transfer_info   Pointer to Object Transfer information structure
 * @param[in] con_lid           Connection local index
 * @param[in] ind_char_type     Indication-capable characteristic type
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_cli_cfg_written(ots_transfer_t* p_transfer_info, uint8_t con_lid,
                                      uint8_t ind_char_type, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Get pointer to data
    uint8_t *p_data = co_buf_data(p_buf);
    // Extract the written configuration
    uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));
    // Keep current client configuration
    uint8_t cur_cli_cfg = p_transfer_info->cli_cfg_bf[con_lid];

    if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
    {
        // Disable sending of indications for this connection
        p_transfer_info->cli_cfg_bf[con_lid] &= ~CO_BIT(ind_char_type);
    }
    else if (cli_cfg_val == PRF_CLI_START_IND)
    {
        // Enable sending of indications for this connection
        p_transfer_info->cli_cfg_bf[con_lid] |= CO_BIT(ind_char_type);
    }
    else
    {
        status = ATT_ERR_VALUE_NOT_ALLOWED;
    }

    if ((status == GAP_ERR_NO_ERROR)
            && (cur_cli_cfg != p_transfer_info->cli_cfg_bf[con_lid]))
    {
        // Pointer to Environment structure
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        // Pointer to set of callback for communication with upper layer
        const ots_cb_t* p_cb = p_ots_env->p_cb;

        // Inform upper layers about the new client configuration
        p_cb->cb_bond_data(p_transfer_info->transfer_lid, con_lid, p_transfer_info->cli_cfg_bf[con_lid]);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Object Action Control Point characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_cb              Pointer to Object Transfer Server callback functions
 * @param[in] p_ots_env         Pointer to Object Transfer Service Server role environment structure
 * @param[in] p_transfer_info   Pointer to Object Transfer information
 * @param[in] token             Procedure token that must be returned in confirmation function
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_oacp_written(uint8_t con_lid, const ots_cb_t* p_cb, ots_env_t* p_ots_env,
                                   ots_transfer_t* p_transfer_info, uint16_t token, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Opcode
        uint8_t opcode = 0;
        // OACP features
        uint32_t oacp_feature = p_transfer_info->oacp_features;

        // Check minimum data length
        if (co_buf_data_len(p_buf) < OTP_OACP_LEN_OPCODE)
        {
            status = GATT_ERR_INVALID_ATT_LEN;
            break;
        }

        // Get opcode
        opcode = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, OTP_OACP_LEN_OPCODE);

        switch (opcode)
        {
            case (OTP_OACP_OPCODE_CREATE):
            {
                // Check if Created procedure is supported
                if (GETB(oacp_feature, OTP_OACP_FEAT_CREATE_SUPP))
                {
                    // UUID length
                    uint8_t uuid_len;
                    // Minimum allocated size
                    uint32_t size;

                    // Get size
                    size = co_btohl(co_read32p(co_buf_data(p_buf)));
                    co_buf_head_release(p_buf, OTP_OACP_LEN_SIZE);

                    uuid_len = co_buf_data_len(p_buf);

                    if (uuid_len == GATT_UUID_16_LEN)
                    {
                        // 16-bit UUID
                        uint16_t uuid = co_btohs(co_read16p(co_buf_data(p_buf)));

                        co_buf_head_release(p_buf, GATT_UUID_16_LEN);

                        // Inform upper layers about the create procedure
                        p_cb->cb_object_create(con_lid, p_transfer_info->transfer_lid, token, size,
                                               OTP_UUID_TYPE_16_BIT, &uuid);

                    }
                    else if (uuid_len == GATT_UUID_128_LEN)
                    {
                        // 128-bit UUID
                        uint8_t uuid[GATT_UUID_128_LEN] = {0};

                        memcpy(uuid, co_buf_data(p_buf), GATT_UUID_128_LEN);
                        co_buf_head_release(p_buf, GATT_UUID_128_LEN);

                        // Inform upper layers about the Create procedure
                        p_cb->cb_object_create(con_lid, p_transfer_info->transfer_lid, token, size,
                                               OTP_UUID_TYPE_128_BIT, uuid);
                    }
                    else
                    {
                        status = GATT_ERR_INVALID_ATT_LEN;
                    }

                }
                else
                {
                    status = PRF_ERR_FEATURE_NOT_SUPPORTED;
                }
            } break;

            case (OTP_OACP_OPCODE_EXECUTE):
            {
                // Check if Execute procedure is supported
                if (GETB(oacp_feature, OTP_OACP_FEAT_EXECUTE_SUPP))
                {
                    // Execution parameter length
                    uint8_t param_len = co_buf_data_len(p_buf);
                    uint8_t *p_param = (param_len ? co_buf_data(p_buf) : NULL);

                    // Inform upper layers about the Execute procedure
                    p_cb->cb_object_execute(con_lid, p_transfer_info->transfer_lid,
                                            p_transfer_info->object_lids[con_lid], token,
                                            param_len, p_param);
                }
                else
                {
                    status = PRF_ERR_FEATURE_NOT_SUPPORTED;
                }
            } break;

            case (OTP_OACP_OPCODE_CALCULATE_CHECKSUM):
            case (OTP_OACP_OPCODE_READ):
            case (OTP_OACP_OPCODE_WRITE):
            {
                // Check if corresponding feature supported
                if ( ((opcode == OTP_OACP_OPCODE_CALCULATE_CHECKSUM)
                        && !GETB(oacp_feature, OTP_OACP_FEAT_CALCULATE_CHECKSUM_SUPP))
                        || ((opcode == OTP_OACP_OPCODE_READ) && !GETB(oacp_feature, OTP_OACP_FEAT_READ_SUPP))
                        || ((opcode == OTP_OACP_OPCODE_WRITE) && !GETB(oacp_feature, OTP_OACP_FEAT_WRITE_SUPP)) )
                {
                    status = PRF_ERR_FEATURE_NOT_SUPPORTED;
                }
                else
                {
                    // Offset
                    uint32_t offset;
                    // Length
                    uint32_t length;
                    // Mode
                    uint8_t mode;

                    // Get offset
                    offset = co_btohl(co_read32p(co_buf_data(p_buf)));
                    co_buf_head_release(p_buf, OTP_OACP_LEN_OFFSET);

                    // Get length
                    length = co_btohl(co_read32p(co_buf_data(p_buf)));
                    co_buf_head_release(p_buf, OTP_OACP_LEN_LENGTH);

                    // Store the length
                    p_ots_env->oacp_info[con_lid].length = length;

                    if (opcode == OTP_OACP_OPCODE_WRITE)
                    {
                        // Get mode for Write procedure
                        mode = co_buf_data(p_buf)[0];
                        co_buf_head_release(p_buf, OTP_OACP_LEN_MODE);
                    }
                    else
                    {
                        mode = 0;
                    }

                    // Inform upper layers about the Read/Write/Calculate checksum procedure
                    p_cb->cb_object_manipulate(con_lid, p_transfer_info->transfer_lid,
                                               p_transfer_info->object_lids[con_lid], token, opcode,
                                               offset, length, mode);
                }
            } break;

            case (OTP_OACP_OPCODE_DELETE):
            case (OTP_OACP_OPCODE_ABORT):
            default:
            {
                // Check if corresponding feature supported
                if ( ((opcode == OTP_OACP_OPCODE_DELETE) && !GETB(oacp_feature, OTP_OACP_FEAT_DELETE_SUPP))
                        || ((opcode == OTP_OACP_OPCODE_ABORT) && !GETB(oacp_feature, OTP_OACP_FEAT_ABORT_SUPP)) )
                {
                    status = PRF_ERR_FEATURE_NOT_SUPPORTED;
                }
                else
                {
                    // Inform upper layers about the Delete/Abort checksum procedure
                    p_cb->cb_object_control(con_lid, p_transfer_info->transfer_lid,
                                            p_transfer_info->object_lids[con_lid], token, opcode);
                }
            } break;
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Object List Control Point characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_cb              Pointer to Object Transfer Server callback functions
 * @param[in] p_transfer_info   Pointer to Object Transfer information
 * @param[in] token             Procedure token that must be returned in confirmation function
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_olcp_written(uint8_t con_lid, const ots_cb_t* p_cb, ots_transfer_t* p_transfer_info,
                                   uint16_t token, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Opcode
        uint8_t opcode = 0;
        // OACP features
        uint32_t olcp_feature = p_transfer_info->olcp_features;

        // Check minimum data length
        if (co_buf_data_len(p_buf) < OTP_OLCP_LEN_OPCODE)
        {
            status = GATT_ERR_INVALID_ATT_LEN;
            break;
        }

        // Get opcode
        opcode = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, OTP_OLCP_LEN_OPCODE);

        switch (opcode)
        {
            case (OTP_OLCP_OPCODE_ORDER):
            case (OTP_OLCP_OPCODE_REQ_NUM_OBJECTS):
            case (OTP_OLCP_OPCODE_CLEAR_MARKING):
            // Should also inform upper layer if Opcode is not supported
            default:
            {
                // Check if corresponding feature supported
                if ( ((opcode == OTP_OLCP_OPCODE_ORDER)
                        && !GETB(olcp_feature, OTP_OLCP_FEAT_ORDER_SUPP))
                        || ((opcode == OTP_OLCP_OPCODE_REQ_NUM_OBJECTS)
                        && !GETB(olcp_feature, OTP_OLCP_FEAT_REQ_NUM_OBJECTS_SUPP))
                        || ((opcode == OTP_OLCP_OPCODE_CLEAR_MARKING)
                        && !GETB(olcp_feature, OTP_OLCP_FEAT_CLEAR_MARKING_SUPP)))
                {
                    status = PRF_ERR_FEATURE_NOT_SUPPORTED;
                }
                else
                {
                    // List sort order
                    uint8_t order = 0;

                    if (opcode == OTP_OLCP_OPCODE_ORDER)
                    {
                        // Get list sort order
                        order = co_buf_data(p_buf)[0];

                        co_buf_head_release(p_buf, OTP_OLCP_LEN_ORDER);
                    }

                    // Inform upper layers about the OLCP procedure
                    p_cb->cb_list(OTS_LIST_CONTROL, con_lid, p_transfer_info->transfer_lid,
                                  token, opcode, &order);
                }
            } break;

            case (OTP_OLCP_OPCODE_FIRST):
            case (OTP_OLCP_OPCODE_LAST):
            case (OTP_OLCP_OPCODE_PREVIOUS):
            case (OTP_OLCP_OPCODE_NEXT):
            case (OTP_OLCP_OPCODE_GOTO):
            {
                // Check if corresponding feature supported
                if ( ((opcode == OTP_OLCP_OPCODE_GOTO)
                        && !GETB(olcp_feature, OTP_OLCP_FEAT_GOTO_SUPP)) )
                {
                    status = PRF_ERR_FEATURE_NOT_SUPPORTED;
                }
                else
                {
                    // Object ID
                    ot_object_id_t object_id;

                    if (opcode == OTP_OLCP_OPCODE_GOTO)
                    {
                        // Get Object ID
                        memcpy(object_id.object_id, co_buf_data(p_buf), OTP_ID_LEN);
                        co_buf_head_release(p_buf, OTP_ID_LEN);
                    }
                    else
                    {
                        memset(object_id.object_id, 0, OTP_ID_LEN);
                    }

                    // Inform upper layers about the GoTo procedure
                    p_cb->cb_list(OTS_LIST_GOTO, con_lid, p_transfer_info->transfer_lid,
                                  token, opcode, &object_id);
                }
            } break;
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Object List Filter characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_cb              Pointer to Object Transfer Server callback functions
 * @param[in] p_transfer_info   Pointer to Object Transfer information
 * @param[in] filter_lid        Filter local index
 * @param[in] token             Procedure token that must be returned in confirmation function
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_filter_written(uint8_t con_lid, const ots_cb_t* p_cb, ots_transfer_t* p_transfer_info,
                                     uint8_t filter_lid, uint16_t token, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Filter value
        uint8_t filter_val = OTP_INVALID_FILTER_VALUE;

        // Check minimum data length
        if (co_buf_data_len(p_buf) < OTP_FILTER_LEN_VALUE)
        {
            status = GATT_ERR_INVALID_ATT_LEN;
            break;
        }

        // Get filter value
        filter_val = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, OTP_FILTER_LEN_VALUE);

        switch (filter_val)
        {
            case (OTP_FILTER_TYPE_NO_FILTER):
            case (OTP_FILTER_TYPE_MARKED_OBJECTS):
            {
                // Inform upper layers about the No Filter/Marked Objects setting
                p_cb->cb_filter_set(OTS_FILTER_SET, con_lid, p_transfer_info->transfer_lid,
                                    filter_lid, token, filter_val, NULL, NULL);
            } break;

            case (OTP_FILTER_TYPE_CREATED_BETW):
            case (OTP_FILTER_TYPE_MODIFIED_BETW):
            {
                // Left boundary of the timestamp interval
                prf_date_time_t time_start;
                // Right boundary of the timestamp interval
                prf_date_time_t time_end;

                // Get timestamp interval
                prf_unpack_date_time(p_buf, &time_start);
                prf_unpack_date_time(p_buf, &time_end);

                // Inform upper layers about the Created between/Modified between setting
                p_cb->cb_filter_set(OTS_FILTER_SET_TIME, con_lid, p_transfer_info->transfer_lid,
                                    filter_lid, token, filter_val, &time_start, &time_end);
            } break;

            case (OTP_FILTER_TYPE_CURRENT_SIZE_BETW):
            case (OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW):
            {
                // Left boundary of the size interval
                uint32_t size_min;
                // Right boundary of the size interval
                uint32_t size_max;

                // Get size interval
                size_min = co_btohl(co_read32p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, OTP_FILTER_LEN_SIZE);
                size_max = co_btohl(co_read32p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, OTP_FILTER_LEN_SIZE);

                if (size_min > size_max)
                {
                    status = OTP_ERR_WRITE_REQUEST_REJECTED;
                }
                else
                {
                    // Inform upper layers about the Current Size between/Allocated Size between setting
                    p_cb->cb_filter_set(OTS_FILTER_SET_SIZE, con_lid, p_transfer_info->transfer_lid,
                                        filter_lid, token, filter_val, &size_min, &size_max);
                }
            } break;

            case (OTP_FILTER_TYPE_NAME_STARTS_WITH):
            case (OTP_FILTER_TYPE_NAME_ENDS_WITH):
            case (OTP_FILTER_TYPE_NAME_CONTAINS):
            case (OTP_FILTER_TYPE_NAME_IS_EXACTLY):
            {
                // Name length
                uint8_t name_len = co_buf_data_len(p_buf);
                uint8_t *p_name = (name_len ? co_buf_data(p_buf) : NULL);

                // Inform upper layers about the
                // Name Starts With/Name Ends With/Name Contrains/ Name is Exactly setting
                p_cb->cb_filter_set(OTS_FILTER_SET_NAME, con_lid, p_transfer_info->transfer_lid,
                                    filter_lid, token, filter_val, &name_len, p_name);

            } break;

            case (OTP_FILTER_TYPE_OBJECT_TYPE):
            {
                // UUID length
                uint8_t uuid_len = co_buf_data_len(p_buf);

                if (uuid_len == GATT_UUID_16_LEN)
                {
                    // 16-bit
                    uint8_t uuid_type = OTP_UUID_TYPE_16_BIT;
                    uint16_t uuid = co_btohs(co_read16p(co_buf_data(p_buf)));

                    co_buf_head_release(p_buf, GATT_UUID_16_LEN);

                    // Inform upper layers about the Object Type setting
                    p_cb->cb_filter_set(OTS_FILTER_SET_TYPE, con_lid, p_transfer_info->transfer_lid,
                                        filter_lid, token, filter_val, &uuid_type, &uuid);
                }
                else if (uuid_len == GATT_UUID_128_LEN)
                {
                    // 128-bit UUID
                    uint8_t uuid_type = OTP_UUID_TYPE_128_BIT;
                    // 128-bit UUID
                    uint8_t uuid[GATT_UUID_128_LEN] = {0};

                    memcpy(uuid, co_buf_data(p_buf), GATT_UUID_128_LEN);
                    co_buf_head_release(p_buf, GATT_UUID_128_LEN);

                    // Inform upper layers about the Object Type setting
                    p_cb->cb_filter_set(OTS_FILTER_SET_TYPE, con_lid, p_transfer_info->transfer_lid,
                                        filter_lid, token, filter_val, &uuid_type, uuid);
                }
                else
                {
                    status = GATT_ERR_INVALID_ATT_LEN;
                }
            } break;

            default:
            {
                status = OTP_ERR_WRITE_REQUEST_REJECTED;
            } break;
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check content of indication queue for a Transfer
 *
 * @param[in] p_transfer_info        Pointer to Tranfer information structure
 * @param[in] sent                   Indicate if function is called after an
 *                                   indication has been sent
 ****************************************************************************************
 */
__STATIC void ots_check_ind_queue(ots_transfer_t* p_transfer_info, bool sent)
{
    if (sent)
    {
        // Clear the bit indicating that an indication is being sent
        SETB(p_transfer_info->status_bf, OTS_TRANSFER_STATUS_SENDING_IND, 0);
    }

    // Check if an indication must be and can be sent
    while (!GETB(p_transfer_info->status_bf, OTS_TRANSFER_STATUS_SENDING_IND)
                && co_list_pick(&p_transfer_info->ind_queue))
    {
        // Extract the first buffer from the list
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_transfer_info->ind_queue);
        // Pointer to Buffer Metadata structure
        ots_buf_metadata_t* p_metadata = (ots_buf_metadata_t*)co_buf_metadata(p_buf);
        // Connection bit field
        uint32_t conidx_bf = 0;

        // Prepare bit field indicating to which Client device, indication must be sent
        if (p_metadata->ind_policy == PRF_EVT_POLICY_SINGLE)
        {
            if (p_transfer_info->cli_cfg_bf[p_metadata->con_lid] & CO_BIT(p_metadata->ind_char_type))
            {
                conidx_bf |= CO_BIT(p_metadata->con_lid);
            }
        }
        else
        {
            // Connection local index
            uint8_t con_lid;

            for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
            {
                if (p_metadata->ind_policy == PRF_EVT_POLICY_ALL_BUT)
                {
                    // Skip the current connection
                    if (con_lid == p_metadata->con_lid)
                    {
                        continue;
                    }
                }

                if (p_transfer_info->cli_cfg_bf[con_lid] & CO_BIT(p_metadata->ind_char_type))
                {
                    conidx_bf |= CO_BIT(con_lid);
                }
            }
        }

        // Check if indication must be sent to at least one Client device
        if (conidx_bf != 0)
        {
            // Pointer to Environment structure
            ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
            // Handle
            uint16_t hdl = p_transfer_info->shdl + p_transfer_info->offset[p_metadata->char_type];
            // Dummy value
            uint16_t dummy = 0;

            // Prepare dummy value
            SETF(dummy, OTS_L2CAP_DUMMY_TRANSFER_LID, p_transfer_info->transfer_lid);

            // Send the indication
            if (gatt_srv_event_mtp_send(conidx_bf, p_ots_env->user_lid, dummy,
                                        GATT_INDICATE, hdl, p_buf, true) == GAP_ERR_NO_ERROR)
            {
                // Set the bit indicating that an indication is being sent
                SETB(p_transfer_info->status_bf, OTS_TRANSFER_STATUS_SENDING_IND, 1);
            }
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Send a indication for Object Changed characteristic
 *
 * @param[in] con_lid           Connection local index:
 *                              1. Inform all connected Clients if it's invalid
 *                              2. Inform the Client of the connnection local index if it's valid
 * @param[in] p_transfer_info   Pointer to transfer information
 * @param[in] flags             Flags field (@see enum otp_changed_flags_bf)
 * @param[in] p_object_id       Pointer to Object ID
 *
 * @return An error status
 *****************************************************************************************
 */
__STATIC uint16_t ots_send_ind_changed(uint8_t con_lid, ots_transfer_t* p_transfer_info,
                                       uint8_t flags, const ot_object_id_t* p_object_id)
{
    // Buffer containing the message to be sent
    co_buf_t* p_buf = NULL;
    // Prepare the buffer
    uint16_t status = ots_prepare_buf_changed(&p_buf, flags, p_object_id);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Pointer to Buffer Metadata structure
        ots_buf_metadata_t* p_metadata = (ots_buf_metadata_t*)co_buf_metadata(p_buf);

        // Fill the structure
        p_metadata->transfer_lid = p_transfer_info->transfer_lid;
        p_metadata->char_type = OTP_CHAR_TYPE_CHANGED;
        p_metadata->ind_char_type = OTP_IND_CHAR_TYPE_CHANGED;
        p_metadata->ind_policy = (con_lid == OTP_INVALID_LID) ? PRF_EVT_POLICY_ALL : PRF_EVT_POLICY_SINGLE;
        p_metadata->con_lid = con_lid;

        // Put buffer in the indication queue
        co_list_push_back(&p_transfer_info->ind_queue, &p_buf->hdr);

        // Check indication queue
        ots_check_ind_queue(p_transfer_info, false);
    }

    return (status);
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when an event has been sent
 *
 * @param[in] con_lid       Connection local index
 * @param[in] user_lid      User local index
 * @param[in] dummy         Dummy value
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void ots_cb_gatt_event_sent(uint8_t con_lid, uint8_t user_lid,
                                     uint16_t dummy, uint16_t status)
{
    // Transfer local index
    uint8_t transfer_lid = GETF(dummy, OTS_GATT_DUMMY_TRANSFER_LID);
    // Pointer to Transfer information structure
    ots_transfer_t* p_transfer_info;

    // Get Transfer information
    status = ots_get_transfer_info(transfer_lid, &p_transfer_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check indication queue
        ots_check_ind_queue(p_transfer_info, true);
    }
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
__STATIC void ots_cb_gatt_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                       uint16_t hdl, uint16_t offset, uint16_t max_length)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
    // Status
    uint16_t status = GAP_ERR_UNEXPECTED;
    // Transfer local index
    uint8_t transfer_lid;
    // Pointer to buffer containing the read response
    co_buf_t* p_buf = NULL;
    // Indicate if immediately sending confirmation
    bool send_cfm = true;

    for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
    {
        // Pointer to Transfer information structure
        ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check if the read attribute belongs to the service
        if ((hdl > p_transfer_info->shdl)
                && (hdl <= p_transfer_info->ehdl))
        {
            // Attribute offset in the service
            uint8_t att_offset = hdl - p_transfer_info->shdl;
            // Callback functions
            const ots_cb_t* p_cb = (const ots_cb_t*)p_ots_env->p_cb;

            // Read for OTS Feature characteristic
            if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_FEATURE])
            {
                status = ots_prepare_buf_feature(&p_buf, p_transfer_info);
            }
            // Inform upper layer for reading Object Name characteristic
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_NAME]))
            {
                // Check if Current Object is valid
                status = ots_get_object(p_transfer_info->object_lids[con_lid], NULL);
                // Pointer to object metadata
                if (status == GAP_ERR_NO_ERROR)
                {
                    send_cfm = false;
                    p_cb->cb_get_name(con_lid, transfer_lid, p_transfer_info->object_lids[con_lid],
                                      token, offset, max_length);
                }
            }
            // Read for Object Type characteristic
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_TYPE])
            {
                status = ots_prepare_buf(&p_buf, p_transfer_info->object_lids[con_lid],
                                         OTP_CHAR_TYPE_TYPE);
            }
            // Read for Object Size characteristic
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_SIZE])
            {
                status = ots_prepare_buf(&p_buf, p_transfer_info->object_lids[con_lid],
                                         OTP_CHAR_TYPE_SIZE);
            }
            // Read for Object First-Created characteristic
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_FIRST_CREATED])
            {
                status = ots_prepare_buf(&p_buf, p_transfer_info->object_lids[con_lid],
                                         OTP_CHAR_TYPE_FIRST_CREATED);
            }
            // Read for Object Last-Modified characteristic
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_LAST_MODIFIED])
            {
                status = ots_prepare_buf(&p_buf, p_transfer_info->object_lids[con_lid],
                                         OTP_CHAR_TYPE_LAST_MODIFIED);
            }
            // Read for Object ID characteristic
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_ID])
            {
                status = ots_prepare_buf(&p_buf, p_transfer_info->object_lids[con_lid],
                                         OTP_CHAR_TYPE_ID);
            }
            // Read for Object Properties characteristic
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_PROPERTIES])
            {
                status = ots_prepare_buf(&p_buf, p_transfer_info->object_lids[con_lid],
                                         OTP_CHAR_TYPE_PROPERTIES);
            }
            // Read for Client Characteristic Configuration descriptor for OACP characteristic
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_OACP] + 1))
            {
                status = ots_prepare_buf_cfg(&p_buf, p_transfer_info->cli_cfg_bf[con_lid],
                                             OTP_IND_CHAR_TYPE_OACP);
            }
            // Read for Client Characteristic Configuration descriptor for OLCP characteristic
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_OLCP] + 1))
            {
                status = ots_prepare_buf_cfg(&p_buf, p_transfer_info->cli_cfg_bf[con_lid],
                                             OTP_IND_CHAR_TYPE_OLCP);
            }
            // Inform upper layer for reading First instance of Object List Filter characteristic
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER0]))
            {
                uint32_t ots_token = 0;
                uint8_t first_part = 1 ? (offset == 0) : 0;

                send_cfm = false;

                // Set OTS token
                SETF(ots_token, OTS_TOKEN_GATT_TOKEN, token);
                SETF(ots_token, OTS_TOKEN_FIRST_PART, first_part);

                // Inform upper layer for reading First instance of Object List Filter characteristic
                p_cb->cb_filter_get(con_lid, transfer_lid, 0, ots_token, offset, max_length);
            }
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER1]))
            {
                uint32_t ots_token = 0;
                uint8_t first_part = 1 ? (offset == 0) : 0;

                send_cfm = false;

                // Set OTS token
                SETF(ots_token, OTS_TOKEN_GATT_TOKEN, token);
                SETF(ots_token, OTS_TOKEN_FIRST_PART, first_part);

                // Inform upper layer for reading Second instance of Object List Filter characteristic
                p_cb->cb_filter_get(con_lid, transfer_lid, 1, ots_token, offset, max_length);
            }
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER2]))
            {
                uint32_t ots_token = 0;
                uint8_t first_part = 1 ? (offset == 0) : 0;

                send_cfm = false;

                // Set OTS token
                SETF(ots_token, OTS_TOKEN_GATT_TOKEN, token);
                SETF(ots_token, OTS_TOKEN_FIRST_PART, first_part);

                // Inform upper layer for reading Third instance of Object List Filter characteristic
                p_cb->cb_filter_get(con_lid, transfer_lid, 2, ots_token, offset, max_length);
            }
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_CHANGED] + 1))
            {
                // Read for Client Characteristic Configuration descriptor for Object Changed characteristic
                status = ots_prepare_buf_cfg(&p_buf, p_transfer_info->cli_cfg_bf[con_lid],
                                             OTP_IND_CHAR_TYPE_CHANGED);
            }

            break;
        }
    }

    if (send_cfm)
    {
        // Provide the prepared buffer to GATT
        gatt_srv_att_read_get_cfm(con_lid, user_lid, token, status, (p_buf) ? p_buf->data_len : 0, p_buf);

        if (p_buf != NULL)
        {
            // Release the buffer
            co_buf_release(p_buf);
        }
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
__STATIC void ots_cb_gatt_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                      uint16_t offset, co_buf_t* p_buf)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
    // Status
    uint16_t status = GAP_ERR_UNEXPECTED;
    // Transfer local index
    uint8_t transfer_lid;
    // Indicate if immediately sending confirmation
    bool send_cfm = true;

    for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
    {
        // Pointer to Transfer information structure
        ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check if the written attribute belongs to the service
        if ((hdl > p_transfer_info->shdl)
                && (hdl <= p_transfer_info->ehdl))
        {
            // Attribute offset in the service
            uint8_t att_offset = hdl - p_transfer_info->shdl;

            if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_NAME])
            {
                // Check if Current Object is valid
                status = ots_get_object(p_transfer_info->object_lids[con_lid], NULL);
                // Pointer to object metadata
                if (status == GAP_ERR_NO_ERROR)
                {
                    send_cfm = false;
                    // Inform upper layer to update Object Name characteristic value
                    ots_name_written(con_lid, p_ots_env->p_cb, p_transfer_info, token, p_buf);
                }
            }
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_FIRST_CREATED]))
            {
                // Update Object First-Created characteristic value
                status = ots_time_written(p_transfer_info->object_lids[con_lid],
                                          OTP_CHAR_TYPE_FIRST_CREATED, p_buf);
            }
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_LAST_MODIFIED])
            {
                // Update Object Last-Modified characteristic value
                status = ots_time_written(p_transfer_info->object_lids[con_lid],
                                          OTP_CHAR_TYPE_LAST_MODIFIED, p_buf);
            }
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_PROPERTIES])
            {
                // Update Object Properties characteristic value
                status = ots_properties_written(p_transfer_info->object_lids[con_lid], p_buf);
            }
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_OACP])
            {
                // Client Characteristic Configuration Descriptor Improperly Configured
                if (!GETB(p_transfer_info->cli_cfg_bf[con_lid], OTS_CLI_CFG_OACP))
                {
                    status = PRF_CCCD_IMPR_CONFIGURED;
                }
                else
                {
                    // Request actions on Object Action Control Point characteristic
                    status = ots_oacp_written(con_lid, p_ots_env->p_cb, p_ots_env, p_transfer_info, token, p_buf);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        send_cfm = false;
                    }
                }
            }
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_OACP] + 1))
            {
                // Update Client Characteristic Configuration value for Object Action Control Point characteristic
                status = ots_cli_cfg_written(p_transfer_info, con_lid, OTP_IND_CHAR_TYPE_OACP, p_buf);
            }
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_OLCP])
            {
                // Client Characteristic Configuration Descriptor Improperly Configured
                if (!GETB(p_transfer_info->cli_cfg_bf[con_lid], OTS_CLI_CFG_OLCP))
                {
                    status = PRF_CCCD_IMPR_CONFIGURED;
                }
                else
                {
                    // Request actions on Object List Control Point characteristic
                    status = ots_olcp_written(con_lid, p_ots_env->p_cb, p_transfer_info, token, p_buf);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        send_cfm = false;
                    }
                }
            }
            else if (att_offset == (p_transfer_info->offset[OTP_CHAR_TYPE_OLCP] + 1))
            {
                // Update Client Characteristic Configuration value for Object List Control Point characteristic
                status = ots_cli_cfg_written(p_transfer_info, con_lid, OTP_IND_CHAR_TYPE_OLCP, p_buf);
            }
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER0])
            {
                // Inform upper layer to update Object List Filter characteristic value - First instance
                status = ots_filter_written(con_lid, p_ots_env->p_cb, p_transfer_info, 0, token, p_buf);

                if (status == GAP_ERR_NO_ERROR)
                {
                    send_cfm = false;
                }
            }
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER1])
            {
                // Inform upper layer to update Object List Filter characteristic value - Second instance
                status = ots_filter_written(con_lid, p_ots_env->p_cb, p_transfer_info, 1, token, p_buf);

                if (status == GAP_ERR_NO_ERROR)
                {
                    send_cfm = false;
                }
            }
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_LIST_FILTER2])
            {
                // Inform upper layer to update Object List Filter characteristic value - Third instance
                status = ots_filter_written(con_lid, p_ots_env->p_cb, p_transfer_info, 2, token, p_buf);

                if (status == GAP_ERR_NO_ERROR)
                {
                    send_cfm = false;
                }
            }
            else if (att_offset == p_transfer_info->offset[OTP_CHAR_TYPE_CHANGED] + 1)
            {
                // Update Client Characteristic Configuration value for Object Changed characteristic
                status = ots_cli_cfg_written(p_transfer_info, con_lid, OTP_IND_CHAR_TYPE_CHANGED, p_buf);
            }

            break;
        }
    }

    if (send_cfm == true)
    {
        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
    }
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t ots_cb_gatt = {
    .cb_event_sent = ots_cb_gatt_event_sent,
    .cb_att_read_get = ots_cb_gatt_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = ots_cb_gatt_att_val_set,
};

/*
 * L2CAP COC HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief The received SDU buffer must be acquired by upper application module before
 *        function return.
 *        When SDU process is done, the corresponding SDU buffer must be release to
 *        allocate new reception credits onto a L2CAP dynamic channel.
 *
 * @param[in] con_lid   Connection local index
 * @param[in] chan_lid  Connected L2CAP channel local index
 * @param[in] status    Reception status
 * @param[in] p_sdu     Buffer that contains SDU data
 ****************************************************************************************
 */
__STATIC void ots_cb_sdu_rx(uint8_t con_lid, uint8_t chan_lid, uint16_t status, co_buf_t* p_buf)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    // Check reception status
    if ((status == GAP_ERR_NO_ERROR) && (p_ots_env != NULL))
    {
        // Pointer to set of callback for communication with upper layer
        const ots_cb_t* p_cb = p_ots_env->p_cb;
        // Pointer to Buffer Metadata structure
        ots_buf_metadata_t* p_metadata = (ots_buf_metadata_t*)co_buf_metadata(p_buf);
        // Buffer length
        uint16_t length = co_buf_data_len(p_buf);

        if ((p_ots_env->oacp_info[con_lid].length == length)
                && (p_ots_env->oacp_info[con_lid].opcode == OTP_OACP_OPCODE_WRITE))
        {
            // Stop timer and reset information
            ots_oacp_info_cleanup(con_lid, p_ots_env);
        }

        p_metadata->con_lid = con_lid;

        // Put buffer in the reception queue
        co_list_push_back(&(p_ots_env->rx_buf_queue[con_lid]), &(p_buf->hdr));
        co_buf_acquire(p_buf);

        // Inform upper layer about received SDU data
        p_cb->cb_coc_data(con_lid, length, co_buf_data(p_buf));
    }
}

/**
 ****************************************************************************************
 * @brief Function called when SDU has been transmitted or if an error occurs
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid  L2CAP channel local index
 * @param[in] status    Status of the operation (@see enum hl_err)
 * @param[in] p_sdu     Pointer to SDU transmitted
 ****************************************************************************************
 */
__STATIC void ots_cb_sdu_sent(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid,
                              uint16_t status, co_buf_t* p_sdu)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    if (p_ots_env != NULL)
    {
        if (p_ots_env->chan_lid[con_lid] == chan_lid)
        {
            // Pointer to set of callback for communication with upper layer
            const ots_cb_t* p_cb = p_ots_env->p_cb;

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(OTS_COC_SEND, status, con_lid);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when a new Connection Oriented Channel is created
 *
 * @param[in] con_lid      Connection local index
 * @param[in] dummy        Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid     Connected L2CAP channel local index
 * @param[in] local_rx_mtu Local device Maximum Transmit Unit reception size
 * @param[in] peer_rx_mtu  Peer device Maximum Transmit Unit reception size
 ****************************************************************************************
 */
__STATIC void ots_cb_coc_created(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid,
                                 uint16_t local_rx_mtu, uint16_t peer_rx_mtu)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    if (p_ots_env != NULL)
    {
        if (p_ots_env->chan_lid[con_lid] == L2CAP_INVALID_CHAN_LID)
        {
            // Pointer to set of callback for communication with upper layer
            const ots_cb_t* p_cb = p_ots_env->p_cb;

            // Store the channel local index
            p_ots_env->chan_lid[con_lid] = chan_lid;
            // Inform application about the creation of channel
            p_cb->cb_coc_connected(con_lid, peer_rx_mtu, local_rx_mtu);
        }
        else
        {
            // An error occurs terminate channel
            l2cap_coc_terminate(con_lid, dummy, chan_lid);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when Reconfigure L2CAP channel MTU is terminated
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] status    Status of the operation (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void ots_cb_coc_reconfigure_cmp(uint8_t con_lid, uint16_t dummy, uint16_t status)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Function called when Local or Peer RX MTU size has been changed onto the L2CAP channel
 *
 * @param[in] con_lid      Connection local index
 * @param[in] dummy        Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid     L2CAP channel local index
 * @param[in] local_rx_mtu Local device Maximum Transmit Unit reception size
 * @param[in] peer_rx_mtu  Peer device Maximum Transmit Unit reception size
 ****************************************************************************************
 */
__STATIC void ots_cb_coc_mtu_changed(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid, uint16_t local_rx_mtu,
                                      uint16_t peer_rx_mtu)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Function called when a Connection Oriented Channel is terminated
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid  L2CAP channel local index
 * @param[in] reason    Termination Reason (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void ots_cb_coc_terminated(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid, uint16_t reason)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    if (p_ots_env != NULL)
    {
        if (p_ots_env->chan_lid[con_lid] == chan_lid)
        {
            // Pointer to set of callback for communication with upper layer
            const ots_cb_t* p_cb = p_ots_env->p_cb;

            // Inform application about the disconnection of channel
            p_cb->cb_coc_disconnected(con_lid, reason);
            // Release channel
            p_ots_env->chan_lid[con_lid] = L2CAP_INVALID_CHAN_LID;
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when Connection Oriented Channel Termination operation is finished
 *
 * @param[in] con_lid   Connection local index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid  Connected L2CAP channel local index
 * @param[in] status    Status of the operation (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void ots_cb_coc_terminate_cmp(uint8_t con_lid, uint16_t dummy, uint8_t chan_lid, uint16_t status)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    if (p_ots_env != NULL)
    {
        if (p_ots_env->chan_lid[con_lid] == L2CAP_INVALID_CHAN_LID)
        {
            // Pointer to set of callback for communication with upper layer
            const ots_cb_t* p_cb = p_ots_env->p_cb;

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(OTS_COC_DISCONNECT, status, con_lid);
        }
    }
}

/// Service callback hander
static const l2cap_chan_coc_cb_t ots_coc_cb =
{
    .cb_sdu_rx                  = ots_cb_sdu_rx,
    .cb_sdu_sent                = ots_cb_sdu_sent,
    .cb_coc_create_cmp          = NULL,
    .cb_coc_created             = ots_cb_coc_created,
    .cb_coc_reconfigure_cmp     = ots_cb_coc_reconfigure_cmp,
    .cb_coc_mtu_changed         = ots_cb_coc_mtu_changed,
    .cb_coc_terminated          = ots_cb_coc_terminated,
    .cb_coc_terminate_cmp       = ots_cb_coc_terminate_cmp,
};

/**
 ****************************************************************************************
 * @brief Function call when peer device requests to create several Connection oriented
 * channels
 *
 * In response of this function, the upper layer application must call
 * @see l2cap_coc_connect_cfm function
 *
 * @param[in] con_lid       Connection local index
 * @param[in] token         Token provided by L2CAP module that must be reused in
 * confirmation function
 * @param[in] nb_chan       Number of L2CAP channel requested to be created in parallel
 * @param[in] spsm          Simplified Protocol/Service Multiplexer
 * @param[in] peer_max_sdu  Peer device Maximum Transmit Unit reception size
 ****************************************************************************************
 */
__STATIC void ots_cb_coc_connect_req(uint8_t con_lid, uint16_t token, uint8_t nb_chan,
                                     uint16_t spsm, uint16_t peer_max_sdu)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    // Peer can request to open one channel at a time
    if ((p_ots_env != NULL) && (nb_chan == 1))
    {
        if (p_ots_env->chan_lid[con_lid] != L2CAP_INVALID_CHAN_LID)
        {
            l2cap_coc_connect_cfm(con_lid, token, L2CAP_COC_NOT_AUTORIZED, OTP_MTU_SIZE_MIN, NULL);
        }
        else
        {
            // Pointer to set of callback for communication with upper layer
            const ots_cb_t* p_cb = p_ots_env->p_cb;

            // Inform upper layer about COC connection request
            p_cb->cb_coc_connect(con_lid, token, peer_max_sdu);
        }
    }
}

/// Service callback handler
static const l2cap_coc_spsm_cb_t ots_spsm_cb =
{
    .cb_coc_connect_req = ots_cb_coc_connect_req,
};

/*
 * NATIVE HANDLERS
 ****************************************************************************************
 */

uint16_t ots_coc_disconnect(uint8_t con_lid)
{
    // Status
    uint16_t status;
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    do
    {
        // Channel local index
        uint8_t chan_lid;

        if (p_ots_env == NULL)
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check that connection has well been established
        if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        chan_lid = p_ots_env->chan_lid[con_lid];

        // Check validity of channel local index
        if (chan_lid == L2CAP_INVALID_CHAN_LID)
        {
            status = L2CAP_ERR_INVALID_CID;
            break;
        }

        // Disconnect the Object Transfer Channel
        status = l2cap_coc_terminate(con_lid, 0, chan_lid);
    } while (0);

    return (status);
}

uint16_t ots_coc_send(uint8_t con_lid, uint16_t length, const uint8_t* p_sdu)
{
    // Status
    uint16_t status;
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    do
    {
        // Buffer for SDU data
        co_buf_t* p_buf = NULL;
        // Channel local index
        uint8_t chan_lid;

        if (p_ots_env == NULL)
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check that connection has well been established
        if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        chan_lid = p_ots_env->chan_lid[con_lid];

        // Check validity of channel local index
        if (chan_lid == L2CAP_INVALID_CHAN_LID)
        {
            status = L2CAP_ERR_INVALID_CID;
            break;
        }

        // Allocate buffer for SDU
        status = co_buf_alloc(&p_buf, L2CAP_BUFFER_HEADER_LEN, length, L2CAP_BUFFER_TAIL_LEN);

        if (status != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Load SDU data
        co_buf_copy_data_from_mem(p_buf, p_sdu, length);
        // Send SDU
        status = l2cap_chan_sdu_send(con_lid, 0, chan_lid, 0, p_buf);
        // Release buffer
        co_buf_release(p_buf);

        if ((p_ots_env->oacp_info[con_lid].length == length)
                && (p_ots_env->oacp_info[con_lid].opcode == OTP_OACP_OPCODE_READ))
        {
            // Stop timer and reset information
            ots_oacp_info_cleanup(con_lid, p_ots_env);
        }
    } while (0);

    return (status);
}

uint16_t ots_coc_release(uint8_t con_lid)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    do
    {
        // Channel local index
        uint8_t chan_lid;

        if (p_ots_env == NULL)
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check that connection has well been established
        if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        chan_lid = p_ots_env->chan_lid[con_lid];

        // Check validity of channel local index
        if (chan_lid == L2CAP_INVALID_CHAN_LID)
        {
            status = L2CAP_ERR_INVALID_CID;
            break;
        }

        // Release the SDU reception queue
        ots_coc_release_rx_queue(con_lid, p_ots_env);
    } while (0);

    return (status);
}

uint16_t ots_add(uint16_t cfg_bf, uint8_t nb_att_rsvd, uint32_t oacp_features, uint32_t olcp_features,
                 uint8_t* p_transfer_lid, uint16_t* p_start_handle, uint16_t* p_end_handle)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Pointer to Object Transfer information structure
        ots_transfer_t* p_transfer_info;

        // Check validity of parameters
        if ((p_transfer_lid == NULL) || (p_start_handle == NULL) || (p_end_handle == NULL))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        // Find available Object Transfer Service
        p_transfer_info = ots_seek_available_transfer(p_transfer_lid);

        if (p_transfer_info == NULL)
        {
            status = GAP_ERR_INSUFF_RESOURCES;
            break;
        }

        // Keep provided parameters and fill structure
        p_transfer_info->cfg_bf = cfg_bf;
        // Force RFU bits to 0
        SETF(oacp_features, OTP_OACP_FEAT_RFU, 0);
        p_transfer_info->oacp_features = oacp_features;
        // Force RFU bits to 0
        SETF(olcp_features, OTP_OLCP_FEAT_RFU, 0);
        p_transfer_info->olcp_features = olcp_features;

        // Check if Object List Control Point is supported
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_MORE_OBJECTS))
        {
            // Set all bits of the OLCP Features field to 0 if OLCP characteristic is not supported
            SETB(p_transfer_info->olcp_features, OTP_OLCP_FEAT_GOTO_SUPP, 0);
            SETB(p_transfer_info->olcp_features, OTP_OLCP_FEAT_ORDER_SUPP, 0);
            SETB(p_transfer_info->olcp_features, OTP_OLCP_FEAT_REQ_NUM_OBJECTS_SUPP, 0);
            SETB(p_transfer_info->olcp_features, OTP_OLCP_FEAT_CLEAR_MARKING_SUPP, 0);
        }

        // Add the Service
        status = ots_transfer_add(p_transfer_info, nb_att_rsvd, p_start_handle, p_end_handle);
    } while (0);

    return (status);
}

uint16_t ots_restore_bond_data(uint8_t con_lid, uint8_t transfer_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf,
                               uint8_t nb_changes, const ots_changed_info_t *p_changed_info)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Object Transfer information structure
        ots_transfer_t* p_transfer_info;

        // Check validity of parameters
        if ((nb_changes > 0) && (p_changed_info == NULL))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        // Get Transfer information
        status = ots_get_transfer_info(transfer_lid, &p_transfer_info);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check that connection has well been established
        if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // Mask the provided bit field values
        cli_cfg_bf &= OTS_CLI_CFG_BF_MASK;
        evt_cfg_bf &= cli_cfg_bf;

        // Keep the provided configuration
        p_transfer_info->cli_cfg_bf[con_lid] = cli_cfg_bf;

        if (evt_cfg_bf == 0)
        {
            break;
        }

        // Check if Object Changed should be sent
        if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_CHANGED)
                && ((evt_cfg_bf & CO_BIT(OTP_IND_CHAR_TYPE_CHANGED)) != 0)
                && (nb_changes > 0))
        {
            uint8_t change_index;

            for (change_index = 0; change_index < nb_changes; change_index++)
            {
                // Get flags
                uint8_t flags = (p_changed_info[change_index]).flags;

                // Force RFU bits to 0
                SETF(flags, OTP_CHANGE_RFU, 0);

                // Send indications to the current Client device
                status = ots_send_ind_changed(con_lid, p_transfer_info, flags,
                         (const ot_object_id_t*)&((p_changed_info[change_index]).object_id));
            }
        }
    } while (0);

    return (status);
}

uint16_t ots_object_add(const ot_object_id_t * p_object_id, uint32_t current_size, uint32_t allocated_size,
                        const prf_date_time_t * p_first_created_time, const prf_date_time_t* p_last_modified_time,
                        uint32_t properties, uint8_t uuid_type, const void* p_uuid, uint8_t* p_object_lid)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Pointer to Environment structure
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        // Object local index
        uint8_t object_lid = 0;
        // Pointer to available object;
        ots_object_t *p_object = NULL;
        // UUID length
        uint8_t uuid_len = uuid_type ? GATT_UUID_128_LEN : GATT_UUID_16_LEN;
        // Transfer local index
        uint8_t transfer_lid = 0;
        // Support of First-Created characteristic
        bool first_created_supp = false;
        // Support of Last-Modified characteristic
        bool last_modified_supp = false;

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            status = PRF_ERR_REQ_DISALLOWED;
            break;
        }

        // Check validity of parameters
        if ((p_object_id == NULL) || (p_uuid == NULL) || (p_object_lid == NULL)
                || ((current_size > allocated_size))
                || !prf_is_object_id_valid(p_object_id))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        // Check if Object ID to add is existed
        // Object ID should be a LUID (Locally Unique Identifier)
        for (object_lid = 0; object_lid < p_ots_env->nb_objects_max; object_lid++)
        {
            p_object = &p_ots_env->p_objects[object_lid];

            // Found added object local index
            if (GETB(p_object->status_bf, OTS_OBJECT_STATUS_ADDED))
            {
                // Object ID to added existed
                if (memcmp(&p_object->object_id, p_object_id, OTP_ID_LEN) == 0)
                {
                    status = PRF_ERR_INVALID_PARAM;
                    break;
                }
            }
        }

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check support of First-Created characteristic and Last-Modified characteristic for all instances
        for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
        {
            // Pointer to Object Transfer information structure
            ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

            // At least one instance of service support Object First-Created characteristic
            if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_FIRST_CREATED))
            {
                first_created_supp = true;
            }

            // At least one instance of service support Object Last-Modified characteristic
            if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LAST_MODIFIED))
            {
                last_modified_supp = true;
            }
        }

        // Pointers should not be NULL if the corresponding characteristics are supported
        if ( (first_created_supp && (p_first_created_time == NULL))
                || (last_modified_supp && (p_last_modified_time == NULL)) )
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        // Seek for an available object local index
        for (object_lid = 0; object_lid < p_ots_env->nb_objects_max; object_lid++)
        {
            p_object = &p_ots_env->p_objects[object_lid];

            // Found available object local index
            if (!GETB(p_object->status_bf, OTS_OBJECT_STATUS_ADDED))
            {
                SETB(p_object->status_bf, OTS_OBJECT_STATUS_ADDED, 1);
                break;
            }
        }

        // Check if available object has been found
        if (object_lid == p_ots_env->nb_objects_max)
        {
            status = GAP_ERR_INSUFF_RESOURCES;
            break;
        }

        // Fill object information
        p_object->allocated_size = allocated_size;
        p_object->current_size = current_size;

        if (first_created_supp)
        {
            memcpy(&p_object->first_created_time, p_first_created_time, OTP_TIME_LEN);
        }

        if (last_modified_supp)
        {
            memcpy(&p_object->last_modified_time, p_last_modified_time, OTP_TIME_LEN);
        }

        memcpy(&p_object->object_id, p_object_id, OTP_ID_LEN);

        // Force RFU bits to 0
        SETF(properties, OTP_PROP_RFU, 0);
        p_object->properties = properties;
        SETB(p_object->status_bf, OTS_OBJECT_STATUS_TYPE, uuid_type);

        if (uuid_len == GATT_UUID_128_LEN)
        {
            memcpy(p_object->uuid.long_uuid, (uint8_t*)p_uuid, GATT_UUID_128_LEN);
        }
        else
        {
            p_object->uuid.uuid = *((uint16_t*)p_uuid);
        }

        // Initialize number of clients who uses the object
        p_object->nb_clients = 0;

        p_ots_env->nb_curr_objects++;

        // Get object local index
        *p_object_lid = object_lid;
    } while (0);

    return (status);
}

uint16_t ots_object_remove(uint8_t object_lid)
{
    // Status
    uint16_t status = PRF_ERR_REQ_DISALLOWED;

    do
    {
        // Pointer to Environment structure
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        // Pointer to object metadata
        ots_object_t *p_object = NULL;

        // Get object metadata
        ots_get_object(object_lid, &p_object);

        if (p_object != NULL)
        {
            // Object which is not currently used by any Clients can be removed
            if (p_object->nb_clients == 0)
            {
                ASSERT_ERR(p_ots_env->nb_curr_objects > 0);

                // Remove the object
                memset(p_object, 0, sizeof(ots_object_t));

                p_ots_env->nb_curr_objects--;

                status = GAP_ERR_NO_ERROR;
            }
        }
    } while (0);

    return (status);
}

uint16_t ots_object_change(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Object Transfer information structure
        ots_transfer_t* p_transfer_info;
        // Pointer to new object to bond
        ots_object_t *p_curr_object = NULL;
        // Pointer to previous object bonded
        ots_object_t *p_prev_object = NULL;

        status = ots_get_transfer_info(transfer_lid, &p_transfer_info);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Check that connection has well been established
        if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // Get object to bond
        status = ots_get_object(object_lid, &p_curr_object);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Increment number of client
        p_curr_object->nb_clients++;

        // Get previous object
        ots_get_object(p_transfer_info->object_lids[con_lid], &p_prev_object);

        // Check if the previous object exists
        if (p_prev_object != NULL)
        {
            p_prev_object->nb_clients--;
        }

        // Keep the provided object local index
        p_transfer_info->object_lids[con_lid] = object_lid;
    } while (0);

    return (status);
}

uint16_t ots_object_changed(uint8_t flags, const ot_object_id_t* p_object_id)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Transfer local index
        uint8_t transfer_lid;
        // Pointer to Environment structure
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            status = PRF_ERR_REQ_DISALLOWED;
            break;
        }

        // Check validity of parameter
        if (!prf_is_object_id_valid(p_object_id))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        // Check all Object Transfer services
        for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
        {
            // Pointer to Object Transfer information structure
            ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

            if (!GETB(p_transfer_info->status_bf, OTS_TRANSFER_STATUS_ADDED))
            {
                // Skip if Service is not added
                continue;
            }

            // Check if Object Changed characteristic is supported
            if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_CHANGED))
            {
                // Force RFU bits to 0
                SETF(flags, OTP_CHANGE_RFU, 0);

                // Send indications to all Client devices connected to this service
                status = ots_send_ind_changed(OTP_INVALID_LID, p_transfer_info, flags, p_object_id);
            }
        }
    } while (0);

    return (status);
}

uint16_t ots_set(uint8_t object_lid, uint8_t set_type, uint32_t value)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Check validity of parameter
        if (set_type > OTS_SET_TYPE_PROPERTIES)
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        if (set_type == OTS_SET_TYPE_NUM_OBJECTS)
        {
            // Pointer to Environment structure
            ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

            p_ots_env->nb_tot_objects = value;
        }
        else
        {
            // Pointer to object metadata
            ots_object_t *p_object = NULL;
            // Flags
            uint8_t flags = 0;
            // Indicate if Object Changed characteristic should be indicated
            bool send_changed = true;

            // Get pointer to object metadata
            status = ots_get_object(object_lid, &p_object);

            if (status != GAP_ERR_NO_ERROR)
            {
                break;
            }

            // Set Current Size value
            if (set_type == OTS_SET_TYPE_CURRENT_SIZE)
            {
                // Should not indicate Object Changed charateristic if Metadata is not changed
                if (value == p_object->current_size)
                {
                    send_changed = false;
                }
                else
                {
                    // Check validity of parameter
                    if (value <= p_object->allocated_size)
                    {
                        p_object->current_size = value;
                    }
                    else
                    {
                        status = GAP_ERR_INVALID_PARAM;
                    }
                }
            }
            else if (set_type == OTS_SET_TYPE_ALLOCATED_SIZE)
            {
                // Should not indicate Object Changed charateristic if Metadata is not changed
                if (value == p_object->allocated_size)
                {
                    send_changed = false;
                }
                else
                {
                    // Check validity of parameter
                    if (value > p_object->allocated_size)
                    {
                        p_object->allocated_size = value;
                    }
                    else
                    {
                        status = GAP_ERR_INVALID_PARAM;
                    }
                }
            }
            // Set Properties value
            else if (set_type == OTS_SET_TYPE_PROPERTIES)
            {
                // Should not indicate Object Changed charateristic if Metadata is not changed
                if (value == p_object->properties)
                {
                    send_changed = false;
                }
                else
                {
                    // Force RFU bits to 0
                    SETF(value, OTP_PROP_RFU, 0);
                    p_object->properties = value;
                }
            }

            if ((status == GAP_ERR_NO_ERROR) && (send_changed))
            {
                // Changes in metadata
                SETB(flags, OTP_CHANGE_FLAGS_OBJECT_METADATA, 1);

                // Indicate Object Changed to all connected Clients
                status = ots_object_changed(flags, &p_object->object_id);
            }
        }
    } while (0);

    return (status);
}

uint16_t ots_set_time(uint8_t object_lid, const prf_date_time_t* p_time)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to object metadata
        ots_object_t *p_object = NULL;
        // Pointer to Environment structure
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        // Transfer local index
        uint8_t transfer_lid = 0;
        // Support of Last-Modified characteristic
        bool last_modified_supp = false;

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            status = PRF_ERR_REQ_DISALLOWED;
            break;
        }

        // Check support of Last-Modified characteristic for all instances
        for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
        {
            // Pointer to Object Transfer information structure
            ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

            // At least one instance of service support Object Last-Modified characteristic
            if (GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LAST_MODIFIED))
            {
                last_modified_supp = true;
            }
        }

        // Check validity of parameter
        if ((!last_modified_supp) || (p_time == NULL))
        {
            status = PRF_ERR_INVALID_PARAM;
            break;
        }

        // Get pointer to object metadata
        status = ots_get_object(object_lid, &p_object);

        if (status == GAP_ERR_NO_ERROR)
        {
            // Update Time and indicate Object Changed if Time is changed
            if (memcmp(&p_object->last_modified_time, p_time, OTP_TIME_LEN))
            {
                uint8_t flags = 0;

                // Set Time value
                memcpy(&p_object->last_modified_time, p_time, OTP_TIME_LEN);

                // Changes in metadata
                SETB(flags, OTP_CHANGE_FLAGS_OBJECT_METADATA, 1);

                // Indicate Object Changed to all connected Clients
                status = ots_object_changed(flags, &p_object->object_id);
            }
        }
    } while (0);

    return (status);
}

void ots_cfm_get_name(uint16_t status, uint8_t con_lid,
                      uint16_t token, uint8_t name_len, const uint8_t* p_name)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status, 0, NULL);
            break;
        }

        if ((name_len > 0) && (p_name == NULL))
        {
            break;
        }

        // Allocate buffer for object name
        if (prf_buf_alloc(&p_buf, name_len) != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        if (name_len > 0)
        {
            // Pack object name
            memcpy(co_buf_data(p_buf), p_name, name_len);
        }

        // Return buffer that contains report data requested by peer device
        gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status, name_len, p_buf);

        if (p_buf != NULL)
        {
            co_buf_release(p_buf);
        }
    } while (0);
}

void ots_cfm_set_name(uint16_t status, uint8_t con_lid, uint16_t token)
{
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    // Check if environment variable exists
    if (p_ots_env != NULL)
    {
        gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);
    }
}

void ots_cfm_object_control(uint16_t status, uint8_t con_lid, uint8_t transfer_lid,
                            uint16_t token, uint8_t opcode, uint8_t result_code, uint32_t checksum)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;
        ots_buf_metadata_t* p_metadata = NULL;
        ots_transfer_t* p_transfer_info = NULL;
        uint8_t* p_data = NULL;
        uint8_t data_len = 0;

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);
            break;
        }

        // Get pointer to Transfer information
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        if ((opcode == OTP_OACP_OPCODE_CALCULATE_CHECKSUM)
                && (result_code == OTP_OACP_RESULT_SUCCESS))
        {
            data_len = OTP_OACP_RSP_LEN_MIN + OTP_OACP_RSP_LEN_CHECHSUM;
        }
        else
        {
            data_len = OTP_OACP_RSP_LEN_MIN;
        }

        // Allocate buffer for OACP response
        if (prf_buf_alloc(&p_buf, data_len) != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Pointer to data part
        p_data = co_buf_data(p_buf);

        // Pack Response code
        *(p_data + OTP_OACP_RSP_POS_RESPONSE) = OTP_OACP_OPCODE_RESPONSE;
        // Pack Request op code
        *(p_data + OTP_OACP_RSP_POS_OPCODE) = opcode;
        // Pack Result code
        *(p_data + OTP_OACP_RSP_POS_RESULT) = result_code;

        if ((opcode == OTP_OACP_OPCODE_CALCULATE_CHECKSUM) && (result_code == OTP_OACP_RESULT_SUCCESS))
        {
            // Pack checksum
            co_write32p(p_data + OTP_OACP_RSP_POS_PARAM, co_htobl(checksum));
        }

        // Pointer to Buffer Metadata structure
        p_metadata = (ots_buf_metadata_t*)co_buf_metadata(p_buf);

        // Fill the structure
        p_metadata->transfer_lid = transfer_lid;
        p_metadata->char_type = OTP_CHAR_TYPE_OACP;
        p_metadata->ind_char_type = OTP_IND_CHAR_TYPE_OACP;
        p_metadata->ind_policy = PRF_EVT_POLICY_SINGLE;
        p_metadata->con_lid = con_lid;

        // Put buffer in the indication queue
        co_list_push_back(&p_transfer_info->ind_queue, &p_buf->hdr);

        // Check indication queue
        ots_check_ind_queue(p_transfer_info, false);

        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);

        // Set timeout timer for Read or Write procedures
        if ((opcode == OTP_OACP_OPCODE_READ) || (opcode == OTP_OACP_OPCODE_WRITE))
        {
            co_time_timer_set(&p_ots_env->oacp_info[con_lid].timer, OTP_OACP_TIMEOUT);
            p_ots_env->oacp_info[con_lid].opcode = opcode;
        }
    } while (0);
}

void ots_cfm_object_execute(uint16_t status, uint8_t con_lid, uint8_t transfer_lid, uint16_t token,
                            uint8_t result_code, uint16_t rsp_len, const uint8_t* p_rsp)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;
        ots_buf_metadata_t* p_metadata = NULL;
        ots_transfer_t* p_transfer_info = NULL;
        uint8_t* p_data = NULL;

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);
            break;
        }

        if ((rsp_len > 0) && (p_rsp == NULL))
        {
            break;
        }

        // Get pointer to Transfer information
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Allocate buffer for OACP response
        if (prf_buf_alloc(&p_buf, OTP_OACP_RSP_LEN_MIN + rsp_len) != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Pointer to data part
        p_data = co_buf_data(p_buf);

        // Pack Response code
        *(p_data + OTP_OACP_RSP_POS_RESPONSE) = OTP_OACP_OPCODE_RESPONSE;
        // Pack Request op code
        *(p_data + OTP_OACP_RSP_POS_OPCODE) = OTP_OACP_OPCODE_EXECUTE;
        // Pack Result code
        *(p_data + OTP_OACP_RSP_POS_RESULT) = result_code;

        if (rsp_len > 0)
        {
            // Pack response parameter
            memcpy(p_data + OTP_OACP_RSP_POS_PARAM, p_rsp, rsp_len);
        }

        // Pointer to Buffer Metadata structure
        p_metadata = (ots_buf_metadata_t*)co_buf_metadata(p_buf);

        // Fill the structure
        p_metadata->transfer_lid = transfer_lid;
        p_metadata->char_type = OTP_CHAR_TYPE_OACP;
        p_metadata->ind_char_type = OTP_IND_CHAR_TYPE_OACP;
        p_metadata->ind_policy = PRF_EVT_POLICY_SINGLE;
        p_metadata->con_lid = con_lid;

        // Put buffer in the indication queue
        co_list_push_back(&p_transfer_info->ind_queue, &p_buf->hdr);

        // Check indication queue
        ots_check_ind_queue(p_transfer_info, false);

        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);
    } while (0);
}

void ots_cfm_filter_get(uint16_t status, uint8_t con_lid, uint8_t transfer_lid,
                        uint32_t ots_token, uint8_t filter_val)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;
        ots_transfer_t* p_transfer_info = NULL;
        uint8_t* p_data = NULL;
        uint16_t token = GETF(ots_token, OTS_TOKEN_GATT_TOKEN);

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status, 0, NULL);
            break;
        }

        // Pointer to Object Transfer information structure
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check support of Object List Filter characteristic
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LIST_FILTER))
        {
            break;
        }

        // Check validity of parameter
        if ((filter_val != OTP_FILTER_TYPE_NO_FILTER) && (filter_val != OTP_FILTER_TYPE_MARKED_OBJECTS))
        {
            break;
        }

        // Allocate buffer for filter conditions
        if (prf_buf_alloc(&p_buf, OTP_FILTER_LEN_VALUE) != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Pointer to data part
        p_data = co_buf_data(p_buf);

        // Pack filter value
        *(p_data + OTP_FILTER_POS_VALUE) = filter_val;

        // Return buffer that contains report data requested by peer device
        gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token,
                                  status, OTP_FILTER_LEN_VALUE, p_buf);

        if (p_buf != NULL)
        {
            co_buf_release(p_buf);
        }
    } while (0);
}

void ots_cfm_filter_get_time(uint16_t status, uint8_t con_lid, uint8_t transfer_lid, uint32_t ots_token,
                             uint8_t filter_val, const prf_date_time_t* p_time_start,
                             const prf_date_time_t* p_time_end)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;
        ots_transfer_t* p_transfer_info = NULL;
        uint16_t token = GETF(ots_token, OTS_TOKEN_GATT_TOKEN);

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status, 0, NULL);
            break;
        }

        // Pointer to Object Transfer information structure
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check support of Object List Filter characteristic
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LIST_FILTER))
        {
            break;
        }

        // Check validity of parameter
        if ( ((filter_val != OTP_FILTER_TYPE_CREATED_BETW) && (filter_val != OTP_FILTER_TYPE_MODIFIED_BETW))
                || (p_time_start == NULL) || (p_time_end == NULL) )
        {
            break;
        }

        // Chekc if corresponding characteristics are supported
        if (((filter_val == OTP_FILTER_TYPE_CREATED_BETW)
                && !GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_FIRST_CREATED))
                || ((filter_val == OTP_FILTER_TYPE_MODIFIED_BETW)
                && !GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LAST_MODIFIED)))
        {
            break;
        }

        // Allocate buffer for filter conditions
        if (co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0,
                         OTP_FILTER_LEN_VALUE + 2 * OTP_TIME_LEN + GATT_BUFFER_TAIL_LEN)
                != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Pack filter value
        co_buf_tail(p_buf)[0] = filter_val;
        co_buf_tail_reserve(p_buf, OTP_FILTER_LEN_VALUE);

        // Pack time interval
        prf_pack_date_time(p_buf, p_time_start);
        prf_pack_date_time(p_buf, p_time_end);

        // Return buffer that contains report data requested by peer device
        gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status,
                                  OTP_FILTER_LEN_VALUE + 2 * OTP_TIME_LEN, p_buf);

        if (p_buf != NULL)
        {
            co_buf_release(p_buf);
        }
    } while (0);
}

void ots_cfm_filter_get_size(uint16_t status, uint8_t con_lid, uint8_t transfer_lid, uint32_t ots_token,
                             uint8_t filter_val, uint32_t size_min, uint32_t size_max)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;
        ots_transfer_t* p_transfer_info = NULL;
        uint8_t* p_data = NULL;
        uint16_t token = GETF(ots_token, OTS_TOKEN_GATT_TOKEN);

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status, 0, NULL);
            break;
        }

        // Pointer to Object Transfer information structure
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check support of Object List Filter characteristic
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LIST_FILTER))
        {
            break;
        }

        // Allocate buffer for filter conditions
        if (prf_buf_alloc(&p_buf, OTP_FILTER_LEN_VALUE + 2 * OTP_FILTER_LEN_SIZE) != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Pointer to data part
        p_data = co_buf_data(p_buf);

        // Pack filter value
        *(p_data + OTP_FILTER_POS_VALUE) = filter_val;

        // Pack size interval
        co_write32p(p_data + OTP_FILTER_POS_SIZE_MIN, co_htobl(size_min));
        co_write32p(p_data + OTP_FILTER_POS_SIZE_MAX, co_htobl(size_max));

        // Return buffer that contains report data requested by peer device
        gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status,
                                  OTP_FILTER_LEN_VALUE + 2 * OTP_FILTER_LEN_SIZE, p_buf);

        if (p_buf != NULL)
        {
            co_buf_release(p_buf);
        }
    } while (0);
}

void ots_cfm_filter_get_name(uint16_t status, uint8_t con_lid, uint8_t transfer_lid, uint32_t ots_token,
                             uint8_t filter_val, uint8_t name_len, const uint8_t* p_name)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;
        ots_transfer_t* p_transfer_info = NULL;
        uint8_t* p_data = NULL;
        uint16_t token = GETF(ots_token, OTS_TOKEN_GATT_TOKEN);
        uint8_t first_part = GETF(ots_token, OTS_TOKEN_FIRST_PART);
        uint8_t data_len = first_part ? (OTP_FILTER_LEN_VALUE + name_len) : name_len;

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status, 0, NULL);
            break;
        }

        // Pointer to Object Transfer information structure
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check support of Object List Filter characteristic
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LIST_FILTER))
        {
            break;
        }

        // Check validity of parameter
        if ((name_len > 0) && (p_name == NULL))
        {
            break;
        }

        // Allocate buffer for filter conditions
        if (prf_buf_alloc(&p_buf, data_len) != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Pointer to data part
        p_data = co_buf_data(p_buf);

        // Check if it's first part of Object Name
        // First part: Filter Value + Name parameter
        if (first_part)
        {
            // Pack filter value
            *(p_data + OTP_FILTER_POS_VALUE) = filter_val;

            if (name_len > 0)
            {
                // Pack name
                memcpy(p_data + OTP_FILTER_POS_PARAM, p_name, name_len);
            }
        }
        // Other parts: Pure Name parameter
        else
        {
            if (name_len > 0)
            {
                // Pack name
                memcpy(p_data, p_name, name_len);
            }
        }

        // Return buffer that contains report data requested by peer device
        gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token,
                                  status, data_len, p_buf);

        if (p_buf != NULL)
        {
            co_buf_release(p_buf);
        }
    } while (0);
}

void ots_cfm_filter_get_type(uint16_t status, uint8_t con_lid, uint8_t transfer_lid,
                             uint32_t ots_token, uint8_t uuid_type, const void* p_uuid)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;
        uint8_t uuid_len = uuid_type ? GATT_UUID_128_LEN : GATT_UUID_16_LEN;;
        ots_transfer_t* p_transfer_info = NULL;
        uint8_t* p_data;
        uint16_t token = GETF(ots_token, OTS_TOKEN_GATT_TOKEN);

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token, status, 0, NULL);
            break;
        }

        // Pointer to Object Transfer information structure
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check support of Object List Filter characteristic
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LIST_FILTER))
        {
            break;
        }

        // Check validity of parameter
        if (p_uuid == NULL)
        {
            break;
        }

        // Allocate buffer for filter conditions
        if (prf_buf_alloc(&p_buf, OTP_FILTER_LEN_VALUE + uuid_len) != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Pointer to data part
        p_data = co_buf_data(p_buf);

        // Pack filter value
        *(p_data + OTP_FILTER_POS_VALUE) = OTP_FILTER_TYPE_OBJECT_TYPE;

        // Pack UUID
        if (uuid_len == GATT_UUID_128_LEN)
        {
            memcpy(p_data + OTP_FILTER_POS_PARAM, (const uint8_t *)p_uuid, uuid_len);
        }
        else
        {
            co_write16p(p_data + OTP_FILTER_POS_PARAM, co_htobs( *((uint16_t*)p_uuid) ));
        }

        // Return buffer that contains report data requested by peer device
        gatt_srv_att_read_get_cfm(con_lid, p_ots_env->user_lid, token,
                                  status, OTP_FILTER_LEN_VALUE + uuid_len, p_buf);

        if (p_buf != NULL)
        {
            co_buf_release(p_buf);
        }
    } while (0);
}

void ots_cfm_list_control(uint16_t status, uint8_t con_lid, uint8_t transfer_lid,
                          uint16_t token, uint8_t opcode, uint8_t result_code, uint32_t nb_object)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        co_buf_t* p_buf = NULL;
        ots_buf_metadata_t* p_metadata = NULL;
        ots_transfer_t* p_transfer_info = NULL;
        uint8_t* p_data;
        // Response parameter length
        uint8_t param_len = 0;

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);
            break;
        }

        // Pointer to Object Transfer information structure
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check support of Object List Control Point characteristic
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_MORE_OBJECTS))
        {
            break;
        }

        if ((opcode == OTP_OLCP_OPCODE_REQ_NUM_OBJECTS) && (result_code == OTP_OLCP_RESULT_SUCCESS))
        {
            // Response parameter includes Number of Objects
            param_len = OTP_OLCP_RSP_LEN_NUM_OBJECTS;
        }

        // Allocate buffer for OLCP response
        if (prf_buf_alloc(&p_buf, OTP_OLCP_RSP_LEN_MIN + param_len) != CO_BUF_ERR_NO_ERROR)
        {
            break;
        }

        // Pointer to data part
        p_data = co_buf_data(p_buf);

        // Pack Response code
        *(p_data + OTP_OLCP_RSP_POS_RESPONSE) = OTP_OLCP_OPCODE_RESPONSE;
        // Pack Request op code
        *(p_data + OTP_OLCP_RSP_POS_OPCODE) = opcode;
        // Pack Result code
        *(p_data + OTP_OLCP_RSP_POS_RESULT) = result_code;

        if (param_len > 0)
        {
            // Pack response parameter
            co_write32p(p_data + OTP_OLCP_RSP_POS_PARAM, co_htobl(nb_object));
        }

        // Pointer to Buffer Metadata structure
        p_metadata = (ots_buf_metadata_t*)co_buf_metadata(p_buf);

        // Fill the structure
        p_metadata->transfer_lid = transfer_lid;
        p_metadata->char_type = OTP_CHAR_TYPE_OLCP;
        p_metadata->ind_char_type = OTP_IND_CHAR_TYPE_OLCP;
        p_metadata->ind_policy = PRF_EVT_POLICY_SINGLE;
        p_metadata->con_lid = con_lid;

        // Put buffer in the indication queue
        co_list_push_back(&p_transfer_info->ind_queue, &p_buf->hdr);

        // Check indication queue
        ots_check_ind_queue(p_transfer_info, false);

        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);
    } while (0);
}

void ots_cfm_filter_set(uint16_t status, uint8_t con_lid, uint8_t transfer_lid, uint16_t token)
{
    do
    {
        ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
        ots_transfer_t* p_transfer_info = NULL;

        // Check if environment variable exists
        if (p_ots_env == NULL)
        {
            break;
        }

        // Check if request is accepted by upper layer
        if (status != GAP_ERR_NO_ERROR)
        {
            gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);
            break;
        }

        // Pointer to Object Transfer information structure
        p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

        // Check support of Object List Filter characteristic
        if (!GETB(p_transfer_info->cfg_bf, OTS_ADD_CFG_LIST_FILTER))
        {
            break;
        }

        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(con_lid, p_ots_env->user_lid, token, status);
    } while (0);
}

void ots_cfm_coc_connect(uint16_t status, uint8_t con_lid,
                         uint16_t token, uint16_t local_max_sdu)
{
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    // Check if environment variable exists
    if (p_ots_env != NULL)
    {
        // Get channel local index
        uint8_t chan_lid = p_ots_env->chan_lid[con_lid];

        // Check if the channel is not occupied and connection is accepted by upper layer
        if ((status == GAP_ERR_NO_ERROR) && (chan_lid == L2CAP_INVALID_CHAN_LID))
        {
            l2cap_coc_connect_cfm(con_lid, token, 1, local_max_sdu, &ots_coc_cb);
        }
        else
        {
            l2cap_coc_connect_cfm(con_lid, token, L2CAP_COC_NOT_AUTORIZED, OTP_MTU_SIZE_MIN, NULL);
        }
    }
}

#if (BLE_HL_MSG_API)
/**
 ****************************************************************************************
 * @brief Send a OTS_IND(OTS_BOND_DATA) message
 *
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client configuration bit field meaning
 * (@see enum ots_cli_cfg_bf)
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_bond_data(uint8_t transfer_lid, uint8_t con_lid, uint8_t cli_cfg_bf)
{
    // Allocate the indication message
    ots_bond_data_ind_t* p_ind = KE_MSG_ALLOC(OTS_IND, PRF_DST_TASK(OTS),
                                              PRF_SRC_TASK(OTS), ots_bond_data_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTS_BOND_DATA;
        p_ind->transfer_lid = transfer_lid;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_IND(OTS_COC_CONNECTED) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] peer_max_sdu   Maximum SDU size that the peer on the link can receive
 * @param[in] local_max_sdu  Maximum SDU size that the local device can receive
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_coc_connected(uint8_t con_lid, uint16_t peer_max_sdu, uint16_t local_max_sdu)
{
    // Allocate the indication message
    ots_coc_connected_ind_t *p_ind = KE_MSG_ALLOC(OTS_IND, PRF_DST_TASK(OTS),
                                                  PRF_SRC_TASK(OTS), ots_coc_connected_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTS_COC_CONNECTED;
        p_ind->con_lid = con_lid;
        p_ind->peer_max_sdu = peer_max_sdu;
        p_ind->local_max_sdu = local_max_sdu;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_IND(OTS_COC_DISCONNECTED) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] reason         Disconnection reason
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_coc_disconnected(uint8_t con_lid, uint16_t reason)
{
    // Allocate the indication message
    ots_coc_disconnected_ind_t *p_ind = KE_MSG_ALLOC(OTS_IND, PRF_DST_TASK(OTS),
                                                     PRF_SRC_TASK(OTS), ots_coc_disconnected_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTS_COC_DISCONNECTED;
        p_ind->con_lid = con_lid;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_IND(OTS_COC_DATA) message to upper layer
 *
 * @param[in] con_lid        Connection local index
 * @param[in] length         SDU data length
 * @param[in] p_sdu          Pointer to SDU data
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_coc_data(uint8_t con_lid, uint16_t length, const uint8_t* p_sdu)
{
    // Allocate the indication message
    ots_coc_data_ind_t *p_ind = KE_MSG_ALLOC_DYN(OTS_IND, PRF_DST_TASK(OTS),
                                                 PRF_SRC_TASK(OTS), ots_coc_data_ind, length);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTS_COC_DATA;
        p_ind->con_lid = con_lid;
        p_ind->length = length;
        memcpy(p_ind->sdu, p_sdu, length);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_GET_NAME) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] offset            Offset
 * @param[in] max_len           Maximum length
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_get_name(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                  uint16_t token, uint16_t offset, uint16_t max_len)
{
    // Allocate the request indication message
    ots_get_name_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                     PRF_SRC_TASK(OTS), ots_get_name_req_ind);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = OTS_GET_NAME;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->object_lid = object_lid;
        p_req_ind->token = token;
        p_req_ind->offset = offset;
        p_req_ind->max_len = max_len;

        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_SET_NAME) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] name_len          Name length
 * @param[in] name              Pointer to name
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_set_name(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                  uint16_t token, uint8_t name_len, const uint8_t* p_name)
{
    // Allocate the request indication message
    ots_set_name_req_ind_t* p_req_ind = KE_MSG_ALLOC_DYN(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                         PRF_SRC_TASK(OTS), ots_set_name_req_ind, name_len);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = OTS_SET_NAME;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->object_lid = object_lid;
        p_req_ind->token = token;
        p_req_ind->name_len = name_len;
        memcpy(p_req_ind->name, p_name, name_len);

        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_OBJECT_CREATE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] size              Minimum size of memory allocated for the object
 * @param[in] uuid_type         Indicate if UUID of the newly created object is
 * 128-bit (!=0) or 16-bit
 * @param[in] p_uuid            Pointer to UUID
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_object_create(uint8_t con_lid, uint8_t transfer_lid, uint16_t token,
                                       uint32_t size, uint8_t uuid_type, const void* p_uuid)
{
    // Allocate the request indication message
    ots_object_create_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                          PRF_SRC_TASK(OTS), ots_object_create_req_ind);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = OTS_OBJECT_CREATE;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->token = token;
        p_req_ind->size = size;
        p_req_ind->uuid_type = uuid_type;

        if (uuid_type)
        {
            memcpy(p_req_ind->uuid.long_uuid, (uint8_t*)p_uuid, GATT_UUID_128_LEN);
        }
        else
        {
            p_req_ind->uuid.uuid = *((uint16_t*) p_uuid);
        }

        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_OBJECT_EXECUTE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] param_len         Parameter length
 * @param[in] p_param           Pointer to parameter
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_object_execute(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                        uint16_t token, uint16_t param_len, const uint8_t* p_param)
{
    // Allocate the request indication message
    ots_object_execute_req_ind_t* p_req_ind = KE_MSG_ALLOC_DYN(OTS_REQ_IND, PRF_DST_TASK(OTS), PRF_SRC_TASK(OTS),
                                                               ots_object_execute_req_ind, param_len);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = OTS_OBJECT_EXECUTE;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->token = token;
        p_req_ind->object_lid = object_lid;
        p_req_ind->param_len = param_len;
        memcpy(p_req_ind->param, p_param, param_len);

        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_OBJECT_MANIPULATE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] opcode            Operation code (@see enum otp_oacp_opcode)
 * @param[in] offset            Position of the first octet to calculate checksum/read/write/
 * on the Current Object
 * @param[in] length            Total number of octets to calculate checksum/read/write
 * on the Current Object
 * @param[in] mode              Mode bit field, only for write operation (@see enum otp_oacp_mode_bf)
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_object_manipulate(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                           uint16_t token, uint8_t opcode, uint32_t offset,
                                           uint32_t length, uint8_t mode)
{
    // Allocate the request indication message
    ots_object_manipulate_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                              PRF_SRC_TASK(OTS), ots_object_manipulate_req_ind);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = OTS_OBJECT_MANIPULATE;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->token = token;
        p_req_ind->opcode = opcode;
        p_req_ind->offset = offset;
        p_req_ind->object_lid = object_lid;
        p_req_ind->length = length;
        p_req_ind->mode = mode;

        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_OBJECT_CONTROL) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] opcode            Operation code (@see enum otp_oacp_opcode)
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_object_control(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                        uint16_t token, uint8_t opcode)
{
    // Allocate the request indication message
    ots_object_control_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                           PRF_SRC_TASK(OTS), ots_object_control_req_ind);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = OTS_OBJECT_CONTROL;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->object_lid = object_lid;
        p_req_ind->token = token;
        p_req_ind->opcode = opcode;

        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_FILTER_GET) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] filter_lid        Filter Local index
 * @param[in] ots_token         Token value to return in the confirmation
 * @param[in] offset            Offset
 * @param[in] max_len           Maximum length
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_filter_get(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid,
                                    uint32_t ots_token, uint16_t offset, uint16_t max_len)
{
    // Allocate the request indication message
    ots_filter_get_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                       PRF_SRC_TASK(OTS), ots_filter_get_req_ind);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = OTS_FILTER_GET;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->filter_lid = filter_lid;
        p_req_ind->ots_token = ots_token;
        p_req_ind->offset = offset;
        p_req_ind->max_len = max_len;

        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_LIST_CONTROL/LIST_GOTO) message
 *
 * @param[in] req_ind_code      Request indication code (@see enum ots_msg_req_ind_codes)
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] opcode            Operation code (@see enum otp_olcp_opcode)
 * @param[in] order             List Sort Order (@see enum otp_olcp_order)
 * @param[in] p_value           Pointer to Order/Object ID
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_list(uint16_t req_ind_code, uint8_t con_lid, uint8_t transfer_lid,
                              uint16_t token, uint8_t opcode, const void* p_value)
{
    if (req_ind_code == OTS_LIST_CONTROL)
    {
        // Allocate the request indication message
        ots_list_control_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                             PRF_SRC_TASK(OTS), ots_list_control_req_ind);
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = OTS_LIST_CONTROL;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->token = token;
            p_req_ind->opcode = opcode;
            p_req_ind->order = *((uint8_t*)p_value);

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_LIST_GOTO)
    {
        // Allocate the request indication message
        ots_list_goto_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                          PRF_SRC_TASK(OTS), ots_list_goto_req_ind);
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = OTS_LIST_GOTO;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->token = token;
            p_req_ind->opcode = opcode;
            memcpy(p_req_ind->object_id.object_id, (uint8_t*)p_value, OTP_ID_LEN);

            ke_msg_send(p_req_ind);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_FILTER_SET/SET_TIME/SET_SIZE/SET_NAME/SET_TYPE) message
 *
 * @param[in] req_ind_code      Request indication code (@see enum ots_msg_req_ind_codes)
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] filter_lid        Filter Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] filter_val        Filter value (@see enum otp_filter_type)
 * @param[in] p_value1          Pointer to start time/minimum size/name length/UUID type
 * @param[in] p_value2          Pointer to end time/maximum size/name/UUID
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_filter_set(uint16_t req_ind_code, uint8_t con_lid, uint8_t transfer_lid,
                                    uint8_t filter_lid, uint16_t token, uint8_t filter_val,
                                    const void* p_value1, const void* p_value2)
{
    if (req_ind_code == OTS_FILTER_SET)
    {
        // Allocate the request indication message
        ots_filter_set_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                           PRF_SRC_TASK(OTS), ots_filter_set_req_ind);
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = OTS_FILTER_SET;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->filter_val = filter_val;

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_FILTER_SET_TIME)
    {
        // Allocate the request indication message
        ots_filter_set_time_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                                PRF_SRC_TASK(OTS), ots_filter_set_time_req_ind);
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = OTS_FILTER_SET_TIME;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->filter_val = filter_val;
            memcpy(&p_req_ind->time_start, (prf_date_time_t*)p_value1, OTP_TIME_LEN);
            memcpy(&p_req_ind->time_end, (prf_date_time_t*)p_value2, OTP_TIME_LEN);

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_FILTER_SET_SIZE)
    {
        // Allocate the request indication message
        ots_filter_set_size_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                                PRF_SRC_TASK(OTS), ots_filter_set_size_req_ind);
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = OTS_FILTER_SET_SIZE;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->filter_val = filter_val;
            p_req_ind->size_min = *((uint32_t*)p_value1);
            p_req_ind->size_max = *((uint32_t*)p_value2);

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_FILTER_SET_NAME)
    {
        // Name length
        uint8_t name_len = *((uint8_t*)p_value1);
        // Allocate the request indication message
        ots_filter_set_name_req_ind_t* p_req_ind = KE_MSG_ALLOC_DYN(OTS_REQ_IND, PRF_DST_TASK(OTS), PRF_SRC_TASK(OTS),
                                                                    ots_filter_set_name_req_ind, name_len);
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = OTS_FILTER_SET_NAME;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->filter_val = filter_val;
            p_req_ind->name_len = name_len;
            memcpy(p_req_ind->name, (uint8_t*)p_value2, p_req_ind->name_len);

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_FILTER_SET_TYPE)
    {
        // Allocate the request indication message
        ots_filter_set_type_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                                PRF_SRC_TASK(OTS), ots_filter_set_type_req_ind);
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = OTS_FILTER_SET_TYPE;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->uuid_type = *((uint8_t*)p_value1);

            if (p_req_ind->uuid_type)
            {
                memcpy(p_req_ind->uuid.long_uuid, (uint8_t*)p_value2, GATT_UUID_128_LEN);

            }
            else
            {
                p_req_ind->uuid.uuid = *((uint16_t*) p_value2);
            }

            ke_msg_send(p_req_ind);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_REQ_IND(OTS_COC_CONNECT) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] peer_max_sdu      Maximum SDU size that the peer on the link can receive
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_coc_connect(uint8_t con_lid, uint16_t token,
                                     uint16_t peer_max_sdu)
{
    // Allocate the request indication message
    ots_coc_connect_req_ind_t* p_req_ind = KE_MSG_ALLOC(OTS_REQ_IND, PRF_DST_TASK(OTS),
                                                        PRF_SRC_TASK(OTS), ots_coc_connect_req_ind);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = OTS_COC_CONNECT;
        p_req_ind->con_lid = con_lid;
        p_req_ind->token = token;
        p_req_ind->peer_max_sdu = peer_max_sdu;

        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_CMP_EVT message to upper layer
 *
 * @param[in] cmd_code       Command code (@see enum otc_cmd_codes)
 * @param[in] status         Command complete status
 * @param[in] con_lid        Connection local index
 ****************************************************************************************
 */
__STATIC void ots_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid)
{
    // Allocate the command complete event message
    ots_cmp_evt_t *p_cmp_evt = KE_MSG_ALLOC(OTS_CMP_EVT, PRF_DST_TASK(OTS),
                                            PRF_SRC_TASK(OTS), ots_cmp_evt);

    if (p_cmp_evt != NULL)
    {
        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/// Set of callback functions for Object Transfer Server
__STATIC const ots_cb_t ots_msg_cb =
{
    .cb_bond_data = ots_msg_cb_bond_data,
    .cb_coc_connected = ots_msg_cb_coc_connected,
    .cb_coc_disconnected = ots_msg_cb_coc_disconnected,
    .cb_coc_data = ots_msg_cb_coc_data,
    .cb_get_name = ots_msg_cb_get_name,
    .cb_set_name = ots_msg_cb_set_name,
    .cb_object_create = ots_msg_cb_object_create,
    .cb_object_execute = ots_msg_cb_object_execute,
    .cb_object_manipulate = ots_msg_cb_object_manipulate,
    .cb_object_control = ots_msg_cb_object_control,
    .cb_filter_get = ots_msg_cb_filter_get,
    .cb_list = ots_msg_cb_list,
    .cb_filter_set = ots_msg_cb_filter_set,
    .cb_coc_connect = ots_msg_cb_coc_connect,
    .cb_cmp_evt = ots_msg_cb_cmp_evt,
};

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a OTS_RSP message
 *
 * @param[in] req_code          Request Code (@see enum ots_msg_req_codes)
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer local index
 * @param[in] object_lid        Object local index
 ****************************************************************************************
 */
__STATIC void ots_msg_send_rsp(uint16_t req_code, uint16_t status, uint8_t con_lid,
                               uint8_t transfer_lid, uint8_t object_lid)
{
    // Allocate the response message
    ots_rsp_t *p_rsp = KE_MSG_ALLOC(OTS_RSP, PRF_DST_TASK(OTS),
                                    PRF_SRC_TASK(OTS), ots_rsp);

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->con_lid = con_lid;
        p_rsp->transfer_lid = transfer_lid;
        p_rsp->object_lid = object_lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Send a OTS_RSP(OTS_ADD) message
 *
 * @param[in] status            Status
 * @param[in] transfer_lid      Transfer local index
 * @param[in] start_handle      Start handle
 * @param[in] end_handle        End handle
 ****************************************************************************************
 */
__STATIC void ots_msg_send_add_rsp(uint16_t status, uint8_t transfer_lid,
                                   uint16_t start_handle, uint16_t end_handle)
{
    // Allocate the response message
    ots_add_rsp_t *p_rsp = KE_MSG_ALLOC(OTS_RSP, PRF_DST_TASK(OTS),
                                        PRF_SRC_TASK(OTS), ots_add_rsp);

    if (p_rsp != NULL)
    {
        p_rsp->req_code = OTS_ADD;
        p_rsp->status = status;
        p_rsp->transfer_lid = transfer_lid;
        p_rsp->start_handle = start_handle;
        p_rsp->end_handle = end_handle;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ(OTS_ADD) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_add_req_handler(ots_add_req_t const* p_req)
{
    // Transfer local index
    uint8_t transfer_lid;
    // Start handle
    uint16_t start_handle;
    // End handle
    uint16_t end_handle;
    // Call the native API function
    uint16_t status = ots_add(p_req->cfg_bf, p_req->nb_att_rsvd, p_req->oacp_features, p_req->olcp_features,
                              &transfer_lid, &start_handle, &end_handle);

    // Send the response
    ots_msg_send_add_rsp(status, transfer_lid, start_handle, end_handle);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ(OTS_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_restore_bond_data_req_handler(ots_restore_bond_data_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = ots_restore_bond_data(p_req->con_lid, p_req->transfer_lid, p_req->cli_cfg_bf, p_req->evt_cfg_bf,
                                            p_req->nb_changes, (const ots_changed_info_t*)&p_req->changed_info[0]);

    // Send the response
    ots_msg_send_rsp(p_req->req_code, status, p_req->con_lid, p_req->transfer_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ(OTS_OBJECT_ADD) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_object_add_req_handler(ots_object_add_req_t const* p_req)
{
    // Object local index
    uint8_t object_lid;
    // Call the native API function
    uint16_t status = ots_object_add((const ot_object_id_t*)&p_req->object_id, p_req->current_size,
                                     p_req->allocated_size, (const prf_date_time_t*)&p_req->first_created_time,
                                     (const prf_date_time_t*)&p_req->last_modified_time, p_req->properties,
                                     p_req->uuid_type, (const void*)&p_req->uuid, (uint8_t*)&object_lid);

    // Send the response
    ots_msg_send_rsp(p_req->req_code, status, 0, 0, object_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ(OTS_OBJECT_REMOVE) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_object_remove_req_handler(ots_object_remove_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = ots_object_remove(p_req->object_lid);

    // Send the response
    ots_msg_send_rsp(p_req->req_code, status, 0, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ(OTS_OBJECT_CHANGE) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_object_change_req_handler(ots_object_change_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = ots_object_change(p_req->con_lid, p_req->transfer_lid, p_req->object_lid);

    // Send the response
    ots_msg_send_rsp(p_req->req_code, status, p_req->con_lid, p_req->transfer_lid, p_req->object_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ(OTS_OBJECT_CHANGED) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_object_changed_req_handler(ots_object_changed_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = ots_object_changed(p_req->flags, (const ot_object_id_t*)&p_req->object_id);

    // Send the response
    ots_msg_send_rsp(p_req->req_code, status, 0, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ(OTS_SET) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_set_req_handler(ots_set_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = ots_set(p_req->object_lid, p_req->set_type, p_req->value.current_size);

    // Send the response
    ots_msg_send_rsp(p_req->req_code, status, 0, 0, p_req->object_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ(OTS_SET_TIME) message
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_set_time_req_handler(ots_set_time_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = ots_set_time(p_req->object_lid, (const prf_date_time_t*)&p_req->time);

    // Send the response
    ots_msg_send_rsp(p_req->req_code, status, 0, 0, p_req->object_lid);
}

/**
 ****************************************************************************************
 * @brief Default request handler
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_dflt_req_handler(ots_req_t const* p_req)
{
    // Send the response
    ots_msg_send_rsp(p_req->req_code, PRF_ERR_REQ_DISALLOWED, 0, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_GET_NAME) message
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_get_name_cfm_handler(ots_get_name_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_get_name(p_cfm->status, p_cfm->con_lid,
                     p_cfm->token, p_cfm->name_len, (const uint8_t*)p_cfm->name);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_SET_NAME) message
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_set_name_cfm_handler(ots_set_name_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_set_name(p_cfm->status, p_cfm->con_lid, p_cfm->token);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_OBJECT_CONTROL), OTS_CFM(OTS_OBJECT_CREATE),
 * OTS_CFM(OTS_OBJECT_MANIPULATE) messages
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_object_control_cfm_handler(ots_object_control_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_object_control(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid,
                           p_cfm->token, p_cfm->opcode, p_cfm->result_code, p_cfm->checksum);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_OBJECT_EXECUTE) message
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_object_execute_cfm_handler(ots_object_execute_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_object_execute(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->token,
                           p_cfm->result_code, p_cfm->rsp_len, (const uint8_t*)p_cfm->rsp);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_FILTER_GET) message and following filer values:
 *     - OTP_FILTER_TYPE_NO_FILTER
 *     - OTP_FILTER_TYPE_MARKED_OBJECTS
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_filter_get_empty_cfm_handler(ots_filter_get_empty_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_filter_get(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid,
                       p_cfm->ots_token, p_cfm->filter_val);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_FILTER_GET) message and following filer values:
 *     - OTP_FILTER_TYPE_CREATED_BETW
 *     - OTP_FILTER_TYPE_MODIFIED_BETW
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_filter_get_time_cfm_handler(ots_filter_get_time_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_filter_get_time(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->ots_token,
                            p_cfm->filter_val, (const prf_date_time_t*)&p_cfm->time_start,
                            (const prf_date_time_t*)&p_cfm->time_end);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_FILTER_GET) message and following filer values:
 *     - OTP_FILTER_TYPE_CURRENT_SIZE_BETW
 *     - OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_filter_get_size_cfm_handler(ots_filter_get_size_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_filter_get_size(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->ots_token,
                            p_cfm->filter_val, p_cfm->size_min, p_cfm->size_max);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_FILTER_GET) message and following filer values:
 *     - OTP_FILTER_TYPE_NAME_STARTS_WITH
 *     - OTP_FILTER_TYPE_NAME_ENDS_WITH
 *     - OTP_FILTER_TYPE_NAME_CONTAINS
 *      -OTP_FILTER_TYPE_NAME_IS_EXACTLY
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_filter_get_name_cfm_handler(ots_filter_get_name_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_filter_get_name(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->ots_token,
                            p_cfm->filter_val, p_cfm->name_len, (const uint8_t*)p_cfm->name);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_FILTER_GET) message and OTP_FILTER_TYPE_OBJECT_TYPE
 * filer value
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_filter_get_type_cfm_handler(ots_filter_get_type_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_filter_get_type(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid,
                            p_cfm->ots_token, p_cfm->uuid_type, (const void*)&p_cfm->uuid);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_LIST_CONTROL), OTS_CFM(OTS_LIST_GOTO) messages
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_list_control_cfm_handler(ots_list_control_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_list_control(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid,
                         p_cfm->token, p_cfm->opcode, p_cfm->result_code, p_cfm->nb_object);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_FILTER_SET), OTS_CFM(OTS_FILET_SET_NAME),
 * OTS_CFM(OTS_FILET_SET_TIME), OTS_CFM(OTS_FILET_SET_SIZE), OTS_CFM(OTS_FILET_SET_TYPE)
 * messages
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_filter_set_cfm_handler(ots_filter_set_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_filter_set(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->token);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM(OTS_COC_CONNECT) message
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_coc_connect_cfm_handler(ots_coc_connect_cfm_t const* p_cfm)
{
    // Call the native API function
    ots_cfm_coc_connect(p_cfm->status, p_cfm->con_lid,
                        p_cfm->token, p_cfm->local_max_sdu);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CMD(OTS_COC_DISCONNECT) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_coc_disconnect_cmd_handler(ots_coc_disconnect_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = ots_coc_disconnect(p_cmd->con_lid);

    if (status != GAP_ERR_NO_ERROR)
    {
        ots_msg_cb_cmp_evt(OTS_COC_DISCONNECT, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CMD(OTS_COC_SEND) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_coc_send_cmd_handler(ots_coc_send_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = ots_coc_send(p_cmd->con_lid, p_cmd->length, (const uint8_t*)p_cmd->sdu);

    if (status != GAP_ERR_NO_ERROR)
    {
        ots_msg_cb_cmp_evt(OTS_COC_SEND, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CMD(OTS_COC_RELEASE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_coc_release_cmd_handler(ots_coc_release_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = ots_coc_release(p_cmd->con_lid);

    ots_msg_cb_cmp_evt(OTS_COC_RELEASE, status, p_cmd->con_lid);
}

/**
 ****************************************************************************************
 * @brief Default command handler
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void ots_msg_dflt_cmd_handler(ots_cmd_t const* p_cmd)
{
    ots_msg_cb_cmp_evt(p_cmd->cmd_code, PRF_ERR_REQ_DISALLOWED, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CMD message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_cmd         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int ots_msg_cmd_handler(ke_msg_id_t const msg_id, ots_cmd_t const* p_cmd,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_cmd->cmd_code)
    {
        case (OTS_COC_DISCONNECT):
        {
            ots_msg_coc_disconnect_cmd_handler((ots_coc_disconnect_cmd_t const*)p_cmd);
        } break;

        case (OTS_COC_SEND):
        {
            ots_msg_coc_send_cmd_handler((ots_coc_send_cmd_t const*)p_cmd);
        } break;

        case (OTS_COC_RELEASE):
        {
            ots_msg_coc_release_cmd_handler((ots_coc_release_cmd_t const*)p_cmd);
        } break;

        default:
        {
            ots_msg_dflt_cmd_handler(p_cmd);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_REQ message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_req         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int ots_msg_req_handler(ke_msg_id_t const msg_id, ots_req_t const* p_req,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_req->req_code)
    {
        case (OTS_ADD):
        {
            ots_msg_add_req_handler((ots_add_req_t const*)p_req);
        } break;

        case (OTS_RESTORE_BOND_DATA):
        {
            ots_msg_restore_bond_data_req_handler((ots_restore_bond_data_req_t const*)p_req);
        } break;

        case (OTS_OBJECT_ADD):
        {
            ots_msg_object_add_req_handler((ots_object_add_req_t const*)p_req);
        } break;

        case (OTS_OBJECT_REMOVE):
        {
            ots_msg_object_remove_req_handler((ots_object_remove_req_t const*)p_req);
        } break;

        case (OTS_OBJECT_CHANGE):
        {
            ots_msg_object_change_req_handler((ots_object_change_req_t const*)p_req);
        } break;

        case (OTS_OBJECT_CHANGED):
        {
            ots_msg_object_changed_req_handler((ots_object_changed_req_t const*)p_req);
        } break;

        case (OTS_SET):
        {
            ots_msg_set_req_handler((ots_set_req_t const*)p_req);
        } break;

        case (OTS_SET_TIME):
        {
            ots_msg_set_time_req_handler((ots_set_time_req_t const*)p_req);
        } break;

        default:
        {
            ots_msg_dflt_req_handler(p_req);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handler for OTS_CFM message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_req         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int ots_msg_cfm_handler(ke_msg_id_t const msg_id, ots_cfm_t const* p_cfm,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_cfm->req_ind_code)
    {
        case (OTS_GET_NAME):
        {
            ots_msg_get_name_cfm_handler((ots_get_name_cfm_t const*)p_cfm);
        } break;

        case (OTS_SET_NAME):
        {
            ots_msg_set_name_cfm_handler((ots_set_name_cfm_t const*)p_cfm);
        } break;

        case (OTS_OBJECT_CREATE):
        case (OTS_OBJECT_MANIPULATE):
        case (OTS_OBJECT_CONTROL):
        {
            ots_msg_object_control_cfm_handler((ots_object_control_cfm_t const*)p_cfm);
        } break;

        case (OTS_OBJECT_EXECUTE):
        {
            ots_msg_object_execute_cfm_handler((ots_object_execute_cfm_t const*)p_cfm);

        } break;

        case (OTS_FILTER_GET):
        {
            switch (((ots_filter_get_empty_cfm_t const*)p_cfm)->filter_val)
            {
                case (OTP_FILTER_TYPE_NO_FILTER):
                case (OTP_FILTER_TYPE_MARKED_OBJECTS):
                {
                    ots_msg_filter_get_empty_cfm_handler((ots_filter_get_empty_cfm_t const*)p_cfm);
                } break;

                case (OTP_FILTER_TYPE_CREATED_BETW):
                case (OTP_FILTER_TYPE_MODIFIED_BETW):
                {
                    ots_msg_filter_get_time_cfm_handler((ots_filter_get_time_cfm_t const*)p_cfm);
                } break;

                case (OTP_FILTER_TYPE_CURRENT_SIZE_BETW):
                case (OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW):
                {
                    ots_msg_filter_get_size_cfm_handler((ots_filter_get_size_cfm_t const*)p_cfm);
                } break;

                case (OTP_FILTER_TYPE_NAME_STARTS_WITH):
                case (OTP_FILTER_TYPE_NAME_ENDS_WITH):
                case (OTP_FILTER_TYPE_NAME_CONTAINS):
                case (OTP_FILTER_TYPE_NAME_IS_EXACTLY):
                {
                    ots_msg_filter_get_name_cfm_handler((ots_filter_get_name_cfm_t const*)p_cfm);
                } break;

                case (OTP_FILTER_TYPE_OBJECT_TYPE):
                {
                    ots_msg_filter_get_type_cfm_handler((ots_filter_get_type_cfm_t const*)p_cfm);
                } break;

                default:
                {
                    // Do nothing
                } break;
            }
        } break;

        case (OTS_LIST_CONTROL):
        case (OTS_LIST_GOTO):
        {
            ots_msg_list_control_cfm_handler((ots_list_control_cfm_t const*)p_cfm);
        } break;

        case (OTS_FILTER_SET):
        case (OTS_FILTER_SET_NAME):
        case (OTS_FILTER_SET_TIME):
        case (OTS_FILTER_SET_SIZE):
        case (OTS_FILTER_SET_TYPE):
        {
            ots_msg_filter_set_cfm_handler((ots_filter_set_cfm_t const*)p_cfm);
        } break;

        case (OTS_COC_CONNECT):
        {
            ots_msg_coc_connect_cfm_handler((ots_coc_connect_cfm_t const*)p_cfm);
        } break;

        default:
        {
            // Do nothing
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}
#endif // (BLE_HL_MSG_API)

/**
 ****************************************************************************************
 * @brief Default handler for unknown messages
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_msg         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int ots_msg_dflt_handler(ke_msg_id_t const msg_id, void const* p_msg,
                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    #if (BLE_HL_MSG_API)
    // Allocate the indication message
    ots_unknown_msg_ind_t *p_ind = KE_MSG_ALLOC(OTS_IND, src_id,
                                                PRF_SRC_TASK(OTS), ots_unknown_msg_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = OTS_UNKNOWN_MSG;
        p_ind->msg_id = msg_id;

        // Send the message
        ke_msg_send(p_ind);
    }
    #endif // (BLE_HL_MSG_API)

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/// Default State handlers definition
KE_MSG_HANDLER_TAB(ots)
{
    // Note: all messages must be sorted in ID ascending order
    #if (BLE_HL_MSG_API)
    {OTS_CMD, (ke_msg_func_t)ots_msg_cmd_handler},
    {OTS_REQ, (ke_msg_func_t)ots_msg_req_handler},
    {OTS_CFM, (ke_msg_func_t)ots_msg_cfm_handler},
    #endif // (BLE_HL_MSG_API)
    {KE_MSG_DEFAULT_HANDLER, (ke_msg_func_t)ots_msg_dflt_handler},
};

/*
 * PROFILE MANAGER CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when profile is added
 *
 * @param[out] p_env            Collector or Service allocated environment data.
 * @param[in|out] p_start_hdl   Service start handle (0 - dynamically allocated), only applies for services.
 * @param[in] sec_lvl           Security level (@see enum gatt_svc_info_bf)
 * @param[in] user_prio         GATT User priority
 * @param[in] p_param           Configuration parameters of profile collector or service (32 bits aligned)
 * @param[in] p_cb              Callback structure that handles event from profile
 *
 * @return status code to know if profile initialization succeed or not.
 ****************************************************************************************
 */
__STATIC uint16_t ots_cb_prf_init(prf_data_t *p_env, uint16_t *p_start_hdl, uint8_t sec_lvl,
                                  uint8_t user_prio, ots_cfg_t *p_params, const ots_cb_t* p_cb)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Environment structure
        ots_env_t* p_ots_env;
        // Size of environment to allocated
        uint16_t size;
        // Size of Object list
        uint16_t size_objects;
        // SPSM security level
        uint16_t spsm_sec_lvl = 0;

        #if (BLE_HL_MSG_API)
        if (p_cb == NULL)
        {
            p_cb = &ots_msg_cb;
        }
        #endif //(BLE_HL_MSG_API)

        // Check provided parameters
        if ((p_cb == NULL)
                || (p_params == NULL)
                || (p_cb->cb_bond_data == NULL)
                || (p_cb->cb_coc_connected == NULL)
                || (p_cb->cb_coc_disconnected == NULL)
                || (p_cb->cb_coc_data == NULL)
                || (p_cb->cb_get_name == NULL)
                || (p_cb->cb_set_name == NULL)
                || (p_cb->cb_object_create == NULL)
                || (p_cb->cb_object_execute == NULL)
                || (p_cb->cb_object_manipulate == NULL)
                || (p_cb->cb_object_control == NULL)
                || (p_cb->cb_filter_get == NULL)
                || (p_cb->cb_list == NULL)
                || (p_cb->cb_filter_set == NULL)
                || (p_cb->cb_coc_connect == NULL)
                || (p_cb->cb_cmp_evt == NULL)
                || (p_params->nb_transfers == 0))
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // Allocate environment
        size = sizeof(ots_env_t) + (p_params->nb_transfers * sizeof(ots_transfer_t));
        p_ots_env = (ots_env_t*)ke_malloc(size, KE_MEM_ENV);

        if (p_ots_env == NULL)
        {
            status = GAP_ERR_INSUFF_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_ots_env, 0, size);

        // Allocate Object list
        size_objects = sizeof(ots_object_t) * 2 * p_params->nb_transfers;
        p_ots_env->p_objects = (ots_object_t*)ke_malloc(size_objects, KE_MEM_ENV);

        if (p_ots_env->p_objects == NULL)
        {
            // Free the environment
            ke_free(p_ots_env);

            status = GAP_ERR_INSUFF_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_ots_env->p_objects, 0, size_objects);

        // Register as GATT User
        status = gatt_user_srv_register(L2CAP_LE_MTU_MIN, 0, &ots_cb_gatt, &p_ots_env->user_lid);

        if (status != GAP_ERR_NO_ERROR)
        {
            // Free the Object list
            ke_free(p_ots_env->p_objects);

            // Free the environment
            ke_free(p_ots_env);
            break;
        }

        // Retrieve security level parameters
        SETB(spsm_sec_lvl, L2CAP_COC_EKS,  GETB(sec_lvl, GATT_SVC_EKS));
        SETF(spsm_sec_lvl, L2CAP_COC_AUTH, GETF(sec_lvl, GATT_SVC_AUTH));

        // Register SPSM to accept L2cap connection oriented channels
        status = l2cap_coc_spsm_add(OTS_SPSM, spsm_sec_lvl, &ots_spsm_cb);

        if (status == GAP_ERR_NO_ERROR)
        {
            // Transfer local index
            uint8_t transfer_lid;
            // Connection local index
            uint8_t con_lid;

            // Keep provided information
            p_ots_env->p_cb = p_cb;
            p_ots_env->nb_transfers = p_params->nb_transfers;
            p_ots_env->nb_objects_max = 2 * p_params->nb_transfers;

            for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
            {
                // Initialize channel local indexes with invalid value
                p_ots_env->chan_lid[con_lid] = L2CAP_INVALID_CHAN_LID;
                // Initialize Object Action Control Point timer
                co_time_timer_init(&(p_ots_env->oacp_info[con_lid].timer), (co_time_timer_cb)ots_oacp_timer_handler,
                                   (uint8_t*) ((uint32_t) con_lid));
                // Initialize RX queue
                co_list_init(&(p_ots_env->rx_buf_queue[con_lid]));
            }

            #if (BLE_HL_MSG_API)
            p_env->desc.msg_handler_tab = ots_msg_handler_tab;
            p_env->desc.msg_cnt = ARRAY_LEN(ots_msg_handler_tab);
            #endif // (BLE_HL_MSG_API)

            for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
            {
                // Pointer to Object Transfer information structure
                ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];
                // Connection local index
                uint8_t con_lid;

                // Set local index
                p_transfer_info->transfer_lid = transfer_lid;
                // Initialize indication queue
                co_list_init(&p_transfer_info->ind_queue);

                // Initialize Object local indexes with invalid value
                for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
                {
                    p_transfer_info->object_lids[con_lid] = OTP_INVALID_LID;
                }
            }

            // Keep allocated environment
            p_env->p_env = (prf_hdr_t *)p_ots_env;
        }
        else
        {
            // Unregister GATT
            gatt_user_unregister(p_ots_env->user_lid);

            // Free the Object list
            ke_free(p_ots_env->p_objects);

            // Free the environment
            ke_free(p_ots_env);
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Callback function called when profile is removed.
 *
 * @param[in|out] p_env     Pointer to Environment data structure
 * @param[in] reason        Destroy reason (@see enum prf_destroy_reason)
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t ots_cb_prf_destroy(prf_data_t *p_env, uint8_t reason)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);

    if (p_ots_env != NULL)
    {
        if (reason != PRF_DESTROY_RESET)
        {
            status = gatt_user_unregister(p_ots_env->user_lid);
        }

        if (status == GAP_ERR_NO_ERROR)
        {
            // Transfer local index
            uint8_t transfer_lid;
            // Connection local index
            uint8_t con_lid;

            for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
            {
                // Pointer to Object Transfer information structure
                ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

                if (GETB(p_transfer_info->status_bf, OTS_TRANSFER_STATUS_ADDED))
                {
                    // Release all buffer in indication queue
                    while (!co_list_is_empty(&p_transfer_info->ind_queue))
                    {
                        co_buf_release((co_buf_t*)co_list_pop_front(&p_transfer_info->ind_queue));
                    }
                }

                for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
                {
                    // Clear information for the connection
                    p_transfer_info->cli_cfg_bf[con_lid] = 0;
                    // Unbind object with the client
                    p_transfer_info->object_lids[con_lid] = OTP_INVALID_LID;
                }
            }

            for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
            {
                // Clean-up of the COC channel information
                ots_chan_info_cleanup(con_lid, p_ots_env);
                // Clean-up of OACP information
                ots_oacp_info_cleanup(con_lid, p_ots_env);
            }

            // Free allocated object metadata
            ke_free(p_ots_env->p_objects);

            p_env->p_env = NULL;
            ke_free(p_ots_env);
        }
    }

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback function called when an ACL connection has been established
 *
 * @param[in|out]    p_env        Pointer to Environment data structure
 * @param[in]        con_lid      Connection local index
 * @param[in]        p_con_param  Pointer to connection parameters information
 ****************************************************************************************
 */
__STATIC void ots_cb_prf_con_create(prf_data_t *p_env, uint8_t con_lid, const gap_con_param_t* p_con_param)
{
    // Nothing to be done
}

/**
 ****************************************************************************************
 * @brief Callback function called when an ACL connection has been disconnected
 *
 * @param[in|out] p_env     Pointer to Environment data structure
 * @param[in] con_lid       Connection local index
 * @param[in] reason        Disconnection reason
 ****************************************************************************************
 */
__STATIC void ots_cb_prf_con_cleanup(prf_data_t *p_env, uint8_t con_lid, uint16_t reason)
{
    // Pointer to Environment structure
    ots_env_t* p_ots_env = PRF_ENV_GET(OTS, ots);
    // Transfer local index
    uint8_t transfer_lid;

    if (p_ots_env != NULL)
    {
        for (transfer_lid = 0; transfer_lid < p_ots_env->nb_transfers; transfer_lid++)
        {
            // Pointer to Object Transfer information structure
            ots_transfer_t* p_transfer_info = &p_ots_env->transfer_info[transfer_lid];

            // Clear information for the connection
            p_transfer_info->cli_cfg_bf[con_lid] = 0;
            // Unbind object with the client
            p_transfer_info->object_lids[con_lid] = OTP_INVALID_LID;
        }

        // Clean-up of the COC channel information
        ots_chan_info_cleanup(con_lid, p_ots_env);
        // Clean-up of timer
        ots_oacp_info_cleanup(con_lid, p_ots_env);
    }
}

/// Set of callback functions for the Profile Manager
const prf_task_cbs_t ots_cb_prf =
{
    .cb_init          = (prf_init_cb)ots_cb_prf_init,
    .cb_destroy       = ots_cb_prf_destroy,
    .cb_con_create    = ots_cb_prf_con_create,
    .cb_con_cleanup   = ots_cb_prf_con_cleanup,
    .cb_con_upd       = NULL,
};

/**
 ****************************************************************************************
 * @brief Get set of callback functions for the Profile Manager
 *
 * @return Pointer to set of callback functions for the Profile Manager
 ****************************************************************************************
 */
const prf_task_cbs_t *ots_prf_itf_get(void)
{
    return (&ots_cb_prf);
}

#endif //(BLE_OT_SERVER)

/// @} OTS
