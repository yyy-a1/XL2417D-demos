/**
 ****************************************************************************************
 *
 * @file acc_tbs.c
 *
 * @brief Audio Content Control - Telephone Bearer Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_TBS Audio Content Control - Telephone Bearer Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "acc_tbs.h"         // Telephone Bearer Server Definitions

#if (GAF_ACC_TBS)

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions
#include "co_time.h"         // Common Timer Definitions
#include "co_endian.h"       // Common Endianness Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Mask for Client Configuration bit field value
#define ACC_TBS_CLI_CFG_BF_MASK     (CO_BIT(ACC_TB_CHAR_TYPE_PROV_NAME)             \
                                        | CO_BIT(ACC_TB_CHAR_TYPE_TECHNO)           \
                                        | CO_BIT(ACC_TB_CHAR_TYPE_CURR_CALLS_LIST)  \
                                        | CO_BIT(ACC_TB_CHAR_TYPE_STATUS_FLAGS)     \
                                        | CO_BIT(ACC_TB_CHAR_TYPE_CALL_STATE)       \
                                        | CO_BIT(ACC_TB_CHAR_TYPE_CALL_CTL_PT)      \
                                        | CO_BIT(ACC_TB_CHAR_TYPE_TERM_REASON)      \
                                        | CO_BIT(ACC_TB_CHAR_TYPE_INCOMING_CALL))

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Optional characteristic type values
enum acc_tbs_opt_char_type
{
    /// Bearer Signal Strength characteristic
    ACC_TBS_OPT_CHAR_TYPE_SIGN_STRENGTH = 0,
    /// Bearer Signal Strength Reporting Interval characteristic
    ACC_TBS_OPT_CHAR_TYPE_SIGN_STRENGTH_INTV,
    /// Incoming Call Target Bearer URI characteristic
    ACC_TBS_OPT_CHAR_TYPE_IN_TGT_CALLER_ID,
    /// Call Friendly Name characteristic
    ACC_TBS_OPT_CHAR_TYPE_CALL_FRIENDLY_NAME,

    ACC_TBS_OPT_CHAR_MAX,
};

/// Index of attributes for Telephone Bearer Service
enum acc_tbs_att
{
    /// Telephone Bearer Service Declaration
    ACC_TBS_ATT_SVC,

    /// Bearer Provider Name Characteristic Declaration
    ACC_TBS_ATT_PROV_NAME_CHAR,
    /// Bearer Provider Name Characteristic Value
    ACC_TBS_ATT_PROV_NAME_VAL,
    /// Bearer Provider Name Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_PROV_NAME_CFG,

    /// Bearer UCI Characteristic Declaration
    ACC_TBS_ATT_UCI_CHAR,
    /// Bearer UCI Characteristic Value
    ACC_TBS_ATT_UCI_VAL,

    /// Bearer Technology Characteristic Declaration
    ACC_TBS_ATT_TECHNO_CHAR,
    /// Bearer Technology Characteristic Value
    ACC_TBS_ATT_TECHNO_VAL,
    /// Bearer Technology Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_TECHNO_CFG,

    /// Bearer List Current Calls Characteristic Declaration
    ACC_TBS_ATT_CURR_CALLS_LIST_CHAR,
    /// Bearer List Current Calls Characteristic Value
    ACC_TBS_ATT_CURR_CALLS_LIST_VAL,
    /// Bearer List Current Calls Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_CURR_CALLS_LIST_CFG,

    /// Content Control ID Characteristic Declaration
    ACC_TBS_ATT_CCID_CHAR,
    /// Content Control ID Characteristic Value
    ACC_TBS_ATT_CCID_VAL,

    /// Status Flags Characteristic Declaration
    ACC_TBS_ATT_STATUS_FLAGS_CHAR,
    /// Status Flags Characteristic Value
    ACC_TBS_ATT_STATUS_FLAGS_VAL,
    /// Status Flags Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_STATUS_FLAGS_CFG,

    /// Call State Characteristic Declaration
    ACC_TBS_ATT_CALL_STATE_CHAR,
    /// Call State Characteristic Value
    ACC_TBS_ATT_CALL_STATE_VAL,
    /// Call State Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_CALL_STATE_CFG,

    /// Call Control Point Characteristic Declaration
    ACC_TBS_ATT_CALL_CP_CHAR,
    /// Call Control Point Characteristic Value
    ACC_TBS_ATT_CALL_CP_VAL,
    /// Call Control Point Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_CALL_CP_CFG,

    /// Call Control Point Optional Opcodes Characteristic Declaration
    ACC_TBS_ATT_CALL_CP_OPT_OPCODES_CHAR,
    /// Call Control Point Optional Opcodes Characteristic Value
    ACC_TBS_ATT_CALL_CP_OPT_OPCODES_VAL,

    /// Termination Reason Characteristic Declaration
    ACC_TBS_ATT_TERM_REASON_CHAR,
    /// Termination Reason Characteristic Value
    ACC_TBS_ATT_TERM_REASON_VAL,
    /// Termination Reason Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_TERM_REASON_CFG,

    /// Incoming Call Characteristic Declaration
    ACC_TBS_ATT_INCOMING_CALL_CHAR,
    /// Incoming Call Characteristic Value
    ACC_TBS_ATT_INCOMING_CALL_VAL,
    /// Incoming Call Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_INCOMING_CALL_CFG,

    /// Bearer URI Schemes Supported List Characteristic Declaration
    ACC_TBS_ATT_URI_SCHEMES_LIST_CHAR,
    /// Bearer URI Schemes Supported List Characteristic Value
    ACC_TBS_ATT_URI_SCHEMES_LIST_VAL,

    /// Minimum number of attributes that can be present in the service
    ACC_TBS_ATT_MIN_NB,

    /// Bearer URI Schemes Supported List Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_URI_SCHEMES_LIST_CFG = ACC_TBS_ATT_MIN_NB,

    /// Bearer Signal Strength Characteristic Declaration
    ACC_TBS_ATT_SIGN_STRENGTH_CHAR,
    /// Bearer Signal Strength Characteristic Value
    ACC_TBS_ATT_SIGN_STRENGTH_VAL,
    /// Bearer Signal Strength Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_SIGN_STRENGTH_CFG,

    /// Bearer Signal Strength Report Interval Characteristic Declaration
    ACC_TBS_ATT_SIGN_STRENGTH_INTV_CHAR,
    /// Bearer Signal Strength Report Interval Characteristic Value
    ACC_TBS_ATT_SIGN_STRENGTH_INTV_VAL,

    /// Incoming Call Target Bearer URI Characteristic Declaration
    ACC_TBS_ATT_IN_TGT_CALLER_ID_CHAR,
    /// Incoming Call Target Bearer URI Characteristic Value
    ACC_TBS_ATT_IN_TGT_CALLER_ID_VAL,
    /// Incoming Call Target Bearer URI Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_IN_TGT_CALLER_ID_CFG,

    /// Call Friendly Name Characteristic Declaration
    ACC_TBS_ATT_CALL_FRIENDLY_NAME_CHAR,
    /// Call Friendly Name Characteristic Value
    ACC_TBS_ATT_CALL_FRIENDLY_NAME_VAL,
    /// Call Friendly Name Characteristic Client Characteristic Configuration Descriptor
    ACC_TBS_ATT_CALL_FRIENDLY_NAME_CFG,

    /// Maximum number of attributes that can be present in the service
    ACC_TBS_ATT_MAX_NB,
};

/// Call status bit field meaning
enum acc_tbs_call_status_bf
{
    /// Indicate if Call information structure has been dynamically allocated
    ACC_TBS_CALL_STATUS_DYN_ALLOC_POS = 0,
    ACC_TBS_CALL_STATUS_DYN_ALLOC_BIT = CO_BIT(ACC_TBS_CALL_STATUS_DYN_ALLOC_POS),

    /// Indicate if confirmation for outgoing call is expected from application
    ACC_TBS_CALL_STATUS_OUTGOING_CFM_EXP_POS = 1,
    ACC_TBS_CALL_STATUS_OUTGOING_CFM_EXP_BIT = CO_BIT(ACC_TBS_CALL_STATUS_OUTGOING_CFM_EXP_POS),
};

/// Bearer status bit field meaning
enum acc_tbs_bearer_status_bf
{
    /// Indicate if a notification is being sent
    ACC_TBS_BEARER_STATUS_SENDING_NTF_POS = 0,
    ACC_TBS_BEARER_STATUS_SENDING_NTF_BIT = CO_BIT(ACC_TBS_BEARER_STATUS_SENDING_NTF_POS),
};

/// Dummy value provided to GATT for sending of notifications
enum acc_tbs_gatt_dummy_ntf
{
    /// Bearer local index
    ACC_TBS_GATT_DUMMY_NTF_BEARER_LID_LSB = 0,
    ACC_TBS_GATT_DUMMY_NTF_BEARER_LID_MASK = 0x00FF,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Call information structure
typedef struct acc_tbs_call
{
    /// List header
    co_list_hdr_t hdr;
    /// Call index
    uint8_t id;
    /// Call state
    uint8_t state;
    /// Call flags
    uint8_t flags;
    /// Status bit field
    uint8_t status_bf;
    /// URI length
    uint8_t uri_len;
    /// Bearer local index
    uint8_t bearer_lid;
    /// URI
    uint8_t uri[__ARRAY_EMPTY];
} acc_tbs_call_t;

/// Signal Strength Reporting information structure
typedef struct acc_tbs_sign_strength_rep
{
    /// Signal strength reporting timer
    co_time_timer_t timer_report;
    /// Signal Strength Reporting Interval in seconds
    uint8_t sign_strength_intv_s;
    /// Last notified signal strength value
    uint8_t last_sign_strength;
    /// Bearer local index
    uint8_t bearer_lid;
    /// Connection local index
    uint8_t con_lid;
} acc_tbs_sign_strength_rep_t;

/// Connection information structure (Bearer Signal Strength characteristic not supported)
typedef struct acc_tbs_con
{
    /// Client configuration bit field
    uint16_t cli_cfg_bf;
} acc_tbs_con_t;

/// Bearer information structure
typedef struct acc_tbs_bearer
{
    /// Pointer to Signal Strength Reporting information structure
    acc_tbs_sign_strength_rep_t* p_signal_strength_rep;
    /// Pointer to Connection information structures
    acc_tbs_con_t con_info[BLE_CONNECTION_MAX];
    /// Notification queue
    co_list_t queue_ntf;
    /// Write queue
    co_list_t queue_wr;
    /// List of Call information structure
    co_list_t list_call;
    /// Pointer to currently exposed incoming call
    acc_tbs_call_t* p_in_call_info;
    /// Pointer to currently exposed call
    acc_tbs_call_t* p_call_info;
    /// Start handle
    uint16_t shdl;
    /// End handle
    uint16_t ehdl;
    /// Offset of optional characteristic value attributes in the service
    uint8_t offset[ACC_TBS_OPT_CHAR_MAX];
    /// Bearer local index
    uint8_t lid;
    /// Number of calls
    uint8_t nb_calls;
    /// Configuration bit field
    uint8_t cfg_bf;
    /// CCID
    uint8_t ccid;
    /// Optional operation codes
    uint8_t opt_opcodes_bf;
    /// Status bit field
    uint8_t status_bf;
    /// Status Flags
    uint8_t status_flags;
    /// Bearer Technology
    uint8_t techno;
    /// Signal Strength
    uint8_t sign_strength;
    /// Termination reason
    uint8_t reason;
    /// Length of Bearer UCI value
    uint8_t uci_len;
    /// Bearer UCI value
    uint8_t uci[__ARRAY_EMPTY];
} acc_tbs_bearer_t;

/// Buffer Metadata structure for a buffer containing a written value
typedef struct acc_tbs_buf_metadata_wr
{
    /// Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    /// Pointer to Call information structure
    acc_tbs_call_t* p_call_info;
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
    /// Operation code
    uint8_t opcode;
} acc_tbs_buf_metadata_wr_t;

/// Buffer Metadata structure for a buffer containing a notified value
typedef struct acc_tbs_buf_metadata_ntf
{
    /// Attribute handle
    uint16_t hdl;
    /// Bearer local index
    uint8_t bearer_lid;
    /// Characteristic type
    uint8_t char_type;
    /// Notification policy
    uint8_t ntf_policy;
    /// Connection local index
    uint8_t con_lid;
} acc_tbs_buf_metadata_ntf_t;

/// Telephone Bearer Server environment structure
typedef struct acc_tbs_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const acc_tbs_cb_t* p_cb;
    /// Pool of available Call information structures
    co_list_t pool_call;
    /// GATT User local index
    uint8_t user_lid;
    /// Maximum length of Incoming or Outgoing URI
    uint8_t uri_len_max;
    /// Maximum URI length allowed for pre-allocated Call structures
    uint8_t pool_uri_len;
    /// Number of bearers
    uint8_t nb_bearers;
    /// Call ID
    uint8_t call_id;
    /// Pointer to Bearer information structures
    acc_tbs_bearer_t* p_bearer_info[__ARRAY_EMPTY];
} acc_tbs_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Pointer to Telephone Bearer Server environment
__STATIC acc_tbs_env_t* p_tbs_env;

/// Telephone Bearer Service content description
__STATIC const gatt_att16_desc_t acc_tbs_att[ACC_TBS_ATT_MAX_NB] =
{
    /// Telephone Bearer Service Declaration
    [ACC_TBS_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// Bearer Provider Name Characteristic Declaration
    [ACC_TBS_ATT_PROV_NAME_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Bearer Provider Name Characteristic Value
    [ACC_TBS_ATT_PROV_NAME_VAL] = {GATT_CHAR_TBS_PROV_NAME, PROP(RD) | PROP(N), 0},
    /// Bearer Provider Name Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_PROV_NAME_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                   OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Bearer UCI Characteristic Declaration
    [ACC_TBS_ATT_UCI_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Bearer UCI Characteristic Value
    [ACC_TBS_ATT_UCI_VAL] = {GATT_CHAR_TBS_UCI, PROP(RD), 0},

    /// Bearer Technology Characteristic Declaration
    [ACC_TBS_ATT_TECHNO_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Bearer Technology Characteristic Value
    [ACC_TBS_ATT_TECHNO_VAL] = {GATT_CHAR_TBS_TECHNO, PROP(RD) | PROP(N),
                                OPT(NO_OFFSET) | ACC_TB_TECHNO_LEN},
    /// Bearer Technology Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_TECHNO_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Bearer List Current Calls Characteristic Declaration
    [ACC_TBS_ATT_CURR_CALLS_LIST_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Bearer List Current Calls Characteristic Value
    [ACC_TBS_ATT_CURR_CALLS_LIST_VAL] = {GATT_CHAR_TBS_CURR_CALLS_LIST, PROP(RD) | PROP(N), 0},
    /// Bearer List Current Calls Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_CURR_CALLS_LIST_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                         OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Content Control ID Characteristic Declaration
    [ACC_TBS_ATT_CCID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Content Control ID Characteristic Value
    [ACC_TBS_ATT_CCID_VAL] = {GATT_CHAR_CCID, PROP(RD), OPT(NO_OFFSET) | GATT_CCID_LEN},

    /// Status Flags Characteristic Declaration
    [ACC_TBS_ATT_STATUS_FLAGS_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Status Flags Characteristic Value
    [ACC_TBS_ATT_STATUS_FLAGS_VAL] = {GATT_CHAR_TBS_STATUS_FLAGS, PROP(RD) | PROP(N),
                                      OPT(NO_OFFSET) | ACC_TB_STATUS_FLAGS_LEN},
    /// Status Flags Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_STATUS_FLAGS_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                      OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Call State Characteristic Declaration
    [ACC_TBS_ATT_CALL_STATE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Call State Characteristic Value
    [ACC_TBS_ATT_CALL_STATE_VAL] = {GATT_CHAR_TBS_CALL_STATE, PROP(RD) | PROP(N), 0},
    /// Call State Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_CALL_STATE_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                    OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Call Control Point Characteristic Declaration
    [ACC_TBS_ATT_CALL_CP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Call Control Point Characteristic Value
    [ACC_TBS_ATT_CALL_CP_VAL] = {GATT_CHAR_TBS_CALL_CP, PROP(N) | PROP(WC) | PROP(WR), 64},
    /// Call Control Point Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_CALL_CP_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                 OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Call Control Point Optional Opcodes Characteristic Declaration
    [ACC_TBS_ATT_CALL_CP_OPT_OPCODES_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Call Control Point Optional Opcodes Characteristic Value
    [ACC_TBS_ATT_CALL_CP_OPT_OPCODES_VAL] = {GATT_CHAR_TBS_CALL_CP_OPT_OPCODES, PROP(RD),
                                             OPT(NO_OFFSET) | ACC_TB_OPT_OPCODES_LEN},

    /// Termination Reason Characteristic Declaration
    [ACC_TBS_ATT_TERM_REASON_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Termination Reason Characteristic Value
    [ACC_TBS_ATT_TERM_REASON_VAL] = {GATT_CHAR_TBS_TERM_REASON, PROP(N),
                                     OPT(NO_OFFSET) | ACC_TB_TERM_REASON_LEN},
    /// Termination Reason Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_TERM_REASON_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                     OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Incoming Call Characteristic Declaration
    [ACC_TBS_ATT_INCOMING_CALL_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Incoming Call Characteristic Value
    [ACC_TBS_ATT_INCOMING_CALL_VAL] = {GATT_CHAR_TBS_INCOMING_CALL, PROP(RD) | PROP(N), 0},
    /// Incoming Call Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_INCOMING_CALL_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                       OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Bearer URI Schemes Supported List Characteristic Declaration
    [ACC_TBS_ATT_URI_SCHEMES_LIST_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Bearer URI Schemes Supported List Characteristic Value
    [ACC_TBS_ATT_URI_SCHEMES_LIST_VAL] = {GATT_CHAR_TBS_URI_SCHEMES_LIST, PROP(RD), 0},
    /// Bearer URI Schemes Supported List Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_URI_SCHEMES_LIST_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                          OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Bearer Signal Strength Characteristic Declaration
    [ACC_TBS_ATT_SIGN_STRENGTH_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Bearer Signal Strength Characteristic Value
    [ACC_TBS_ATT_SIGN_STRENGTH_VAL] = {GATT_CHAR_TBS_SIGN_STRENGTH, PROP(RD) | PROP(N),
                                       OPT(NO_OFFSET) | ACC_TB_SIGN_STRENGTH_LEN},
    /// Bearer Signal Strength Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_SIGN_STRENGTH_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                       OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Bearer Signal Strength Report Interval Characteristic Declaration
    [ACC_TBS_ATT_SIGN_STRENGTH_INTV_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Bearer Signal Strength Report Interval Characteristic Value
    [ACC_TBS_ATT_SIGN_STRENGTH_INTV_VAL] = {GATT_CHAR_TBS_SIGN_STRENGTH_INTV, PROP(RD) | PROP(WC) | PROP(WR),
                                            OPT(NO_OFFSET) | ACC_TB_SIGN_STRENGTH_INTV_LEN},

    /// Incoming Call Target Bearer URI Characteristic Declaration
    [ACC_TBS_ATT_IN_TGT_CALLER_ID_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Incoming Call Target Bearer URI Characteristic Value
    [ACC_TBS_ATT_IN_TGT_CALLER_ID_VAL] = {GATT_CHAR_TBS_IN_TGT_CALLER_ID, PROP(RD) | PROP(N), 0},
    /// Incoming Call Target Bearer URI Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_IN_TGT_CALLER_ID_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                          OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// Call Friendly Name Characteristic Declaration
    [ACC_TBS_ATT_CALL_FRIENDLY_NAME_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Call Friendly Name Characteristic Value
    [ACC_TBS_ATT_CALL_FRIENDLY_NAME_VAL] = {GATT_CHAR_TBS_CALL_FRIENDLY_NAME, PROP(RD) | PROP(N), 0},
    /// Call Friendly Name Characteristic Client Characteristic Configuration Descriptor
    [ACC_TBS_ATT_CALL_FRIENDLY_NAME_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR),
                                               OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Get pointer to a Bearer environment structure
 *
 * @param[in] bearer_lid        Bearer local index
 * @param[out] pp_bearer_info   Pointer at which pointer to found Bearer environment structure
 * will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_get_bearer(uint8_t bearer_lid, acc_tbs_bearer_t** pp_bearer_info)
{
    // Status
    uint16_t status;

    if (p_tbs_env != NULL)
    {
        // Check provided local index
        if (bearer_lid < p_tbs_env->nb_bearers)
        {
            *pp_bearer_info = p_tbs_env->p_bearer_info[bearer_lid];
            status = (*pp_bearer_info != NULL) ? GAF_ERR_NO_ERROR : GAF_ERR_INVALID_BEARER;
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
 * @brief Get pointer to a Connection information structure for a given Bearer
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] con_lid           Connection local index
 * @param[out] pp_con_info      Pointer at which pointer to found Connection information structure
 * will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_get_con(acc_tbs_bearer_t* p_bearer_info,
                                  uint8_t con_lid, acc_tbs_con_t** pp_con_info)
{
    // Status
    uint16_t status;

    // Check if connection local index is valid
    if (con_lid < BLE_CONNECTION_MAX)
    {
        // Check if connection exists
        if (gapc_get_conhdl(con_lid) != GAP_INVALID_CONHDL)
        {
            *pp_con_info = &p_bearer_info->con_info[con_lid];
            status = GAF_ERR_NO_ERROR;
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

    return (status);
}

/**
 ****************************************************************************************
 * @brief Seek for an available Call information structure
 *
 * @param[in] uri_len           URI length
 * @param[in] direction         Direction
 * @param[in] p_uri             Pointer to URI value
 * @param[in] pp_call_info      Pointer at which pointer to allocated Call information
 * structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_get_call_new(uint8_t uri_len, uint8_t direction, uint8_t* p_uri,
                                       acc_tbs_call_t** pp_call_info)
{
    // Status
    uint16_t status;
    // Pointer to Call information structure
    acc_tbs_call_t* p_call_info;
    // Indicate if Call information structure has been dynamically allocated
    bool dyn_alloc = false;

    if (uri_len <= p_tbs_env->pool_uri_len)
    {
        p_call_info = (acc_tbs_call_t*)co_list_pop_front(&p_tbs_env->pool_call);
    }
    else
    {
        p_call_info = NULL;
    }

    if (p_call_info == NULL)
    {
        // Allocate a new Call information structure
        p_call_info = (acc_tbs_call_t*)ke_malloc(sizeof(acc_tbs_call_t) + uri_len, KE_MEM_KE_MSG);
        dyn_alloc = true;
    }

    if (p_call_info != NULL)
    {
        // Fill the allocated structure
        p_call_info->flags = 0;
        p_call_info->uri_len = uri_len;
        p_call_info->id = p_tbs_env->call_id;
        p_call_info->status_bf = 0;
        SETB(p_call_info->status_bf, ACC_TBS_CALL_STATUS_DYN_ALLOC, dyn_alloc);
        memcpy(&p_call_info->uri[0], p_uri, uri_len);

        // Initialize call state
        if (direction == ACC_TB_DIRECTION_INCOMING)
        {
            p_call_info->state = ACC_TB_CALL_STATE_INCOMING;
        }
        else
        {
            SETB(p_call_info->flags, ACC_TB_CALL_FLAGS_OUTGOING, 1);
            p_call_info->state = ACC_TB_CALL_STATE_DIALING;
        }

        // Increase the Call ID value
        p_tbs_env->call_id++;
        if (p_tbs_env->call_id == 0)
        {
            p_tbs_env->call_id++;
        }

        // Return pointer to Call information structure
        *pp_call_info = p_call_info;
        status = GAF_ERR_NO_ERROR;
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Seek for a Call information structure on a given Bearer
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] call_id           Call ID
 * @param[in] pp_call_info      Pointer at which pointer to found Call information
 * structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_get_call(acc_tbs_bearer_t* p_bearer_info, uint8_t call_id,
                                   acc_tbs_call_t** pp_call_info)
{
    // Status
    uint16_t status;
    // Pointer to Call information structure
    acc_tbs_call_t* p_call_info = (acc_tbs_call_t*)co_list_pick(&p_bearer_info->list_call);

    while (p_call_info)
    {
        if (p_call_info->id == call_id)
        {
            break;
        }

        p_call_info = (acc_tbs_call_t*)(p_call_info->hdr.next);
    }

    if (p_call_info)
    {
        // Return the found Call information structure
        *pp_call_info = p_call_info;
        status = GAF_ERR_NO_ERROR;
    }
    else
    {
        status = GAF_ERR_INVALID_CALL;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Move a call in active state, all other calls must be held
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] p_call_info       Pointer to Call information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_call_active(acc_tbs_bearer_t* p_bearer_info, acc_tbs_call_t* p_call_info)
{
    // Pointer to Call information structure for loop
    acc_tbs_call_t* p_call_info_loop = (acc_tbs_call_t*)co_list_pick(&p_bearer_info->list_call);

    // Update call state
    p_call_info->state = ACC_TB_CALL_STATE_ACTIVE;

    // Any other call in active state must be placed in Locally Held state
    // Any other call in Remotely Held state must be placed in Locally and Remotely
    // Held state
    while (p_call_info_loop)
    {
        if (p_call_info_loop != p_call_info)
        {
            if (p_call_info_loop->state == ACC_TB_CALL_STATE_ACTIVE)
            {
                p_call_info_loop->state = ACC_TB_CALL_STATE_LOC_HELD;
            }
            else if (p_call_info_loop->state == ACC_TB_CALL_STATE_REMOTE_HELD)
            {
                p_call_info_loop->state = ACC_TB_CALL_STATE_LOC_REMOTE_HELD;
            }
        }

        // Get information structure for the next call
        p_call_info_loop = (acc_tbs_call_t*)p_call_info_loop->hdr.next;
    }
}

/**
 ****************************************************************************************
 * @brief Unbind a Call from a Bearer
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] p_call_info       Pointer to Call information structure
 ****************************************************************************************
 */
__STATIC void acc_tbs_remove_call(acc_tbs_bearer_t* p_bearer_info, acc_tbs_call_t* p_call_info)
{
    // Remove the call from the list of calls for the bearer
    co_list_extract(&p_bearer_info->list_call, &p_call_info->hdr);
    p_bearer_info->nb_calls--;

    if (p_bearer_info->p_call_info == p_call_info)
    {
        p_bearer_info->p_call_info = NULL;
    }

    if (p_bearer_info->p_in_call_info == p_call_info)
    {
        p_bearer_info->p_in_call_info = NULL;
    }

    // Check if call has been dynamically allocated
    if (GETB(p_call_info->status_bf, ACC_TBS_CALL_STATUS_DYN_ALLOC))
    {
        ke_free(p_call_info);
    }
    else
    {
        // Insert the Call information structure in the list of available structures
        co_list_push_back(&p_tbs_env->pool_call, &p_call_info->hdr);
    }
}

/**
 ****************************************************************************************
 * @brief Identify an attribute in a Telephone Bearer Service instance
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] hdl               Attribute handle
 * @param[in] read              Indicate if attribute has been read or written
 * @param[out] p_type           Pointer at which characteristic type or notification-capable
 * characteristic type will be returned
 * @param[out] p_desc           Pointer at which kind of attribute (descriptor or not) will
 * be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_find_attribute(acc_tbs_bearer_t* p_bearer_info, uint16_t hdl,
                                         uint8_t* p_type, bool* p_desc)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Offset of attribute in the service
    uint16_t offset = hdl - p_bearer_info->shdl;

    // Initialize attribute status
    *p_desc = false;
    *p_type = ACC_TB_CHAR_TYPE_MAX;

    switch (offset)
    {
        case (ACC_TBS_ATT_PROV_NAME_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_PROV_NAME;
        } break;

        case (ACC_TBS_ATT_PROV_NAME_CFG):
        {
            *p_type = ACC_TB_CHAR_TYPE_PROV_NAME;
            *p_desc = true;
        } break;

        case (ACC_TBS_ATT_UCI_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_UCI;
        } break;

        case (ACC_TBS_ATT_TECHNO_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_TECHNO;
        } break;

        case (ACC_TBS_ATT_TECHNO_CFG):
        {
            *p_type = ACC_TB_CHAR_TYPE_TECHNO;
            *p_desc = true;
        } break;

        case (ACC_TBS_ATT_CURR_CALLS_LIST_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_CURR_CALLS_LIST;
        } break;

        case (ACC_TBS_ATT_CURR_CALLS_LIST_CFG):
        {
            *p_type = ACC_TB_CHAR_TYPE_CURR_CALLS_LIST;
            *p_desc = true;
        } break;

        case (ACC_TBS_ATT_CCID_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_CCID;
        } break;

        case (ACC_TBS_ATT_STATUS_FLAGS_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_STATUS_FLAGS;
        } break;

        case (ACC_TBS_ATT_STATUS_FLAGS_CFG):
        {
            *p_type = ACC_TB_CHAR_TYPE_STATUS_FLAGS;
            *p_desc = true;
        } break;

        case (ACC_TBS_ATT_CALL_STATE_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_CALL_STATE;
        } break;

        case (ACC_TBS_ATT_CALL_STATE_CFG):
        {
            *p_type = ACC_TB_CHAR_TYPE_CALL_STATE;
            *p_desc = true;
        } break;

        case (ACC_TBS_ATT_CALL_CP_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_CALL_CTL_PT;
        } break;

        case (ACC_TBS_ATT_CALL_CP_CFG):
        {
            *p_type = ACC_TB_CHAR_TYPE_CALL_CTL_PT;
            *p_desc = true;
        } break;

        case (ACC_TBS_ATT_CALL_CP_OPT_OPCODES_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_CALL_CTL_PT_OPT_OPCODES;
        } break;

        case (ACC_TBS_ATT_TERM_REASON_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_TERM_REASON;
        } break;

        case (ACC_TBS_ATT_TERM_REASON_CFG):
        {
            *p_type = ACC_TB_CHAR_TYPE_TERM_REASON;
            *p_desc = true;
        } break;

        case (ACC_TBS_ATT_INCOMING_CALL_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_INCOMING_CALL;
        } break;

        case (ACC_TBS_ATT_INCOMING_CALL_CFG):
        {
            *p_type = ACC_TB_CHAR_TYPE_INCOMING_CALL;
            *p_desc = true;
        } break;

        case (ACC_TBS_ATT_URI_SCHEMES_LIST_VAL):
        {
            *p_type = ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST;
        } break;

        default:
        {
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_URI_SCHEMES_NTF_SUPP))
            {
                if (offset == ACC_TBS_ATT_URI_SCHEMES_LIST_CFG)
                {
                    *p_type = ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST;
                    *p_desc = true;
                    break;
                }
            }

            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_SIGNAL_STRENGTH_SUPP))
            {
                if (offset == p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_SIGN_STRENGTH])
                {
                    *p_type = ACC_TB_CHAR_TYPE_SIGN_STRENGTH;
                    break;
                }
                else if (offset == (p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_SIGN_STRENGTH] + 1))
                {
                    *p_type = ACC_TB_CHAR_TYPE_SIGN_STRENGTH;
                    *p_desc = true;
                    break;
                }
                else if (offset == p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_SIGN_STRENGTH_INTV])
                {
                    *p_type = ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV;
                    break;
                }
            }

            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_INCOMING_TARGET_URI_SUPP))
            {
                if (offset == p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_IN_TGT_CALLER_ID])
                {
                    *p_type = ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID;
                    break;
                }
                else if (offset == (p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_IN_TGT_CALLER_ID] + 1))
                {
                    *p_type = ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID;
                    *p_desc = true;
                    break;
                }
            }

            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_FRIENDLY_NAME_SUPP))
            {
                if (offset == p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_CALL_FRIENDLY_NAME])
                {
                    *p_type = ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME;
                    break;
                }
                else if (offset == (p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_CALL_FRIENDLY_NAME] + 1))
                {
                    *p_type = ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME;
                    *p_desc = true;
                    break;
                }
            }
        } break;
    }

    if (*p_type == ACC_TB_CHAR_TYPE_MAX)
    {
        // Attribute has not been found
        status = ATT_ERR_ATTRIBUTE_NOT_FOUND;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Add Telephone Bearer Service in the database
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] nb_att_rsvd       Number of attributes reserved for the service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_tbs_add(acc_tbs_bearer_t* p_bearer_info, uint16_t nb_att_rsvd)
{
    // Status
    uint16_t status;
    // Number of attributes in the service
    uint8_t nb_atts = ACC_TBS_ATT_MIN_NB;
    // List of attribute information
    gatt_att16_desc_t tbs_att[ACC_TBS_ATT_MAX_NB];
    // Service UUID
    uint16_t uuid;

    // Copy information about mandatory attributes
    memcpy(&tbs_att[0], &acc_tbs_att[0], ACC_TBS_ATT_MIN_NB * sizeof(gatt_att16_desc_t));

    // Update maximum length that can be written in Call Control Point characteristic
    tbs_att[ACC_TBS_ATT_CALL_CP_VAL].ext_info = ACC_TB_CP_MIN_LEN + p_tbs_env->uri_len_max;

    // Check if sending of notifications is supported for Bearer URI Schemes Supported List characteristic
    if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_URI_SCHEMES_NTF_SUPP))
    {
        // Pointer to characteristic value attribute
        gatt_att16_desc_t* p_att = &tbs_att[ACC_TBS_ATT_URI_SCHEMES_LIST_VAL];

        p_att->info |= PROP(N);
        memcpy(&tbs_att[nb_atts],
               &acc_tbs_att[ACC_TBS_ATT_URI_SCHEMES_LIST_CFG], sizeof(gatt_att16_desc_t));
        nb_atts++;
    }

    // Check if Bearer Signal Strength characteristic is supported
    if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_SIGNAL_STRENGTH_SUPP))
    {
        // Number of attributes to add
        uint8_t nb_atts_add = ACC_TBS_ATT_SIGN_STRENGTH_INTV_VAL - ACC_TBS_ATT_SIGN_STRENGTH_CHAR + 1;

        // Add Bearer Signal Strength characteristic and Bearer Signal Strength Reporting
        // Interval characteristic
        memcpy(&tbs_att[nb_atts], &acc_tbs_att[ACC_TBS_ATT_SIGN_STRENGTH_CHAR],
               nb_atts_add * sizeof(gatt_att16_desc_t));

        // Keep offset of characteristic value attributes
        p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_SIGN_STRENGTH]
                  = nb_atts + (ACC_TBS_ATT_SIGN_STRENGTH_VAL - ACC_TBS_ATT_SIGN_STRENGTH_CHAR);
        p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_SIGN_STRENGTH_INTV]
                  = nb_atts + (ACC_TBS_ATT_SIGN_STRENGTH_INTV_VAL - ACC_TBS_ATT_SIGN_STRENGTH_CHAR);

        nb_atts += nb_atts_add;
    }

    // Check if Incoming Call Target Bearer URI characteristic is supported
    if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_INCOMING_TARGET_URI_SUPP))
    {
        // Number of attributes to add
        uint8_t nb_atts_add = ACC_TBS_ATT_IN_TGT_CALLER_ID_CFG - ACC_TBS_ATT_IN_TGT_CALLER_ID_CHAR + 1;

        // Add Incoming Call Target Bearer URI characteristic
        memcpy(&tbs_att[nb_atts], &acc_tbs_att[ACC_TBS_ATT_IN_TGT_CALLER_ID_CHAR],
               nb_atts_add * sizeof(gatt_att16_desc_t));

        // Keep offset of characteristic value attributes
        p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_IN_TGT_CALLER_ID]
                  = nb_atts + (ACC_TBS_ATT_IN_TGT_CALLER_ID_VAL - ACC_TBS_ATT_IN_TGT_CALLER_ID_CHAR);

        nb_atts += nb_atts_add;
    }

    // Check if Call Friendly Name characteristic is supported
    if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_FRIENDLY_NAME_SUPP))
    {
        // Number of attributes to add
        uint8_t nb_atts_add = ACC_TBS_ATT_CALL_FRIENDLY_NAME_CFG - ACC_TBS_ATT_CALL_FRIENDLY_NAME_CHAR + 1;

        // Add Incoming Call Target Bearer URI characteristic
        memcpy(&tbs_att[nb_atts], &acc_tbs_att[ACC_TBS_ATT_CALL_FRIENDLY_NAME_CHAR],
               nb_atts_add * sizeof(gatt_att16_desc_t));

        // Keep offset of characteristic value attributes
        p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_CALL_FRIENDLY_NAME]
                  = nb_atts + (ACC_TBS_ATT_CALL_FRIENDLY_NAME_VAL - ACC_TBS_ATT_CALL_FRIENDLY_NAME_CHAR);

        nb_atts += nb_atts_add;
    }

    // Add the service in the database
    uuid = (p_bearer_info->lid == 0) ? GATT_SVC_GENERIC_TELEPHONE_BEARER: GATT_SVC_TELEPHONE_BEARER;
    status = gatt_db_svc16_add(p_tbs_env->user_lid, SVC_SEC_LVL(NO_AUTH), uuid,
                               nb_atts, NULL, (const gatt_att16_desc_t*)&tbs_att,
                               co_max(nb_atts, nb_att_rsvd), &p_bearer_info->shdl);

    if (status == GAP_ERR_NO_ERROR)
    {
        p_bearer_info->ehdl = p_bearer_info->shdl + nb_atts;
    }

    return (status);
}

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
__STATIC uint16_t acc_tbs_prepare_buf_cfg(co_buf_t** pp_buf, uint16_t cli_cfg_bf, uint8_t char_type)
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

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Bearer UCI characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_uci(co_buf_t** pp_buf, acc_tbs_bearer_t* p_bearer_info)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN,
                                   p_bearer_info->uci_len, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        memcpy(p_data, &p_bearer_info->uci[0], p_bearer_info->uci_len);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Bearer Technology characteristic or Bearer Signal
 * Strength characteristic or Content Control ID characteristic which are 8-bit values.
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] type              Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_u8(co_buf_t** pp_buf, acc_tbs_bearer_t* p_bearer_info,
                                         uint8_t char_type)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, sizeof(uint8_t), GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        switch (char_type)
        {
            case (ACC_TB_CHAR_TYPE_TECHNO):
            {
                *p_data = p_bearer_info->techno;
            } break;

            case (ACC_TB_CHAR_TYPE_SIGN_STRENGTH):
            {
                *p_data = p_bearer_info->sign_strength;
            } break;

            // case (ACC_TB_CHAR_TYPE_CCID):
            default:
            {
                *p_data = p_bearer_info->ccid;
            } break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Status Flags characteristic or Call Control
 * Point Optional Opcodes characteristic which are 16-bit values.
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] type              Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_u16(co_buf_t** pp_buf, acc_tbs_bearer_t* p_bearer_info,
                                          uint8_t char_type)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, sizeof(uint16_t), GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        switch (char_type)
        {
            case (ACC_TB_CHAR_TYPE_STATUS_FLAGS):
            {
                co_write16p(p_data, co_htobs(p_bearer_info->status_flags));
            } break;

            // case (ACC_TB_CHAR_TYPE_CALL_CTL_PT_OPT_OPCODES):
            default:
            {
                co_write16p(p_data, co_htobs(p_bearer_info->opt_opcodes_bf));
            } break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Bearer Signal Strength Reporting
 * Interval characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] con_lid           Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_sign_strength_intv(co_buf_t** pp_buf, acc_tbs_bearer_t* p_bearer_info,
                                                         uint8_t con_lid)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, sizeof(uint8_t), GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *p_data = p_bearer_info->p_signal_strength_rep[con_lid].sign_strength_intv_s;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Bearer List Current Calls characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_curr_calls_list(co_buf_t** pp_buf, acc_tbs_bearer_t* p_bearer_info)
{
    // Pointer to Call information structure
    acc_tbs_call_t* p_call_info = (acc_tbs_call_t*)co_list_pick(&p_bearer_info->list_call);
    // Length of value for Bearer List Current Calls characteristic
    uint16_t val_len = 0;
    // Status
    uint16_t status;

    // Compute length of characteristic value
    while (p_call_info)
    {
        val_len += (ACC_TB_CURR_CALL_MIN_LEN + p_call_info->uri_len);

        // Get next Call information structure
        p_call_info = (acc_tbs_call_t*)p_call_info->hdr.next;
    }

    // Allocate the buffer
    status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, val_len, GATT_BUFFER_TAIL_LEN);

    if ((status == CO_ERROR_NO_ERROR)
            && (val_len != 0))
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Compute length of characteristic value
        p_call_info = (acc_tbs_call_t*)co_list_pick(&p_bearer_info->list_call);
        while (p_call_info)
        {
            // Length
            uint16_t length = ACC_TB_CURR_CALL_MIN_LEN + p_call_info->uri_len;

            *(p_data + ACC_TB_CURR_CALL_LIST_ITEM_LEN_POS) = length - 1;
            *(p_data + ACC_TB_CURR_CALL_INDEX_POS) = p_call_info->id;
            *(p_data + ACC_TB_CURR_CALL_STATE_POS) = p_call_info->state;
            *(p_data + ACC_TB_CURR_CALL_FLAGS_POS) = p_call_info->flags;
            memcpy(p_data + ACC_TB_CURR_CALL_URI_POS, &p_call_info->uri[0], p_call_info->uri_len);
            p_data += length;

            // Get next Call information structure
            p_call_info = (acc_tbs_call_t*)p_call_info->hdr.next;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Call State characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_call_state(co_buf_t** pp_buf, acc_tbs_bearer_t* p_bearer_info)
{
    // Pointer to Call information structure
    acc_tbs_call_t* p_call_info = (acc_tbs_call_t*)co_list_pick(&p_bearer_info->list_call);
    // Length of value for Bearer List Current Calls characteristic
    uint16_t val_len = p_bearer_info->nb_calls * ACC_TB_CALL_STATE_MIN_LEN;
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, val_len, GATT_BUFFER_TAIL_LEN);

    if ((status == CO_ERROR_NO_ERROR)
            && (val_len != 0))
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Compute length of characteristic value
        while (p_call_info)
        {
            *(p_data + ACC_TB_CALL_STATE_INDEX_POS) = p_call_info->id;
            *(p_data + ACC_TB_CALL_STATE_STATE_POS) = p_call_info->state;
            *(p_data + ACC_TB_CALL_STATE_FLAGS_POS) = p_call_info->flags;
            p_data += ACC_TB_CALL_STATE_MIN_LEN;

            // Get next Call information structure
            p_call_info = (acc_tbs_call_t*)p_call_info->hdr.next;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Incoming Call characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_incoming_call(co_buf_t** pp_buf, acc_tbs_bearer_t* p_bearer_info)
{
    // Pointer to Call information structure
    acc_tbs_call_t* p_call_info = p_bearer_info->p_in_call_info;
    // Length of characteristic value
    uint16_t val_len = (p_call_info != NULL)
                            ? (ACC_TB_INCOMING_CALL_MIN_LEN + p_call_info->uri_len) : 0;
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, val_len, GATT_BUFFER_TAIL_LEN);

    if ((status == CO_ERROR_NO_ERROR)
            && (val_len != 0))
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        *(p_data + ACC_TB_INCOMING_CALL_INDEX_POS) = p_call_info->id;
        memcpy(p_data + ACC_TB_INCOMING_CALL_URI_POS, &p_call_info->uri[0], p_call_info->uri_len);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for Incoming Call Target Bearer URI
 * characteristic and Call Friendly Name characteristic
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] p_call_info       Pointer to Call information structure
 * @param[in] first_seg         Indicate if it's the first segment (true) of packet or not (false)
 * @param[in] length            Length of Incoming Call Target URI or Call Friendly Name
 * @param[in] p_str             Pointer to Incoming Call Target URI or Call Friendly Name
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_call_str(co_buf_t** pp_buf, acc_tbs_call_t* p_call_info,
                                               bool first_seg, uint8_t length, uint8_t* p_str)
{
    // Data length
    uint16_t data_len = first_seg ? (length + ACC_TB_INCOMING_CALL_MIN_LEN) : length;
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN,
                                   data_len, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        if (first_seg)
        {
            // Fill the buffer
            *(p_data + ACC_TB_INCOMING_CALL_INDEX_POS) = p_call_info->id;
            memcpy(p_data + ACC_TB_INCOMING_CALL_URI_POS, p_str, length);
        }
        else
        {
            // Fill the buffer
            memcpy(p_data, p_str, length);
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_prepare_buf_str(co_buf_t** pp_buf, uint8_t length, uint8_t* p_str)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, length, GATT_BUFFER_TAIL_LEN);

    if ((status == CO_ERROR_NO_ERROR)
            && (length != 0))
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        memcpy(p_data, p_str, length);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Get bit field indicating Client device to which notification can be sent for
 * a given characteristic
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] char_type     Characteristic type
 *
 * @return Connection local index bit field
 ****************************************************************************************
 */
__STATIC uint32_t acc_tbs_get_con_lid_bf(acc_tbs_bearer_t* p_bearer_info, uint8_t char_type)
{
    // Connection local index bit field
    uint32_t conlid_bf = 0;
    // Connection local index
    uint8_t con_lid;

    for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
    {
        // Pointer to Connection information structure
        acc_tbs_con_t* p_con_info;

        // Check that connection is well established
        if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
        {
            continue;
        }

        p_con_info = &p_bearer_info->con_info[con_lid];

        if (char_type == ACC_TB_CHAR_TYPE_SIGN_STRENGTH)
        {
            // Pointer to Signal Strength Reporting information structure
            acc_tbs_sign_strength_rep_t* p_signal_strength_rep
                                                = &p_bearer_info->p_signal_strength_rep[con_lid];

            if (p_signal_strength_rep->sign_strength_intv_s != 0)
            {
                // Wait for timer expiration
                continue;
            }
        }

        // Check that sending of notification is enabled for the characteristic
         if (p_con_info->cli_cfg_bf & CO_BIT(char_type))
         {
             conlid_bf |= CO_BIT(con_lid);
         }
    }

    return (conlid_bf);
}

/**
 ****************************************************************************************
 * @brief Check content of notification queue
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] sent              Indicate if function is called after indication that a
 * notification has been sent
 ****************************************************************************************
 */
__STATIC void acc_tbs_check_ntf_queue(acc_tbs_bearer_t* p_bearer_info, bool sent)
{
    if (sent)
    {
        // Clear the bit indicating that a notification is being sent
        SETB(p_bearer_info->status_bf, ACC_TBS_BEARER_STATUS_SENDING_NTF, 0);
    }

    // Check if a notification must and be can be sent
    while (!GETB(p_bearer_info->status_bf, ACC_TBS_BEARER_STATUS_SENDING_NTF)
                && co_list_pick(&p_bearer_info->queue_ntf))
    {
        // Extract the first buffer from the list
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_bearer_info->queue_ntf);
        // Pointer to Buffer Metadata structure
        acc_tbs_buf_metadata_ntf_t* p_metadata = (acc_tbs_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
        // Pointer to Connection information structure
        acc_tbs_con_t* p_con_info;
        // Connection local index bit field
        uint32_t conlid_bf = 0;

        // Prepare bit field indicating to which Client device notification must be sent
        if (p_metadata->ntf_policy == PRF_EVT_POLICY_SINGLE)
        {
            // Get Connection information structure
            p_con_info = &p_bearer_info->con_info[p_metadata->con_lid];

            if (p_con_info->cli_cfg_bf & CO_BIT(p_metadata->char_type))
            {
                conlid_bf |= CO_BIT(p_metadata->con_lid);
            }
        }
        else
        {
            // Get connection local index bit field
            conlid_bf = acc_tbs_get_con_lid_bf(p_bearer_info, p_metadata->char_type);
        }

        // Check if notification must be sent to at least one Client device
        if (conlid_bf != 0)
        {
            // Dummy value
            uint16_t dummy = 0;

            // Prepare dummy value
            SETF(dummy, ACC_TBS_GATT_DUMMY_NTF_BEARER_LID, p_bearer_info->lid);

            // Send the notification
            if (gatt_srv_event_mtp_send(conlid_bf, p_tbs_env->user_lid, dummy,
                                        GATT_NOTIFY, p_metadata->hdl, p_buf, true) == GAP_ERR_NO_ERROR)
            {
                // Set the bit indicating that a notification is being sent
                SETB(p_bearer_info->status_bf, ACC_TBS_BEARER_STATUS_SENDING_NTF, 1);
            }
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Insert a buffer at end of notification queue for a Bearer
 *
 * @param[in] p_bearer_info         Pointer to Bearer information structure
 * @param[in] p_buf                 Pointer to Buffer
 * @param[in] char_type         Characteristic type
 * @param[in] hdl                   Attribute handle
 * @param[in] ntf_policy            Notification policy
 * @param[in] con_lid               Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_queue_ntf(acc_tbs_bearer_t* p_bearer_info, co_buf_t* p_buf,
                                uint8_t char_type, uint16_t hdl, uint8_t ntf_policy, uint8_t con_lid)
{
    // Pointer to Metadata part of the buffer
    acc_tbs_buf_metadata_ntf_t* p_metadata = (acc_tbs_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
    //
    // Fill the metadata structure
    p_metadata->bearer_lid = p_bearer_info->lid;
    p_metadata->ntf_policy = ntf_policy;
    p_metadata->char_type = char_type;
    p_metadata->con_lid = con_lid;
    p_metadata->hdl = hdl;

    // Insert the buffer in the notification queue
    co_list_push_back(&p_bearer_info->queue_ntf, &p_buf->hdr);

    // Check if notification can be sent
    acc_tbs_check_ntf_queue(p_bearer_info, false);
}

/**
 ****************************************************************************************
 * @brief Check if notification can be sent for a characteristic and sent it
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_send_ntf(acc_tbs_bearer_t* p_bearer_info, uint8_t char_type)
{
    // Pointer to Buffer
    co_buf_t* p_buf;
    // Attribute handle
    uint16_t hdl = p_bearer_info->shdl;
    // Status
    uint16_t status;

    // Prepare the buffer
    switch (char_type)
    {
        case (ACC_TB_CHAR_TYPE_TECHNO):
        {
            hdl += ACC_TBS_ATT_TECHNO_VAL;
            status = acc_tbs_prepare_buf_u8(&p_buf, p_bearer_info, ACC_TB_CHAR_TYPE_TECHNO);
        } break;

        case (ACC_TB_CHAR_TYPE_CURR_CALLS_LIST):
        {
            hdl += ACC_TBS_ATT_CURR_CALLS_LIST_VAL;
            status = acc_tbs_prepare_buf_curr_calls_list(&p_buf, p_bearer_info);
        } break;

        case (ACC_TB_CHAR_TYPE_STATUS_FLAGS):
        {
            hdl += ACC_TBS_ATT_STATUS_FLAGS_VAL;
            status = acc_tbs_prepare_buf_u16(&p_buf, p_bearer_info, ACC_TB_CHAR_TYPE_STATUS_FLAGS);
        } break;

        //case (ACC_TB_CHAR_TYPE_CALL_STATE):
        default:
        {
            hdl += ACC_TBS_ATT_CALL_STATE_VAL;
            status = acc_tbs_prepare_buf_call_state(&p_buf, p_bearer_info);
        } break;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Insert the buffer in the notification queue
        acc_tbs_queue_ntf(p_bearer_info, p_buf, char_type, hdl, PRF_EVT_POLICY_ALL, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Prepare notification for Bearer Provider Name or Bearer URI Schemes Supported
 * List characteristic
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] char_type         Characteristic type
 * @param[in] len               Length of value
 * @param[in] p_val             Pointer to value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_send_ntf_str(acc_tbs_bearer_t* p_bearer_info, uint8_t char_type,
                                   uint8_t len, uint8_t* p_val)
{
    // Pointer to Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, len, GATT_BUFFER_TAIL_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Buffer Data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Handle
        uint16_t hdl = p_bearer_info->shdl;

        if (char_type == ACC_TB_CHAR_TYPE_PROV_NAME)
        {
            hdl += ACC_TBS_ATT_PROV_NAME_VAL;
        }
        else
        {
            hdl += ACC_TBS_ATT_URI_SCHEMES_LIST_VAL;
        }

        // Fill the Buffer
        memcpy(p_data, p_val, len);

        // Insert the buffer in the notification queue
        acc_tbs_queue_ntf(p_bearer_info, p_buf, char_type, hdl, PRF_EVT_POLICY_ALL, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Check if notification can be sent for a call-related characteristic and sent it
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] p_call_info       Pointer to Call information structure
 * @param[in] char_type     Characteristic type
 * @param[in] str_len           String parameter length
 * @param[in] p_str             Pointer to String parameter value
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_send_ntf_call(acc_tbs_bearer_t* p_bearer_info, acc_tbs_call_t* p_call_info,
                                    uint8_t char_type, uint8_t str_len, uint8_t* p_str)
{
    // Pointer to Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status;
    // Attribute handle
    uint16_t hdl = p_bearer_info->shdl;

    switch (char_type)
    {
        case (ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID):
        {
            hdl += p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_IN_TGT_CALLER_ID];
        } break;

        case (ACC_TB_CHAR_TYPE_TERM_REASON):
        {
            str_len = ACC_TB_TERM_REASON_LEN - 1;
            hdl += ACC_TBS_ATT_TERM_REASON_VAL;
        } break;

        case (ACC_TB_CHAR_TYPE_INCOMING_CALL):
        {
            str_len = p_call_info->uri_len;
            p_str = &p_call_info->uri[0];
            hdl += ACC_TBS_ATT_INCOMING_CALL_VAL;
        } break;

        //case (ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME):
        default:
        {
            hdl += p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_CALL_FRIENDLY_NAME];
        } break;
    }

    // Allocate buffer
    status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, str_len + 1, GATT_BUFFER_TAIL_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Buffer Data part
        uint8_t* p_data = co_buf_data(p_buf);

        // Fill the Buffer
        *p_data = p_call_info->id;
        if (char_type == ACC_TB_CHAR_TYPE_TERM_REASON)
        {
            *(p_data + ACC_TB_TERM_REASON_CODE_POS) = p_bearer_info->reason;
        }
        else
        {
            memcpy(p_data + 1, p_str, str_len);
        }

        // Insert the buffer in the notification queue
        acc_tbs_queue_ntf(p_bearer_info, p_buf, char_type, hdl, PRF_EVT_POLICY_ALL, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Send notification for the Bearer Signal Strength characteristic.
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] con_lid           Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_send_ntf_sign_strength(acc_tbs_bearer_t* p_bearer_info,
                                             uint8_t con_lid)
{
    // Pointer to Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status = acc_tbs_prepare_buf_u8(&p_buf, p_bearer_info, ACC_TB_CHAR_TYPE_SIGN_STRENGTH);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Notification policy
        uint8_t ntf_policy = (con_lid == GAP_INVALID_CONIDX) ? PRF_EVT_POLICY_ALL : PRF_EVT_POLICY_SINGLE;

        // Insert the buffer in the notification queue
        acc_tbs_queue_ntf(p_bearer_info, p_buf, ACC_TB_CHAR_TYPE_SIGN_STRENGTH,
                          p_bearer_info->shdl + p_bearer_info->offset[ACC_TBS_OPT_CHAR_TYPE_SIGN_STRENGTH],
                          ntf_policy, con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Check if notification can be sent for a Call Control Point characteristic and sent it
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] con_lid           Connection local index
 * @param[in] opcode            Operation code
 * @param[in] call_id           Call index
 * @param[in] ntf_status        Notification result status
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_tbs_send_ntf_cp_rsp(acc_tbs_bearer_t* p_bearer_info, uint8_t con_lid, uint8_t opcode,
                                      uint8_t call_id, uint8_t ntf_status)
{
    // Pointer to Buffer
    co_buf_t* p_buf;
    // Allocate a buffer containing the notification
    uint16_t status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN,
                                   ACC_TB_CP_NTF_LEN, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to Data part of the buffer
        uint8_t *p_data = co_buf_data(p_buf);

        // Fill the buffer
        *(p_data + ACC_TB_CP_NTF_OPCODE_POS) = opcode;
        *(p_data + ACC_TB_CP_NTF_CALL_INDEX_POS) = call_id;
        *(p_data + ACC_TB_CP_NTF_RESULT_POS) = ntf_status;

        // Insert the buffer in the notification queue
        acc_tbs_queue_ntf(p_bearer_info, p_buf, ACC_TB_CHAR_TYPE_CALL_CTL_PT,
                          p_bearer_info->shdl + ACC_TBS_ATT_CALL_CP_VAL,
                          PRF_EVT_POLICY_SINGLE, con_lid);
    }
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
__STATIC uint16_t acc_tbs_cli_cfg_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    if (co_buf_data_len(p_buf) == PRF_CCC_DESC_LEN)
    {
        // Pointer to Buffer metadata structure
        acc_tbs_buf_metadata_wr_t* p_metadata = (acc_tbs_buf_metadata_wr_t*)co_buf_metadata(p_buf);
        // Pointer to Bearer information structure
        acc_tbs_bearer_t* p_bearer_info = p_metadata->p_bearer_info;
        // Pointer to Connection information structure
        acc_tbs_con_t* p_con_info = &p_bearer_info->con_info[p_metadata->con_lid];
        // Keep current client configuration
        uint8_t cur_cli_cfg = p_con_info->cli_cfg_bf;
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract the written configuration
        uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            // Disable sending of notifications for this connection
            p_con_info->cli_cfg_bf &= ~CO_BIT(p_metadata->type);
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            // Enable sending of notifications for this connection
            p_con_info->cli_cfg_bf |= CO_BIT(p_metadata->type);
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if ((status == GAP_ERR_NO_ERROR)
                && (cur_cli_cfg != p_con_info->cli_cfg_bf))
        {
            // Pointer to set of callback functions for communication with upper layer
            const acc_tbs_cb_t* p_cb = p_tbs_env->p_cb;

            // Inform upper layers about the new client configuration
            p_cb->cb_bond_data(p_bearer_info->lid, p_metadata->con_lid, p_con_info->cli_cfg_bf);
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
 * @brief Handle write of Bearer Signal Strength Reporting Interval characteristic
 *
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_sign_strength_rep_intv_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status;

    if (co_buf_data_len(p_buf) == ACC_TB_SIGN_STRENGTH_INTV_LEN)
    {
        // Pointer to Buffer metadata structure
        acc_tbs_buf_metadata_wr_t* p_metadata = (acc_tbs_buf_metadata_wr_t*)co_buf_metadata(p_buf);
        // Pointer to Bearer local index
        acc_tbs_bearer_t* p_bearer_info = p_metadata->p_bearer_info;
        // Pointer to Signal Strength Reporting information structure
        acc_tbs_sign_strength_rep_t* p_sign_strength_rep
                                = &p_bearer_info->p_signal_strength_rep[p_metadata->con_lid];
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract the written reporting interval
        uint8_t intv_s = *p_data;

        // Check if the reporting interval is modified
        if (p_sign_strength_rep->sign_strength_intv_s != intv_s)
        {
            // Pointer to set of callback functions for communication with upper layer
            const acc_tbs_cb_t* p_cb = p_tbs_env->p_cb;

            // Keep the interval value
            p_sign_strength_rep->sign_strength_intv_s = intv_s;

            if (intv_s == 0)
            {
                // Stop the timer
                co_time_timer_stop(&p_sign_strength_rep->timer_report);
            }
            else
            {
                // Start the timer
                co_time_timer_periodic_set(&p_sign_strength_rep->timer_report, (uint32_t)intv_s * 1000);
            }

            // Inform the host about the new interval value
            p_cb->cb_report_intv(p_bearer_info->lid, p_metadata->con_lid, intv_s);
        }

        status = GAF_ERR_NO_ERROR;
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Call Control Point characteristic
 *
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_cp_written(co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Data length
    uint16_t data_len = co_buf_data_len(p_buf);

    // Check length
    if (data_len >= ACC_TB_CP_MIN_LEN)
    {
        // Pointer to Buffer metadata structure
        acc_tbs_buf_metadata_wr_t* p_metadata = (acc_tbs_buf_metadata_wr_t*)co_buf_metadata(p_buf);
        // Pointer to Bearer local index
        acc_tbs_bearer_t* p_bearer_info = p_metadata->p_bearer_info;
        // Pointer to Call information structure
        acc_tbs_call_t* p_call_info;
        // Notification status
        uint8_t ntf_status = ACC_TB_CP_NTF_RESULT_SUCCESS;
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Opcode to return in the result if an error is detected
        uint8_t opcode = *(p_data + ACC_TB_CP_OPCODE_POS);
        // Call index to return in the result if an error is detected
        uint8_t call_id = 0;

        // Check if operation code value is valid
        if (opcode < ACC_TB_OPCODE_MAX)
        {
            if (opcode == ACC_TB_OPCODE_ORIGINATE)
            {
                do
                {
                    // URI length
                    uint16_t uri_len = data_len - ACC_TB_CP_URI_POS;

                    if (uri_len <= p_tbs_env->uri_len_max)
                    {
                        // Create a new call
                        if (acc_tbs_get_call_new(uri_len, ACC_TB_DIRECTION_OUTGOING,
                                                 p_data + ACC_TB_CP_URI_POS,
                                                 &p_call_info) == GAF_ERR_NO_ERROR)
                        {
                            // Keep call information
                            p_metadata->p_call_info = p_call_info;
                            call_id = p_call_info->id;
                            break;
                        }
                    }

                    ntf_status = ACC_TB_CP_NTF_RESULT_LACK_OF_RESSOURCES;
                } while (0);
            }
            else
            {
                if (opcode == ACC_TB_OPCODE_JOIN)
                {
                    // Operation not supported by default
                    ntf_status = ACC_TB_CP_NTF_RESULT_OPCODE_NOT_SUPPORTED;

                    // Check if Join operation is supported
                    if (GETB(p_bearer_info->opt_opcodes_bf, ACC_TB_OPT_OPCODES_JOIN))
                    {
                        // Number of calls to join
                        uint8_t nb_calls = data_len - ACC_TB_CP_CALL_ID_POS;

                        // Check that at least one operation codes has been provided
                        if (nb_calls != 0)
                        {
                            // Pointer to list of call indexes
                            uint8_t* p_call_ids = p_data + ACC_TB_CP_CALL_ID_POS;

                            // First provided call index must be returned
                            call_id = p_call_ids[0];

                            // Check that at least two operation codes have been provided
                            if (nb_calls >= 2)
                            {
                                // Counter
                                uint8_t cnt;

                                for (cnt = 0; cnt < nb_calls; cnt++)
                                {
                                    // Seek for indicated call
                                    status = acc_tbs_get_call(p_bearer_info, p_call_ids[cnt],
                                                              &p_call_info);

                                    // Call cannot be in incoming state
                                    if ((status != GAF_ERR_NO_ERROR)
                                            || (p_call_info->state == ACC_TB_CALL_STATE_INCOMING))
                                    {
                                        break;
                                    }

                                    if (cnt == 0)
                                    {
                                        p_metadata->p_call_info = p_call_info;
                                    }
                                }

                                if (cnt == nb_calls)
                                {
                                    ntf_status = ACC_TB_CP_NTF_RESULT_SUCCESS;
                                }
                            }
                        }
                    }
                }
                else
                {
                    do
                    {
                        // Check that call index has well been provided
                        if (data_len != (ACC_TB_CP_MIN_LEN + 1))
                        {
                            status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
                            break;
                        }

                        // Extract Call Index
                        call_id = *(p_data + ACC_TB_CP_CALL_ID_POS);

                        // Seek for indicated call
                        if (acc_tbs_get_call(p_bearer_info, call_id, &p_call_info) != GAF_ERR_NO_ERROR)
                        {
                            ntf_status = ACC_TB_CP_NTF_RESULT_INVALID_CALL_INDEX;
                            break;
                        }

                        // Keep address of Call information structure
                        p_metadata->p_call_info = p_call_info;

                        if (opcode == ACC_TB_OPCODE_ACCEPT)
                        {
                            // Check that call is well in incoming state
                            if (p_call_info->state != ACC_TB_CALL_STATE_INCOMING)
                            {
                                ntf_status = ACC_TB_CP_NTF_RESULT_STATE_MISMATCH;
                            }
                        }
                        else if (opcode != ACC_TB_OPCODE_TERMINATE)
                        {
                            // Check if Local Hold and Local Retrieve operations are supported
                            if (GETB(p_bearer_info->opt_opcodes_bf, ACC_TB_OPT_OPCODES_LOCAL_HOLD))
                            {
                                if (opcode == ACC_TB_OPCODE_RETRIEVE)
                                {
                                    if ((p_call_info->state != ACC_TB_CALL_STATE_LOC_HELD)
                                            && (p_call_info->state != ACC_TB_CALL_STATE_LOC_REMOTE_HELD))
                                    {
                                        ntf_status = ACC_TB_CP_NTF_RESULT_STATE_MISMATCH;
                                    }
                                }
                                else // (opcode == ACC_TB_OPCODE_HOLD)
                                {
                                    if ((p_call_info->state == ACC_TB_CALL_STATE_LOC_HELD)
                                            || (p_call_info->state == ACC_TB_CALL_STATE_LOC_REMOTE_HELD)
                                            || (p_call_info->state == ACC_TB_CALL_STATE_DIALING)
                                            || (p_call_info->state == ACC_TB_CALL_STATE_ALERTING))
                                    {
                                        ntf_status = ACC_TB_CP_NTF_RESULT_STATE_MISMATCH;
                                    }
                                }
                            }
                            else
                            {
                                ntf_status = ACC_TB_CP_NTF_RESULT_OPCODE_NOT_SUPPORTED;
                            }
                        }
                    } while (0);
                }
            }
        }
        else
        {
            ntf_status = ACC_TB_CP_NTF_RESULT_OPCODE_NOT_SUPPORTED;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            if (ntf_status == ACC_TB_CP_NTF_RESULT_SUCCESS)
            {
                // Pointer to set of callback functions for communication with upper layer
                const acc_tbs_cb_t* p_cb = p_tbs_env->p_cb;

                // Inform upper request about client request
                p_cb->cb_call_req(p_bearer_info->lid, p_metadata->con_lid, opcode,
                                  call_id, data_len - ACC_TB_CP_MIN_LEN,
                                  p_data + ACC_TB_CP_PARAM_POS);
                p_metadata->wait_cfm = true;
                p_metadata->opcode = opcode;
            }
            else
            {
                // Prepare response notification
                acc_tbs_send_ntf_cp_rsp(p_bearer_info, p_metadata->con_lid, opcode,
                                        call_id, ntf_status);
            }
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
 * @brief Check content of write queue
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 ****************************************************************************************
 */
__STATIC void acc_tbs_check_wr_queue(acc_tbs_bearer_t* p_bearer_info)
{
    // Get first buffer in the write queue
    co_buf_t* p_buf = (co_buf_t*)co_list_pick(&p_bearer_info->queue_wr);

    while (p_buf)
    {
        // Status
        uint16_t status;
        // Pointer to Buffer metadata structure
        acc_tbs_buf_metadata_wr_t* p_metadata = (acc_tbs_buf_metadata_wr_t*)co_buf_metadata(p_buf);

        if (p_metadata->wait_cfm)
        {
            break;
        }

        if (p_metadata->desc)
        {
            // Client Characteristic Configuration descriptor written
            status = acc_tbs_cli_cfg_written(p_buf);
        }
        else
        {
            if (p_metadata->type == ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV)
            {
                // Bearer Signal Strength Reporting Interval characteristic written
                status = acc_tbs_sign_strength_rep_intv_written(p_buf);
            }
            else // if (p_metadata->type == ACC_TB_CHAR_TYPE_CALL_CTL_PT)
            {
                // Call Control Point characteristic written
                status = acc_tbs_cp_written(p_buf);
            }
        }

        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(p_metadata->con_lid, p_tbs_env->user_lid,
                                 p_metadata->token, status);

        // Check if a notification must be sent
        acc_tbs_check_ntf_queue(p_bearer_info, false);

        if (p_metadata->wait_cfm == true)
        {
            break;
        }

        // Remove the buffer from the write queue
        co_list_pop_front(&p_bearer_info->queue_wr);

        // Release the buffer
        co_buf_release(p_buf);

        // Get next buffer in the write queue
        p_buf = (co_buf_t*)co_list_pick(&p_bearer_info->queue_wr);
    }
}

/**
 ****************************************************************************************
 * @brief Start an outgoing call
 *
 * @param[in] p_bearer_info         Pointer to Bearer information structure
 * @param[in] p_call_info           Pointer to Call information structure
 * @param[in] friendly_name_len     Length of Call Friendly Name value
 * @param[in] p_friendly_name       Pointer to Call Friendly Name value
 ****************************************************************************************
 */
__STATIC void acc_tbs_call_outgoing_exe(acc_tbs_bearer_t* p_bearer_info, acc_tbs_call_t* p_call_info,
                                        uint8_t friendly_name_len, uint8_t* p_friendly_name)
{
    // Insert the Call structure in the list of Calls for the Bearer
    co_list_push_back(&p_bearer_info->list_call, &p_call_info->hdr);
    p_call_info->bearer_lid = p_bearer_info->lid;
    p_bearer_info->nb_calls++;
    p_bearer_info->p_call_info = p_call_info;

    // Send a notification for the Call State characteristic
    acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_CALL_STATE);

    // Check if Call Friendly Name characteristic is supported
    if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_FRIENDLY_NAME_SUPP)
            && (friendly_name_len != 0))
    {
        // Send a notification for the Call Friendly Name characteristic
        acc_tbs_send_ntf_call(p_bearer_info, p_call_info, ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME,
                              friendly_name_len, p_friendly_name);
    }

    // Send a notification for the Bearer List Current Calls characteristic
    acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_CURR_CALLS_LIST);
}

/**
 ****************************************************************************************
 * @brief Execute a call operation
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] p_call_info       Pointer to Call information structure
 * @param[in] action            Action
 * @param[in] reason            Reason
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t acc_tbs_call_action_exe(acc_tbs_bearer_t* p_bearer_info, acc_tbs_call_t* p_call_info,
                                          uint8_t action, uint8_t reason)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    switch (action)
    {
        case (ACC_TBS_ACTION_ACCEPT):
        {
            // Check that call is an incoming call in Incoming state
            if (!GETB(p_call_info->flags, ACC_TB_CALL_FLAGS_OUTGOING)
                    && (p_call_info->state == ACC_TB_CALL_STATE_INCOMING))
            {
                acc_tbs_call_active(p_bearer_info, p_call_info);
            }
            else
            {
              status = GAF_ERR_COMMAND_DISALLOWED;
            }
        } break;

        case (ACC_TBS_ACTION_TERMINATE):
        {
            if (reason < ACC_TB_TERM_REASON_MAX)
            {
                // Keep termination reason
                p_bearer_info->reason = reason;

                // Send notification for the Termination Reason characteristic
                acc_tbs_send_ntf_call(p_bearer_info, p_call_info,
                                      ACC_TB_CHAR_TYPE_TERM_REASON, 0, NULL);

                // Remove the call
                acc_tbs_remove_call(p_bearer_info, p_call_info);
            }
            else
            {
                status = GAF_ERR_INVALID_PARAM;
            }
        } break;

        case (ACC_TBS_ACTION_HOLD_LOCAL):
        {
            if (p_call_info->state == ACC_TB_CALL_STATE_REMOTE_HELD)
            {
                p_call_info->state = ACC_TB_CALL_STATE_LOC_REMOTE_HELD;
            }
            else if ((p_call_info->state == ACC_TB_CALL_STATE_ACTIVE)
                        || (p_call_info->state == ACC_TB_CALL_STATE_INCOMING))
            {
                p_call_info->state = ACC_TB_CALL_STATE_LOC_HELD;
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
        } break;

        case (ACC_TBS_ACTION_RETRIEVE_LOCAL):
        {
            if (p_call_info->state == ACC_TB_CALL_STATE_LOC_HELD)
            {
                acc_tbs_call_active(p_bearer_info, p_call_info);
            }
            else if (p_call_info->state == ACC_TB_CALL_STATE_LOC_REMOTE_HELD)
            {
                p_call_info->state = ACC_TB_CALL_STATE_REMOTE_HELD;
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
        } break;

        case (ACC_TBS_ACTION_HOLD_REMOTE):
        {
            if (p_call_info->state == ACC_TB_CALL_STATE_LOC_HELD)
            {
                p_call_info->state = ACC_TB_CALL_STATE_LOC_REMOTE_HELD;
            }
            else if (p_call_info->state == ACC_TB_CALL_STATE_ACTIVE)
            {
                p_call_info->state = ACC_TB_CALL_STATE_REMOTE_HELD;
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
        } break;

        case (ACC_TBS_ACTION_RETRIEVE_REMOTE):
        {
            if (p_call_info->state == ACC_TB_CALL_STATE_LOC_REMOTE_HELD)
            {
                p_call_info->state = ACC_TB_CALL_STATE_LOC_HELD;
            }
            else if (p_call_info->state == ACC_TB_CALL_STATE_REMOTE_HELD)
            {
                acc_tbs_call_active(p_bearer_info, p_call_info);
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
        } break;

        case (ACC_TBS_ACTION_ALERT_START):
        {
            // Check that call is an outgoing call in Dialing state
            if (GETB(p_call_info->flags, ACC_TB_CALL_FLAGS_OUTGOING)
                    && (p_call_info->state == ACC_TB_CALL_STATE_DIALING))
            {
                // Update call state
                p_call_info->state = ACC_TB_CALL_STATE_ALERTING;
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
        } break;

        default:
        // case (ACC_TBS_ACTION_ANSWER):
        {
            // Check that call is an outgoing call in Alerting state
            if (GETB(p_call_info->flags, ACC_TB_CALL_FLAGS_OUTGOING)
                    && (p_call_info->state == ACC_TB_CALL_STATE_ALERTING))
            {
                // Update call state
                p_call_info->state = ACC_TB_CALL_STATE_ACTIVE;
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
        } break;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Send a notification for the Call State characteristic
        acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_CALL_STATE);

        // Send a notification for the Bearer List Current Calls characteristic
        acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_CURR_CALLS_LIST);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Execute join operation
 *
 * @param[in] p_bearer_info     Pointer to Bearer information structure
 * @param[in] nb_calls          Number of calls to join
 * @param[in] p_call_ids        Pointer to list of call indexes
 ****************************************************************************************
 */
__STATIC void acc_tbs_call_join_exe(acc_tbs_bearer_t* p_bearer_info, uint8_t nb_calls,
                                    uint8_t* p_call_ids)
{
    // Indicate if at least one call state has been updated
    bool state_update = false;
    // Counter
    uint8_t cnt;
    // Pointer to Call information structure
    acc_tbs_call_t* p_call_info = (acc_tbs_call_t*)co_list_pick(&p_bearer_info->list_call);

    while (p_call_info != NULL)
    {
        // Check if call is joined
        for (cnt = 0; cnt < nb_calls; cnt++)
        {
            if (p_call_ids[cnt] == p_call_info->id)
            {
                break;
            }
        }

        if (cnt == nb_calls)
        {
            // Call in not in the list of calls to join
            if (p_call_info->state == ACC_TB_CALL_STATE_ACTIVE)
            {
                // Jump to locally held state
                p_call_info->state = ACC_TB_CALL_STATE_LOC_HELD;
                state_update = true;
            }
        }
        else
        {
            if (p_call_info->state == ACC_TB_CALL_STATE_LOC_HELD)
            {
                // Jump to active state
                p_call_info->state = ACC_TB_CALL_STATE_ACTIVE;
                state_update = true;
            }
            else if (p_call_info->state == ACC_TB_CALL_STATE_LOC_REMOTE_HELD)
            {
                // Jump to locally remotely held state
                p_call_info->state = ACC_TB_CALL_STATE_REMOTE_HELD;
                state_update = true;
            }
        }

        // Get next call
        p_call_info = (acc_tbs_call_t*)p_call_info->hdr.next;
    }

    if (state_update)
    {
        // Send a notification for the Call State characteristic
        acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_CALL_STATE);

        // Send a notification for the Bearer List Current Calls characteristic
        acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_CURR_CALLS_LIST);
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when Signal Strength Reporting timer expires
 *
 * @param[in] p_env     Pointer to Signal Strength Reporting management structure
 ****************************************************************************************
 */
__STATIC void acc_tbs_cb_report_timer(void* p_env)
{
    // Pointer to Signal Strength Reporting management structure
    acc_tbs_sign_strength_rep_t* p_signal_strength_rep = (acc_tbs_sign_strength_rep_t*)p_env;
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info = p_tbs_env->p_bearer_info[p_signal_strength_rep->bearer_lid];

    // Check if signal strength value has been updated since last notification
    if (p_bearer_info->sign_strength != p_signal_strength_rep->last_sign_strength)
    {
        // Check if current signal strength value must be notified to the Client device
        acc_tbs_send_ntf_sign_strength(p_bearer_info, p_signal_strength_rep->con_lid);
    }
}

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
__STATIC void acc_tbs_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid,
                                         uint16_t dummy, uint16_t status)
{
    // Bearer Set local index
    uint8_t bearer_lid = GETF(dummy, ACC_TBS_GATT_DUMMY_NTF_BEARER_LID);
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info = p_tbs_env->p_bearer_info[bearer_lid];

    // Check notification queue
    acc_tbs_check_ntf_queue(p_bearer_info, true);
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
__STATIC void acc_tbs_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                           uint16_t hdl, uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Pointer to Buffer
    co_buf_t* p_buf = NULL;
    // Bearer local index
    uint8_t bearer_lid;
    // Send configuration to GATT
    bool send_cfm = true;

    // Loop over the Telephone Bearer Service instance
    for (bearer_lid = 0; bearer_lid < p_tbs_env->nb_bearers; bearer_lid++)
    {
        // Pointer to Bearer information service
        acc_tbs_bearer_t* p_bearer_info = p_tbs_env->p_bearer_info[bearer_lid];
        // Characteristic type or notification-capable characteristic type
        uint8_t type;
        // Indicate if attribute is a descriptor or not
        bool desc;

        // Check if attribute belongs to this service
        if ((p_bearer_info == NULL)
                || (hdl < p_bearer_info->shdl)
                || (hdl > p_bearer_info->ehdl))
        {
            continue;
        }

        // Look for read attribute
        status = acc_tbs_find_attribute(p_bearer_info, hdl, &type, &desc);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to set of callback functions for communication with upper layer
            const acc_tbs_cb_t* p_cb = p_tbs_env->p_cb;

            if (desc)
            {
                status = acc_tbs_prepare_buf_cfg(&p_buf, p_bearer_info->con_info[con_lid].cli_cfg_bf,
                                                 type);
            }
            else
            {
                if ((type == ACC_TB_CHAR_TYPE_PROV_NAME)
                        || (type == ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST))
                {
                    // Request needed value from the upper layer
                    p_cb->cb_get_req(bearer_lid, 0, con_lid, type, token, offset, max_length);
                    send_cfm = false;
                }
                else if (type == ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID)
                {
                    // Pointer to Call information structure
                    acc_tbs_call_t* p_call_info = p_bearer_info->p_in_call_info;

                    if (p_bearer_info->p_in_call_info != NULL)
                    {
                        // Maximum data length should be reduced by 1 as we will have to set the call index
                        if (offset == 0)
                        {
                            max_length -= 1;
                        }

                        // Request needed value from the upper layer
                        p_cb->cb_get_req(bearer_lid, p_call_info->id, con_lid, type, token,
                                         offset, max_length);
                        send_cfm = false;
                    }
                    else
                    {
                        // TODO [LT] - Send an empty value for now, which call index to set ?
                        status = acc_tbs_prepare_buf_str(&p_buf, 0, NULL);
                    }
                }
                else if (type == ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME)
                {
                    // Pointer to Call information structure
                    acc_tbs_call_t* p_call_info = p_bearer_info->p_call_info;

                    if (p_bearer_info->p_call_info != NULL)
                    {
                        // Maximum data length should be reduced by 1 as we will have to set the call index
                        if (offset == 0)
                        {
                            max_length -= 1;
                        }

                        // Request needed value from the upper layer
                        p_cb->cb_get_req(bearer_lid, p_call_info->id, con_lid, type, token,
                                         offset, max_length);
                        send_cfm = false;
                    }
                    else
                    {
                        // TODO [LT] - Send an empty value for now, which call index to set ?
                        status = acc_tbs_prepare_buf_str(&p_buf, 0, NULL);
                    }
                }
                else if (type == ACC_TB_CHAR_TYPE_UCI)
                {
                    status = acc_tbs_prepare_buf_uci(&p_buf, p_bearer_info);
                }
                else if ((type == ACC_TB_CHAR_TYPE_TECHNO)
                            || (type == ACC_TB_CHAR_TYPE_SIGN_STRENGTH)
                            || (type == ACC_TB_CHAR_TYPE_CCID)
                            || (type == ACC_TB_CHAR_TYPE_TERM_REASON))
                {
                    status = acc_tbs_prepare_buf_u8(&p_buf, p_bearer_info, type);
                }
                else if (type == ACC_TB_CHAR_TYPE_SIGN_STRENGTH_INTV)
                {
                    status = acc_tbs_prepare_buf_sign_strength_intv(&p_buf, p_bearer_info, con_lid);
                }
                else if ((type == ACC_TB_CHAR_TYPE_STATUS_FLAGS)
                            || (type == ACC_TB_CHAR_TYPE_CALL_CTL_PT_OPT_OPCODES))
                {
                    status = acc_tbs_prepare_buf_u16(&p_buf, p_bearer_info, type);
                }
                else if (type == ACC_TB_CHAR_TYPE_CURR_CALLS_LIST)
                {
                    status = acc_tbs_prepare_buf_curr_calls_list(&p_buf, p_bearer_info);
                }
                else if (type == ACC_TB_CHAR_TYPE_CALL_STATE)
                {
                    status = acc_tbs_prepare_buf_call_state(&p_buf, p_bearer_info);
                }
                else // if (type == ACC_TB_CHAR_TYPE_INCOMING_CALL)
                {
                    status = acc_tbs_prepare_buf_incoming_call(&p_buf, p_bearer_info);
                }
            }

            break;
        }
    }

    if (send_cfm == true)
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
__STATIC void acc_tbs_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                          uint16_t offset, co_buf_t* p_buf)
{
    // Bearer local index
    uint8_t bearer_lid;

    // Loop over the Telephone Bearer Service instance
    for (bearer_lid = 0; bearer_lid < p_tbs_env->nb_bearers; bearer_lid++)
    {
        // Pointer to Bearer information service
        acc_tbs_bearer_t* p_bearer_info = p_tbs_env->p_bearer_info[bearer_lid];
        // Characteristic type or notification-capable characteristic type
        uint8_t type;
        // Indicate if attribute is a descriptor or not
        bool desc;

        // Check if attribute belongs to this service
        if ((p_bearer_info == NULL)
                || (hdl < p_bearer_info->shdl)
                || (hdl > p_bearer_info->ehdl))
        {
            continue;
        }

        // Look for read attribute
        if (acc_tbs_find_attribute(p_bearer_info, hdl, &type, &desc) == GAF_ERR_NO_ERROR)
        {
            // Pointer to Buffer metadata structure
            acc_tbs_buf_metadata_wr_t* p_metadata = (acc_tbs_buf_metadata_wr_t*)co_buf_metadata(p_buf);

            // Fill the metadata structure
            p_metadata->con_lid = con_lid;
            p_metadata->type = type;
            p_metadata->p_bearer_info = p_bearer_info;
            p_metadata->token = token;
            p_metadata->desc = desc;
            p_metadata->wait_cfm = false;

            // Insert the buffer in the write queue
            co_list_push_back(&p_bearer_info->queue_wr, &p_buf->hdr);

            // Acquire the buffer
            co_buf_acquire(p_buf);

            // Check write queue
            acc_tbs_check_wr_queue(p_bearer_info);
        }

        break;
    }
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t acc_tbs_gatt_cb = {
    .cb_event_sent = acc_tbs_gatt_cb_event_sent,
    .cb_att_read_get = acc_tbs_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = acc_tbs_gatt_cb_att_val_set,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void acc_tbs_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_tbs_env != NULL)
        {
            // Bearer local index
            uint8_t bearer_lid;

            for (bearer_lid = 0; bearer_lid < p_tbs_env->nb_bearers; bearer_lid++)
            {
                // Pointer to Bearer information structure
                acc_tbs_bearer_t* p_bearer_info = p_tbs_env->p_bearer_info[bearer_lid];

                if (p_bearer_info != NULL)
                {
                    // Pointer to Call information structure
                    acc_tbs_call_t* p_call_info = (acc_tbs_call_t*)co_list_pick(&p_bearer_info->list_call);

                    while (p_call_info != NULL)
                    {
                        // Pointer to next Call information structure
                        acc_tbs_call_t* p_call_info_next = (acc_tbs_call_t*)p_call_info->hdr.next;

                        // Check if Call information structure has been dynamically allocated
                        if (GETB(p_call_info->status_bf, ACC_TBS_CALL_STATUS_DYN_ALLOC))
                        {
                            // Free the Call information structure
                            ke_free(p_call_info);
                        }

                        p_call_info = p_call_info_next;
                    }

                    // Free the information structure
                    ke_free(p_bearer_info);
                }
            }

            // Free the environment
            ke_free(p_tbs_env);
        }
    }

    // Reset pointer to environment
    p_tbs_env = NULL;
}

void acc_tbs_disconnect(uint8_t con_lid)
{
    if (p_tbs_env != NULL)
    {
        // Bearer local index
        uint8_t bearer_lid;

        for (bearer_lid = 0; bearer_lid < p_tbs_env->nb_bearers; bearer_lid++)
        {
            // Pointer to Bearer information structure
            acc_tbs_bearer_t* p_bearer_info = p_tbs_env->p_bearer_info[bearer_lid];

            if (p_bearer_info != NULL)
            {
                // Pointer to Connection information structure
                acc_tbs_con_t* p_con_info = &p_bearer_info->con_info[con_lid];

                // Check if reporting of signal strength is supported
                if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_SIGNAL_STRENGTH_SUPP))
                {
                    // Pointer to Signal Strength Reporting information structure
                    acc_tbs_sign_strength_rep_t* p_sign_strength_rep
                                            = &p_bearer_info->p_signal_strength_rep[con_lid];

                    // Stop the timer
                    co_time_timer_stop(&p_sign_strength_rep->timer_report);

                    // Clear the interval
                    p_sign_strength_rep->sign_strength_intv_s = 0;
                }

                // Clear content of the Connection information structure
                p_con_info->cli_cfg_bf = 0;
            }
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t acc_tbs_configure(uint8_t nb_tbs, uint8_t call_pool_size, uint8_t call_pool_uri_len,
                           uint8_t uri_len_max, const acc_tbs_cb_t* p_cb, uint16_t pref_mtu)
{
    // Status
    uint16_t status;

    if (p_tbs_env == NULL)
    {
        // Check provided parameters
        if ((uri_len_max != 0)
                && !((call_pool_size != 0)
                        && ((call_pool_uri_len == 0) || (call_pool_uri_len > uri_len_max)))
                && (p_cb != NULL)
                && (p_cb->cb_bond_data != NULL)
                && (p_cb->cb_report_intv != NULL)
                && (p_cb->cb_get_req != NULL)
                && (p_cb->cb_call_req != NULL))
        {
            // URI length for Call structure
            uint8_t pool_uri_len = (call_pool_uri_len != 0) ? call_pool_uri_len : uri_len_max;
            // Size of memory block to allocate for Environment structure (+ 1 for Generic Telephone
            // Bearer Service) and pool of Call structure
            uint16_t size = sizeof(acc_tbs_env_t) + (nb_tbs + 1) * sizeof(acc_tbs_bearer_t*);
            uint16_t size_pool = call_pool_size * CO_ALIGN4_HI(sizeof(acc_tbs_call_t) + pool_uri_len);

            // Allocate environment structure
            p_tbs_env = (acc_tbs_env_t*)ke_malloc(size + size_pool, KE_MEM_ENV);

            if (p_tbs_env != NULL)
            {
                // Initialize content of the allocated structure
                memset(p_tbs_env, 0, size + size_pool);

                // Keep provided parameters
                p_tbs_env->p_cb = p_cb;
                p_tbs_env->uri_len_max = uri_len_max;
                p_tbs_env->nb_bearers = nb_tbs + 1;
                p_tbs_env->call_id = 1;
                p_tbs_env->pool_uri_len = pool_uri_len;

                // Register as GATT User
                status = gatt_user_srv_register(co_max(L2CAP_COC_MTU_MIN, pref_mtu), 0,
                                                &acc_tbs_gatt_cb, &p_tbs_env->user_lid);

                if (call_pool_size)
                {
                    // Allocate Call information structure
                    acc_tbs_call_t* p_call_info = (acc_tbs_call_t*)((uint32_t)p_tbs_env + size);
                    // Counter
                    uint8_t cnt;

                    for (cnt = 0; cnt < call_pool_size; cnt++)
                    {
                        // Add the structure in the pool of Call information structures
                        co_list_push_back(&p_tbs_env->pool_call, &p_call_info->hdr);

                        p_call_info = (acc_tbs_call_t*)((uint32_t)p_call_info
                                            + CO_ALIGN4_HI(sizeof(acc_tbs_call_t) + pool_uri_len));
                    }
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

uint16_t acc_tbs_add(uint8_t cfg_bf, uint8_t nb_att_rsvd, uint8_t ccid, uint8_t opt_opcodes_bf,
                     uint8_t bearer_uci_len, uint8_t* p_bearer_uci, uint8_t* p_bearer_lid)
{
    // Status
    uint16_t status;

    if (p_tbs_env != NULL)
    {
        // Check provided parameters
        if ((bearer_uci_len != 0)
                && (p_bearer_uci != NULL)
                && (p_bearer_lid != NULL))
        {
            // Pointer to Bearer information structure
            acc_tbs_bearer_t* p_bearer_info;

            // Check if a new instance can be added
            for ((*p_bearer_lid) = 0; (*p_bearer_lid) < p_tbs_env->nb_bearers; (*p_bearer_lid)++)
            {
                p_bearer_info = p_tbs_env->p_bearer_info[*p_bearer_lid];

                if (p_bearer_info == NULL)
                {
                    break;
                }
            }

            if (*p_bearer_lid < p_tbs_env->nb_bearers)
            {
                // Size of memory block to allocate for Bearer Information structure and
                // Signal Strength Reporting information structures
                uint16_t size = CO_ALIGN4_HI(sizeof(acc_tbs_bearer_t) + bearer_uci_len);
                uint16_t size_sign_strength;

                // Check if reporting of signal strength is supported
                if (GETB(cfg_bf, ACC_TBS_CFG_SIGNAL_STRENGTH_SUPP))
                {
                    size_sign_strength = (BLE_CONNECTION_MAX * sizeof(acc_tbs_sign_strength_rep_t));
                }
                else
                {
                    size_sign_strength = 0;
                }

                // Allocate the memory block
                p_bearer_info = (acc_tbs_bearer_t*)ke_malloc(size + size_sign_strength, KE_MEM_ENV);

                if (p_bearer_info != NULL)
                {
                    // Initialize allocated memory block
                    memset(p_bearer_info, 0, size + size_sign_strength);

                    // Keep provided parameters
                    p_bearer_info->cfg_bf = cfg_bf;
                    p_bearer_info->ccid = ccid;
                    p_bearer_info->lid = *p_bearer_lid;
                    p_bearer_info->opt_opcodes_bf = opt_opcodes_bf & ACC_TB_OPT_OPCODES_MASK;
                    p_bearer_info->sign_strength = ACC_TB_SIGN_STRENGTH_UNAVA;
                    p_bearer_info->uci_len = bearer_uci_len;
                    memcpy(&p_bearer_info->uci[0], p_bearer_uci, bearer_uci_len);

                    if (GETB(cfg_bf, ACC_TBS_CFG_SIGNAL_STRENGTH_SUPP))
                    {
                        // Connection local index
                        uint8_t con_lid;

                        p_bearer_info->p_signal_strength_rep
                                = (acc_tbs_sign_strength_rep_t*)((uint32_t)p_bearer_info + size);

                        for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
                        {
                            // Pointer to Connection information structure
                            acc_tbs_sign_strength_rep_t* p_signal_strength_rep
                                                    = &p_bearer_info->p_signal_strength_rep[con_lid];

                            p_signal_strength_rep->con_lid = con_lid;
                            p_signal_strength_rep->bearer_lid = *p_bearer_lid;
                            p_signal_strength_rep->sign_strength_intv_s = 0;
                            p_signal_strength_rep->timer_report.p_env = p_signal_strength_rep;
                            p_signal_strength_rep->timer_report.cb = acc_tbs_cb_report_timer;
                        }
                    }
                    else
                    {
                        p_bearer_info->p_signal_strength_rep = NULL;
                    }

                    // Add the service in the database
                    status = acc_tbs_tbs_add(p_bearer_info, nb_att_rsvd);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        p_tbs_env->p_bearer_info[*p_bearer_lid] = p_bearer_info;
                    }
                    else
                    {
                        // Free the allocated memory block
                        ke_free(p_bearer_info);
                    }
                }
                else
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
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

uint16_t acc_tbs_enable(void)
{
    return (GAF_ERR_NO_ERROR);
}

uint16_t acc_tbs_restore_bond_data(uint8_t bearer_lid, uint8_t con_lid, uint8_t sign_strength_intv_s,
                          uint16_t cli_cfg_bf, uint16_t evt_cfg_bf)
{
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    // Status
    uint16_t status = acc_tbs_get_bearer(bearer_lid, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Connection information structure
        acc_tbs_con_t* p_con_info;

        // Get Connection information structure
        status = acc_tbs_get_con(p_bearer_info, con_lid, &p_con_info);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Mask
            uint16_t mask = ACC_TBS_CLI_CFG_BF_MASK;

            // Check if Bearer Signal Strength characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_SIGNAL_STRENGTH_SUPP))
            {
                mask |= CO_BIT(ACC_TB_CHAR_TYPE_SIGN_STRENGTH);
            }

            // Check if Incoming Call Target Bearer URI characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_INCOMING_TARGET_URI_SUPP))
            {
                mask |= CO_BIT(ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID);
            }

            // Check if Call Friendly Name characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_FRIENDLY_NAME_SUPP))
            {
                mask |= CO_BIT(ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME);
            }

            // Check if sending of notifications is supported for Bearer URI Schemes Supported
            // List characteristic
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_URI_SCHEMES_NTF_SUPP))
            {
                mask |= CO_BIT(ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST);
            }

            // Mask provided client configuration bit field and keep it
            cli_cfg_bf &= mask;
            p_con_info->cli_cfg_bf = cli_cfg_bf;

            // Check if reporting of signal strength is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_SIGNAL_STRENGTH_SUPP))
            {
                /// Pointer to Signal Strength Reporting management structure
                acc_tbs_sign_strength_rep_t* p_signal_strength_rep
                                                = &p_bearer_info->p_signal_strength_rep[con_lid];

                // Keep provided interval
                p_signal_strength_rep->sign_strength_intv_s = sign_strength_intv_s;
            }

            // TODO [LT] - Use evt_cfg_bf
            evt_cfg_bf &= cli_cfg_bf;
        }
    }

    return (status);
}

uint16_t acc_tbs_set(uint8_t bearer_lid, uint8_t char_type, uint8_t val)
{
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    // Status
    uint16_t status = acc_tbs_get_bearer(bearer_lid, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided characteristic type
        if (char_type == ACC_TB_CHAR_TYPE_SIGN_STRENGTH)
        {
            // Check if reporting of signal strength is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_SIGNAL_STRENGTH_SUPP))
            {
                uint8_t sign_strength = val;

                if ((sign_strength <= ACC_TB_SIGN_STRENGTH_MAX)
                        || (sign_strength == ACC_TB_SIGN_STRENGTH_UNAVA))
                {
                    // Check if the signal strength value has been updated
                    if (sign_strength != p_bearer_info->sign_strength)
                    {
                        // Keep the provided value
                        p_bearer_info->sign_strength = sign_strength;

                        // Send notification for the Bearer Signal Strength characteristic
                        acc_tbs_send_ntf_sign_strength(p_bearer_info, GAP_INVALID_CONIDX);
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
        }
        else if (char_type == ACC_TB_CHAR_TYPE_TECHNO)
        {
            uint8_t techno = val;

            if (techno < ACC_TB_TECHNO_MAX)
            {
                // Check if technology value has been updated
                if (techno != p_bearer_info->techno)
                {
                    // Keep the provided value
                    p_bearer_info->techno = techno;

                    // Send notification for the updated characteristic
                    acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_TECHNO);
                }
            }
            else
            {
                status = GAF_ERR_INVALID_PARAM;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_tbs_set_status(uint8_t bearer_lid, uint8_t status_type, uint8_t val)
{
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    // Status
    uint16_t status = acc_tbs_get_bearer(bearer_lid, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided value
        if (status_type < ACC_TBS_STATUS_TYPE_MAX)
        {
            // Current Status Flags characteristic value
            uint8_t status_flags = p_bearer_info->status_flags;

            if (val)
            {
                p_bearer_info->status_flags |= CO_BIT(status_type);
            }
            else
            {
                p_bearer_info->status_flags &= ~CO_BIT(status_type);
            }

            // Check if characteristic value has changed
            if (status_flags != p_bearer_info->status_flags)
            {
                // Send notification for the updated characteristic
                acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_STATUS_FLAGS);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t acc_tbs_set_long(uint8_t bearer_lid, uint8_t char_type, uint8_t len, uint8_t* p_val)
{
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    // Status
    uint16_t status = acc_tbs_get_bearer(bearer_lid, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        do
        {
            // Check provided characteristic type
            if (((char_type != ACC_TB_CHAR_TYPE_PROV_NAME)
                    && (char_type != ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST))
                    || ((len != 0) && (p_val == NULL)))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            if (char_type == ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST)
            {
                // Check that sending of notifications is supported for Bearer URI Schemes
                // Supported List
                if (!GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_URI_SCHEMES_NTF_SUPP))
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }
            }

            // Send notification for the indicated characteristic
            acc_tbs_send_ntf_str(p_bearer_info, char_type, len, p_val);
        } while (0);
    }

    return (status);
}

uint16_t acc_tbs_call_incoming(uint8_t bearer_lid, uint8_t uri_len, uint8_t tgt_uri_len,
                               uint8_t friendly_name_len, uint8_t* p_uri, uint8_t* p_tgt_uri,
                               uint8_t* p_friendly_name, uint8_t* p_call_id)
{
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    // Status
    uint16_t status = acc_tbs_get_bearer(bearer_lid, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        do
        {
            // Pointer to Call information structure
            acc_tbs_call_t* p_call_info;

            // By default, consider that a parameter is invalid
            status = GAF_ERR_INVALID_PARAM;

            // Check provided parameters
            if ((uri_len > p_tbs_env->uri_len_max)
                    || ((uri_len != 0) && (p_uri == NULL))
                    || (p_call_id == NULL))
            {
                break;
            }

            // Check if Incoming Call Target Bearer URI characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_INCOMING_TARGET_URI_SUPP))
            {
                if ((tgt_uri_len != 0) && (p_tgt_uri == NULL))
                {
                    break;
                }
            }

            // Check if Call Friendly Name characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_FRIENDLY_NAME_SUPP))
            {
                if ((friendly_name_len != 0) && (p_friendly_name == NULL))
                {
                    break;
                }
            }

            // Seek for a Call structure
            status = acc_tbs_get_call_new(uri_len, ACC_TB_DIRECTION_INCOMING,
                                          p_uri, &p_call_info);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Return the allocated index
            *p_call_id = p_call_info->id;

            // Insert the Call structure in the list of Calls for the Bearer
            co_list_push_back(&p_bearer_info->list_call, &p_call_info->hdr);
            p_call_info->bearer_lid = p_bearer_info->lid;
            p_bearer_info->nb_calls++;
            p_bearer_info->p_in_call_info = p_call_info;
            p_bearer_info->p_call_info = p_call_info;

            // Send a notification for the Call State characteristic
            acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_CALL_STATE);

            // Send a notification for the Incoming Call characteristic
            acc_tbs_send_ntf_call(p_bearer_info, p_call_info,
                                  ACC_TB_CHAR_TYPE_INCOMING_CALL, 0, NULL);

            // Check if Incoming Call Target Bearer URI characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_INCOMING_TARGET_URI_SUPP)
                    && (tgt_uri_len != 0))
            {
                // Send a notification for the Incoming Call Target Bearer URI characteristic
                acc_tbs_send_ntf_call(p_bearer_info, p_call_info,
                                      ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID, tgt_uri_len, p_tgt_uri);
            }

            // Check if Call Friendly Name characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_FRIENDLY_NAME_SUPP)
                    && (friendly_name_len != 0))
            {
                // Send a notification for the Call Friendly Name characteristic
                acc_tbs_send_ntf_call(p_bearer_info, p_call_info, ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME,
                                      friendly_name_len, p_friendly_name);
            }

            // Send a notification for the Bearer List Current Calls characteristic
            acc_tbs_send_ntf(p_bearer_info, ACC_TB_CHAR_TYPE_CURR_CALLS_LIST);
        } while (0);
    }

    return (status);
}

uint16_t acc_tbs_call_outgoing(uint8_t bearer_lid, uint8_t uri_len,
                               uint8_t friendly_name_len, uint8_t* p_uri,
                               uint8_t* p_friendly_name, uint8_t* p_call_id)
{
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    // Status
    uint16_t status = acc_tbs_get_bearer(bearer_lid, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        do
        {
            // Pointer to Call information structure
            acc_tbs_call_t* p_call_info;

            // By default, consider that a parameter is invalid
            status = GAF_ERR_INVALID_PARAM;

            // Check provided parameters
            if ((uri_len > p_tbs_env->uri_len_max)
                    || ((uri_len != 0) && (p_uri == NULL))
                    || (p_call_id == NULL))
            {
                break;
            }

            // Check if Call Friendly Name characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_FRIENDLY_NAME_SUPP))
            {
                if ((friendly_name_len != 0) && (p_friendly_name == NULL))
                {
                    break;
                }
            }

            // Seek for a Call structure
            status = acc_tbs_get_call_new(uri_len, ACC_TB_DIRECTION_OUTGOING,
                                          p_uri, &p_call_info);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Return the allocated index
            *p_call_id = p_call_info->id;

            // Bind the call with the bearer
            acc_tbs_call_outgoing_exe(p_bearer_info, p_call_info, friendly_name_len, p_friendly_name);
        } while (0);
    }

    return (status);
}

uint16_t acc_tbs_call_action(uint8_t bearer_lid, uint8_t call_id, uint8_t action, uint8_t reason)
{
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    // Status
    uint16_t status = acc_tbs_get_bearer(bearer_lid, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        do
        {
            // Pointer to Call information structure
            acc_tbs_call_t* p_call_info;

            // Check provided parameter
            if (action >= ACC_TBS_ACTION_MAX)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            if (action == ACC_TBS_ACTION_TERMINATE)
            {
                if (reason == ACC_TB_TERM_REASON_CLI_END)
                {
                    status = GAF_ERR_INVALID_PARAM;
                    break;
                }
            }

            // Seek for indicated call
            status = acc_tbs_get_call(p_bearer_info, call_id, &p_call_info);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            status = acc_tbs_call_action_exe(p_bearer_info, p_call_info, action, reason);
        } while (0);
    }

    return (status);
}

uint16_t acc_tbs_call_join(uint8_t bearer_lid, uint8_t nb_calls, uint8_t* p_call_ids)
{
    // Pointer to Bearer information structure
    acc_tbs_bearer_t* p_bearer_info;
    // Status
    uint16_t status = acc_tbs_get_bearer(bearer_lid, &p_bearer_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((bearer_lid < p_tbs_env->nb_bearers)
                && (p_call_ids != NULL)
                && (nb_calls >= 2))
        {
            // Counter
            uint8_t cnt;

            // Check if list of calls is valid
            for (cnt = 0; cnt < nb_calls; cnt++)
            {
                // Pointer to Call information structure
                acc_tbs_call_t* p_call_info;

               // Seek for indicated call
               status = acc_tbs_get_call(p_bearer_info, p_call_ids[cnt],
                                         &p_call_info);

               // Call cannot be in incoming state
               if (status != GAF_ERR_NO_ERROR)
               {
                   break;
               }

               if (p_call_info->state == ACC_TB_CALL_STATE_INCOMING)
               {
                   status = GAF_ERR_COMMAND_DISALLOWED;
                   break;
               }
            }

            if (status == GAF_ERR_NO_ERROR)
            {
                // Execute join operation
                acc_tbs_call_join_exe(p_bearer_info, nb_calls, p_call_ids);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

void acc_tbs_cfm_get(uint16_t status, uint8_t bearer_lid, uint8_t call_id, uint8_t con_lid,
                     uint8_t char_type, uint16_t token, uint16_t offset, uint16_t length, uint8_t* p_val)
{
    do
    {
        // Pointer to Buffer
        co_buf_t* p_buf = NULL;
        // Pointer to Bearer information structure
        acc_tbs_bearer_t* p_bearer_info;

        if (acc_tbs_get_bearer(bearer_lid, &p_bearer_info) != GAF_ERR_NO_ERROR)
        {
            break;
        }

        // Check provided parameters
        if (((char_type != ACC_TB_CHAR_TYPE_PROV_NAME)
                        && (char_type != ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID)
                        && (char_type != ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME)
                        && (char_type != ACC_TB_CHAR_TYPE_URI_SCHEMES_LIST))
                || (con_lid >= BLE_CONNECTION_MAX)
                || ((status == GAF_ERR_NO_ERROR)
                        && (length != 0)
                        && (p_val == NULL)))
        {
            break;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            if ((char_type == ACC_TB_CHAR_TYPE_IN_TGT_CALLER_ID)
                    || (char_type == ACC_TB_CHAR_TYPE_CALL_FRIENDLY_NAME))
            {
                // Pointer to Call information structure
                acc_tbs_call_t* p_call_info;

                status = acc_tbs_get_call(p_bearer_info, call_id, &p_call_info);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Indicate if it's the first segment of packet
                    bool first_seg = offset ? false : true;

                    acc_tbs_prepare_buf_call_str(&p_buf, p_call_info, first_seg, length, p_val);
                }
            }
            else
            {
                status = acc_tbs_prepare_buf_str(&p_buf, length, p_val);
            }
        }

        // Provide the prepared buffer to GATT
        gatt_srv_att_read_get_cfm(con_lid, p_tbs_env->user_lid, token, status,
                                  co_buf_data_len(p_buf), p_buf);

        // Release the buffer
        co_buf_release(p_buf);
    } while (0);
}

void acc_tbs_cfm_call(uint16_t status, uint8_t bearer_lid,
                      uint8_t friendly_name_len, uint8_t* p_friendly_name)
{
    do
    {
        // Pointer to Bearer information structure
        acc_tbs_bearer_t* p_bearer_info;
        // Pointer to Buffer
        co_buf_t* p_buf;
        // Pointer to Buffer metadata structure
        acc_tbs_buf_metadata_wr_t* p_metadata;

        if (acc_tbs_get_bearer(bearer_lid, &p_bearer_info) != GAF_ERR_NO_ERROR)
        {
            break;
        }

        // Get first buffer in the write queue
        p_buf = (co_buf_t*)co_list_pick(&p_bearer_info->queue_wr);

        if (p_buf == NULL)
        {
            break;
        }

        p_metadata = (acc_tbs_buf_metadata_wr_t*)co_buf_metadata(p_buf);

        // Check that confirmation was expected
        if ((p_metadata->wait_cfm == 0)
                || (p_metadata->p_bearer_info != p_bearer_info))
        {
            break;
        }

        // Send notification response
        acc_tbs_send_ntf_cp_rsp(p_bearer_info, p_metadata->con_lid,
                                p_metadata->opcode, p_metadata->p_call_info->id, status);

        // Perform the appropriate action
        if (p_metadata->opcode == ACC_TB_OPCODE_ORIGINATE)
        {
            // Check if Call Friendly Name characteristic is supported
            if (GETB(p_bearer_info->cfg_bf, ACC_TBS_CFG_FRIENDLY_NAME_SUPP))
            {
                if ((friendly_name_len != 0) && (p_friendly_name == NULL))
                {
                    break;
                }
            }

            acc_tbs_call_outgoing_exe(p_bearer_info, p_metadata->p_call_info,
                                      friendly_name_len, p_friendly_name);
        }
        else if (p_metadata->opcode == ACC_TB_OPCODE_JOIN)
        {
            // Retrieve number of calls and list of call indexes
            uint8_t nb_calls = co_buf_data_len(p_buf) - ACC_TB_CP_CALL_ID_POS;
            uint8_t* p_call_ids = co_buf_data(p_buf) + ACC_TB_CP_CALL_ID_POS;

            acc_tbs_call_join_exe(p_bearer_info, nb_calls, p_call_ids);
        }
        else
        {
            // Convert operation into an action
            uint8_t action;

            switch (p_metadata->opcode)
            {
                case (ACC_TB_OPCODE_ACCEPT):
                {
                    action = ACC_TBS_ACTION_ACCEPT;
                } break;

                case (ACC_TB_OPCODE_TERMINATE):
                {
                    action = ACC_TBS_ACTION_TERMINATE;
                } break;

                case (ACC_TB_OPCODE_HOLD):
                {
                    action = ACC_TBS_ACTION_HOLD_LOCAL;
                } break;

                //case (ACC_TB_OPCODE_RETRIEVE):
                default:
                {
                    action = ACC_TBS_ACTION_RETRIEVE_LOCAL;
                } break;
            }

            status = acc_tbs_call_action_exe(p_bearer_info, p_metadata->p_call_info, action,
                                             ACC_TB_TERM_REASON_CLI_END);
        }

        // Remove the buffer from the write queue
        co_list_pop_front(&p_bearer_info->queue_wr);

        // Release the buffer
        co_buf_release(p_buf);

        // Check content of the write queue
        acc_tbs_check_wr_queue(p_bearer_info);
    } while (0);
}

#endif //(GAF_ACC_TBS)

/// @} ACC_TBS
