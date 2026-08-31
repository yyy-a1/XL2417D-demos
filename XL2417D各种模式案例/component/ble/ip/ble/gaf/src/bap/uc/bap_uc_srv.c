/**
 ****************************************************************************************
 *
 * @file bap_uc_srv.c
 *
 * @brief Basic Audio Profile - Unicast Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_UC_SRV Basic Audio Profile - Unicast Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_uc_srv.h"             // Basic Audio Profile Unicast Server Definitions

#if (GAF_BAP_UC_SRV)

#include "bap_uc_ascs_int.h"        // Audio Stream Control Service Definitions
#include "gaf_int.h"                // Internal Definitions
#include "co_djob.h"                // Delayed Job Definitions
#include "iap.h"                    // Isochronous Access Profile Definitions
#include "../codec/bap_codec.h"     // BAP Codec Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Number of attributes in an instance of the ASE characteristic
#define BAP_UC_SRV_ASE_ATT_NB         (3)

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Index of attributes for Audio Stream Control Service
enum bap_uc_srv_att
{
    /// Audio Stream Control Service Declaration
    BAP_UC_SRV_ATT_SVC,

    /// ASE Control Point Characteristic Declaration
    BAP_UC_SRV_ATT_CP_CHAR,
    /// ASE Control Point Characteristic Value
    BAP_UC_SRV_ATT_CP_VAL,
    /// ASE Control Point Client Characteristic Configuration Descriptor
    BAP_UC_SRV_ATT_CP_CFG,

    /// ASE Characteristic Declaration
    BAP_UC_SRV_ATT_ASE_CHAR,
    /// ASE Characteristic Value
    BAP_UC_SRV_ATT_ASE_VAL,
    /// ASE Client Characteristic Configuration Descriptor
    BAP_UC_SRV_ATT_ASE_CFG,

    BAP_UC_SRV_ATT_MAX_NB,
};

/// Meaning of dummy value provided to GATT
enum bap_uc_srv_gatt_dummy_bf
{
    /// Characteristic type
    BAP_UC_SRV_GATT_DUMMY_CHAR_TYPE_LSB = 0,
    BAP_UC_SRV_GATT_DUMMY_CHAR_TYPE_MASK = 0x00FF,
};

/// Status bit field meaning
enum bap_uc_srv_status_bf
{
    /// Indicate if a notification is being sent
    BAP_UC_SRV_STATUS_NTF_POS = 0,
    BAP_UC_SRV_STATUS_NTF_BIT = CO_BIT(BAP_UC_SRV_STATUS_NTF_POS),

    /// Indicate if confirmation from upper layer is expected
    BAP_UC_SRV_STATUS_WAIT_CFM_POS = 1,
    BAP_UC_SRV_STATUS_WAIT_CFM_BIT = CO_BIT(BAP_UC_SRV_STATUS_WAIT_CFM_POS),

    /// Indicate if a write of ASE Control Point characteristic is being handled
    BAP_UC_SRV_STATUS_WR_CP_BUSY_POS = 2,
    BAP_UC_SRV_STATUS_WR_CP_BUSY_BIT = CO_BIT(BAP_UC_SRV_STATUS_WR_CP_BUSY_POS),

    /// Indicate if IAP is busy or not
    BAP_UC_SRV_STATUS_IAP_BUSY_POS = 3,
    BAP_UC_SRV_STATUS_IAP_BUSY_BIT = CO_BIT(BAP_UC_SRV_STATUS_IAP_BUSY_POS),
};

/// Status bit field meaning for a Group
enum bap_uc_srv_grp_status_bf
{
    /// Indicate if Group is used or not
    BAP_UC_SRV_GRP_STATUS_USED_POS = 0,
    BAP_UC_SRV_GRP_STATUS_USED_BIT = CO_BIT(BAP_UC_SRV_GRP_STATUS_USED_POS),
};

/// Status bit field meaning for a Stream
enum bap_uc_srv_stream_status_bf
{
    /// Indicate if Stream is used or not
    BAP_UC_SRV_STREAM_STATUS_USED_POS = 0,
    BAP_UC_SRV_STREAM_STATUS_USED_BIT = CO_BIT(BAP_UC_SRV_STREAM_STATUS_USED_POS),

    /// Indicate if Stream is busy or not
    BAP_UC_SRV_STREAM_STATUS_BUSY_POS = 1,
    BAP_UC_SRV_STREAM_STATUS_BUSY_BIT = CO_BIT(BAP_UC_SRV_STREAM_STATUS_BUSY_POS),

    /// Indicate if CIS is established or not
    BAP_UC_SRV_STREAM_STATUS_ESTAB_POS = 2,
    BAP_UC_SRV_STREAM_STATUS_ESTAB_BIT = CO_BIT(BAP_UC_SRV_STREAM_STATUS_ESTAB_POS),

    /// Indicate if CIS is prepared or not
    BAP_UC_SRV_STREAM_STATUS_PREPARED_POS = 3,
    BAP_UC_SRV_STREAM_STATUS_PREPARED_BIT = CO_BIT(BAP_UC_SRV_STREAM_STATUS_PREPARED_POS),

    /// Indicate if trigger must be enabled for BAP_UC_SRV_VS_SET_TRIGGER command
    BAP_UC_SRV_STREAM_STATUS_VS_SET_TRIGGER_ENABLE_POS = 4,
    BAP_UC_SRV_STREAM_STATUS_VS_SET_TRIGGER_ENABLE_BIT = CO_BIT(BAP_UC_SRV_STREAM_STATUS_VS_SET_TRIGGER_ENABLE_POS),
};

/// Status bit field for an ASE
enum bap_uc_srv_ase_status_bf
{
    /// Indicate if ASE is used or not
    BAP_UC_SRV_ASE_STATUS_USED_POS = 0,
    BAP_UC_SRV_ASE_STATUS_USED_BIT = CO_BIT(BAP_UC_SRV_ASE_STATUS_USED_POS),

    /// Indicate if ASE is busy or not
    BAP_UC_SRV_ASE_STATUS_BUSY_POS = 1,
    BAP_UC_SRV_ASE_STATUS_BUSY_BIT = CO_BIT(BAP_UC_SRV_ASE_STATUS_BUSY_POS),

    /// Indicate if data path has been setup or not
    BAP_UC_SRV_ASE_STATUS_DP_SETUP_POS = 2,
    BAP_UC_SRV_ASE_STATUS_DP_SETUP_BIT = CO_BIT(BAP_UC_SRV_ASE_STATUS_DP_SETUP_POS),

    /// If current state is Releasing, indicate if next state will be IDLE or Codec Configure
    BAP_UC_SRV_ASE_STATUS_RELEASE_IDLE_POS = 3,
    BAP_UC_SRV_ASE_STATUS_RELEASE_IDLE_BIT = CO_BIT(BAP_UC_SRV_ASE_STATUS_RELEASE_IDLE_POS),

    /// Indicate if data path is being setup
    BAP_UC_SRV_ASE_STATUS_DP_SETUPING_POS = 4,
    BAP_UC_SRV_ASE_STATUS_DP_SETUPING_BIT = CO_BIT(BAP_UC_SRV_ASE_STATUS_DP_SETUPING_POS),

    /// Indicate if Release or Disable procedure has been locally started
    BAP_UC_SRV_ASE_STATUS_LOCAL_POS = 5,
    BAP_UC_SRV_ASE_STATUS_LOCAL_BIT = CO_BIT(BAP_UC_SRV_ASE_STATUS_LOCAL_POS),
};

/// States for Enable procedure for an ASE
enum bap_uc_srv_ase_enable_state
{
    /// Wait for sending of notification for Enabling state
    BAP_UC_SRV_ASE_ENABLE_WAIT_SENT_ENABLING = 0,
    /// Wait for CIS establishment
    BAP_UC_SRV_ASE_ENABLE_WAIT_CIS_ESTAB,
    /// Wait for end of Setup Data Path
    BAP_UC_SRV_ASE_ENABLE_WAIT_DP_SETUP,
    /// Wait for Receiver Start Ready operation code
    BAP_UC_SRV_ASE_ENABLE_WAIT_RX_START_READY,
    /// Wait for sending of notification for Streaming state
    BAP_UC_SRV_ASE_ENABLE_WAIT_SENT_STREAMING,
};

/// States for Disable procedure for an ASE
enum bap_uc_srv_ase_disable_state
{
    /// Wait for sending of notification for Disabling state
    BAP_UC_SRV_ASE_DISABLE_WAIT_SENT_DISABLING = 0,
    /// Wait for end of Remove Data Path
    BAP_UC_SRV_ASE_DISABLE_WAIT_DP_REMOVE,
    /// Wait for Receiver Stop Ready operation code
    BAP_UC_SRV_ASE_DISABLE_WAIT_RX_STOP_READY,
    /// Wait for sending of notification for QoS Configured state
    BAP_UC_SRV_ASE_DISABLE_WAIT_SENT_QOS_CONFIGURED,
};

/// States for Release procedure for an ASE
enum bap_uc_srv_ase_release_state
{
    /// Wait for sending of notification for Releasing state
    BAP_UC_SRV_ASE_RELEASE_WAIT_SENT_RELEASING = 0,
    /// Wait for end of Remove Data Path
    BAP_UC_SRV_ASE_RELEASE_WAIT_DP_REMOVED,
    /// Wait for end of CIS disconnection
    BAP_UC_SRV_ASE_RELEASE_WAIT_CIS_DISC,
    /// Wait for sending of notification for Idle or Codec Configured state
    BAP_UC_SRV_ASE_RELEASE_WAIT_SENT_IDLE_CODEC,
};

/// States for Set Trigger procedure for a Stream
enum bap_uc_srv_stream_vs_set_trigger_state
{
    /// Wait for IAP access
    BAP_UC_SRV_STREAM_VS_SET_TRIGGER_WAIT_IAP = 0,
    /// Wait for end of Set Trigger IAP procedure
    BAP_UC_SRV_STREAM_VS_SET_TRIGGER_WAIT_IAP_END,
};

/// States for Release procedure for a stream
enum bap_uc_srv_stream_release_state
{
    /// Wait for IAP access for CIS disconnection
    BAP_UC_SRV_STREAM_RELEASE_WAIT_IAP_ACCESS = 0,
    /// Wait for end of CIS disconnection procedure
    BAP_UC_SRV_STREAM_RELEASE_WAIT_CIS_DISC,
    /// Wait for CIS disconnection initiated by Client
    BAP_UC_SRV_STREAM_RELEASE_WAIT_CIS_DISC_CLIENT,
};

/// States for Get Quality procedure for a Stream
enum bap_uc_srv_stream_get_quality_state
{
    /// Wait for IAP access
    BAP_UC_SRV_STREAM_GET_QUALITY_WAIT_IAP = 0,
    /// Wait for end of Get Quality IAP procedure
    BAP_UC_SRV_STREAM_GET_QUALITY_WAIT_QUALITY,
};

/// Procedure Types
enum bap_uc_srv_proc_type
{
    /// None
    BAP_UC_SRV_PROC_TYPE_NONE = 0,

    /// Enable
    BAP_UC_SRV_PROC_TYPE_ENABLE,
    /// Disable
    BAP_UC_SRV_PROC_TYPE_DISABLE,
    /// Release
    BAP_UC_SRV_PROC_TYPE_RELEASE,
    /// Get Quality
    BAP_UC_SRV_PROC_TYPE_GET_QUALITY,
    /// VS Set Trigger
    BAP_UC_SRV_PROC_TYPE_VS_SET_TRIGGER,
};

/// Events for BAP Unicast Server procedures
enum bap_uc_srv_evt
{
    /// Notification has been pushed for transmission
    BAP_UC_SRV_EVT_NTF_SENT = 0,
    /// CIS established
    BAP_UC_SRV_EVT_CIS_ESTABLISHED,
    /// CIS disconnected
    BAP_UC_SRV_EVT_CIS_DISCONNECTED,
    /// Data path setup
    BAP_UC_SRV_EVT_DP_SETUP,
    /// Data path removed
    BAP_UC_SRV_EVT_DP_REMOVED,
    /// Receiver Start Ready operation code received
    BAP_UC_SRV_EVT_RX_START_READY,
    /// Receiver Stop Ready operation code received
    BAP_UC_SRV_EVT_RX_STOP_READY,
    /// IAP access
    BAP_UC_SRV_EVT_IAP_ACCESS,
    /// Complete event for IAP VS Set Trigger procedure received
    BAP_UC_SRV_EVT_IAP_VS_SET_TRIGGER_END,
    /// Complete event for IAP Get Quality procedure received
    BAP_UC_SRV_EVT_IAP_GET_QUALITY_END,
    /// Complete event for IAP Disable Unicast Stream procedure received
    BAP_UC_SRV_EVT_IAP_DISABLE_END,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure for Write procedure
typedef struct bap_uc_srv_buf_metadata_wr
{
    /// Token
    uint16_t token;
    /// Total Data offset
    uint16_t data_offset;
    /// Data offset for the currently parsed ASE
    uint16_t data_offset_ase;
    /// Connection local index
    uint8_t con_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// ASE local index
    uint8_t ase_lid;
    /// Index of parsed ASE
    uint8_t ase_parsed_idx;
} bap_uc_srv_buf_metadata_wr_t;

/// Buffer Metadata structure for Notification procedure
typedef struct bap_uc_srv_buf_metadata_ntf
{
    /// Characteristic type
    uint8_t char_type;
    /// Connection local index
    uint8_t con_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// ASE local index
    uint8_t ase_lid;
} bap_uc_srv_buf_metadata_ntf_t;

/// Group information structure
typedef struct bap_uc_srv_grp
{
    /// CIG ID
    uint8_t cig_id;
    /// Number of streams in the group
    uint8_t nb_streams;
    /// IAP group local index
    uint8_t iap_group_lid;
    /// Status bit field (@see enum bap_uc_srv_grp_status_bf)
    uint8_t status_bf;
    /// Group local index
    uint8_t grp_lid;
} bap_uc_srv_grp_t;

/// Stream information structure
typedef struct bap_uc_srv_stream
{
    /// List header for IAP access queue
    co_list_hdr_t hdr;
    #if (GAF_VS)
    int32_t vs_trigger_offset_us;
    #endif //(GAF_VS)
    /// Status bit field (@see enum bap_uc_srv_stream_status_bf)
    uint8_t status_bf;
    /// ASE local index for each direction
    uint8_t ase_lid[GAF_DIRECTION_MAX];
    /// Procedure type
    uint8_t proc_type;
    /// Procedure state
    /// Meaning depends on procedure type
    uint8_t proc_state;
    /// Stream local index
    uint8_t stream_lid;
    /// Connection local index
    uint8_t con_lid;
    /// Link group local index
    uint8_t grp_lid;
    /// CIS ID
    uint8_t cis_id;
    /// IAP stream local index
    uint8_t iap_stream_lid;
    /// ASE for which BAP_UC_SRV_GET_QUALITY or BAP_UC_SRV_VS_SET_TRIGGER command has been sent
    uint8_t cmd_ase_lid;
} bap_uc_srv_stream_t;

/// ASE information structure
typedef struct bap_uc_srv_ase
{
    /// List header for ASE queue
    co_list_hdr_t hdr;
    /// Data Path Configuration
    iap_dp_config_t dp_cfg;
    /// Pointer to Codec Parameters structure
    union
    {
        void* p_codec_params;
        /// Pointer to LC3 Parameters structure
        bap_lc3_param_t* p_lc3_params;
    } u;
    /// QoS Requirements structure
    bap_qos_req_t qos_req;
    /// QoS Configuration structure
    bap_qos_cfg_t qos_cfg;
    /// Pointer to Metadata structure
    bap_metadata_cfg_t* p_metadata;
    /// ASE state (@see enum bap_uc_ase_state)
    uint8_t ase_state;
    /// Procedure type
    uint8_t proc_type;
    /// Procedure state
    /// Meaning depends on procedure type
    uint8_t proc_state;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// ASE local index
    uint8_t ase_lid;
    /// Connection local index
    uint8_t con_lid;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Stream local index
    uint8_t stream_lid;
    /// Status bit field (@see enum bap_uc_srv_ase_status_bf)
    uint8_t status_bf;
} bap_uc_srv_ase_t;

/// Audio Stream Control Service Server environment structure
typedef struct bap_uc_srv_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const bap_uc_srv_cb_t* p_cb;
    /// Delayed job for notification queue management
    co_djob_t djob_ntf;
    /// Delayed job for write queue management
    co_djob_t djob_write;
    /// Delayed job for IAP access
    co_djob_t djob_iap;
    /// Write queue
    co_list_t queue_write;
    /// Notification queue
    co_list_t queue_ntf;
    /// ASE queue
    co_list_t queue_ase;
    /// IAP queue
    co_list_t queue_iap;
    /// Pointer to Buffer being prepared for notification of ASE Control Point characteristic
    co_buf_t* p_buf_cp_ntf;
    /// Start handle
    uint16_t shdl;
    /// Client Configuration bit field for instances of the ASE characteristics
    uint16_t ase_cli_cfg_bf[BLE_CONNECTION_MAX];
    /// Client Configuration bit field
    uint8_t cli_cfg_bf[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
    /// Status bit field (@see bap_uc_srv_status_bf)
    uint8_t status_bf;
    /// Number of ASE characteristic instances
    uint8_t nb_ase_chars;
    /// Number of ASE configurations that can be maintained
    uint8_t nb_ases_cfg;
    /// IAP interface local index
    uint8_t iap_intf_lid;
    /// Pointer to ASE information structures (nb_ases_cfg elements)
    bap_uc_srv_ase_t* p_ase_info;
    /// Pointer to Stream information structures (nb_ases_cfg elements)
    bap_uc_srv_stream_t* p_stream_info;
    /// Pointer to Group information structures (nb_ases_cfg elements)
    bap_uc_srv_grp_t* p_grp_info;
    /// Offset of characteristic value attribute for each characteristic in the service
    /// BAP_UC_CHAR_TYPE_ASE + nb_ase_chars elements
    uint8_t char_offset[__ARRAY_EMPTY];
} bap_uc_srv_env_t;

/*
 * EXTERNAL VARIABLES
 ****************************************************************************************
 */

#if (GAF_API_MSG)
/// Task ID used as destination for communication with upper layers
extern ke_task_id_t bap_msg_task_id;
#endif //(GAF_API_MSG)

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Audio Stream Control Service Server environment
__STATIC bap_uc_srv_env_t* p_uc_srv_env;

/// Audio Stream Control Service description
__STATIC const gatt_att16_desc_t bap_uc_srv_att[BAP_UC_SRV_ATT_MAX_NB] =
{
    /// Audio Stream Control Service Declaration
    [BAP_UC_SRV_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// ASE Control Point Characteristic Declaration
    [BAP_UC_SRV_ATT_CP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// ASE Control Point Characteristic Value
    [BAP_UC_SRV_ATT_CP_VAL] = {GATT_CHAR_ASE_CP, PROP(WR) | PROP(WC) | PROP(N), GATT_ATT_WRITE_MAX_SIZE_MASK},
    /// ASE Control Point Characteristic Client Characteristic Configuration Descriptor
    [BAP_UC_SRV_ATT_CP_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},

    /// ASE Characteristic Declaration
    [BAP_UC_SRV_ATT_ASE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// ASE Characteristic Value
    [BAP_UC_SRV_ATT_ASE_VAL] = {GATT_CHAR_ASE, PROP(RD) | PROP(N), 0},
    /// ASE Characteristic Configuration Descriptor
    [BAP_UC_SRV_ATT_ASE_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET) | PRF_CCC_DESC_LEN},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Seek for a Group knowing its CIG ID
 *
 * @param[in] cig_id        CIG ID
 *
 * @return Pointer to found Group information structure
 ****************************************************************************************
 */
__STATIC bap_uc_srv_grp_t* bap_uc_srv_seek_grp_with_id(uint8_t cig_id)
{
    // Pointer to Group information structure
    bap_uc_srv_grp_t* p_grp_info = NULL;
    // Group local index
    uint8_t grp_lid;

    for (grp_lid = 0; grp_lid < p_uc_srv_env->nb_ases_cfg; grp_lid++)
    {
        // Pointer to Group information structure
        bap_uc_srv_grp_t* p_grp_info_loop = &p_uc_srv_env->p_grp_info[grp_lid];

        if (GETB(p_grp_info_loop->status_bf, BAP_UC_SRV_GRP_STATUS_USED)
                && (p_grp_info_loop->cig_id == cig_id))
        {
            // Group has been found
            p_grp_info = p_grp_info_loop;
            break;
        }
    }

    return (p_grp_info);
}

/**
 ****************************************************************************************
 * @brief Seek for an available Group information structure. Start Group configuration if available structure is found
 *
 * @param[in] cig_id        CIG ID
 *
 * @return Pointer to found available Group information structure
 ****************************************************************************************
 */
__STATIC bap_uc_srv_grp_t* bap_uc_srv_seek_grp_ava(uint8_t cig_id)
{
    // Pointer to Group information structure
    bap_uc_srv_grp_t* p_grp_info = NULL;
    // Group local index
    uint8_t grp_lid;

    for (grp_lid = 0; grp_lid < p_uc_srv_env->nb_ases_cfg; grp_lid++)
    {
        // Pointer to Group information structure
        bap_uc_srv_grp_t* p_grp_info_loop = &p_uc_srv_env->p_grp_info[grp_lid];

        if (!GETB(p_grp_info_loop->status_bf, BAP_UC_SRV_GRP_STATUS_USED))
        {
            // Prepare the structure
            p_grp_info_loop->cig_id = cig_id;

            // Available Group structure has been found
            p_grp_info = p_grp_info_loop;
            break;
        }
    }

    return (p_grp_info);
}

/**
 ****************************************************************************************
 * @brief Seek for an available Stream information structure. Start Stream configuration if available structure is
 * found
 *
 * @param[in] con_lid       Connection local index
 * @param[in] cis_id        CIS ID
 *
 * @return Pointer to found available Stream information structure
 ****************************************************************************************
 */
__STATIC bap_uc_srv_stream_t* bap_uc_srv_seek_stream_ava(uint8_t con_lid, uint8_t cis_id)
{
    // Pointer to Stream information structure
    bap_uc_srv_stream_t* p_stream_info = NULL;
    // Stream local index
    uint8_t stream_lid;

    for (stream_lid = 0; stream_lid < p_uc_srv_env->nb_ases_cfg; stream_lid++)
    {
        // Pointer to Stream information structure
        bap_uc_srv_stream_t* p_stream_info_loop = &p_uc_srv_env->p_stream_info[stream_lid];

        if (!GETB(p_stream_info_loop->status_bf, BAP_UC_SRV_STREAM_STATUS_USED))
        {
            // Prepare the structure
            p_stream_info_loop->cis_id = cis_id;
            p_stream_info_loop->con_lid = con_lid;

            // Available Stream structure has been found
            p_stream_info = p_stream_info_loop;
            break;
        }
    }

    return (p_stream_info);
}

/**
 ****************************************************************************************
 * @brief Seek for a Stream knowing its CIS ID and CIG ID of group it belongs to
 *
 * @param[in] cis_id        CIS ID
 * @param[in] cig_id        CIG ID
 *
 * @return Pointer to found Stream information structure
 ****************************************************************************************
 */
__STATIC bap_uc_srv_stream_t* bap_uc_srv_seek_stream_with_id(uint8_t cis_id, uint8_t cig_id)
{
    // Pointer to Stream information structure
    bap_uc_srv_stream_t* p_stream_info = NULL;
    // Stream local index
    uint8_t stream_lid;

    for (stream_lid = 0; stream_lid < p_uc_srv_env->nb_ases_cfg; stream_lid++)
    {
        // Pointer to Stream information structure
        bap_uc_srv_stream_t* p_stream_info_loop = &p_uc_srv_env->p_stream_info[stream_lid];
        // Pointer to Group information structure
        bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[p_stream_info_loop->grp_lid];

        if (GETB(p_stream_info_loop->status_bf, BAP_UC_SRV_STREAM_STATUS_USED)
                && (p_stream_info_loop->cis_id == cis_id)
                && (p_grp_info->cig_id == cig_id))
        {
            p_stream_info = p_stream_info_loop;
            break;
        }
    }

    return (p_stream_info);
}

/**
 ****************************************************************************************
 * @brief Seek for a used stream configured with a given IAP stream local index
 *
 * @param[in] iap_stream_lid    IAP stream local index
 *
 * @return Pointer to found Stream information structure
 ****************************************************************************************
 */
__STATIC bap_uc_srv_stream_t* bap_uc_srv_seek_stream_with_iap_lid(uint8_t iap_stream_lid)
{
    // Pointer to Stream information structure
    bap_uc_srv_stream_t* p_stream_info = NULL;
    // Stream local index
    uint8_t stream_lid;

    for (stream_lid = 0; stream_lid < p_uc_srv_env->nb_ases_cfg; stream_lid++)
    {
        // Pointer to Stream information structure
        bap_uc_srv_stream_t* p_stream_info_loop = &p_uc_srv_env->p_stream_info[stream_lid];

        if (GETB(p_stream_info_loop->status_bf, BAP_UC_SRV_STREAM_STATUS_USED)
                && (p_stream_info_loop->iap_stream_lid == iap_stream_lid))
        {
            p_stream_info = p_stream_info_loop;
            break;
        }
    }

    return (p_stream_info);
}

/**
 ****************************************************************************************
 * @brief Seek for an ASE bound with a connection and with an instance of the ASE characteristic
 *
 * @param[in] con_lid               Connection local index
 * @param[in] ase_instance_idx      ASE instance index
 *
 * @return Pointer to found ASE information structure
 ****************************************************************************************
 */
__STATIC bap_uc_srv_ase_t* bap_uc_srv_seek_ase(uint8_t con_lid, uint8_t ase_instance_idx)
{
    // Pointer to ASE information structure
    bap_uc_srv_ase_t* p_ase_info = NULL;
    // ASE local index
    uint8_t ase_lid;

    for (ase_lid = 0; ase_lid < p_uc_srv_env->nb_ases_cfg; ase_lid++)
    {
        // Pointer to ASE information structure
        bap_uc_srv_ase_t* p_ase_info_loop = &p_uc_srv_env->p_ase_info[ase_lid];

        if (GETB(p_ase_info_loop->status_bf, BAP_UC_SRV_STREAM_STATUS_USED)
                && (p_ase_info_loop->con_lid == con_lid)
                && (p_ase_info_loop->ase_instance_idx == ase_instance_idx))
        {
            p_ase_info = p_ase_info_loop;
            break;
        }
    }

    return (p_ase_info);
}

/**
 ****************************************************************************************
 * @brief Add Audio Stream Control Service in the database
 *
 * @param[in] shdl      Required start handle
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_srv_ascs_add(uint16_t shdl)
{
    // Status
    uint16_t status;
    // Number of attributes in the service
    uint8_t nb_atts = BAP_UC_SRV_ATT_ASE_CHAR + (p_uc_srv_env->nb_ase_chars * BAP_UC_SRV_ASE_ATT_NB);
    // Allocate a structure in which attribute information will be set
    gatt_att16_desc_t* p_ascs_att = (gatt_att16_desc_t*)ke_malloc(nb_atts * sizeof(gatt_att16_desc_t), KE_MEM_KE_MSG);

    if (p_ascs_att != NULL)
    {
        // Attribute counter
        uint8_t att_cnt = BAP_UC_SRV_ATT_ASE_CHAR;
        // ASE instance index
        uint8_t ase_instance_idx;

        // Copy information about first attributes
        memcpy(&p_ascs_att[0], &bap_uc_srv_att[0], (BAP_UC_SRV_ATT_ASE_CHAR * sizeof(gatt_att16_desc_t)));

        // Keep offset of ASE Control Point characteristic
        p_uc_srv_env->char_offset[BAP_UC_CHAR_TYPE_CP] = BAP_UC_SRV_ATT_CP_VAL;

        for (ase_instance_idx = 0; ase_instance_idx < p_uc_srv_env->nb_ase_chars; ase_instance_idx++)
        {
            // Copy information for adding of ASE characteristic instance
            memcpy(&p_ascs_att[att_cnt], &bap_uc_srv_att[BAP_UC_SRV_ATT_ASE_CHAR],
                   (BAP_UC_SRV_ASE_ATT_NB * sizeof(gatt_att16_desc_t)));

            // Keep offset of ASE characteristic
            p_uc_srv_env->char_offset[BAP_UC_CHAR_TYPE_ASE + ase_instance_idx] = att_cnt + 1;
            att_cnt += BAP_UC_SRV_ASE_ATT_NB;
        }

        // Add the service in the database
        status = gatt_db_svc16_add(p_uc_srv_env->user_lid, SVC_SEC_LVL(NO_AUTH), GATT_SVC_AUDIO_STREAM_CTRL,
                                   nb_atts, NULL, p_ascs_att, 0, &p_uc_srv_env->shdl);

        // Release the allocated structure
        ke_free(p_ascs_att);
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Free memory allocated to store information provided by upper layer for an ASE
 *
 * @param[in] p_ase_info     Pointer to ASE information structure
 * @param[in] next_state     Next state (@see enum bap_uc_ase_state)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_free_ase(bap_uc_srv_ase_t* p_ase_info, uint8_t next_state)
{
    if (next_state <= BAP_UC_ASE_STATE_CODEC_CONFIGURED)
    {
        if (p_ase_info->dp_cfg.p_cfg != NULL)
        {
            // Free the structure
            ke_free((void*)p_ase_info->dp_cfg.p_cfg);
            p_ase_info->dp_cfg.p_cfg = NULL;
        }

        #if (GAF_API_MSG)
        if (bap_msg_task_id != KE_TASK_INVALID)
        {
            if (p_ase_info->u.p_codec_params != NULL)
            {
                // Free the structure
                ke_free(p_ase_info->u.p_codec_params);
                p_ase_info->u.p_codec_params = NULL;
            }

            if (p_ase_info->dp_cfg.p_add_cfg != NULL)
            {
                // Free the structure
                ke_free((void*)p_ase_info->dp_cfg.p_add_cfg);
                p_ase_info->dp_cfg.p_add_cfg = NULL;
            }
        }
        #endif //(GAF_API_MSG)
    }

    #if (GAF_API_MSG)
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        if (p_ase_info->p_metadata != NULL)
        {
            // Free the structure
            ke_free((void*)p_ase_info->p_metadata);
            p_ase_info->p_metadata = NULL;
        }
    }
    #endif //(GAF_API_MSG)
}

/**
 ****************************************************************************************
 * @brief Inform upper layer about updated state for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_send_cis_state(bap_uc_srv_stream_t* p_stream_info)
{
    // Pointer to set of callback functions for communication with upper layers
    const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;
    // Pointer to Group information structure
    bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[p_stream_info->grp_lid];
    // Connection handle
    uint16_t conhdl;

    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_ESTAB))
    {
        conhdl = iap_sm_stream_lid_to_conhdl(p_stream_info->iap_stream_lid);
    }
    else
    {
        conhdl = GAP_INVALID_CONHDL;
    }

    // Inform the upper layer about the CIS state
    p_cb->cb_cis_state(p_stream_info->ase_lid[GAF_DIRECTION_SINK], p_stream_info->ase_lid[GAF_DIRECTION_SRC],
                       p_grp_info->cig_id, p_stream_info->cis_id, conhdl);
}

/**
 ****************************************************************************************
 * @brief Inform upper layer about updated state for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_send_ase_state(bap_uc_srv_ase_t* p_ase_info)
{
    // Pointer to set of callback functions for communication with upper layers
    const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;

    // Inform the upper layer about the ASE state
    p_cb->cb_ase_state(p_ase_info->ase_lid, p_ase_info->con_lid, p_ase_info->ase_state, p_ase_info->direction);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for a Client Characteristic Configuration descriptor
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer must be returned
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_srv_prepare_buf_cfg(co_buf_t** pp_buf, uint8_t con_lid, uint8_t char_type)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, PRF_CCC_DESC_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Value
        uint16_t value;

        if (char_type >= BAP_UC_CHAR_TYPE_ASE)
        {
            // ASE instance index
            uint8_t ase_instance_idx = char_type - BAP_UC_CHAR_TYPE_ASE;

            value = ((p_uc_srv_env->ase_cli_cfg_bf[con_lid] & CO_BIT(ase_instance_idx)) != 0)
                                                                        ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
        }
        else
        {
            value = ((p_uc_srv_env->cli_cfg_bf[con_lid] & CO_BIT(char_type)) != 0)
                                                                        ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
        }

        // Fill the buffer
        co_write16p(p_data, co_htobs(value));
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of an instance of the ASE characteristic when ASE state
 * is not Idle
 *
 * @param[out] pp_buf           Pointer at which address of allocated buffer must be returned
 * @param[in] p_ase_info        Pointer to ASE information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_srv_prepare_buf_ase(co_buf_t** pp_buf, bap_uc_srv_ase_t* p_ase_info)
{
    // Status
    uint16_t status;
    // Data length
    uint16_t data_len = BAP_UC_ASE_LEN_MIN;

    if (p_ase_info->ase_state == BAP_UC_ASE_STATE_CODEC_CONFIGURED)
    {
        // Update data length
        data_len += (BAP_UC_ASE_CODEC_LEN_MIN + p_ase_info->dp_cfg.cfg_len + p_ase_info->dp_cfg.add_cfg_len);
    }
    else if (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)
    {
        // Update data length
        data_len += BAP_UC_ASE_QOS_LEN;
    }
    else if (p_ase_info->ase_state != BAP_UC_ASE_STATE_RELEASING)
    {
        // Update data length
        data_len += (BAP_UC_ASE_METADATA_LEN_MIN + bap_codec_get_ltv_len_metadata_cfg(p_ase_info->p_metadata));
    }

    // Allocate buffer
    status = prf_buf_alloc(pp_buf, data_len);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill common fields
        *(p_data + BAP_UC_ASE_ID_POS) = BAP_UC_ASE_ID_MIN + p_ase_info->ase_instance_idx;
        *(p_data + BAP_UC_ASE_STATE_POS) = p_ase_info->ase_state;

        if (p_ase_info->ase_state == BAP_UC_ASE_STATE_CODEC_CONFIGURED)
        {
            // Fill remaining buffer part
            *(p_data + BAP_UC_ASE_CODEC_DIRECTION_POS) = p_ase_info->direction + 1;
            memcpy(p_data + BAP_UC_ASE_CODEC_ID_POS, &p_ase_info->dp_cfg.codec_id, CODEC_ID_LEN);
            *(p_data + BAP_UC_ASE_CODEC_PREF_FRAMING_POS) = p_ase_info->qos_req.framing;
            *(p_data + BAP_UC_ASE_CODEC_PREF_PHY_POS) = p_ase_info->qos_req.phy_bf;
            *(p_data + BAP_UC_ASE_CODEC_PREF_RETX_NB_POS) = p_ase_info->qos_req.retx_nb;
            co_write16p(p_data + BAP_UC_ASE_CODEC_PREF_MAX_SDU_SIZE_POS, co_htobs(p_ase_info->qos_req.max_sdu_size));
            co_write16p(p_data + BAP_UC_ASE_CODEC_PREF_MAX_TRANS_LATENCY_POS,
                        co_htobs(p_ase_info->qos_req.trans_latency_max_ms));
            co_write24p(p_data + BAP_UC_ASE_CODEC_PREF_SDU_INTV_MIN_POS,
                        co_htob24(p_ase_info->qos_req.sdu_intv_min_us));
            co_write24p(p_data + BAP_UC_ASE_CODEC_PREF_SDU_INTV_MAX_POS,
                        co_htob24(p_ase_info->qos_req.sdu_intv_max_us));
            co_write24p(p_data + BAP_UC_ASE_CODEC_PRES_DELAY_MIN_POS,
                        co_htob24(p_ase_info->qos_req.pres_delay_min_us));
            co_write24p(p_data + BAP_UC_ASE_CODEC_PRES_DELAY_MAX_POS,
                        co_htob24(p_ase_info->qos_req.pres_delay_max_us));
            memcpy(p_data + BAP_UC_ASE_CODEC_SPEC_CFG_POS, p_ase_info->dp_cfg.p_cfg, p_ase_info->dp_cfg.cfg_len);
            memcpy(p_data + BAP_UC_ASE_CODEC_SPEC_CFG_POS + p_ase_info->dp_cfg.cfg_len,
                   p_ase_info->dp_cfg.p_add_cfg, p_ase_info->dp_cfg.add_cfg_len);
            *(p_data + BAP_UC_ASE_CODEC_SPEC_CFG_LEN_POS) = p_ase_info->dp_cfg.cfg_len
                                                                            + p_ase_info->dp_cfg.add_cfg_len;
        }
        else
        {
            // Pointer to Stream information structure
            bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];
            // Pointer to Group information structure
            bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[p_stream_info->grp_lid];

            if (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)
            {
                // Fill remaining buffer part
                *(p_data + BAP_UC_ASE_QOS_CIS_ID_POS) = p_stream_info->cis_id;
                *(p_data + BAP_UC_ASE_QOS_CIG_ID_POS) = p_grp_info->cig_id;
                *(p_data + BAP_UC_ASE_QOS_FRAMING_POS) = p_ase_info->qos_cfg.framing;
                *(p_data + BAP_UC_ASE_QOS_PHY_POS) = p_ase_info->qos_cfg.phy;
                *(p_data + BAP_UC_ASE_QOS_RETX_NB_POS) = p_ase_info->qos_cfg.retx_nb;
                co_write16p(p_data + BAP_UC_ASE_QOS_MAX_SDU_SIZE_POS, co_htobs(p_ase_info->qos_cfg.max_sdu_size));
                co_write16p(p_data + BAP_UC_ASE_QOS_TRANS_LATENCY_POS, co_htobs(p_ase_info->qos_cfg.trans_latency_ms));
                co_write24p(p_data + BAP_UC_ASE_QOS_PRES_DELAY_POS, co_htob24(p_ase_info->qos_cfg.pres_delay_us));
                co_write24p(p_data + BAP_UC_ASE_QOS_SDU_INTV_POS, co_htob24(p_ase_info->qos_cfg.sdu_intv_us));
            }
            else if (p_ase_info->ase_state != BAP_UC_ASE_STATE_RELEASING)
            {
                // Pointer to Stream information structure
                bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];
                // Pointer to Group information structure
                bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[p_stream_info->grp_lid];

                // Fill remaining buffer part
                *(p_data + BAP_UC_ASE_METADATA_CIS_ID_POS) = p_stream_info->cis_id;
                *(p_data + BAP_UC_ASE_METADATA_CIG_ID_POS) = p_grp_info->cig_id;
                bap_codec_pack_cfg_metadata(p_ase_info->p_metadata, p_data + BAP_UC_ASE_METADATA_METADATA_POS,
                                            p_data + BAP_UC_ASE_METADATA_METADATA_LEN_POS);
            }
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of an instance of the ASE characteristic when ASE state is
 * Idle
 *
 * @param[out] pp_buf           Pointer at which address of allocated buffer must be returned
 * @param[in] ase_instance_idx  ASE instance index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_srv_prepare_buf_ase_idle(co_buf_t** pp_buf, uint8_t ase_instance_idx)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, BAP_UC_ASE_LEN_MIN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill common fields
        *(p_data + BAP_UC_ASE_ID_POS) = BAP_UC_ASE_ID_MIN + ase_instance_idx;
        *(p_data + BAP_UC_ASE_STATE_POS) = BAP_UC_ASE_STATE_IDLE;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Send a notification for an instance of the ASE characteristic
 *
 * @param[in] p_ase_info     Pointer to ASE information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_srv_send_ntf_ase(bap_uc_srv_ase_t* p_ase_info)
{
    // Pointer to Buffer structure
    co_buf_t* p_buf;
    // Status
    uint16_t status;

    if (p_ase_info->ase_state == BAP_UC_ASE_STATE_IDLE)
    {
        status = bap_uc_srv_prepare_buf_ase_idle(&p_buf, p_ase_info->ase_instance_idx);
    }
    else
    {
        status = bap_uc_srv_prepare_buf_ase(&p_buf, p_ase_info);
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to Buffer Metadata structure
        bap_uc_srv_buf_metadata_ntf_t* p_buf_metadata = (bap_uc_srv_buf_metadata_ntf_t*)co_buf_metadata(p_buf);

        // Fill Buffer Metadata
        p_buf_metadata->char_type = BAP_UC_CHAR_TYPE_ASE;
        p_buf_metadata->con_lid = p_ase_info->con_lid;
        p_buf_metadata->ase_instance_idx = p_ase_info->ase_instance_idx;
        p_buf_metadata->ase_lid = p_ase_info->ase_lid;

        // Add the Buffer in the notification queue
        co_list_push_back(&p_uc_srv_env->queue_ntf, &p_buf->hdr);

        // Delay handling of notification queue
        co_djob_reg(&p_uc_srv_env->djob_ntf);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check content of ASE queue
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_check_queue_ase(void)
{
    while (co_list_pick(&p_uc_srv_env->queue_ase))
    {
        // Pointer to ASE information structure
        bap_uc_srv_ase_t* p_ase_info = (bap_uc_srv_ase_t*)co_list_pop_front(&p_uc_srv_env->queue_ase);

        // Send a notification for the ASE
        bap_uc_srv_send_ntf_ase(p_ase_info);
    }
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 *
 * @param[in] p_stream_info        Pointer to Stream information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_check_stream_busy(bap_uc_srv_stream_t* p_stream_info)
{
    // Direction
    uint8_t direction;

    for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
    {
        // ASE local index
        uint8_t ase_lid = p_stream_info->ase_lid[direction];

        if (ase_lid != GAF_INVALID_LID)
        {
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY))
            {
                break;
            }
        }
    }

    if (direction == GAF_DIRECTION_MAX)
    {
        // Stream is no more busy
        SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY, 0);
        p_stream_info->proc_type = BAP_UC_SRV_PROC_TYPE_NONE;
    }
}

/**
 ****************************************************************************************
 * @brief Unbind an ASE from the Stream it belongs to
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_ase_unbind(bap_uc_srv_ase_t* p_ase_info)
{
    // Pointer to Stream information structure
    bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];
    // Pointer to Group information structure
    bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[p_stream_info->grp_lid];

    // ASE is no more part of the Stream
    p_stream_info->ase_lid[p_ase_info->direction] = GAF_INVALID_LID;

    // Inform upper layer about updated CIS state
    bap_uc_srv_send_cis_state(p_stream_info);

    // Check if Stream is still used
    if ((p_stream_info->ase_lid[GAF_DIRECTION_SINK] == GAF_INVALID_LID)
            && (p_stream_info->ase_lid[GAF_DIRECTION_SRC] == GAF_INVALID_LID))
    {
        // Stream is no more used
        SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_USED, 0);

        // Decrease number of Streams in the group
        p_grp_info->nb_streams--;

        // Check if Group is still used
        if (p_grp_info->nb_streams == 0)
        {
            // Group is no more used
            SETB(p_grp_info->status_bf, BAP_UC_SRV_STREAM_STATUS_USED, 0);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Handle write of Client Characteristic Descriptor for ASE Control Point or an instance of ASE characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_buf             Pointer to buffer containing the received PDU
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_srv_cli_cfg_written(uint8_t con_lid, co_buf_t* p_buf, uint8_t char_type)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    if (p_buf->data_len == PRF_CCC_DESC_LEN)
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract the written configuration
        uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));
        // Keep current client configuration
        uint8_t cur_cli_cfg_bf = p_uc_srv_env->cli_cfg_bf[con_lid];
        uint8_t cur_ase_cli_cfg_bf = p_uc_srv_env->ase_cli_cfg_bf[con_lid];

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            // Disable sending of events for this connection
            if (char_type >= BAP_UC_CHAR_TYPE_ASE)
            {
                p_uc_srv_env->ase_cli_cfg_bf[con_lid] &= ~CO_BIT(char_type - BAP_UC_CHAR_TYPE_ASE);
            }
            else
            {
                p_uc_srv_env->cli_cfg_bf[con_lid] &= ~CO_BIT(char_type);
            }
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            // Enable sending of event for this connection
            if (char_type >= BAP_UC_CHAR_TYPE_ASE)
            {
                p_uc_srv_env->ase_cli_cfg_bf[con_lid] |= CO_BIT(char_type - BAP_UC_CHAR_TYPE_ASE);
            }
            else
            {
                p_uc_srv_env->cli_cfg_bf[con_lid] |= CO_BIT(char_type);
            }
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if client configuration has been updated
            if ((cur_cli_cfg_bf != p_uc_srv_env->cli_cfg_bf[con_lid])
                    || (cur_ase_cli_cfg_bf != p_uc_srv_env->ase_cli_cfg_bf[con_lid]))
            {
                // Pointer to set of callback functions for communication with upper layers
                const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;

                // Inform upper layers about the new client configuration
                p_cb->cb_bond_data(con_lid, p_uc_srv_env->cli_cfg_bf[con_lid], p_uc_srv_env->ase_cli_cfg_bf[con_lid]);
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
 * @brief Continue Enable procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_srv_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_ase_proc_continue_enable(bap_uc_srv_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY))
    {
        // Indicate if Disable procedure is finished
        bool finished = false;
        // Pointer to Stream information structure
        bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];

        if (status == GAF_ERR_NO_ERROR)
        {
            while (1)
            {
                if (p_ase_info->proc_state == BAP_UC_SRV_ASE_ENABLE_WAIT_SENT_ENABLING)
                {
                    if (event != BAP_UC_SRV_EVT_NTF_SENT)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_ENABLE_WAIT_CIS_ESTAB;

                    // Check if CIS has been established
                    if (!GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_ESTAB))
                    {
                        if (!GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_PREPARED))
                        {
                            // Pointer to Group information structure
                            bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[p_stream_info->grp_lid];

                            // Prepare for CIS establishment
                            status = iap_us_prepare(p_grp_info->cig_id, p_stream_info->cis_id, p_stream_info->con_lid,
                                                    p_uc_srv_env->iap_intf_lid, &p_grp_info->iap_group_lid,
                                                    &p_stream_info->iap_stream_lid);
                        }

                        // CIS establishment should be initiated by the client
                        break;
                    }

                    // CIS has already been established
                    event = BAP_UC_SRV_EVT_CIS_ESTABLISHED;
                }
                else if (p_ase_info->proc_state == BAP_UC_SRV_ASE_ENABLE_WAIT_CIS_ESTAB)
                {
                    if (event != BAP_UC_SRV_EVT_CIS_ESTABLISHED)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_ENABLE_WAIT_RX_START_READY;

                    if (p_ase_info->direction == GAF_DIRECTION_SRC)
                    {
                        // Receiver Start Ready operation code should be sent by the client
                        break;
                    }

                    // Ready to start data path for reception
                    event = BAP_UC_SRV_EVT_RX_START_READY;
                }
                else if (p_ase_info->proc_state == BAP_UC_SRV_ASE_ENABLE_WAIT_RX_START_READY)
                {
                    if (event == BAP_UC_SRV_EVT_RX_START_READY)
                    {
                        // IAP direction
                        uint8_t iap_direction = (p_ase_info->direction == GAF_DIRECTION_SINK)
                                                            ? IAP_DP_DIRECTION_OUTPUT : IAP_DP_DIRECTION_INPUT;

                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_SRV_ASE_ENABLE_WAIT_DP_SETUP;

                        // Configure data path
                        status = iap_dp_config(p_stream_info->iap_stream_lid, iap_direction, &p_ase_info->dp_cfg);

                        if (status != IAP_ERR_NO_ERROR)
                        {
                            break;
                        }

                        // Setup data path
                        status = iap_dp_setup(p_stream_info->iap_stream_lid, iap_direction);
                    }
                    break;
                }
                else if (p_ase_info->proc_state == BAP_UC_SRV_ASE_ENABLE_WAIT_DP_SETUP)
                {
                    if (event != BAP_UC_SRV_EVT_DP_SETUP)
                    {
                        break;
                    }

                    // Update ASE state
                    p_ase_info->ase_state = BAP_UC_ASE_STATE_STREAMING;

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_ENABLE_WAIT_SENT_STREAMING;

                    // Send a notification for the new ASE state
                    if (bap_uc_srv_send_ntf_ase(p_ase_info) == GAF_ERR_NO_ERROR)
                    {
                        break;
                    }

                    event = BAP_UC_SRV_EVT_NTF_SENT;
                }
                else // if (p_ase_info->proc_state == BAP_UC_SRV_ASE_ENABLE_WAIT_SENT_STREAMING)
                {
                    if (event != BAP_UC_SRV_EVT_NTF_SENT)
                    {
                        break;
                    }

                    finished = true;
                    break;
                }
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY, 0);

            // Check if Stream is still busy
            bap_uc_srv_check_stream_busy(p_stream_info);

            // Inform the upper layer about the new ASE state
            bap_uc_srv_send_ase_state(p_ase_info);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue Disable procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_srv_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_ase_proc_continue_disable(bap_uc_srv_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY))
    {
        // Pointer to Stream information structure
        bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];
        // Indicate if Disable procedure is finished
        bool finished = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            while (1)
            {
                if (p_ase_info->proc_state == BAP_UC_SRV_ASE_DISABLE_WAIT_SENT_DISABLING)
                {
                    if (event != BAP_UC_SRV_EVT_NTF_SENT)
                    {
                        break;
                    }

                    if (p_ase_info->direction == GAF_DIRECTION_SINK)
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_SRV_ASE_DISABLE_WAIT_DP_REMOVE;

                        // Check if Data Path has been setup
                        if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_DP_SETUP))
                        {
                            // Remove reception data path
                            iap_dp_remove(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_OUT_BIT);
                            break;
                        }

                        event = BAP_UC_SRV_EVT_DP_REMOVED;
                    }
                    else // if (p_ase_info->direction == GAF_DIRECTION_SRC)
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_SRV_ASE_DISABLE_WAIT_RX_STOP_READY;
                        break;
                    }
                }
                else if (p_ase_info->proc_state == BAP_UC_SRV_ASE_DISABLE_WAIT_DP_REMOVE)
                {
                    if (event != BAP_UC_SRV_EVT_DP_REMOVED)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_DISABLE_WAIT_SENT_QOS_CONFIGURED;

                    // Free memory allocated for the ASE
                    bap_uc_srv_free_ase(p_ase_info, BAP_UC_ASE_STATE_QOS_CONFIGURED);

                    // Update ASE state
                    p_ase_info->ase_state = BAP_UC_ASE_STATE_QOS_CONFIGURED;

                    // Send a notification for the new ASE state
                    if (bap_uc_srv_send_ntf_ase(p_ase_info) == GAF_ERR_NO_ERROR)
                    {
                        break;
                    }

                    event = BAP_UC_SRV_EVT_NTF_SENT;
                }
                else if (p_ase_info->proc_state == BAP_UC_SRV_ASE_DISABLE_WAIT_RX_STOP_READY)
                {
                    if (event != BAP_UC_SRV_EVT_RX_STOP_READY)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_DISABLE_WAIT_DP_REMOVE;

                    // Check if Data Path has been setup
                    if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_DP_SETUP))
                    {
                        // Remove reception data path
                        iap_dp_remove(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_IN_BIT);
                        break;
                    }

                    event = BAP_UC_SRV_EVT_DP_REMOVED;
                }
                else // if (p_ase_info->proc_state == BAP_UC_SRV_ASE_DISABLE_WAIT_SENT_QOS_CONFIGURED)
                {
                    if (event != BAP_UC_SRV_EVT_NTF_SENT)
                    {
                        break;
                    }

                    finished = true;
                    break;
                }
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY, 0);

            if ((status == GAF_ERR_NO_ERROR)
                    || !GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL))
            {
                // Inform the upper layer about the new ASE state
                bap_uc_srv_send_ase_state(p_ase_info);
            }

            // Check if procedure has been locally started for the ASE
            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL))
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;

                // Clear the bit indicating that the procedure was a local procedure
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL, 0);

                // Inform upper layer about end of procedure for the ASE
                p_cb->cb_cmp_evt(BAP_UC_SRV_DISABLE, status, p_ase_info->ase_lid);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue Release procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_srv_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_ase_proc_continue_release(bap_uc_srv_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY))
    {
        // Indicate if Release procedure is finished
        bool finished = false;
        // Pointer to Stream information structure
        bap_uc_srv_stream_t* p_stream_info;

        if (p_ase_info->stream_lid != GAF_INVALID_LID)
        {
            p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];
        }
        else
        {
            p_stream_info = NULL;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            while (1)
            {
                if (p_ase_info->proc_state == BAP_UC_SRV_ASE_RELEASE_WAIT_SENT_RELEASING)
                {
                    if (event != BAP_UC_SRV_EVT_NTF_SENT)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_RELEASE_WAIT_DP_REMOVED;

                    // Check if Data Path has been setup or is being setup
                    if ((p_ase_info->ase_state >= BAP_UC_ASE_STATE_QOS_CONFIGURED)
                            && (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_DP_SETUP)
                                    || GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_DP_SETUPING)))
                    {
                        // IAP direction
                        uint8_t iap_direction = (p_ase_info->direction == GAF_DIRECTION_SINK)
                                                                ? IAP_DP_DIRECTION_OUT_BIT : IAP_DP_DIRECTION_IN_BIT;

                        // Remove reception data path
                        iap_dp_remove(p_stream_info->iap_stream_lid, iap_direction);
                        break;
                    }

                    event = BAP_UC_SRV_EVT_DP_REMOVED;
                }
                else if (p_ase_info->proc_state == BAP_UC_SRV_ASE_RELEASE_WAIT_DP_REMOVED)
                {
                    if (event != BAP_UC_SRV_EVT_DP_REMOVED)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_RELEASE_WAIT_CIS_DISC;

                    // Check if CIS is established
                    if (p_ase_info->ase_state >= BAP_UC_ASE_STATE_QOS_CONFIGURED)
                    {
                        if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_ESTAB))
                        {
                            // Check if Release procedure has been locally started
                            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL))
                            {
                                // Insert the Stream information structure in the IAP access queue
                                co_list_push_back(&p_uc_srv_env->queue_iap, &p_stream_info->hdr);

                                // Delay handling of IAP queue content
                                co_djob_reg(&p_uc_srv_env->djob_iap);
                            }

                            break;
                        }
                    }

                    if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL))
                    {
                        event = BAP_UC_SRV_EVT_IAP_DISABLE_END;
                    }
                    else
                    {
                        event = BAP_UC_SRV_EVT_CIS_DISCONNECTED;
                    }
                }
                else if (p_ase_info->proc_state == BAP_UC_SRV_ASE_RELEASE_WAIT_CIS_DISC)
                {
                    // Current ASE state
                    uint8_t ase_state = p_ase_info->ase_state;

                    if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL))
                    {
                        if (event != BAP_UC_SRV_EVT_IAP_DISABLE_END)
                        {
                            break;
                        }
                    }
                    else
                    {
                        if (event != BAP_UC_SRV_EVT_CIS_DISCONNECTED)
                          {
                              break;
                          }
                        event = BAP_UC_SRV_EVT_CIS_DISCONNECTED;
                    }

                    // Jump to either Idle or Codec Configured state
                    if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_RELEASE_IDLE))
                    {
                        // Update ASE state
                        p_ase_info->ase_state = BAP_UC_ASE_STATE_IDLE;
                    }
                    else
                    {
                        // Update ASE state
                        p_ase_info->ase_state = BAP_UC_ASE_STATE_CODEC_CONFIGURED;
                    }

                    SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_RELEASE_IDLE, 0);

                    if (ase_state >= BAP_UC_ASE_STATE_QOS_CONFIGURED)
                    {
                        // Unbind the ASE and the Stream
                        bap_uc_srv_ase_unbind(p_ase_info);
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_RELEASE_WAIT_SENT_IDLE_CODEC;

                    // Send a notification for the new ASE state
                    if (bap_uc_srv_send_ntf_ase(p_ase_info) == GAF_ERR_NO_ERROR)
                    {
                        break;
                    }

                    event = BAP_UC_SRV_EVT_NTF_SENT;
                }
                else // if (p_ase_info->proc_state == BAP_UC_SRV_ASE_RELEASE_WAIT_SENT_IDLE_CODEC)
                {
                    if (event != BAP_UC_SRV_EVT_NTF_SENT)
                    {
                        break;
                    }

                    finished = true;
                    break;
                }
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY, 0);

            // Check if Stream is still busy
            bap_uc_srv_check_stream_busy(p_stream_info);

            if (p_ase_info->ase_state == BAP_UC_ASE_STATE_IDLE)
            {
                // ASE is no more used
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED, 0);
            }

            if ((status == GAF_ERR_NO_ERROR)
                    || !GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL))
            {
                // Inform the upper layer about the new ASE state
                bap_uc_srv_send_ase_state(p_ase_info);
            }

            // Check if procedure has been locally started for the ASE
            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL))
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;

                // Clear the bit indicating that the procedure was a local procedure
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL, 0);

                // Inform upper layer about end of procedure for the ASE
                p_cb->cb_cmp_evt(BAP_UC_SRV_RELEASE, status, p_ase_info->ase_lid);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue current procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_srv_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_ase_proc_continue(bap_uc_srv_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    switch (p_ase_info->proc_type)
    {
        case (BAP_UC_SRV_PROC_TYPE_ENABLE):
        {
            bap_uc_srv_ase_proc_continue_enable(p_ase_info, status, event);
        } break;

        case (BAP_UC_SRV_PROC_TYPE_DISABLE):
        {
            bap_uc_srv_ase_proc_continue_disable(p_ase_info, status, event);
        } break;

        case (BAP_UC_SRV_PROC_TYPE_RELEASE):
        {
            bap_uc_srv_ase_proc_continue_release(p_ase_info, status, event);
        } break;

        default:
        {
        } break;
    }
}

/**
 ****************************************************************************************
 * @brief Continue Enable procedure for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_srv_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_stream_proc_continue_enable(bap_uc_srv_stream_t* p_stream_info, uint16_t status,
                                                     uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY))
    {
        // Direction
        uint8_t direction;

        for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
        {
            // ASE local index
            uint8_t ase_lid = p_stream_info->ase_lid[direction];

            if (ase_lid != GAF_INVALID_LID)
            {
                // Pointer to ASE information structure
                bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

                // Continue ASE procedure
                bap_uc_srv_ase_proc_continue_enable(p_ase_info, status, event);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue Release procedure for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_srv_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_stream_proc_continue_release(bap_uc_srv_stream_t* p_stream_info, uint16_t status,
                                                      uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY))
    {
        // Indicate if procedure must be continued for ASEs
        bool continue_proc_ase = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            switch (p_stream_info->proc_state)
            {
                case (BAP_UC_SRV_STREAM_RELEASE_WAIT_IAP_ACCESS):
                {
                    if (event == BAP_UC_SRV_EVT_IAP_ACCESS)
                    {
                        // Disconnect the CIS
                        status = iap_us_disable(p_stream_info->iap_stream_lid);

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            // Update procedure state
                            p_stream_info->proc_state = BAP_UC_SRV_STREAM_RELEASE_WAIT_CIS_DISC;

                            // IAP is now busy
                            SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_IAP_BUSY, 1);
                        }
                    }
                } break;

                case (BAP_UC_SRV_STREAM_RELEASE_WAIT_CIS_DISC):
                {
                    if (event == BAP_UC_SRV_EVT_IAP_DISABLE_END)
                    {
                        continue_proc_ase = true;
                    }
                } break;

                // case (BAP_UC_SRV_STREAM_RELEASE_WAIT_CIS_DISC_CLIENT):
                default:
                {
                    if (event == BAP_UC_SRV_EVT_CIS_DISCONNECTED)
                    {
                        continue_proc_ase = true;
                    }
                } break;
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (continue_proc_ase))
        {
            // Direction
            uint8_t direction;

            for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
            {
                // ASE local index
                uint8_t ase_lid = p_stream_info->ase_lid[direction];

                if (ase_lid != GAF_INVALID_LID)
                {
                    // Pointer to ASE information structure
                    bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

                    // Continue ASE procedure
                    bap_uc_srv_ase_proc_continue_release(p_ase_info, status, event);
                }
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue Get Quality procedure for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 * @param[in] status            Status
 * @param[in] event             Event
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_stream_proc_continue_get_quality(bap_uc_srv_stream_t* p_stream_info, uint16_t status,
                                                          uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY))
    {
        // Indicate if procedure is finished
        bool finished = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            if (p_stream_info->proc_state == BAP_UC_SRV_STREAM_GET_QUALITY_WAIT_IAP)
            {
                if (event == BAP_UC_SRV_EVT_IAP_ACCESS)
                {
                    status = iap_gen_get_quality(p_stream_info->iap_stream_lid);

                    if (status == IAP_ERR_NO_ERROR)
                    {
                        // Update procedure state
                        p_stream_info->proc_state = BAP_UC_SRV_STREAM_GET_QUALITY_WAIT_QUALITY;

                        // IAP is now busy
                        SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_IAP_BUSY, 1);
                    }
                }
            }
            else // if (p_stream_info->proc_state == BAP_UC_SRV_STREAM_GET_QUALITY_WAIT_QUALITY)
            {
                if (event == BAP_UC_SRV_EVT_IAP_GET_QUALITY_END)
                {
                    finished = true;
                }
            }
        }

        if ((finished = true)
                || (status != GAF_ERR_NO_ERROR))
        {
            // Stream is no longer busy
            SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY, 0);
            p_stream_info->proc_type = BAP_UC_SRV_PROC_TYPE_NONE;

            if (finished == false)
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;

                // Inform upper layer about end of procedure
                p_cb->cb_quality_cmp_evt(status, p_stream_info->cmd_ase_lid, 0, 0, 0, 0, 0, 0, 0);
            }
        }
    }
}


#if (GAF_VS)
/**
 ****************************************************************************************
 * @brief Continue VS Set Trigger procedure for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_srv_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_stream_proc_continue_vs_set_trigger(bap_uc_srv_stream_t* p_stream_info, uint16_t status,
                                                             uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY))
    {
        // Indicate if VS Set Trigger procedure is finished
        bool finished = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            if (p_stream_info->proc_state == BAP_UC_SRV_STREAM_VS_SET_TRIGGER_WAIT_IAP)
            {
                if (event == BAP_UC_SRV_EVT_IAP_ACCESS)
                {
                    // Update procedure state
                    p_stream_info->proc_state = BAP_UC_SRV_STREAM_VS_SET_TRIGGER_WAIT_IAP_END;

                    // Start IAP VS Set Trigger procedure
                    status = iap_dp_vs_set_trigger(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_OUTPUT,
                                                   GETB(p_stream_info->status_bf,
                                                        BAP_UC_SRV_STREAM_STATUS_VS_SET_TRIGGER_ENABLE),
                                                   p_stream_info->vs_trigger_offset_us);

                    if (status == IAP_ERR_NO_ERROR)
                    {
                        // IAP is now busy
                        SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_IAP_BUSY, 1);
                    }
                }
            }
            else // if (p_ase_info->proc_state == BAP_UC_SRV_STREAM_VS_SET_TRIGGER_WAIT_IAP_END)
            {
                if (event == BAP_UC_SRV_EVT_IAP_VS_SET_TRIGGER_END)
                {
                    // Procedure is finished
                    finished = true;
                }
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // Pointer to set of callback for communication with upper layer
            const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;

            // Stream is no longer busy
            SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY, 0);
            p_stream_info->proc_type = BAP_UC_SRV_PROC_TYPE_NONE;

            // Inform upper layer about end of procedure for the ASE
            p_cb->cb_cmp_evt(BAP_UC_SRV_VS_SET_TRIGGER, status, p_stream_info->cmd_ase_lid);
        }
    }
}
#endif //(GAF_VS)

/**
 ****************************************************************************************
 * @brief Continue procedure for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 * @param[in] status            Status
 * @param[in] event             Event
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_stream_proc_continue(bap_uc_srv_stream_t* p_stream_info, uint16_t status, uint8_t event)
{
    switch (p_stream_info->proc_type)
    {
        case (BAP_UC_SRV_PROC_TYPE_ENABLE):
        {
            bap_uc_srv_stream_proc_continue_enable(p_stream_info, status, event);
        } break;

        case (BAP_UC_SRV_PROC_TYPE_RELEASE):
        {
            bap_uc_srv_stream_proc_continue_release(p_stream_info, status, event);
        } break;

        case (BAP_UC_SRV_PROC_TYPE_GET_QUALITY):
        {
            bap_uc_srv_stream_proc_continue_get_quality(p_stream_info, status, event);
        } break;

        #if (GAF_VS)
        case (BAP_UC_SRV_PROC_TYPE_VS_SET_TRIGGER):
        {
            bap_uc_srv_stream_proc_continue_vs_set_trigger(p_stream_info, status, event);
        } break;
        #endif //(GAF_VS)

        default:
        {
        } break;
    }
}

/**
 ****************************************************************************************
 * @brief End handling of value written in ASE Control Point characteristic by a peer client
 *
 * @param[in] p_buf     Pointer to buffer containing the received PDU
 * @param[in] status    Status
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cp_handle_end(co_buf_t* p_buf, uint16_t status)
{
    // Pointer to Buffer Metadata structure
    bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);
    // Pointer to Buffer structure for ASE Control Point notification
    co_buf_t* p_buf_cp_ntf = p_uc_srv_env->p_buf_cp_ntf;

    // Buffer is no more being handled
    SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WR_CP_BUSY, 0);

    // Remove the buffer from the write queue
    co_list_pop_front(&p_uc_srv_env->queue_write);

    // Release the buffer
    co_buf_release(p_buf);

    // Inform GATT about handling of written value
    gatt_srv_att_val_set_cfm(p_buf_metadata->con_lid, p_uc_srv_env->user_lid, p_buf_metadata->token, status);

    if (p_buf_cp_ntf != NULL)
    {
        // Pointer to Buffer Metadata structure for notification
        bap_uc_srv_buf_metadata_ntf_t* p_buf_metadata_ntf
                                    = (bap_uc_srv_buf_metadata_ntf_t*)co_buf_metadata(p_buf_cp_ntf);

        p_buf_metadata_ntf->char_type = BAP_UC_CHAR_TYPE_CP;
        p_buf_metadata_ntf->con_lid = p_buf_metadata->con_lid;

        // Push notification buffer in the notification queue and delay handling
        co_list_push_back(&p_uc_srv_env->queue_ntf, &p_buf_cp_ntf->hdr);
        p_uc_srv_env->p_buf_cp_ntf = NULL;
        co_djob_reg(&p_uc_srv_env->djob_ntf);
    }

    // Check ASE queue content
    bap_uc_srv_check_queue_ase();
}

/**
 ****************************************************************************************
 * @brief Update content of Buffer containing ASE Control Point characteristic value to notify
 *
 * @param[in] ase_parsed_idx        Index of ASE parsed in written ASE Control Point characteristic value
 * @param[in] ase_instance_idx      ASE characteristic instance index
 * @param[in] rsp_code              Response code (@see enum bap_uc_cp_rsp_code)
 * @param[in] reason                Reason (@see enum bap_uc_cp_reason)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cp_ntf_update(uint8_t ase_parsed_idx, uint8_t ase_instance_idx, uint8_t rsp_code,
                                       uint8_t reason)
{
    // Pointer to Buffer structure
    co_buf_t* p_buf = p_uc_srv_env->p_buf_cp_ntf;
    // Pointer to data
    uint8_t* p_data = co_buf_data(p_buf) + BAP_UC_CP_NTF_LEN_MIN + (ase_parsed_idx * BAP_UC_CP_NTF_PER_ASE_LEN);

    // Fill the buffer
    if (rsp_code == BAP_UC_CP_RSP_CODE_INVALID_ASE_ID)
    {
        // ASE ID provided
        *(p_data + BAP_UC_CP_NTF_ASE_ID_POS) = ase_instance_idx;
    }
    else
    {
        *(p_data + BAP_UC_CP_NTF_ASE_ID_POS) = BAP_UC_ASE_ID_MIN + ase_instance_idx;
    }
    *(p_data + BAP_UC_CP_NTF_RSP_CODE_POS) = rsp_code;
    *(p_data + BAP_UC_CP_NTF_REASON_POS) = reason;
}

/**
 ****************************************************************************************
 * @brief Check if length of data written in ASE Control Point characteristic is valid or not
 *
 * @param[in] p_data        Pointer to data
 * @param[in] data_len      Data length
 * @param[in] opcode        Operation code (@see enum bap_uc_opcode)
 * @param[in] nb_ases       Number of ASEs
 *
 * @return Response code
 ****************************************************************************************
 */
__STATIC uint8_t bap_uc_srv_cp_check_len(uint8_t* p_data, uint16_t data_len, uint8_t opcode, uint8_t nb_ases)
{
    // Response code
    uint8_t rsp_code = BAP_UC_CP_RSP_CODE_SUCCESS;
    // Counter
    uint8_t cnt;
    // Remaining length
    uint16_t rem_data_len = data_len;

    for (cnt = 0; cnt < nb_ases; cnt++)
    {
        // Length
        uint16_t length;

        switch (opcode)
        {
            case (BAP_UC_OPCODE_CFG_CODEC):
            {
                // Codec Specific Configuration length
                uint8_t cfg_len = *(p_data + BAP_UC_CP_CODEC_SPEC_CFG_LEN_POS);

                // Get total length
                length = cfg_len + BAP_UC_CP_CODEC_LEN_MIN;
            } break;

            case (BAP_UC_OPCODE_CFG_QOS):
            {
                length = BAP_UC_CP_QOS_LEN;
            } break;

            case (BAP_UC_OPCODE_UPDATE_METADATA):
            case (BAP_UC_OPCODE_ENABLE):
            {
                // Metadata length
                uint8_t metadata_len = *(p_data + BAP_UC_CP_METADATA_METADATA_LEN_POS);

                // Get total length
                length = metadata_len + BAP_UC_CP_METADATA_LEN_MIN;
            } break;

            // case (BAP_UC_OPCODE_RX_START_READY):
            // case (BAP_UC_OPCODE_DISABLE):
            // case (BAP_UC_OPCODE_RX_STOP_READY):
            // case (BAP_UC_OPCODE_RELEASE):
            default:
            {
                length = 1;
            } break;
        }

        // Check remaining length of data
        if (rem_data_len < length)
        {
            break;
        }

        rem_data_len -= length;
        p_data += length;
    }

    if (cnt < nb_ases)
    {
        rsp_code = BAP_UC_CP_RSP_CODE_TRUNACTED_OPERATION;
    }

    return (rsp_code);
}

/**
 ****************************************************************************************
 * @brief Extract ASE operation information for Configure Codec operation code and forward it to upper layers
 *
 * @param[in] ase_id        ASE ID
 * @param[in] p_ase_info    Pointer to ASE information structure
 * @param[in] p_buf         Pointer to Buffer structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cp_extract_codec(uint8_t ase_id, bap_uc_srv_ase_t* p_ase_info, co_buf_t* p_buf)
{
    // Pointer to Buffer Metadata structure
    bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);
    // Response code
    uint8_t rsp_code = BAP_UC_CP_RSP_CODE_SUCCESS;
    // Reason
    uint8_t reason = 0;

    do
    {
        // Pointer to set of callback functions for communication with upper layers
        const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;
        // Pointer to received data
        uint8_t *p_data = (co_buf_data(p_buf) + p_buf_metadata->data_offset);
        // Codec Configuration structure
        union
        {
            // LC3 Configuration structure
            bap_lc3_cfg_ptr_t lc3_cfg;
            // Vendor Codec Configuration structure
            bap_vendor_codec_cfg_ptr_t vendor_cfg;
        } u_cfg;
        // Codec Parameters structure
        union
        {
            // LC3 Parameters structure
            bap_lc3_param_t lc3_params;
        } u_params;
        // Direction
        uint8_t direction = *(p_data + BAP_UC_CP_CODEC_DIRECTION_POS);
        // Target Latency
        uint8_t tgt_latency = *(p_data + BAP_UC_CP_CODEC_TGT_LATENCY_POS);
        // Target PHY
        uint8_t tgt_phy = *(p_data + BAP_UC_CP_CODEC_TGT_PHY_POS);
        // Pointer to Codec ID
        gaf_codec_id_t* p_codec_id = (gaf_codec_id_t*)(p_data + BAP_UC_CP_CODEC_ID_POS);

        // Remove direction offset
        direction--;

        if (direction >= GAF_DIRECTION_MAX)
        {
            rsp_code = BAP_UC_CP_RSP_CODE_INVALID_CFG_PARAM;
            reason = BAP_UC_CP_REASON_DIRECTION;
            break;
        }

        if ((tgt_latency < BAP_UC_TGT_LATENCY_MIN)
                || (tgt_latency >= BAP_UC_TGT_LATENCY_MAX))
        {
            rsp_code = BAP_UC_CP_RSP_CODE_INVALID_CFG_PARAM;
            reason = BAP_UC_CP_REASON_TRANS_LATENCY;
            break;
        }

        if ((tgt_phy < BAP_UC_TGT_PHY_MIN)
                || (tgt_phy >= BAP_UC_TGT_PHY_MAX))
        {
            rsp_code = BAP_UC_CP_RSP_CODE_INVALID_CFG_PARAM;
            reason = BAP_UC_CP_REASON_PHY;
            break;
        }

        // Unpack Codec Configuration
        if (bap_codec_unpack_cfg(p_codec_id, *(p_data + BAP_UC_CP_CODEC_SPEC_CFG_LEN_POS),
                                 p_data + BAP_UC_CP_CODEC_SPEC_CFG_POS, &u_params.lc3_params,
                                 &u_cfg.lc3_cfg) != GAF_ERR_NO_ERROR)
        {
            rsp_code = BAP_UC_CP_RSP_CODE_INVALID_CFG_PARAM;
            reason = BAP_UC_CP_REASON_CODEC_CFG_LEN;
            break;
        }

        // Check Codec Parameters
        if (bap_codec_check_params(p_codec_id, &u_params.lc3_params) != GAF_ERR_NO_ERROR)
        {
            rsp_code = BAP_UC_CP_RSP_CODE_INVALID_CFG_PARAM;
            reason = BAP_UC_CP_REASON_CODEC_CFG;
            break;
        }

        if (p_ase_info != NULL)
        {
            // Check transition
            if ((p_ase_info->ase_state != BAP_UC_ASE_STATE_CODEC_CONFIGURED)
                    && (p_ase_info->ase_state != BAP_UC_ASE_STATE_QOS_CONFIGURED))
            {
                rsp_code = BAP_UC_CP_RSP_CODE_INVALID_TRANSITION;
                break;
            }

            // Keep ASE local index
            p_buf_metadata->ase_lid = p_ase_info->ase_lid;
        }
        else
        {
            // ASE local index
            uint8_t ase_lid;

            // Keep ASE local index
            p_buf_metadata->ase_lid = GAF_INVALID_LID;

            // Check if an ASE information structure is available
            for (ase_lid = 0; ase_lid < p_uc_srv_env->nb_ases_cfg; ase_lid++)
            {
                p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

                if (!GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED))
                {
                    break;
                }
            }

            if (ase_lid == p_uc_srv_env->nb_ases_cfg)
            {
                rsp_code = BAP_UC_CP_RSP_CODE_INSUFFICIENT_RESOURCES;
                break;
            }
        }

        // Inform upper layer about the received request
        SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM, 1);
        p_cb->cb_configure_codec_req(p_buf_metadata->con_lid, p_buf_metadata->ase_instance_idx,
                                     p_buf_metadata->ase_lid, direction, tgt_latency, tgt_phy, p_codec_id,
                                     &u_cfg.lc3_cfg);
    } while (0);

    if (rsp_code != BAP_UC_CP_RSP_CODE_SUCCESS)
    {
        bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, ase_id, rsp_code, reason);
    }
}

/**
 ****************************************************************************************
 * @brief Extract ASE operation information for Configure QoS operation code and forward it to upper layers
 *
 * @param[in] p_ase_info    Pointer to ASE information structure
 * @param[in] p_buf         Pointer to Buffer structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cp_extract_qos(bap_uc_srv_ase_t* p_ase_info, co_buf_t* p_buf)
{
    // Pointer to Buffer Metadata structure
    bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);
    // Response code
    uint8_t rsp_code = BAP_UC_CP_RSP_CODE_INVALID_CFG_PARAM;
    // Reason
    uint8_t reason = 0;

    do
    {
        // Pointer to received data
        uint8_t *p_data = (co_buf_data(p_buf) + p_buf_metadata->data_offset);
        // Pointer to Stream information structure
        bap_uc_srv_stream_t* p_stream_info = NULL;
        // Pointer to Group information structure
        bap_uc_srv_grp_t* p_grp_info;
        // QoS Configuration structure
        bap_qos_cfg_t qos_cfg;
        // CIG ID and CIS ID
        uint8_t cig_id, cis_id;
        // Indicate if a new Stream is create
        bool new_stream = false;

        // Extract QoS parameters
        cig_id = *(p_data + BAP_UC_CP_QOS_CIG_ID_POS);
        cis_id = *(p_data + BAP_UC_CP_QOS_CIS_ID_POS);
        qos_cfg.framing = *(p_data + BAP_UC_CP_QOS_FRAMING_POS);
        qos_cfg.phy = *(p_data + BAP_UC_CP_QOS_PHY_POS);
        qos_cfg.retx_nb = *(p_data + BAP_UC_CP_QOS_RETX_NB_POS);
        qos_cfg.max_sdu_size = co_btohs(co_read16p(p_data + BAP_UC_CP_QOS_MAX_SDU_SIZE_POS));
        qos_cfg.trans_latency_ms = co_btohs(co_read16p(p_data + BAP_UC_CP_QOS_MAX_TRANS_LATENCY_POS));
        qos_cfg.sdu_intv_us = co_btoh24(co_read24p(p_data + BAP_UC_CP_QOS_SDU_INTV_POS));
        qos_cfg.pres_delay_us = co_btoh24(co_read24p(p_data + BAP_UC_CP_QOS_PRES_DELAY_POS));

        // Check QoS parameters
        if (qos_cfg.framing >= ISO_FRAME_MODE_MAX)
        {
            reason = BAP_UC_CP_REASON_FRAMING;
            break;
        }

        if (qos_cfg.retx_nb > BLE_CIS_MAX_RTN)
        {
            reason = BAP_UC_CP_REASON_RETX_NB;
            break;
        }

        if (qos_cfg.max_sdu_size > BLE_ISO_MAX_SDU_SIZE)
        {
            reason = BAP_UC_CP_REASON_MAX_SDU_SIZE;
            break;
        }

        if ((qos_cfg.trans_latency_ms < BLE_ISO_MIN_TRANS_LATENCY)
                || (qos_cfg.trans_latency_ms > BLE_ISO_MAX_TRANS_LATENCY))
        {
            reason = BAP_UC_CP_REASON_TRANS_LATENCY;
            break;
        }

        if (qos_cfg.sdu_intv_us > BLE_ISO_MAX_SDU_INTERVAL)
        {
            reason = BAP_UC_CP_REASON_SDU_INTERVAL;
            break;
        }

        if (qos_cfg.pres_delay_us <= p_ase_info->dp_cfg.ctl_delay_us)
        {
            rsp_code = BAP_UC_CP_RSP_CODE_REJECTED_CFG_PARAM;
            reason = BAP_UC_CP_REASON_PRES_DELAY;
        }

        // Get Group information structure
        p_grp_info = bap_uc_srv_seek_grp_with_id(cig_id);

        if (p_grp_info != NULL)
        {
            // Seek for an available Stream information structure
            p_stream_info = bap_uc_srv_seek_stream_with_id(cis_id, cig_id);

            if (p_stream_info != NULL)
            {
                // ASE local index
                uint8_t ase_lid = p_stream_info->ase_lid[p_ase_info->direction];

                // Check that the Stream is not already configured for this direction
                if (ase_lid != GAF_INVALID_LID)
                {
                    // Reject if ASE for the direction is another ASE
                    if (p_ase_info->ase_lid != ase_lid)
                    {
                        rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                        break;
                    }
                }
            }
        }
        else
        {
            // Seek for an available Group information structure
            p_grp_info = bap_uc_srv_seek_grp_ava(cig_id);
        }

        if (p_grp_info == NULL)
        {
            rsp_code = BAP_UC_CP_RSP_CODE_INSUFFICIENT_RESOURCES;
            break;
        }

        if (p_stream_info == NULL)
        {
            // Seek for an available Stream information structure
            p_stream_info = bap_uc_srv_seek_stream_ava(p_buf_metadata->con_lid, cis_id);
            new_stream = true;
        }

        if (p_stream_info == NULL)
        {
            rsp_code = BAP_UC_CP_RSP_CODE_INSUFFICIENT_RESOURCES;
            break;
        }

        if (!GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_PREPARED))
        {
            // Prepare for Stream establishment
            if (iap_us_prepare(cig_id, cis_id, p_ase_info->con_lid, p_uc_srv_env->iap_intf_lid,
                               &p_grp_info->iap_group_lid, &p_stream_info->iap_stream_lid) == IAP_ERR_NO_ERROR)
            {
                SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_PREPARED, 1);
            }
            else
            {
                rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                break;
            }
        }

        SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_USED, 1);
        SETB(p_grp_info->status_bf, BAP_UC_SRV_GRP_STATUS_USED, 1);

        // Check if Stream is a new Stream
        if (new_stream)
        {
            // A new Stream will be added to the Group
            p_grp_info->nb_streams++;

            p_stream_info->ase_lid[GAF_DIRECTION_SINK] = GAF_INVALID_LID;
            p_stream_info->ase_lid[GAF_DIRECTION_SRC] = GAF_INVALID_LID;
        }

        // Bind the ASE, the Stream and the Group together
        p_stream_info->grp_lid = p_grp_info->grp_lid;
        p_stream_info->ase_lid[p_ase_info->direction] = p_ase_info->ase_lid;
        p_ase_info->stream_lid = p_stream_info->stream_lid;

        // Update ASE state
        p_ase_info->ase_state = BAP_UC_ASE_STATE_QOS_CONFIGURED;

        // Keep provided QoS Configuration
        memcpy(&p_ase_info->qos_cfg, &qos_cfg, sizeof(bap_qos_cfg_t));

        // Inform the upper layer about the updated ASE state
        bap_uc_srv_send_ase_state(p_ase_info);

        // Inform the upper layer about the updated CIS state
        bap_uc_srv_send_cis_state(p_stream_info);

        // Add the ASE in the ASE queue
        co_list_push_back(&p_uc_srv_env->queue_ase, &p_ase_info->hdr);

        rsp_code = BAP_UC_CP_RSP_CODE_SUCCESS;
    } while (0);

    bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, p_ase_info->ase_instance_idx, rsp_code, reason);
}

/**
 ****************************************************************************************
 * @brief Extract ASE operation information and forward it to upper layers
 *
 * @param[in] p_ase_info    Pointer to ASE information structure
 * @param[in] p_buf         Pointer to Buffer structure
 * @param[in] opcode        Operation code (@see enum bap_uc_opcode)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cp_extract_metadata(bap_uc_srv_ase_t* p_ase_info, co_buf_t* p_buf, uint8_t opcode)
{
    // Pointer to set of callback functions for communication with upper layers
    const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;
    // Pointer to Buffer Metadata structure
    bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);
    // Pointer to received data
    uint8_t *p_data = co_buf_data(p_buf) + p_buf_metadata->data_offset;
    // Reason
    uint8_t reason = 0;
    // Response code
    uint8_t rsp_code = BAP_UC_CP_RSP_CODE_SUCCESS;
    // Metadata structure
    bap_metadata_cfg_ptr_t metadata;

    // Extract Metadata
    if (bap_codec_unpack_cfg_metadata(&metadata, *(p_data + BAP_UC_CP_METADATA_METADATA_LEN_POS),
                                      p_data + BAP_UC_CP_METADATA_METADATA_POS) != GAF_ERR_NO_ERROR)
    {
        rsp_code = BAP_UC_CP_RSP_CODE_INVALID_METADATA;
        reason = BAP_UC_CP_REASON_METADATA_LEN;
    }
    else
    {
        if (opcode == BAP_UC_OPCODE_ENABLE)
        {
            // Check ASE state
            if (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)
            {
                // Inform upper layer about the received request
                SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM, 1);
                p_cb->cb_enable_req(p_ase_info->ase_lid, &metadata);
            }
            else
            {
                rsp_code = BAP_UC_CP_RSP_CODE_INVALID_TRANSITION;
            }
        }
        else // if (opcode == BAP_UC_OPCODE_UPDATE_METADATA)
        {
            // Check ASE state
            if ((p_ase_info->ase_state == BAP_UC_ASE_STATE_ENABLING)
                    || (p_ase_info->ase_state == BAP_UC_ASE_STATE_STREAMING))
            {
                // Inform upper layer about the received request
                SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM, 1);
                p_cb->cb_update_metadata_req(p_ase_info->ase_lid, &metadata);
            }
            else
            {
                rsp_code = BAP_UC_CP_RSP_CODE_INVALID_TRANSITION;
            }
        }
    }

    if (rsp_code != BAP_UC_CP_RSP_CODE_SUCCESS)
    {
        bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, p_ase_info->ase_instance_idx, rsp_code, reason);
    }
}

/**
 ****************************************************************************************
 * @brief Extract ASE operation information and forward it to upper layers
 *
 * @param[in] ase_id        ASE ID
 * @param[in] p_ase_info    Pointer to ASE information structure
 * @param[in] p_buf         Pointer to Buffer structure
 * @param[in] opcode        Operation code (@see enum bap_uc_opcode)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cp_extract_basic(uint8_t ase_id, bap_uc_srv_ase_t* p_ase_info, co_buf_t* p_buf,
                                          uint8_t opcode)
{
    // Pointer to Buffer Metadata structure
    bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);
    // Extract Metadata
    uint8_t rsp_code = BAP_UC_CP_RSP_CODE_SUCCESS;

    switch (opcode)
    {
        case (BAP_UC_OPCODE_RX_START_READY):
        {
            // Check ASE state
            if (p_ase_info->ase_state == BAP_UC_ASE_STATE_ENABLING)
            {
                // Check ASE direction
                if (p_ase_info->direction == GAF_DIRECTION_SRC)
                {
                    // Continue current procedure
                    bap_uc_srv_ase_proc_continue(p_ase_info, GAF_ERR_NO_ERROR, BAP_UC_SRV_EVT_RX_START_READY);
                }
                else
                {
                    rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                }
            }
            else
            {
                rsp_code = BAP_UC_CP_RSP_CODE_INVALID_TRANSITION;
            }
        } break;

        case (BAP_UC_OPCODE_DISABLE):
        {
            // Check ASE state
            if ((p_ase_info->ase_state == BAP_UC_ASE_STATE_ENABLING)
                    || (p_ase_info->ase_state == BAP_UC_ASE_STATE_STREAMING))
            {
                // Keep current ASE state
                uint8_t ase_state = p_ase_info->ase_state;

                if (ase_state == BAP_UC_ASE_STATE_ENABLING)
                {
                    // Stop Enable procedure by reporting an error
                    bap_uc_srv_ase_proc_continue(p_ase_info, GAF_ERR_INTERNAL_ERROR, 0);
                }

                // Update ASE state
                p_ase_info->ase_state = BAP_UC_ASE_STATE_DISABLING;

                if (bap_uc_srv_send_ntf_ase(p_ase_info) == GAF_ERR_NO_ERROR)
                {
                    // Start Disable procedure
                    p_ase_info->proc_type = BAP_UC_SRV_PROC_TYPE_DISABLE;
                    p_ase_info->proc_state = BAP_UC_SRV_ASE_DISABLE_WAIT_SENT_DISABLING;
                    SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY, 1);
                    SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL, 0);

                    // Inform upper layer about the new ASE state
                    bap_uc_srv_send_ase_state(p_ase_info);
                }
                else
                {
                    // Come back to the previous state
                    p_ase_info->ase_state = ase_state;

                    // Report an error
                    rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                }
            }
            else
            {
                rsp_code = BAP_UC_CP_RSP_CODE_INVALID_TRANSITION;
            }
        } break;

        case (BAP_UC_OPCODE_RX_STOP_READY):
        {
            // Check ASE state
            if (p_ase_info->ase_state == BAP_UC_ASE_STATE_DISABLING)
            {
                // Check ASE direction
                if (p_ase_info->direction == GAF_DIRECTION_SRC)
                {
                    // Continue current procedure
                    bap_uc_srv_ase_proc_continue(p_ase_info, GAF_ERR_NO_ERROR, BAP_UC_SRV_EVT_RX_STOP_READY);
                }
                else
                {
                    rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                }
            }
            else
            {
                rsp_code = BAP_UC_CP_RSP_CODE_INVALID_TRANSITION;
            }
        } break;

        // case (BAP_UC_OPCODE_RELEASE):
        default:
        {
            // Pointer to set of callback functions for communication with upper layers
            const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;

            // Inform upper layer about the received request
            SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM, 1);
            p_cb->cb_release_req(p_ase_info->ase_lid);
        } break;
    }

    if ((opcode != BAP_UC_OPCODE_RELEASE)
            || (rsp_code != BAP_UC_CP_RSP_CODE_SUCCESS))
    {
        bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, p_ase_info->ase_instance_idx, rsp_code, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Parse value written by peer client device in ASE Control Point characteristic
 *
 * @param[in] p_buf     Pointer to buffer containing the received PDU
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cp_extract_continue(co_buf_t* p_buf)
{
    // Pointer to Buffer Metadata structure
    bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);

    while (!GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM))
    {
        // Pointer to received data
        uint8_t *p_data = co_buf_data(p_buf);
        // ASE ID
        uint8_t ase_id;
        // Operation code
        uint8_t opcode;

        p_buf_metadata->ase_parsed_idx++;
        p_buf_metadata->data_offset += p_buf_metadata->data_offset_ase;

        if (p_buf_metadata->data_offset >= p_buf->data_len)
        {
            break;
        }

        opcode = *(p_data + BAP_UC_CP_OPCODE_POS);
        p_data += p_buf_metadata->data_offset;
        ase_id = *(p_data + BAP_UC_CP_CODEC_ASE_ID_POS);

        // Check ASE ID
        if ((ase_id < BAP_UC_ASE_ID_MIN)
                || (ase_id > (BAP_UC_ASE_ID_MIN + p_uc_srv_env->nb_ase_chars)))
        {
            bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, ase_id, BAP_UC_CP_RSP_CODE_INVALID_ASE_ID, 0);
        }
        else
        {
            // ASE instance index
            uint8_t ase_instance_idx = ase_id - BAP_UC_ASE_ID_MIN;
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info = bap_uc_srv_seek_ase(p_buf_metadata->con_lid, ase_instance_idx);

            p_buf_metadata->ase_instance_idx = ase_instance_idx;

            if ((opcode != BAP_UC_OPCODE_CFG_CODEC)
                    && (p_ase_info == NULL))
            {
                bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, ase_id,
                                         BAP_UC_CP_RSP_CODE_INVALID_TRANSITION, 0);
            }
            else
            {
                if (p_ase_info != NULL)
                {
                    p_buf_metadata->ase_lid = p_ase_info->ase_lid;
                }
                else
                {
                    p_buf_metadata->ase_lid = GAF_INVALID_LID;
                }

                switch (opcode)
                {
                    case (BAP_UC_OPCODE_CFG_CODEC):
                    {
                        bap_uc_srv_cp_extract_codec(ase_id, p_ase_info, p_buf);
                    } break;

                    case (BAP_UC_OPCODE_CFG_QOS):
                    {
                        bap_uc_srv_cp_extract_qos(p_ase_info, p_buf);
                    } break;

                    case (BAP_UC_OPCODE_ENABLE):
                    case (BAP_UC_OPCODE_UPDATE_METADATA):
                    {
                        bap_uc_srv_cp_extract_metadata(p_ase_info, p_buf, opcode);
                    } break;

                    // case (BAP_UC_OPCODE_RX_START_READY):
                    // case (BAP_UC_OPCODE_DISABLE):
                    // case (BAP_UC_OPCODE_RX_STOP_READY):
                    // case (BAP_UC_OPCODE_RELEASE):
                    default:
                    {
                        bap_uc_srv_cp_extract_basic(ase_id, p_ase_info, p_buf, opcode);
                    } break;
                }
            }
        }

        // Update data offset
        switch (opcode)
        {
            case (BAP_UC_OPCODE_CFG_CODEC):
            {
                // Length of Codec Configuration value
                uint8_t cfg_len = *(p_data + BAP_UC_CP_CODEC_SPEC_CFG_LEN_POS);

                p_buf_metadata->data_offset_ase = (BAP_UC_CP_CODEC_LEN_MIN + cfg_len);
            } break;

            case (BAP_UC_OPCODE_CFG_QOS):
            {
                p_buf_metadata->data_offset_ase = BAP_UC_CP_QOS_LEN;
            } break;

            case (BAP_UC_OPCODE_ENABLE):
            case (BAP_UC_OPCODE_UPDATE_METADATA):
            {
                // Length of Metadata value
                uint8_t metadata_len = *(p_data + BAP_UC_CP_METADATA_METADATA_LEN_POS);

                p_buf_metadata->data_offset_ase = (BAP_UC_CP_METADATA_LEN_MIN + metadata_len);
            } break;

            // case (BAP_UC_OPCODE_RX_START_READY):
            // case (BAP_UC_OPCODE_DISABLE):
            // case (BAP_UC_OPCODE_RX_STOP_READY):
            // case (BAP_UC_OPCODE_RELEASE):
            default:
            {
                p_buf_metadata->data_offset_ase = 1;
            } break;
        }
    }

    if ((p_buf_metadata->data_offset >= p_buf->data_len)
            && !GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM))
    {
        // Handling of buffer is finished
        bap_uc_srv_cp_handle_end(p_buf, GAF_ERR_NO_ERROR);
    }
}

/**
 ****************************************************************************************
 * @brief Start handling of value written in ASE Control Point characteristic by a peer client
 *
 * @param[in] p_buf     Pointer to buffer containing the received PDU
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cp_handle_start(co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Indicate if handling of buffer is finished
    bool finished = false;

    if (p_buf->data_len > BAP_UC_CP_LEN_MIN)
    {
        do
        {
            // Pointer to received data
            uint8_t *p_data = co_buf_data(p_buf);
            // Response code
            uint8_t rsp_code = BAP_UC_CP_RSP_CODE_SUCCESS;
            // Extract operation code
            uint8_t opcode = *(p_data + BAP_UC_CP_OPCODE_POS);
            // Number of ASEs
            uint8_t nb_ases = *(p_data + BAP_UC_CP_NB_ASES_POS);
            // Size of notified data for ASE Control Point characteristic
            uint16_t ntf_data_len;
            // Pointer to Buffer for ASE Control Point characteristic notification
            co_buf_t* p_buf_cp_ntf = NULL;
            // Pointer to data for notification
            uint8_t* p_data_ntf = NULL;

            // Check operation code value
            if ((opcode < BAP_UC_OPCODE_MIN)
                    || (opcode >= BAP_UC_OPCODE_MAX))
            {
                rsp_code = BAP_UC_CP_RSP_CODE_UNSUPPORTED_OPCODE;
            }
            else
            {
                // Check written length
                rsp_code = bap_uc_srv_cp_check_len(p_data + BAP_UC_CP_LEN_MIN, p_buf->data_len - BAP_UC_CP_LEN_MIN,
                                                   opcode, nb_ases);
            }

            if (rsp_code == BAP_UC_CP_RSP_CODE_SUCCESS)
            {
                ntf_data_len = BAP_UC_CP_NTF_LEN_MIN + (nb_ases * BAP_UC_CP_NTF_PER_ASE_LEN);
            }
            else
            {
                ntf_data_len = BAP_UC_CP_NTF_LEN_MIN + BAP_UC_CP_NTF_PER_ASE_LEN;
            }

            // Allocate Buffer for notification of ASE Control Point characteristic
            if (prf_buf_alloc(&p_buf_cp_ntf, ntf_data_len) != CO_ERROR_NO_ERROR)
            {
                status = ATT_ERR_INSUFF_RESOURCE;
                break;
            }

            // Keep address of allocated buffer
            p_uc_srv_env->p_buf_cp_ntf = p_buf_cp_ntf;

            // Start filling the notification buffer
            p_data_ntf = co_buf_data(p_buf_cp_ntf);
            *(p_data_ntf + BAP_UC_CP_NTF_OPCODE_POS) = opcode;

            if (rsp_code == BAP_UC_CP_RSP_CODE_SUCCESS)
            {
                // Fill the notification buffer
                *(p_data_ntf + BAP_UC_CP_NTF_NB_ASES_POS) = nb_ases;

                // Delay processing of Buffer
                SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WR_CP_BUSY, 1);
                co_djob_reg(&p_uc_srv_env->djob_write);
            }
            else
            {
                // Fill the notification buffer
                *(p_data_ntf + BAP_UC_CP_NTF_NB_ASES_POS) = 0xFF;
                p_data_ntf += BAP_UC_CP_NTF_LEN_MIN;
                *(p_data_ntf + BAP_UC_CP_NTF_ASE_ID_POS) = 0;
                *(p_data_ntf + BAP_UC_CP_NTF_RSP_CODE_POS) = rsp_code;
                *(p_data_ntf + BAP_UC_CP_NTF_REASON_POS) = 0;

                finished = true;
            }
        } while (0);
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
    }

    if ((status != GAF_ERR_NO_ERROR)
            || finished)
    {
        // Handling of buffer is finished
        bap_uc_srv_cp_handle_end(p_buf, status);
    }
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
__STATIC void bap_uc_srv_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Notification has been sent
    SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_NTF, 0);

    // Delay processing of notification queue
    co_djob_reg(&p_uc_srv_env->djob_ntf);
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
__STATIC void bap_uc_srv_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                              uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Buffer
    co_buf_t* p_buf = NULL;
    // Characteristic type
    uint8_t char_type;
    // Attribute offset in the service
    uint16_t att_offset = hdl - p_uc_srv_env->shdl;

    for (char_type = 0; char_type < (BAP_UC_CHAR_TYPE_ASE + p_uc_srv_env->nb_ase_chars); char_type++)
    {
        if (att_offset == (p_uc_srv_env->char_offset[char_type] + 1))
        {
            // Client Characteristic Configuration descriptor is being read
            status = bap_uc_srv_prepare_buf_cfg(&p_buf, con_lid, char_type);
            break;
        }
        else if (att_offset == (p_uc_srv_env->char_offset[char_type]))
        {
            // ASE instance index
            uint8_t ase_instance_idx = char_type - BAP_UC_CHAR_TYPE_ASE;
            // Seek for ASE information structure
            bap_uc_srv_ase_t* p_ase_info = bap_uc_srv_seek_ase(con_lid, ase_instance_idx);

            if (p_ase_info != NULL)
            {
                status = bap_uc_srv_prepare_buf_ase(&p_buf, p_ase_info);
            }
            else
            {
                status = bap_uc_srv_prepare_buf_ase_idle(&p_buf, ase_instance_idx);
            }

            if (status == GAF_ERR_NO_ERROR)
            {
                if ((offset != 0)
                        && (offset <= co_buf_data_len(p_buf)))
                {
                    co_buf_head_release(p_buf, offset);
                }

                if (max_length < co_buf_data_len(p_buf))
                {
                    co_buf_tail_release(p_buf, co_buf_data_len(p_buf) - max_length);
                }
            }

            break;
        }
    }

    // Provide the prepared buffer to GATT
    gatt_srv_att_read_get_cfm(con_lid, user_lid, token, status, (p_buf != NULL) ? p_buf->data_len : 0, p_buf);

    // Release the buffer
    co_buf_release(p_buf);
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
__STATIC void bap_uc_srv_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                             uint16_t offset, co_buf_t* p_buf)
{
    // Attribute offset
    uint8_t att_offset = hdl - p_uc_srv_env->shdl;
    // Characteristic type
    uint8_t char_type;

    for (char_type = 0; char_type < (BAP_UC_CHAR_TYPE_ASE + p_uc_srv_env->nb_ase_chars); char_type++)
    {
        if (att_offset == p_uc_srv_env->char_offset[char_type])
        {
            // Pointer to Buffer Metadata structure
            bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);

            // Fill Buffer Metadata
            p_buf_metadata->con_lid = con_lid;
            p_buf_metadata->token = token;
            p_buf_metadata->data_offset = BAP_UC_CP_LEN_MIN;
            p_buf_metadata->data_offset_ase = 0;
            p_buf_metadata->ase_parsed_idx = 0xFF;
            p_buf_metadata->ase_lid = GAF_INVALID_LID;

            // Insert the buffer in the write queue
            co_list_push_back(&p_uc_srv_env->queue_write, &p_buf->hdr);

            // Acquire the buffer
            co_buf_acquire(p_buf);

            // Delay handling of the write queue
            co_djob_reg(&p_uc_srv_env->djob_write);
            break;
        }
        else if (att_offset == (p_uc_srv_env->char_offset[char_type] + 1))
        {
            // Client Characteristic Configuration descriptor has been written
            uint16_t status = bap_uc_srv_cli_cfg_written(con_lid, p_buf, char_type);

            // Inform GATT about handling
            gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
            break;
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when an IAP command has been fully processed
 *
 * @param[in] intf_lid      Interface local index
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] group_lid     Group local index
 * @param[in] stream_lid    Stream local index
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_iap_cb_cmp_evt(uint8_t intf_lid, uint16_t cmd_code, uint16_t status,
                                        uint8_t group_lid, uint8_t stream_lid)
{
    // Seek for Stream information structure
    bap_uc_srv_stream_t* p_stream_info = bap_uc_srv_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        // Event
        uint8_t event;

        #if (GAF_VS)
        if (cmd_code == IAP_DP_VS_SET_TRIGGER)
        {
            event = BAP_UC_SRV_EVT_IAP_VS_SET_TRIGGER_END;
        }
        else // if (cmd_code == IAP_US_DISABLE)
        #endif //(GAF_VS)
        {
            event = BAP_UC_SRV_EVT_IAP_DISABLE_END;
        }

        // Continue procedure for the stream
        bap_uc_srv_stream_proc_continue(p_stream_info, status, event);
    }

    // IAP is no more busy
    SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_IAP_BUSY, 0);

    // Delay processing of IAP queue
    co_djob_reg(&p_uc_srv_env->djob_iap);
}

/**
 ****************************************************************************************
 * @brief Callback function called when a CIS has been successfully established
 *
 * @param[in] intf_lid      Interface local index
 * @param[in] group_lid     Group local index
 * @param[in] stream_lid    Stream local index
 * @param[in] p_ug_cfg      Pointer to Unicast Group configuration structure
 * @param[in] p_us_cfg      Pointer to Unicast Stream configuration structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_iap_cb_us_enabled(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid,
                                           iap_ug_config_t* p_ug_cfg, iap_us_config_t* p_us_cfg)
{
    // Seek for Stream information structure
    bap_uc_srv_stream_t* p_stream_info = bap_uc_srv_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        // Keep in mind that CIS has been disconnected
        SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_ESTAB, 1);

        // Inform upper layer about CIS state update
        bap_uc_srv_send_cis_state(p_stream_info);

        // Continue procedure for the stream
        bap_uc_srv_stream_proc_continue(p_stream_info, GAF_ERR_NO_ERROR, BAP_UC_SRV_EVT_CIS_ESTABLISHED);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called by IAP when a CIS has been disconnected
 *
 * @param[in] intf_lid          Interface local index
 * @param[in] stream_lid        Stream local index
 * @param[in] reason            Reason
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_iap_cb_us_disabled(uint8_t intf_lid, uint8_t stream_lid, uint8_t reason)
{
    // Seek for Stream information structure
    bap_uc_srv_stream_t* p_stream_info = bap_uc_srv_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        // Direction
        uint8_t direction;

        // Keep in mind that CIS has been disconnected
        SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_ESTAB, 0);

        // Inform upper layer about CIS state update
        bap_uc_srv_send_cis_state(p_stream_info);

        // Continue procedure for the stream
        bap_uc_srv_stream_proc_continue(p_stream_info, GAF_ERR_NO_ERROR, BAP_UC_SRV_EVT_CIS_DISCONNECTED);

        // Check if establishment of CIS must be prepared
        for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
        {
            // ASE local index
            uint8_t ase_lid = p_stream_info->ase_lid[direction];

            if (ase_lid != GAF_INVALID_LID)
            {
                // Pointer to ASE information structure
                bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

                if (p_ase_info->ase_state >= BAP_UC_ASE_STATE_QOS_CONFIGURED)
                {
                    // Pointer to Group information structure
                    bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[p_stream_info->grp_lid];

                    // Prepare for Stream establishment
                    iap_us_prepare(p_grp_info->cig_id, p_stream_info->cis_id, p_ase_info->con_lid,
                                   p_uc_srv_env->iap_intf_lid, &p_grp_info->iap_group_lid,
                                   &p_stream_info->iap_stream_lid);
                    SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_PREPARED, 1);
                    break;
                }
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function quality information about a stream have been received
 *
 * @param[in] intf_lid                  Interface local index
 * @param[in] status                    Status
 * @param[in] stream_lid                Stream local index
 * @param[in] tx_unacked_packets        Number of packets transmitted and unacked
 * @param[in] tx_flushed_packets        Number of flushed transmitted packets
 * @param[in] tx_last_subevent_packets  Number of packets transmitted during last subevent
 * @param[in] retx_packets              Number of retransmitted packets
 * @param[in] crc_error_packets         Number of packets received with a CRC error
 * @param[in] rx_unrx_packets           Number of unreceived packets
 * @param[in] duplicate_packets         Number of duplicate packet received
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_iap_cb_quality(uint8_t intf_lid, uint16_t status, uint8_t stream_lid,
                                        uint32_t tx_unacked_packets, uint32_t tx_flushed_packets,
                                        uint32_t tx_last_subevent_packets, uint32_t retransmitted_packets,
                                        uint32_t crc_error_packets, uint32_t rx_unreceived_packets,
                                        uint32_t duplicate_packets)
{
    // Seek for Stream information structure
    bap_uc_srv_stream_t* p_stream_info = bap_uc_srv_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        // Continue the procedure
        bap_uc_srv_stream_proc_continue_get_quality(p_stream_info, status, BAP_UC_SRV_EVT_IAP_GET_QUALITY_END);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to set of callback functions for communication with upper layers
            const bap_uc_srv_cb_t* p_cb = p_uc_srv_env->p_cb;

            // Inform upper layers about the received quality information
            p_cb->cb_quality_cmp_evt(status, p_stream_info->cmd_ase_lid, tx_unacked_packets, tx_flushed_packets,
                                     tx_last_subevent_packets, retransmitted_packets, crc_error_packets,
                                     rx_unreceived_packets, duplicate_packets);
        }
    }

    // IAP is no more busy
    SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_IAP_BUSY, 0);

    // Delay processing of IAP queue
    co_djob_reg(&p_uc_srv_env->djob_iap);
}

/**
 ****************************************************************************************
 * @brief Callback function called when data path state for a stream has been updated
 *
 * @param[in] intf_lid      Interface local index
 * @param[in] group_lid     Group local index
 * @param[in] stream_lid    Stream local index
 * @param[in] dp_update     Data path update type
 * @param[in] direction     Direction for setup update, direction bit field for remove update
 * @param[in] status        Update status
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_iap_cb_dp_update(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid, uint8_t dp_update,
                                          uint8_t direction, uint16_t status)
{
    // Seek for Stream information structure
    bap_uc_srv_stream_t* p_stream_info = bap_uc_srv_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        if (dp_update == IAP_DP_UPDATE_SETUP)
        {
            // ASE local index
            uint8_t ase_lid = (direction == IAP_DP_DIRECTION_OUTPUT) ? p_stream_info->ase_lid[GAF_DIRECTION_SINK]
                                                                     : p_stream_info->ase_lid[GAF_DIRECTION_SRC];
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

            // Keep in mind that data path has been setup
            SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_DP_SETUP, 1);

            // Continue current procedure
            bap_uc_srv_ase_proc_continue(p_ase_info, status, BAP_UC_SRV_EVT_DP_SETUP);
        }
        else
        {
            // IAP Direction
            uint8_t iap_direction;

            for (iap_direction = IAP_DP_DIRECTION_INPUT; iap_direction < IAP_DP_DIRECTION_MAX; iap_direction++)
            {
                if ((direction & CO_BIT(iap_direction)) == CO_BIT(iap_direction))
                {
                    // ASE local index
                    uint8_t ase_lid = (iap_direction == IAP_DP_DIRECTION_OUTPUT)
                            ? p_stream_info->ase_lid[GAF_DIRECTION_SINK] : p_stream_info->ase_lid[GAF_DIRECTION_SRC];
                    // Pointer to ASE information structure
                    bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

                    // Keep in mind that data path has been removed
                    SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_DP_SETUP, 0);

                    // Continue current procedure
                    bap_uc_srv_ase_proc_continue(p_ase_info, status, BAP_UC_SRV_EVT_DP_REMOVED);
                }
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called for delayed handling of notification queue
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cb_djob_ntf(void* p_env)
{
    while (!GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_NTF)
               && (co_list_pick(&p_uc_srv_env->queue_ntf) != NULL))
    {
        // Pointer to Buffer structure
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_uc_srv_env->queue_ntf);

        do
        {
            // Pointer to Buffer Metadata structure
            bap_uc_srv_buf_metadata_ntf_t* p_buf_metadata = (bap_uc_srv_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
            // Handle
            uint16_t hdl = p_uc_srv_env->shdl;
            // Status
            uint16_t status;


            if (p_buf_metadata->char_type == BAP_UC_CHAR_TYPE_ASE)
            {
                // Check if sending of notifications enabled for the ASE characteristic
                if ((p_uc_srv_env->ase_cli_cfg_bf[p_buf_metadata->con_lid]
                                                              & CO_BIT(p_buf_metadata->ase_instance_idx)) == 0)
                {
                    break;
                }

                hdl += p_uc_srv_env->char_offset[p_buf_metadata->char_type + p_buf_metadata->ase_instance_idx];
            }
            else
            {
                // Check if sending of notifications enabled for the ASE Control Point characteristic
                if ((p_uc_srv_env->cli_cfg_bf[p_buf_metadata->con_lid] & CO_BIT(p_buf_metadata->char_type)) == 0)
                {
                    break;
                }

                hdl += p_uc_srv_env->char_offset[p_buf_metadata->char_type];
            }

            // Send the notification
            status = gatt_srv_event_send(p_buf_metadata->con_lid, p_uc_srv_env->user_lid, 0, GATT_NOTIFY, hdl, p_buf);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Set the bit indicating that a notification is being sent
                SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_NTF, 1);
            }

            if (p_buf_metadata->char_type == BAP_UC_CHAR_TYPE_ASE)
            {
                // Pointer to ASE information structure
                bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[p_buf_metadata->ase_lid];

                // Continue current procedure
                bap_uc_srv_ase_proc_continue(p_ase_info, status, BAP_UC_SRV_EVT_NTF_SENT);
            }
        } while (0);

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called for delayed handling of write queue
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cb_djob_write(void* p_env)
{
    while (!GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM)
               && !co_list_pick(&p_uc_srv_env->queue_ntf)
               && co_list_pick(&p_uc_srv_env->queue_write))
    {
        // Pointer to Buffer structure
        co_buf_t* p_buf = (co_buf_t*)co_list_pick(&p_uc_srv_env->queue_write);

        if (GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WR_CP_BUSY))
        {
            // Continue parsing of written data
            bap_uc_srv_cp_extract_continue(p_buf);
        }
        else
        {
            // Start parsing of written data
            bap_uc_srv_cp_handle_start(p_buf);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called for delayed handling of IAP queue
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_cb_djob_iap(void* p_env)
{
    while (!GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_IAP_BUSY)
               && (co_list_pick(&p_uc_srv_env->queue_iap) != NULL))
    {
        // Pointer to Stream information structure
        bap_uc_srv_stream_t* p_stream_info = (bap_uc_srv_stream_t*)co_list_pop_front(&p_uc_srv_env->queue_iap);

        // Continue the procedure for the Stream
        bap_uc_srv_stream_proc_continue(p_stream_info, GAF_ERR_NO_ERROR, BAP_UC_SRV_EVT_IAP_ACCESS);
    }
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t bap_uc_srv_gatt_cb = {
    .cb_event_sent = bap_uc_srv_gatt_cb_event_sent,
    .cb_att_read_get = bap_uc_srv_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = bap_uc_srv_gatt_cb_att_val_set,
};

/// Set of callback functions for communication with IAP
__STATIC const iap_cb_t bap_uc_srv_iap_cb = {
    .cb_cmp_evt = bap_uc_srv_iap_cb_cmp_evt,
    .cb_us_enabled = bap_uc_srv_iap_cb_us_enabled,
    .cb_us_disabled = bap_uc_srv_iap_cb_us_disabled,
    .cb_bg_enabled = NULL,
    .cb_bg_disabled = NULL,
    .cb_dp_update = bap_uc_srv_iap_cb_dp_update,
    .cb_tm_cnt = NULL,
    .cb_quality_cmp_evt = bap_uc_srv_iap_cb_quality,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void bap_uc_srv_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_uc_srv_env != NULL)
        {
            #if (GAF_API_MSG)
            if (bap_msg_task_id != KE_TASK_INVALID)
            {
                // ASE local index
                uint8_t ase_lid;

                for (ase_lid = 0; ase_lid < p_uc_srv_env->nb_ases_cfg; ase_lid++)
                {
                    // Pointer to ASE information structure
                    bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

                    if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED))
                    {
                        // Free memory allocated for the ASE
                        bap_uc_srv_free_ase(p_ase_info, BAP_UC_ASE_STATE_IDLE);
                    }
                }
            }
            #endif //(GAF_API_MSG)

            // Free the environment
            ke_free(p_uc_srv_env);
        }
    }

    // Reset pointer to environment
    p_uc_srv_env = NULL;
}

void bap_uc_srv_disconnect(uint8_t con_lid)
{
    if (p_uc_srv_env != NULL)
    {
        // Stream local index
        uint8_t stream_lid;

        for (stream_lid = 0; stream_lid < p_uc_srv_env->nb_ases_cfg; stream_lid++)
        {
            // Pointer to Stream information structure
            bap_uc_srv_stream_t* p_stream_info = &(p_uc_srv_env->p_stream_info[stream_lid]);

            if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_USED)
                    && (p_stream_info->con_lid == con_lid))
            {
                // Direction
                uint8_t direction;
                // Pointer to Group information structure
                bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[p_stream_info->grp_lid];

                // Stop the current Stream procedure
                bap_uc_srv_stream_proc_continue(p_stream_info, GAF_ERR_DISCONNECTED, 0);

                for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
                {
                    // ASE local index
                    uint8_t ase_lid = p_stream_info->ase_lid[direction];

                    if (ase_lid != GAF_INVALID_LID)
                    {
                        // Pointer to ASE information structure
                        bap_uc_srv_ase_t* p_ase_info = &(p_uc_srv_env->p_ase_info[ase_lid]);

                        // Stop the current ASE procedure
                        bap_uc_srv_ase_proc_continue(p_ase_info, GAF_ERR_DISCONNECTED, 0);

                        // Free memory allocated for the ASE
                        bap_uc_srv_free_ase(p_ase_info, BAP_UC_ASE_STATE_IDLE);

                        // ASE is no more used
                        SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED, 0);
                        p_stream_info->ase_lid[direction] = GAF_INVALID_LID;
                    }
                }

                // Stream is no more used
                SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_USED, 0);

                // Decrease number of Stream in the Group
                p_grp_info->nb_streams--;

                // Check if Group is still used
                if (p_grp_info->nb_streams == 0)
                {
                    // Group is no more used
                    SETB(p_grp_info->status_bf, BAP_UC_SRV_GRP_STATUS_USED, 0);
                }
            }
        }

        // Clear configuration bit fields for the connection
        p_uc_srv_env->cli_cfg_bf[con_lid] = 0;
        p_uc_srv_env->ase_cli_cfg_bf[con_lid] = 0;
    }
}

uint16_t bap_uc_srv_configure(const bap_uc_srv_cb_t* p_cb, bap_uc_srv_cfg_t* p_cfg)
{
    // Status
    uint16_t status;

    do
    {
        // Check provided parameters
        if ((p_cb == NULL)
                || (p_cb->cb_cmp_evt == NULL)
                || (p_cb->cb_quality_cmp_evt == NULL)
                || (p_cb->cb_bond_data == NULL)
                || (p_cb->cb_ase_state == NULL)
                || (p_cb->cb_cis_state == NULL)
                || (p_cb->cb_configure_codec_req == NULL)
                || (p_cb->cb_enable_req == NULL)
                || (p_cb->cb_update_metadata_req == NULL)
                || (p_cb->cb_release_req == NULL)
                || (p_cfg == NULL)
                || (p_cfg->nb_ase_chars > BAP_UC_SRV_NB_ASES_MAX)
                || (p_cfg->nb_ases_cfg > (BLE_CONNECTION_MAX * p_cfg->nb_ase_chars)))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        if (p_uc_srv_env == NULL)
        {
            // Compute size of allocated memory block
            uint16_t size = sizeof(bap_uc_srv_env_t) + CO_ALIGN4_HI(p_cfg->nb_ase_chars)
                                                     + (p_cfg->nb_ases_cfg * sizeof(bap_uc_srv_ase_t))
                                                     + (p_cfg->nb_ases_cfg * sizeof(bap_uc_srv_stream_t))
                                                     + (p_cfg->nb_ases_cfg * sizeof(bap_uc_srv_grp_t));

            // Allocate environment
            p_uc_srv_env = (bap_uc_srv_env_t*)ke_malloc(size, KE_MEM_ENV);

            if (p_uc_srv_env == NULL)
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
                break;
            }

            // Reset environment content
            memset(p_uc_srv_env, 0, size);

            // Initialize environment content
            p_uc_srv_env->nb_ase_chars = p_cfg->nb_ase_chars;
            p_uc_srv_env->nb_ases_cfg = p_cfg->nb_ases_cfg;
            p_uc_srv_env->p_cb = p_cb;
            p_uc_srv_env->djob_iap.cb = bap_uc_srv_cb_djob_iap;
            p_uc_srv_env->djob_ntf.cb = bap_uc_srv_cb_djob_ntf;
            p_uc_srv_env->djob_write.cb = bap_uc_srv_cb_djob_write;
            p_uc_srv_env->p_ase_info = (bap_uc_srv_ase_t*)((uint32_t)p_uc_srv_env
                                                    + sizeof(bap_uc_srv_env_t) + CO_ALIGN4_HI(p_cfg->nb_ase_chars));
            p_uc_srv_env->p_stream_info = (bap_uc_srv_stream_t*)((uint32_t)(p_uc_srv_env->p_ase_info)
                                                                + (p_cfg->nb_ases_cfg * sizeof(bap_uc_srv_ase_t)));
            p_uc_srv_env->p_grp_info = (bap_uc_srv_grp_t*)((uint32_t)(p_uc_srv_env->p_stream_info)
                                                                + (p_cfg->nb_ases_cfg * sizeof(bap_uc_srv_stream_t)));

            // Connect to IAP module
            status = iap_intf_register(&p_uc_srv_env->iap_intf_lid, &bap_uc_srv_iap_cb);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Register as GATT User
                status = gatt_user_srv_register(co_max(L2CAP_COC_MTU_MIN, p_cfg->pref_mtu), 0, &bap_uc_srv_gatt_cb,
                                                &p_uc_srv_env->user_lid);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Local index
                    uint8_t lid;

                    for (lid = 0; lid < p_cfg->nb_ase_chars; lid++)
                    {
                        // Pointer to ASE local index
                        bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[lid];
                        // Pointer to Stream local index
                        bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[lid];
                        // Pointer to Group local index
                        bap_uc_srv_grp_t* p_grp_info = &p_uc_srv_env->p_grp_info[lid];

                        p_ase_info->ase_lid = lid;
                        p_stream_info->stream_lid = lid;
                        p_grp_info->grp_lid = lid;
                    }

                    // Add Audio Stream Control Service in the database
                    status = bap_uc_srv_ascs_add(p_cfg->shdl);
                }
            }

            if (status != GAF_ERR_NO_ERROR)
            {
                // Free the environment
                ke_free(p_uc_srv_env);
                p_uc_srv_env = NULL;
            }
        }
        else
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    return (status);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t bap_uc_srv_restore_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint16_t ase_cli_cfg_bf)
{
    // Status
    uint16_t status;

    // Check if Basic Audio Profile Unicast Server block has been configured
    if (p_uc_srv_env != NULL)
    {
        // Check if indicated connection is valid and established
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Keep provided client configuration
            p_uc_srv_env->cli_cfg_bf[con_lid] = cli_cfg_bf;
            p_uc_srv_env->ase_cli_cfg_bf[con_lid] = ase_cli_cfg_bf;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_uc_srv_restore_bond_data_codec(uint8_t con_lid, uint8_t ase_lid, uint8_t ase_instance_idx,
                                            uint8_t direction, gaf_codec_id_t* p_codec_id, bap_qos_req_t* p_qos_req,
                                            uint32_t ctl_delay_us, uint8_t dp_id, void* p_cfg)
{

    // Status
    uint16_t status;

    // Check if BAP Unicast Server module has been configured
    if (p_uc_srv_env != NULL)
    {
        do
        {
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info;
            // Length of packed Codec Configuration
            uint8_t codec_cfg_len = 0;
            // Pointer to packed Codec Configuration
            uint8_t* p_codec_cfg = NULL;

            // Check provided parameters
            if ((p_codec_id == NULL)
                    || (p_qos_req == NULL)
                    || (p_cfg == NULL)
                    || (direction >= GAF_DIRECTION_MAX)
                    || (ase_instance_idx >= p_uc_srv_env->nb_ase_chars)
                    || (ase_lid >= p_uc_srv_env->nb_ases_cfg))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            // Check provided QoS Required Configuration
            status = bap_codec_check_qos_req(p_qos_req);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Check provided Codec Configuration
            status = bap_codec_check_cfg(p_codec_id, p_cfg);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Check connection local index
            status = gaf_check_con_lid(con_lid);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

            // Check that ASE is not used
            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED))
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Pack provided Codec parameters
            status = bap_codec_pack_cfg(p_codec_id, p_cfg, &p_codec_cfg, &codec_cfg_len);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Keep provided parameters
            SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED, 1);
            p_ase_info->con_lid = con_lid;
            p_ase_info->ase_instance_idx = ase_instance_idx;
            p_ase_info->direction = direction;
            p_ase_info->ase_state = BAP_UC_ASE_STATE_CODEC_CONFIGURED;
            p_ase_info->dp_cfg.ctl_delay_us = ctl_delay_us;
            p_ase_info->dp_cfg.dp_id = dp_id;
            memcpy(&p_ase_info->dp_cfg.codec_id, p_codec_id, sizeof(gaf_codec_id_t));
            memcpy(&p_ase_info->qos_req, p_qos_req, sizeof(bap_qos_req_t));

            if (bap_codec_is_lc3(p_codec_id))
            {
                // Cast provided configuration
                bap_lc3_cfg_ptr_t* p_lc3_cfg = (bap_lc3_cfg_ptr_t*)p_cfg;

                p_ase_info->dp_cfg.add_cfg_len = p_lc3_cfg->cfg_len;
                p_ase_info->dp_cfg.p_add_cfg = p_lc3_cfg->p_cfg;
                p_ase_info->u.p_lc3_params = p_lc3_cfg->p_params;
            }
            else
            {
                // Cast provided configuration
                bap_vendor_codec_cfg_ptr_t* p_vendor_cfg = (bap_vendor_codec_cfg_ptr_t*)p_cfg;

                p_ase_info->dp_cfg.add_cfg_len = p_vendor_cfg->cfg_len;
                p_ase_info->dp_cfg.p_add_cfg = p_vendor_cfg->p_cfg;
                p_ase_info->u.p_codec_params = NULL;
            }

            p_ase_info->dp_cfg.cfg_len = codec_cfg_len;
            p_ase_info->dp_cfg.p_cfg = p_codec_cfg;
        } while (0);
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_uc_srv_configure_codec(uint8_t con_lid, uint8_t ase_lid, uint8_t ase_instance_idx, uint8_t direction,
                                    gaf_codec_id_t* p_codec_id, bap_qos_req_t* p_qos_req, uint32_t ctl_delay_us,
                                    uint8_t dp_id, void* p_cfg)
{
    // Status
    uint16_t status;

    // Check if BAP Unicast Server module has been configured
    if (p_uc_srv_env != NULL)
    {
        do
        {
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info;
            // Length of packed Codec Configuration
            uint8_t codec_cfg_len = 0;
            // Pointer to packed Codec Configuration
            uint8_t* p_codec_cfg = NULL;

            // Check provided parameters
            if ((p_codec_id == NULL)
                    || (p_qos_req == NULL)
                    || (p_cfg == NULL)
                    || (direction >= GAF_DIRECTION_MAX)
                    || (ase_instance_idx >= p_uc_srv_env->nb_ase_chars)
                    || (ase_lid >= p_uc_srv_env->nb_ases_cfg))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            // Check provided QoS Required Configuration
            status = bap_codec_check_qos_req(p_qos_req);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Check provided Codec Configuration
            status = bap_codec_check_cfg(p_codec_id, p_cfg);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Check connection local index
            status = gaf_check_con_lid(con_lid);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

            // Check if ASE is busy or not
            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY))
            {
                status = GAF_ERR_BUSY;
                break;
            }

            // Pack provided Codec parameters
            status = bap_codec_pack_cfg(p_codec_id, p_cfg, &p_codec_cfg, &codec_cfg_len);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED))
            {
                if ((p_ase_info->con_lid != con_lid)
                        || (p_ase_info->ase_instance_idx != ase_instance_idx)
                        || ((p_ase_info->ase_state != BAP_UC_ASE_STATE_CODEC_CONFIGURED)
                                && (p_ase_info->ase_state != BAP_UC_ASE_STATE_QOS_CONFIGURED)))
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                if (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)
                {
                    // Pointer to Stream information structure
                    bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];

                    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_ESTAB))
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                        break;
                    }

                    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY))
                    {
                        status = GAF_ERR_BUSY;
                        break;
                    }

                    // Unbind the ASE from the Stream it belongs to
                    bap_uc_srv_ase_unbind(p_ase_info);
                }

                // Free memory allocated for the ASE
                bap_uc_srv_free_ase(p_ase_info, BAP_UC_ASE_STATE_CODEC_CONFIGURED);
            }
            else
            {
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED, 1);
                p_ase_info->con_lid = con_lid;
                p_ase_info->ase_instance_idx = ase_instance_idx;
            }

            // Keep provided parameters
            p_ase_info->direction = direction;
            p_ase_info->ase_state = BAP_UC_ASE_STATE_CODEC_CONFIGURED;
            p_ase_info->dp_cfg.ctl_delay_us = ctl_delay_us;
            p_ase_info->dp_cfg.dp_id = dp_id;
            memcpy(&p_ase_info->qos_req, p_qos_req, sizeof(bap_qos_req_t));
            memcpy(&p_ase_info->dp_cfg.codec_id, p_codec_id, sizeof(gaf_codec_id_t));

            if (bap_codec_is_lc3(p_codec_id))
            {
                // Cast provided configuration
                bap_lc3_cfg_ptr_t* p_lc3_cfg = (bap_lc3_cfg_ptr_t*)p_cfg;

                p_ase_info->dp_cfg.add_cfg_len = p_lc3_cfg->cfg_len;
                p_ase_info->dp_cfg.p_add_cfg = p_lc3_cfg->p_cfg;
                p_ase_info->u.p_lc3_params = p_lc3_cfg->p_params;
            }
            else
            {
                // Cast provided configuration
                bap_vendor_codec_cfg_ptr_t* p_vendor_cfg = (bap_vendor_codec_cfg_ptr_t*)p_cfg;

                p_ase_info->dp_cfg.add_cfg_len = p_vendor_cfg->cfg_len;
                p_ase_info->dp_cfg.p_add_cfg = p_vendor_cfg->p_cfg;
                p_ase_info->u.p_codec_params = NULL;
            }

            p_ase_info->dp_cfg.cfg_len = codec_cfg_len;
            p_ase_info->dp_cfg.p_cfg = p_codec_cfg;

            // Send a notification for the ASE
            bap_uc_srv_send_ntf_ase(p_ase_info);
        } while (0);
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_uc_srv_update_metadata(uint8_t ase_lid, bap_metadata_cfg_t* p_metadata)
{
    // Status
    uint16_t status;

    // Check if BAP Unicast Server module has been configured
    if (p_uc_srv_env != NULL)
    {
        do
        {
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info;

            // Check provided parameters
            if (ase_lid >= p_uc_srv_env->nb_ases_cfg
                    || (p_metadata == NULL))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            // Check provided Metadata
            status = bap_codec_check_cfg_metadata(p_metadata);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Get indicated ASE information structure
            p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

            // Check ASE state
            if (!GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED)
                    || GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM)
                    || ((p_ase_info->ase_state != BAP_UC_ASE_STATE_ENABLING)
                            && (p_ase_info->ase_state != BAP_UC_ASE_STATE_STREAMING)))
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Free memory allocated for the ASE
            bap_uc_srv_free_ase(p_ase_info, p_ase_info->ase_state);

            // Keep the provided Metadata structure
            p_ase_info->p_metadata = p_metadata;

            // Send notification
            bap_uc_srv_send_ntf_ase(p_ase_info);
        } while (0);
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_uc_srv_disable(uint8_t ase_lid)
{
    // Status
    uint16_t status;

    // Check if BAP Unicast Server module has been configured
    if (p_uc_srv_env != NULL)
    {
        do
        {
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info;
            // Current ASE state
            uint8_t ase_state;

            // Check provided parameters
            if (ase_lid >= p_uc_srv_env->nb_ases_cfg)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];
            ase_state = p_ase_info->ase_state;

            // Check ASE state
            if (!GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED)
                    || GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM)
                    || ((ase_state != BAP_UC_ASE_STATE_ENABLING)
                            && (ase_state != BAP_UC_ASE_STATE_STREAMING)))
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Update ASE state
            p_ase_info->ase_state = BAP_UC_ASE_STATE_DISABLING;

            // Send notification
            status = bap_uc_srv_send_ntf_ase(p_ase_info);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Start Disable procedure
                p_ase_info->proc_type = BAP_UC_SRV_PROC_TYPE_DISABLE;
                p_ase_info->proc_state = BAP_UC_SRV_ASE_DISABLE_WAIT_SENT_DISABLING;
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY, 1);
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL, 1);
            }
            else
            {
                // Go back to previous state
                p_ase_info->ase_state = ase_state;
            }
        } while (0);
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_uc_srv_release(uint8_t ase_lid, bool idle)
{
    // Status
    uint16_t status;

    // Check if BAP Unicast Server module has been configured
    if (p_uc_srv_env != NULL)
    {
        do
        {
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info;
            // Pointer to Stream information structure
            bap_uc_srv_stream_t* p_stream_info = NULL;
            // Current ASE state
            uint8_t ase_state;

            // Check provided parameters
            if (ase_lid >= p_uc_srv_env->nb_ases_cfg)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

            // Check ASE state
            if (!GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED)
                    || GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM))
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Check if ASE is busy or not
            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY))
            {
                status = GAF_ERR_BUSY;
                break;
            }

            if ((p_ase_info->ase_state == BAP_UC_ASE_STATE_ENABLING)
                    || (p_ase_info->ase_state == BAP_UC_ASE_STATE_STREAMING))
            {
                // ASE local index for other ASE in the stream
                uint8_t ase_lid_oth;

                p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];

                if (p_ase_info->direction == GAF_DIRECTION_SINK)
                {
                    ase_lid_oth = p_stream_info->ase_lid[GAF_DIRECTION_SRC];
                }
                else
                {
                    ase_lid_oth = p_stream_info->ase_lid[GAF_DIRECTION_SINK];
                }

                if (ase_lid_oth != GAF_INVALID_LID)
                {
                    // Should disable before release
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }
            }

            // Update ASE state
            ase_state = p_ase_info->ase_state;
            p_ase_info->ase_state = BAP_UC_ASE_STATE_RELEASING;

            // Continue Release procedure for the ASE
            status = bap_uc_srv_send_ntf_ase(p_ase_info);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Free memory allocated for the ASE
                bap_uc_srv_free_ase(p_ase_info, (idle) ? BAP_UC_ASE_STATE_IDLE : BAP_UC_ASE_STATE_CODEC_CONFIGURED);

                // Start Release procedure
                p_ase_info->proc_type = BAP_UC_SRV_PROC_TYPE_RELEASE;
                p_ase_info->proc_state = BAP_UC_SRV_ASE_RELEASE_WAIT_SENT_RELEASING;
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY, 1);
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_LOCAL, 1);
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_RELEASE_IDLE, idle);

                p_stream_info->proc_type = BAP_UC_SRV_PROC_TYPE_RELEASE;
                p_stream_info->proc_state = BAP_UC_SRV_STREAM_RELEASE_WAIT_IAP_ACCESS;
                SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY, 1);
            }
            else
            {
                // Go back to previous state
                p_ase_info->ase_state = ase_state;
            }
        } while (0);
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_uc_srv_get_quality(uint8_t ase_lid)
{
    // Status
    uint16_t status;

    if (p_uc_srv_env != NULL)
    {
        // Check provided parameter
        if (ase_lid < p_uc_srv_env->nb_ases_cfg)
        {
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED)
                    && (p_ase_info->ase_state >= BAP_UC_ASE_STATE_QOS_CONFIGURED))
            {
                // Pointer to Stream information
                bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];

                // Check if Stream is established and not busy
                if (!GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY)
                        && !GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY))
                {
                    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_ESTAB))
                    {
                        // Initialize procedure
                        p_stream_info->proc_type = BAP_UC_SRV_PROC_TYPE_GET_QUALITY;
                        p_stream_info->proc_state = BAP_UC_SRV_STREAM_GET_QUALITY_WAIT_IAP;
                        p_stream_info->cmd_ase_lid = ase_lid;
                        SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY, 1);

                        // Insert the Stream information structure in the IAP queue
                        co_list_push_back(&p_uc_srv_env->queue_iap, &p_stream_info->hdr);

                        // Delay handling of IAP queue content
                        co_djob_reg(&p_uc_srv_env->djob_iap);

                        // No error detected
                        status = GAF_ERR_NO_ERROR;
                    }
                    else
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                    }
                }
                else
                {
                    status = GAF_ERR_BUSY;
                }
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
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

#if (GAF_VS)
uint16_t bap_uc_srv_vs_set_trigger(uint8_t ase_lid, uint8_t enable, uint32_t trigger_offset_us)
{
    // Status
    uint16_t status;

    if (p_uc_srv_env != NULL)
    {
        // Check provided parameter
        if (ase_lid < p_uc_srv_env->nb_ases_cfg)
        {
            // Pointer to ASE information structure
            bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];

            if (GETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED)
                    && (p_ase_info->direction == GAF_DIRECTION_SINK))
            {
                // Pointer to Stream information
                bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];

                // Check that Stream is not busy
                if (!GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY))
                {
                    // Check that Stream is established
                    if (GETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_ESTAB))
                    {
                        // Initialize procedure
                        p_stream_info->proc_type = BAP_UC_SRV_PROC_TYPE_VS_SET_TRIGGER;
                        p_stream_info->proc_state = BAP_UC_SRV_STREAM_VS_SET_TRIGGER_WAIT_IAP;
                        p_stream_info->vs_trigger_offset_us = trigger_offset_us;
                        SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY, 1);
                        SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_VS_SET_TRIGGER_ENABLE, enable);
                        p_stream_info->cmd_ase_lid = ase_lid;

                        // Insert the Stream information structure in the IAP queue
                        co_list_push_back(&p_uc_srv_env->queue_iap, &p_stream_info->hdr);

                        // Delay handling of IAP queue content
                        co_djob_reg(&p_uc_srv_env->djob_iap);

                        // No error detected
                        status = GAF_ERR_NO_ERROR;
                    }
                    else
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                    }
                }
                else
                {
                    status = GAF_ERR_BUSY;
                }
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
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}
#endif //(GAF_VS)

void bap_uc_srv_configure_codec_cfm(uint8_t rsp_code, uint8_t reason, uint8_t ase_lid, bap_qos_req_t* p_qos_req,
                                    void* p_cfg, uint32_t ctl_delay_us, uint8_t dp_id)
{
    // Check if a confirmation is expected and can be handled
    if ((p_uc_srv_env != NULL)
            && GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM))
    {
        // Get first buffer in the write queue
        co_buf_t* p_buf = (co_buf_t*)co_list_pick(&p_uc_srv_env->queue_write);
        // Pointer to Buffer Metadata structure
        bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);

        do
        {
            // Pointer to Buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Opcode
            uint8_t opcode = *(p_data + BAP_UC_CP_OPCODE_POS);
            // Pointer to Codec ID
            gaf_codec_id_t* p_codec_id;

            // Confirmation is no more expected
            SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM, 0);

            // Check that received confirmation is the correct one
            if (opcode != BAP_UC_OPCODE_CFG_CODEC)
            {
                rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                break;
            }

            p_data += p_buf_metadata->data_offset;
            p_codec_id = (gaf_codec_id_t*)(p_data + BAP_UC_CP_CODEC_ID_POS);

            // Check provided parameters
            if ((ase_lid >= p_uc_srv_env->nb_ases_cfg)
                    || (p_qos_req == NULL)
                    || (p_cfg == NULL)
                    || (bap_codec_check_qos_req(p_qos_req) != GAF_ERR_NO_ERROR)
                    || (bap_codec_check_cfg(p_codec_id, p_cfg)) != GAF_ERR_NO_ERROR)
            {
                rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                break;
            }

            if ((p_buf_metadata->ase_lid != GAF_INVALID_LID)
                    && (ase_lid != p_buf_metadata->ase_lid))
            {
                rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                break;
            }

            if (rsp_code == BAP_UC_CP_RSP_CODE_SUCCESS)
            {
                // Pointer to ASE information structure
                bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[ase_lid];
                // Length of packed Codec Configuration
                uint8_t codec_cfg_len = 0;
                // Pointer to packed Codec Configuration
                uint8_t* p_codec_cfg = NULL;

                // Pack provided Codec parameters
                if (bap_codec_pack_cfg(p_codec_id, p_cfg, &p_codec_cfg, &codec_cfg_len) != GAF_ERR_NO_ERROR)
                {
                    rsp_code = BAP_UC_CP_RSP_CODE_INSUFFICIENT_RESOURCES;
                    break;
                }

                // Free memory allocated for the ASE
                bap_uc_srv_free_ase(p_ase_info, BAP_UC_ASE_STATE_IDLE);

                // Keep provided parameters
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_USED, 1);
                p_ase_info->dp_cfg.ctl_delay_us = ctl_delay_us;
                p_ase_info->dp_cfg.dp_id = dp_id;
                p_ase_info->direction = *(p_data + BAP_UC_CP_CODEC_DIRECTION_POS) - 1;
                p_ase_info->con_lid = p_buf_metadata->con_lid;
                p_ase_info->ase_instance_idx = p_buf_metadata->ase_instance_idx;
                memcpy(&p_ase_info->qos_req, p_qos_req, sizeof(bap_qos_req_t));
                memcpy(&p_ase_info->dp_cfg.codec_id, p_codec_id, sizeof(gaf_codec_id_t));
                p_ase_info->ase_state = BAP_UC_ASE_STATE_CODEC_CONFIGURED;

                if (bap_codec_is_lc3(p_codec_id))
                {
                    // Cast provided configuration
                    bap_lc3_cfg_ptr_t* p_lc3_cfg = (bap_lc3_cfg_ptr_t*)p_cfg;

                    p_ase_info->dp_cfg.add_cfg_len = p_lc3_cfg->cfg_len;
                    p_ase_info->dp_cfg.p_add_cfg = p_lc3_cfg->p_cfg;
                    p_ase_info->u.p_lc3_params = p_lc3_cfg->p_params;
                }
                else
                {
                    // Cast provided configuration
                    bap_vendor_codec_cfg_ptr_t* p_vendor_cfg = (bap_vendor_codec_cfg_ptr_t*)p_cfg;

                    p_ase_info->dp_cfg.add_cfg_len = p_vendor_cfg->cfg_len;
                    p_ase_info->dp_cfg.p_add_cfg = p_vendor_cfg->p_cfg;
                    p_ase_info->u.p_codec_params = NULL;
                }

                p_ase_info->dp_cfg.cfg_len = codec_cfg_len;
                p_ase_info->dp_cfg.p_cfg = p_codec_cfg;

                // Add the ASE in the ASE queue
                co_list_push_back(&p_uc_srv_env->queue_ase, &p_ase_info->hdr);
            }
        } while (0);

        // Update buffer for ASE Control Point notification
        bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, p_buf_metadata->ase_instance_idx, rsp_code, reason);

        // Delay processing of buffer
        co_djob_reg(&p_uc_srv_env->djob_write);
    }
    else
    {
        ASSERT_WARN(0, 0, 0);
    }
}

void bap_uc_srv_enable_cfm(uint8_t rsp_code, uint8_t reason, bap_metadata_cfg_t* p_metadata)
{
    // Check if a confirmation is expected and can be handled
    if ((p_uc_srv_env != NULL)
            && GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM))
    {
        // Get first buffer in the write queue
        co_buf_t* p_buf = (co_buf_t*)co_list_pick(&p_uc_srv_env->queue_write);
        // Pointer to Buffer Metadata structure
        bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);
        // Pointer to ASE information structure
        bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[p_buf_metadata->ase_lid];

        do
        {
            // Pointer to Buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Opcode
            uint8_t opcode = *(p_data + BAP_UC_CP_OPCODE_POS);

            // Confirmation is no more expected
            SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM, 0);

            // Check that received confirmation is the correct one
            if (opcode != BAP_UC_OPCODE_ENABLE)
            {
                rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                break;
            }

            if (rsp_code == BAP_UC_CP_RSP_CODE_SUCCESS)
            {
                // Pointer to Stream information structure
                bap_uc_srv_stream_t* p_stream_info = &p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];

                // Check that provided Metadata is valid
                if (bap_codec_check_cfg_metadata(p_metadata) != GAF_ERR_NO_ERROR)
                {
                    rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                    break;
                }

                // Keep provided parameters
                p_ase_info->p_metadata = p_metadata;

                // Start Enable procedure
                p_ase_info->ase_state = BAP_UC_ASE_STATE_ENABLING;
                p_ase_info->proc_type = BAP_UC_SRV_PROC_TYPE_ENABLE;
                p_ase_info->proc_state = BAP_UC_SRV_ASE_ENABLE_WAIT_SENT_ENABLING;
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY, 1);
                p_stream_info->proc_type = BAP_UC_SRV_PROC_TYPE_ENABLE;
                SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY, 1);

                // Add the ASE in the ASE queue
                co_list_push_back(&p_uc_srv_env->queue_ase, &p_ase_info->hdr);
            }
        } while (0);

        // Update buffer for ASE Control Point notification
        bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, p_ase_info->ase_instance_idx, rsp_code, reason);

        // Delay processing of write buffer
        co_djob_reg(&p_uc_srv_env->djob_write);
    }
    else
    {
        ASSERT_WARN(0, 0, 0);
    }
}

void bap_uc_srv_update_metadata_cfm(uint8_t rsp_code, uint8_t reason, bap_metadata_cfg_t* p_metadata)
{
    // Check if a confirmation is expected and can be handled
    if ((p_uc_srv_env != NULL)
            && GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM))
    {
        // Get first buffer in the write queue
        co_buf_t* p_buf = (co_buf_t*)co_list_pick(&p_uc_srv_env->queue_write);
        // Pointer to Buffer Metadata structure
        bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);
        // Pointer to ASE information structure
        bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[p_buf_metadata->ase_lid];

        do
        {
            // Pointer to Buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Opcode
            uint8_t opcode = *(p_data + BAP_UC_CP_OPCODE_POS);

            // Confirmation is no more expected
            SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM, 0);

            // Check that received confirmation is the correct one
            if (opcode != BAP_UC_OPCODE_UPDATE_METADATA)
            {
                rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                break;
            }

            if (rsp_code == BAP_UC_CP_RSP_CODE_SUCCESS)
            {
                // Check that provided Metadata is valid
                if (bap_codec_check_cfg_metadata(p_metadata) != GAF_ERR_NO_ERROR)
                {
                    rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                    break;
                }

                // Free memory allocated for the ASE
                bap_uc_srv_free_ase(p_ase_info, p_ase_info->ase_state);

                // Keep provided parameters
                p_ase_info->p_metadata = p_metadata;

                // Add the ASE in the ASE queue
                co_list_push_back(&p_uc_srv_env->queue_ase, &p_ase_info->hdr);
            }
        } while (0);

        // Update buffer for ASE Control Point notification
        bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, p_ase_info->ase_instance_idx, rsp_code, reason);

        // Delay processing of write buffer
        co_djob_reg(&p_uc_srv_env->djob_write);
    }
    else
    {
        ASSERT_WARN(0, 0, 0);
    }
}

void bap_uc_srv_release_cfm(uint8_t rsp_code, uint8_t reason, bool idle)
{
    // Check if a confirmation is expected and can be handled
    if ((p_uc_srv_env != NULL)
            && GETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM))
    {
        // Get first buffer in the write queue
        co_buf_t* p_buf = (co_buf_t*)co_list_pick(&p_uc_srv_env->queue_write);
        // Pointer to Buffer Metadata structure
        bap_uc_srv_buf_metadata_wr_t* p_buf_metadata = (bap_uc_srv_buf_metadata_wr_t*)co_buf_metadata(p_buf);
        // Pointer to ASE information structure
        bap_uc_srv_ase_t* p_ase_info = &p_uc_srv_env->p_ase_info[p_buf_metadata->ase_lid];

        do
        {
            // Pointer to Buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Opcode
            uint8_t opcode = *(p_data + BAP_UC_CP_OPCODE_POS);

            // Confirmation is no more expected
            SETB(p_uc_srv_env->status_bf, BAP_UC_SRV_STATUS_WAIT_CFM, 0);

            // Check that received confirmation is the correct one
            if (opcode != BAP_UC_OPCODE_RELEASE)
            {
                rsp_code = BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR;
                break;
            }

            if (rsp_code == BAP_UC_CP_RSP_CODE_SUCCESS)
            {
                // Pointer to Stream information structure
                bap_uc_srv_stream_t* p_stream_info
                                    = (bap_uc_srv_stream_t*)&p_uc_srv_env->p_stream_info[p_ase_info->stream_lid];

                // Stop current procedure by reporting an error
                bap_uc_srv_ase_proc_continue(p_ase_info, GAF_ERR_INTERNAL_ERROR, 0);

                // Free memory allocated for the ASE
                bap_uc_srv_free_ase(p_ase_info, (idle) ? BAP_UC_ASE_STATE_IDLE : BAP_UC_ASE_STATE_CODEC_CONFIGURED);

                // Start Release procedure
                p_ase_info->ase_state = BAP_UC_ASE_STATE_RELEASING;
                p_ase_info->proc_type = BAP_UC_SRV_PROC_TYPE_RELEASE;
                p_ase_info->proc_state = BAP_UC_SRV_ASE_RELEASE_WAIT_SENT_RELEASING;
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_RELEASE_IDLE, idle);
                SETB(p_ase_info->status_bf, BAP_UC_SRV_ASE_STATUS_BUSY, 1);
                p_stream_info->proc_type = BAP_UC_SRV_PROC_TYPE_RELEASE;
                p_stream_info->proc_state = BAP_UC_SRV_STREAM_RELEASE_WAIT_CIS_DISC_CLIENT;
                SETB(p_stream_info->status_bf, BAP_UC_SRV_STREAM_STATUS_BUSY, 1);

                if (idle)
                {
                    p_ase_info->u.p_codec_params = NULL;
                    p_ase_info->dp_cfg.p_cfg = NULL;
                    p_ase_info->dp_cfg.p_add_cfg = NULL;
                }
                p_ase_info->p_metadata = NULL;

                // Add the ASE in the ASE queue
                co_list_push_back(&p_uc_srv_env->queue_ase, &p_ase_info->hdr);
            }
        } while (0);

        // Update buffer for ASE Control Point notification
        bap_uc_srv_cp_ntf_update(p_buf_metadata->ase_parsed_idx, p_ase_info->ase_instance_idx, rsp_code, reason);

        // Delay processing of write buffer
        co_djob_reg(&p_uc_srv_env->djob_write);
    }
    else
    {
        ASSERT_WARN(0, 0, 0);
    }
}

#endif //(GAF_BAP_UC_SRV)

/// @} BAP_UC_SRV
