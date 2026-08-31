/**
 ****************************************************************************************
 *
 * @file bap_uc_cli.c
 *
 * @brief Basic Audio Profile - Unicast Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_UC_CLI Basic Audio Profile - Unicast Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_uc_cli.h"             // BAP Unicast Client Definitions

#if (GAF_BAP_UC_CLI)

#include "bap_uc_ascs_int.h"        // Audio Stream Control Service Definitions
#include "gaf_int.h"                // Generic Audio Framework Internal Definitions
#include "co_time.h"                // Timer Definitions
#include "co_djob.h"                // Delayed Job Definitions
#include "iap.h"                    // Isochronous Access Profile Definitions
#include "../codec/bap_codec.h"     // BAP Codec Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Timeout timer duration in milliseconds (1s)
#define BAP_UC_CLI_TIMEOUT_TMR_DUR_MS     (1000)
/// Maximum number of ASEs for which ASE Control Point characteristic can be written
#define BAP_UC_CLI_WR_CP_NB_ASES_MAX      (GAF_DIRECTION_MAX)

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// States for a connection
enum bap_uc_cli_con_state
{
    /// Discovering
    BAP_UC_CLI_CON_STATE_DISCOVERING = 0,
    /// Ready
    BAP_UC_CLI_CON_STATE_READY,
};

/// Discovery state values
enum bap_uc_cli_disc_state
{
    /// Discovering service
    BAP_UC_CLI_DISC_STATE_SVC = 0,
    /// Read characteristic values
    BAP_UC_CLI_DISC_STATE_READ,
    /// Enable sending of notifications
    BAP_UC_CLI_DISC_STATE_CFG,
};

/// Status bit field meaning for a Group
enum bap_uc_cli_grp_status_bf
{
    /// Indicate if Group is used or not
    BAP_UC_CLI_GRP_STATUS_USED_POS = 0,
    BAP_UC_CLI_GRP_STATUS_USED_BIT = CO_BIT(BAP_UC_CLI_GRP_STATUS_USED_POS),

    /// Indicate if Group is busy or not
    BAP_UC_CLI_GRP_STATUS_BUSY_POS = 1,
    BAP_UC_CLI_GRP_STATUS_BUSY_BIT = CO_BIT(BAP_UC_CLI_GRP_STATUS_BUSY_POS),

    /// Procedure type
    BAP_UC_CLI_GRP_STATUS_PROC_TYPE_LSB = 2,
    BAP_UC_CLI_GRP_STATUS_PROC_TYPE_MASK = 0x3C,

    /// Procedure state
    BAP_UC_CLI_GRP_STATUS_PROC_STATE_LSB = 6,
    BAP_UC_CLI_GRP_STATUS_PROC_STATE_MASK = 0xC0,
};

/// Status bit field meaning for a Stream
enum bap_uc_cli_stream_status_bf
{
    /// Indicate if Stream is used or not
    BAP_UC_CLI_STREAM_STATUS_USED_POS = 0,
    BAP_UC_CLI_STREAM_STATUS_USED_BIT = CO_BIT(BAP_UC_CLI_STREAM_STATUS_USED_POS),

    /// Indicate if Stream is busy or not
    BAP_UC_CLI_STREAM_STATUS_BUSY_POS = 1,
    BAP_UC_CLI_STREAM_STATUS_BUSY_BIT = CO_BIT(BAP_UC_CLI_STREAM_STATUS_BUSY_POS),

    /// Indicate if CIS is established or not
    BAP_UC_CLI_STREAM_STATUS_ESTAB_POS = 2,
    BAP_UC_CLI_STREAM_STATUS_ESTAB_BIT = CO_BIT(BAP_UC_CLI_STREAM_STATUS_ESTAB_POS),

    /// Indicate if CIS disconnection is expected
    BAP_UC_CLI_STREAM_STATUS_DISC_EXPECTED_POS = 3,
    BAP_UC_CLI_STREAM_STATUS_DISC_EXPECTED_BIT = CO_BIT(BAP_UC_CLI_STREAM_STATUS_DISC_EXPECTED_POS),

    /// Indicate if trigger must be enabled for BAP_UC_CLI_VS_SET_TRIGGER command
    BAP_UC_CLI_STREAM_STATUS_VS_SET_TRIGGER_ENABLE_POS = 4,
    BAP_UC_CLI_STREAM_STATUS_VS_SET_TRIGGER_ENABLE_BIT = CO_BIT(BAP_UC_CLI_STREAM_STATUS_VS_SET_TRIGGER_ENABLE_POS),
};

/// Status bit field for an ASE
enum bap_uc_cli_ase_status_bf
{
    /// Indicate if ASE is used or not
    BAP_UC_CLI_ASE_STATUS_USED_POS = 0,
    BAP_UC_CLI_ASE_STATUS_USED_BIT = CO_BIT(BAP_UC_CLI_ASE_STATUS_USED_POS),

    /// Indicate if ASE is busy or not
    BAP_UC_CLI_ASE_STATUS_BUSY_POS = 1,
    BAP_UC_CLI_ASE_STATUS_BUSY_BIT = CO_BIT(BAP_UC_CLI_ASE_STATUS_BUSY_POS),

    /// Indicate if data path has been setup or not
    BAP_UC_CLI_ASE_STATUS_DP_SETUP_POS = 2,
    BAP_UC_CLI_ASE_STATUS_DP_SETUP_BIT = CO_BIT(BAP_UC_CLI_ASE_STATUS_DP_SETUP_POS),

    /// Indicate that ASE Control Point characteristic is being written for this ASE
    BAP_UC_CLI_ASE_STATUS_WR_CP_POS = 3,
    BAP_UC_CLI_ASE_STATUS_WR_CP_BIT = CO_BIT(BAP_UC_CLI_ASE_STATUS_WR_CP_POS),

    /// Indicate that start of Configure QoS procedure has been requested
    BAP_UC_CLI_ASE_STATUS_START_QOS_POS = 4,
    BAP_UC_CLI_ASE_STATUS_START_QOS_BIT = CO_BIT(BAP_UC_CLI_ASE_STATUS_START_QOS_POS),

    /// Indicate if Disable or Release procedure has been started locally
    BAP_UC_CLI_ASE_STATUS_LOCAL_POS = 5,
    BAP_UC_CLI_ASE_STATUS_LOCAL_BIT = CO_BIT(BAP_UC_CLI_ASE_STATUS_LOCAL_POS),
};

/// Connection status bit field meaning
enum bap_uc_cli_con_status_bf
{
    /// State
    BAP_UC_CLI_CON_STATUS_STATE_LSB = 0,
    BAP_UC_CLI_CON_STATUS_STATE_MASK = 0x01,

    /// Discovery State
    BAP_UC_CLI_CON_STATUS_DISC_STATE_LSB = 1,
    BAP_UC_CLI_CON_STATUS_DISC_STATE_MASK = 0x06,

    /// Indicate if ASE Control Point characteristic is being written
    BAP_UC_CLI_CON_STATUS_WR_CP_POS = 6,
    BAP_UC_CLI_CON_STATUS_WR_CP_BIT = CO_BIT(BAP_UC_CLI_CON_STATUS_WR_CP_POS),

    /// Indicate if an error has been detected in a read value
    BAP_UC_CLI_CON_STATUS_ERROR_POS = 7,
    BAP_UC_CLI_CON_STATUS_ERROR_BIT = CO_BIT(BAP_UC_CLI_CON_STATUS_ERROR_POS),
};

/// General status bit field meaning
enum bap_uc_cli_status_bf
{
    /// Indicate if IAP is busy or not
    BAP_UC_CLI_STATUS_IAP_BUSY_POS = 0,
    BAP_UC_CLI_STATUS_IAP_BUSY_BIT = CO_BIT(BAP_UC_CLI_STATUS_IAP_BUSY_POS),
};

/// GATT dummy parameter bit field meaning
enum bap_uc_cli_gatt_dummy_bf
{
    /// Characteristic type
    BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE_LSB = 0,
    BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE_MASK = 0x00FF,

    /// Command type
    BAP_UC_CLI_GATT_DUMMY_CMD_TYPE_LSB = 8,
    BAP_UC_CLI_GATT_DUMMY_CMD_TYPE_MASK = 0x0F00,

    /// Indicate if read has been requested after a timeout
    BAP_UC_CLI_GATT_DUMMY_READ_TIMEOUT_POS = 14,
    BAP_UC_CLI_GATT_DUMMY_READ_TIMEOUT_BIT = CO_BIT(BAP_UC_CLI_GATT_DUMMY_READ_TIMEOUT_POS),

    /// Indicate if read has been requested by upper layers and if a complete event must be sent
    BAP_UC_CLI_GATT_DUMMY_READ_LOCAL_POS = 15,
    BAP_UC_CLI_GATT_DUMMY_READ_LOCAL_BIT = CO_BIT(BAP_UC_CLI_GATT_DUMMY_READ_LOCAL_POS),
};

/// States for Configure Codec procedure for an ASE
enum bap_uc_cli_ase_configure_codec_state
{
    /// Wait for write of ASE Control Point characteristic
    BAP_UC_CLI_ASE_CONFIGURE_CODEC_WAIT_WR_CP = 0,
    /// Wait for reception of Codec Configured state for the ASE
    BAP_UC_CLI_ASE_CONFIGURE_CODEC_WAIT_CODEC_CONFIGURED,
    /// Wait for reception of complete event for read after timeout
    BAP_UC_CLI_ASE_CONFIGURE_CODEC_WAIT_READ_CMP_EVT,
};

/// States for Configure QoS procedure for an ASE
enum bap_uc_cli_ase_configure_qos_state
{
    /// Wait for CIS added
    BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_CIS_ADDED = 0,
    /// Wait for write of ASE Control Point characteristic
    BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_WR_CP,
    /// Wait for reception of QoS Configured state for the ASE
    BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_QOS_CONFIGURED,
};

/// States for Configure QoS procedure for an ASE
enum bap_uc_cli_stream_configure_qos_state
{
    /// Wait for IAP access
    BAP_UC_CLI_STREAM_CONFIGURE_QOS_WAIT_IAP = 0,
    /// Wait for end of add CIS operation (IAP)
    BAP_UC_CLI_STREAM_CONFIGURE_QOS_WAIT_ADD_CIS,
};

/// States for Enable procedure for an ASE
enum bap_uc_cli_ase_enable_state
{
    /// Wait for write of ASE Control Point characteristic (Enable)
    BAP_UC_CLI_ASE_ENABLE_WAIT_WR_CP_ENABLE = 0,
    /// Wait for reception of ASE state set to Enabling
    BAP_UC_CLI_ASE_ENABLE_WAIT_ENABLING,
    /// Wait for end of data path setup
    BAP_UC_CLI_ASE_ENABLE_WAIT_DP_SETUP,
    /// Wait for end of CIS establishment
    BAP_UC_CLI_ASE_ENABLE_WAIT_CIS_ESTAB,
    /// Wait for reception of ASE state set to Streaming
    BAP_UC_CLI_ASE_ENABLE_WAIT_STREAMING,
    /// Wait for write of ASE Control Point characteristic (Receiver Start Ready)
    BAP_UC_CLI_ASE_ENABLE_WAIT_WR_CP_RX_READY,
};

/// States for Enable procedure for a stream
enum bap_uc_cli_stream_enable_state
{
    /// Wait for IAP access for CIS establishment
    BAP_UC_CLI_STREAM_ENABLE_WAIT_IAP_ACCESS = 0,
    /// Wait for end of CIS establishment
    BAP_UC_CLI_STREAM_ENABLE_WAIT_CIS_ESTAB,
};

/// States for Update Metadata procedure for an ASE
enum bap_uc_cli_ase_update_metadata_state
{
    /// Wait for write of ASE Control Point characteristic
    BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_WR_CP = 0,
    /// Wait for reception of ASE state set to Enabling
    BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_ENABLING,
    /// Wait for reception of ASE state set to Streaming)
    BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_STREAMING,
};

/// States for Disable procedure for an ASE
enum bap_uc_cli_ase_disable_state
{
    /// Wait for write of ASE Control Point characteristic (Disable)
    BAP_UC_CLI_ASE_DISABLE_WAIT_WR_CP_DISABLE = 0,
    /// Wait for reception of ASE state set to Disabling
    BAP_UC_CLI_ASE_DISABLE_WAIT_DISABLING,
    /// Wait for end of data path remove
    BAP_UC_CLI_ASE_DISABLE_WAIT_DP_REMOVE,
    /// Wait for reception of ASE state set to QoS Configured
    BAP_UC_CLI_ASE_DISABLE_WAIT_QOS_CONFIGURED,
    /// Wait for write of ASE Control Point characteristic (Receiver Stop Ready)
    BAP_UC_CLI_ASE_DISABLE_WAIT_WR_CP_RX_READY,
    /// Wait for end of CIS disconnection
    BAP_UC_CLI_ASE_DISABLE_WAIT_CIS_DISC,
    /// Finished
    BAP_UC_CLI_ASE_DISABLE_FINISHED,
};

/// States for Disable procedure for a stream
enum bap_uc_cli_stream_disable_state
{
    /// Wait for IAP access for CIS disconnection
    BAP_UC_CLI_STREAM_DISABLE_WAIT_IAP_ACCESS = 0,
    /// Wait for end of CIS disconnection
    BAP_UC_CLI_STREAM_DISABLE_WAIT_CIS_DISC,
};

/// States for Release procedure for an ASE
enum bap_uc_cli_ase_release_state
{
    /// Wait for write of ASE Control Point characteristic
    BAP_UC_CLI_ASE_RELEASE_WAIT_WR_CP = 0,
    /// Wait for reception of ASE state set to Releasing
    BAP_UC_CLI_ASE_RELEASE_WAIT_RELEASING,
    /// Wait for end of data path remove
    BAP_UC_CLI_ASE_RELEASE_WAIT_DP_REMOVE,
    /// Wait for end of CIS disconnection
    BAP_UC_CLI_ASE_RELEASE_WAIT_CIS_DISC,
    /// Wait for reception of ASE state set to Idle or Codec Configured
    BAP_UC_CLI_ASE_RELEASE_WAIT_RELEASED,
};

/// States for Release procedure for a stream
enum bap_uc_cli_stream_release_state
{
    /// Wait for IAP access for CIS disconnection
    BAP_UC_CLI_STREAM_RELEASE_WAIT_IAP_ACCESS = 0,
    /// Wait for end of CIS disconnection
    BAP_UC_CLI_STREAM_RELEASE_WAIT_CIS_DISC,
};

/// States for Get Quality procedure for a Stream
enum bap_uc_cli_stream_get_quality_state
{
    /// Wait for IAP access
    BAP_UC_CLI_STREAM_GET_QUALITY_WAIT_IAP = 0,
    /// Wait for end of Get Quality IAP procedure
    BAP_UC_CLI_STREAM_GET_QUALITY_WAIT_QUALITY,
};

/// States for Set Trigger procedure for a Stream
enum bap_uc_cli_stream_vs_set_trigger_state
{
    /// Wait for IAP access
    BAP_UC_CLI_STREAM_VS_SET_TRIGGER_WAIT_IAP = 0,
    /// Wait for end of VS Set Trigger IAP procedure
    BAP_UC_CLI_STREAM_VS_SET_TRIGGER_WAIT_END,
};

/// States for Remove procedure for a Group
enum bap_uc_cli_grp_remove_state
{
    /// Wait for IAP access
    BAP_UC_CLI_GRP_REMOVE_WAIT_IAP = 0,
    /// Wait for end of IAP remove procedure
    BAP_UC_CLI_GRP_REMOVE_WAIT_REMOVE,
};

/// Procedure type values for ASEs and Streams
enum bap_uc_cli_proc_type
{
    /// No procedure
    BAP_UC_CLI_PROC_TYPE_NONE = 0,

    /// Configure Codec
    BAP_UC_CLI_PROC_TYPE_CONFIGURE_CODEC,
    /// Configure QoS
    BAP_UC_CLI_PROC_TYPE_CONFIGURE_QOS,
    /// Enable
    BAP_UC_CLI_PROC_TYPE_ENABLE,
    /// Update Metadata
    BAP_UC_CLI_PROC_TYPE_UPDATE_METADATA,
    /// Disable
    BAP_UC_CLI_PROC_TYPE_DISABLE,
    /// Release
    BAP_UC_CLI_PROC_TYPE_RELEASE,
    /// Get quality
    BAP_UC_CLI_PROC_TYPE_GET_QUALITY,
    /// Remove group
    BAP_UC_CLI_PROC_TYPE_REMOVE_GROUP,
    /// Set Trigger
    BAP_UC_CLI_PROC_TYPE_VS_SET_TRIGGER,

    BAP_UC_CLI_PROC_TYPE_MAX,
};

/// Events for procedures
enum bap_uc_cli_evt
{
    /// No event
    BAP_UC_CLI_EVT_NONE = 0,
    /// Write for ASE Control Point characteristic ready
    BAP_UC_CLI_EVT_WR_READY,
    /// Access to IAP ready
    BAP_UC_CLI_EVT_IAP_ACCESS,
    /// ASE state received
    BAP_UC_CLI_EVT_RX_STATE,
    /// Timeout raised
    BAP_UC_CLI_EVT_TIMEOUT,
    /// Read complete event received
    BAP_UC_CLI_EVT_READ_CMP_EVT,
    /// CIS added
    BAP_UC_CLI_EVT_CIS_ADDED,
    /// CIS established
    BAP_UC_CLI_EVT_CIS_ESTABLISHED,
    /// CIS disconnected
    BAP_UC_CLI_EVT_CIS_DISCONNECTED,
    /// Data path setup
    BAP_UC_CLI_EVT_DP_SETUP,
    /// Data path removed
    BAP_UC_CLI_EVT_DP_REMOVED,
    /// Error received in ASE Control Point notification
    BAP_UC_CLI_EVT_CP_ERR,
    /// Group removed
    BAP_UC_CLI_EVT_GRP_REMOVED,
};

/// Configuration bit field meaning for BAP Unicast Client
enum bap_uc_cli_cfg_bf
{
    /// Indicate if used of reliable write is preferred
    BAP_UC_CLI_CFG_RELIABLE_WR_BIT = 0,
    BAP_UC_CLI_CFG_RELIABLE_WR_POS = CO_BIT(BAP_UC_CLI_CFG_RELIABLE_WR_BIT),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer metadata structure
typedef struct bap_uc_cli_buf_metadata
{
    /// Number of ASEs
    uint8_t nb_ases;
    /// ASE local index
    uint8_t ase_lid[BAP_UC_CLI_WR_CP_NB_ASES_MAX];
} bap_uc_cli_buf_metadata_t;

/// Group information structure
typedef struct bap_uc_cli_grp
{
    /// List header for IAP access queue
    co_list_hdr_t hdr;
    /// Group local index
    uint8_t grp_lid;
    /// CIG ID
    uint8_t cig_id;
    /// Number of streams in the group
    uint8_t nb_streams;
    /// IAP group local index
    uint8_t iap_group_lid;
    /// Status bit field
    uint8_t status_bf;
} bap_uc_cli_grp_t;

/// Stream information structure
typedef struct bap_uc_cli_stream
{
    /// List header for IAP access queue
    co_list_hdr_t hdr;
    #if (GAF_VS)
    int32_t vs_trigger_offset_us;
    #endif //(GAF_VS)
    /// Procedure type (@see enum bap_uc_cli_proc_type)
    uint8_t proc_type;
    /// Procedure state
    /// Meaning depends on procedure type
    uint8_t proc_state;
    /// Status bit field (@see enum bap_uc_cli_stream_status_bf)
    uint8_t status_bf;
    /// ASE local index for each direction
    uint8_t ase_lid[GAF_DIRECTION_MAX];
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
    /// ASE for which BAP_UC_CLI_GET_QUALITY or BAP_UC_CLI_VS_SET_TRIGGER command has been sent
    uint8_t cmd_ase_lid;
} bap_uc_cli_stream_t;

/// ASE information structure
typedef struct bap_uc_cli_ase
{
    /// Timeout timer
    co_time_timer_t timeout_tmr;
    /// Data Path Configuration
    iap_dp_config_t dp_cfg;
    /// Pointer to Codec Parameters structure
    union
    {
        void* p_codec_params;
        /// Pointer to LC3 Parameters structure
        bap_lc3_param_t* p_lc3_params;
    } u;
    /// QoS configuration
    bap_uc_cli_qos_cfg_t qos_cfg;
    /// Procedure type
    uint8_t proc_type;
    /// Procedure state
    /// Meaning depends on procedure type
    uint8_t proc_state;
    /// ASE state (@see enum bap_uc_ase_state)
    uint8_t ase_state;
    /// ASE ID
    uint8_t ase_id;
    /// ASE local index
    uint8_t ase_lid;
    /// Connection local index
    uint8_t con_lid;
    /// ASE instance index
    uint8_t ase_instance_idx;
    /// Direction (@see enum gaf_direction)
    uint8_t direction;
    /// Stream local index
    uint8_t stream_lid;
    /// Status bit field (@see enum bap_uc_cli_ase_status_bf)
    uint8_t status_bf;
} bap_uc_cli_ase_t;

/// Per-connection Audio Stream Control Service Client environment structure
typedef struct bap_uc_cli_con
{
    /// Pointer to Audio Stream Control Service content description structure
    bap_uc_cli_ascs_t* p_ascs_info;
    /// Buffer queue for write of ASE Control Point characteristic
    co_list_t queue_write;
    /// Delayed job for write queue management
    co_djob_t djob_write;
    #if (GAF_DBG)
    /// Characteristic busy bit field
    uint16_t char_busy_bf;
    /// Descriptor busy bit field
    uint16_t desc_busy_bf;
    #endif //(GAF_DBG)
    /// Status bit field (@see enum bap_uc_cli_con_status_bf)
    uint8_t status_bf;
    /// Connection local index
    uint8_t con_lid;
    /// Number of ASEs
    uint8_t nb_ases;
    /// Procedure type
    uint8_t proc_type;
    /// Characteristic type (for discovery)
    uint8_t char_type;
} bap_uc_cli_con_t;

/// Audio Stream Control Service Client environment structure
typedef struct bap_uc_cli_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const bap_uc_cli_cb_t* p_cb;
    /// Delayed job for procedure
    co_djob_t djob_proc;
    /// Delayed job for IAP queue management
    co_djob_t djob_iap;
    /// Pointer to buffer being prepared in order to write ASE Control Point characteristic
    co_buf_t* p_buf_cp;
    /// Queue for IAP accesses (list of @see bap_uc_cli_stream_t or @see bap_uc_cli_grp_t elements)
    co_list_t queue_iap;
    /// Queue of IAP operations
    /// Pointers to Connection environment structures
    bap_uc_cli_con_t* p_con_info[BLE_CONNECTION_MAX];
    /// Pointer to Stream information structures (nb_ases_cfg elements)
    bap_uc_cli_stream_t* p_stream_info;
    /// Pointer to Group information structures (nb_ases_cfg elements)
    bap_uc_cli_grp_t* p_grp_info;
    /// Pointer to ASE information structures (nb_ases_cfg elements)
    bap_uc_cli_ase_t* p_ase_info;
    /// Status (@see enum bap_uc_cli_status_bf)
    uint8_t status_bf;
    /// GATT User local index
    uint8_t user_lid;
    /// Number of ASE configurations that can be maintained
    uint8_t nb_ases_cfg;
    /// Interface local index for communication with IAP
    uint8_t iap_intf_lid;
    /// Configuration bit field (@see enum bap_uc_cli_cfg_bf)
    uint8_t cfg_bf;
    /// Procedure type
    uint8_t proc_type;
} bap_uc_cli_env_t;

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

/// Audio Stream Control Service Client environment
__STATIC bap_uc_cli_env_t* p_uc_cli_env;

/// State machine used to retrieve Audio Stream Control Service characteristics information
__STATIC const prf_char_def_t bap_uc_cli_ascs_char[BAP_UC_CHAR_TYPE_ASE] =
{
    /// ASE Control Point characteristic
    [BAP_UC_CHAR_TYPE_CP] = {GATT_CHAR_ASE_CP, ATT_REQ(PRES, MAND), PROP(WR) | PROP(WC) | PROP(N)},
};

/// State machine used to retrieve Audio Stream Control Service descriptors information
__STATIC const prf_desc_def_t bap_uc_cli_ascs_desc[BAP_UC_DESC_TYPE_CCC_ASE] =
{
    /// Client Characteristic Configuration descriptor for ASE Control Point characteristic
    [BAP_UC_DESC_TYPE_CCC_CP] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), BAP_UC_CHAR_TYPE_CP},
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void bap_uc_cli_disconnect(uint8_t con_lid);

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Seek for an ASE characteristic instance with a given ASE ID.
 * If the found instance is bound with a local ASE information structure, return this structure
 *
 * @param[in] p_con_info            Pointer to Connection information structure
 * @param[in] ase_id                ASE ID
 * @param[in] p_ase_instance_idx    Pointer at which index of found ASE characteristic instance will be returned
 * @param[in] pp_ase_info           Pointer at which pointer to found ASE information structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_ase_seek_id(bap_uc_cli_con_t* p_con_info, uint8_t ase_id, uint8_t* p_ase_instance_idx,
                                         bap_uc_cli_ase_t** pp_ase_info)
{
    // Status
    uint16_t status = GAF_ERR_FAILED;
    // Pointer to Audio Stream Control Service content structure
    bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;
    // ASE instance index
    uint8_t ase_instance_idx;

    for (ase_instance_idx = 0; ase_instance_idx < p_ascs_info->nb_ases; ase_instance_idx++)
    {
        // Characteristic type
        uint8_t char_type = BAP_UC_CHAR_TYPE_ASE + (*p_ase_instance_idx);

        if (p_ascs_info->char_info[char_type].ase_id == ase_id)
        {
            // ASE local index
            uint8_t ase_lid;

            // Return the found ASE instance index
            *p_ase_instance_idx = ase_instance_idx;

            for (ase_lid = 0; ase_lid < p_uc_cli_env->nb_ases_cfg; ase_lid++)
            {
                // Pointer to ASE information structure
                bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                        && (p_ase_info->con_lid == p_con_info->con_lid)
                        && (p_ase_info->ase_id == ase_id))
                {
                    // Return the found ASE information structure
                    *pp_ase_info = p_ase_info;
                    break;
                }
            }

            status = GAF_ERR_NO_ERROR;
            break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Seek for a used group configured with a given IAP group local index
 *
 * @param[in] iap_group_lid    IAP group local index
 *
 * @return Pointer to found Group information structure
 ****************************************************************************************
 */
__STATIC bap_uc_cli_grp_t* bap_uc_cli_grp_seek_iap_lid(uint8_t iap_group_lid)
{
    // Pointer to Group information structure
    bap_uc_cli_grp_t* p_grp_info = NULL;
    // Group local index
    uint8_t grp_lid;

    for (grp_lid = 0; grp_lid < p_uc_cli_env->nb_ases_cfg; grp_lid++)
    {
        // Pointer to Group information structure
        bap_uc_cli_grp_t* p_grp_info_loop = &p_uc_cli_env->p_grp_info[grp_lid];

        if (GETB(p_grp_info_loop->status_bf, BAP_UC_CLI_GRP_STATUS_USED)
                && (p_grp_info_loop->iap_group_lid == iap_group_lid))
        {
            p_grp_info = p_grp_info_loop;
            break;
        }
    }

    return (p_grp_info);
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
__STATIC bap_uc_cli_stream_t* bap_uc_cli_seek_stream_with_iap_lid(uint8_t iap_stream_lid)
{
    // Pointer to Stream information structure
    bap_uc_cli_stream_t* p_stream_info = NULL;
    // Stream local index
    uint8_t stream_lid;

    for (stream_lid = 0; stream_lid < p_uc_cli_env->nb_ases_cfg; stream_lid++)
    {
        // Pointer to Stream information structure
        bap_uc_cli_stream_t* p_stream_info_loop = &p_uc_cli_env->p_stream_info[stream_lid];

        if (GETB(p_stream_info_loop->status_bf, BAP_UC_CLI_STREAM_STATUS_USED)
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
 * @brief Seek for a used stream configured with a given CIS ID
 *
 * @param[in] cis_id        CIS ID
 *
 * @return Pointer to found Stream information structure
 ****************************************************************************************
 */
__STATIC bap_uc_cli_stream_t* bap_uc_cli_stream_seek_cis_id(uint8_t cis_id)
{
    // Pointer to Stream information structure
    bap_uc_cli_stream_t* p_stream_info = NULL;
    // Stream local index
    uint8_t stream_lid;

    for (stream_lid = 0; stream_lid < p_uc_cli_env->nb_ases_cfg; stream_lid++)
    {
        // Pointer to Stream information structure
        bap_uc_cli_stream_t* p_stream_info_loop = &p_uc_cli_env->p_stream_info[stream_lid];

        if (GETB(p_stream_info_loop->status_bf, BAP_UC_CLI_STREAM_STATUS_USED)
                && (p_stream_info_loop->cis_id == cis_id))
        {
            p_stream_info = p_stream_info_loop;
            break;
        }
    }

    return (p_stream_info);
}

/**
 ****************************************************************************************
 * @brief Inform upper layer about updated state for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_send_cis_state(bap_uc_cli_stream_t* p_stream_info)
{
    // Pointer to set of callback functions for communication with upper layers
    const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;
    // Connection handle
    uint16_t conhdl;

    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB))
    {
        conhdl = iap_sm_stream_lid_to_conhdl(p_stream_info->iap_stream_lid);
    }
    else
    {
        conhdl = GAP_INVALID_CONHDL;
    }

    // Inform the upper layer about the CIS state
    p_cb->cb_cis_state(p_stream_info->ase_lid[GAF_DIRECTION_SINK], p_stream_info->ase_lid[GAF_DIRECTION_SRC],
                       p_stream_info->grp_lid, p_stream_info->cis_id, conhdl);
}

/**
 ****************************************************************************************
 * @brief Allocate a Stream information structure and bind it with a given ASE and a given group
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] cis_id            CIS ID
 * @param[in] grp_lid           Group local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_stream_alloc(bap_uc_cli_ase_t* p_ase_info, uint8_t cis_id, uint8_t grp_lid)
{
    // Status
    uint16_t status = GAF_ERR_INSUFFICIENT_RESOURCES;
    // Pointer to Stream information structure
    bap_uc_cli_stream_t* p_stream_info;
    // Stream local index
    uint8_t stream_lid;

    // Seek for an available Stream information structure
    for (stream_lid = 0; stream_lid < p_uc_cli_env->nb_ases_cfg; stream_lid++)
    {
        p_stream_info = &p_uc_cli_env->p_stream_info[stream_lid];

        // Check if stream is available
        if (!GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_USED))
        {
            // Pointer to Group information structure
            bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[grp_lid];

            // Configure the stream
            p_stream_info->status_bf = 0;
            SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_USED, 1);
            p_stream_info->ase_lid[GAF_DIRECTION_SINK] = GAF_INVALID_LID;
            p_stream_info->ase_lid[GAF_DIRECTION_SRC] = GAF_INVALID_LID;
            p_stream_info->ase_lid[p_ase_info->direction] = p_ase_info->ase_lid;
            p_stream_info->cis_id = cis_id;
            p_stream_info->con_lid = p_ase_info->con_lid;
            p_stream_info->grp_lid = grp_lid;

            // Bind the Stream with the ASE
            p_ase_info->stream_lid = stream_lid;

            // Update number of streams in the group
            p_grp_info->nb_streams++;

            status = GAF_ERR_NO_ERROR;
            break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Release a Stream information structure
 *
 * @param[in] p_stream_info        Pointer to Stream information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_stream_release(bap_uc_cli_stream_t* p_stream_info)
{
    // Pointer to Group information structure
    bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[p_stream_info->grp_lid];

    // Inform IAP that the Stream does not exist anymore
    iap_us_release(p_stream_info->iap_stream_lid);

    // Release the stream
    SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_USED, 0);

    // Update number of streams in the group
    p_grp_info->nb_streams--;
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_ase_unbind(bap_uc_cli_ase_t* p_ase_info)
{
    // Pointer to Stream information structure
    bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];
    // Direction
    uint8_t direction;

    // Unbind
    p_stream_info->ase_lid[p_ase_info->direction] = GAF_INVALID_LID;

    // Inform upper layer about Stream update
    bap_uc_cli_send_cis_state(p_stream_info);

    for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
    {
        if (p_stream_info->ase_lid[direction] != GAF_INVALID_LID)
        {
            break;
        }
    }

    if (direction == GAF_DIRECTION_MAX)
    {
        // Release the stream
        bap_uc_cli_stream_release(p_stream_info);
    }
}

/**
 ****************************************************************************************
 * @brief Prepare buffer for write of ASE Control Point characteristic with Codec Configuration operation code
 *
 * @param[in] p_buf             Pointer to Buffer
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] direction         Direction for the ASE
 * @param[in] p_codec_id        Pointer to Codec ID
 * @param[in] tgt_latency       Target Latency (@see enum bap_uc_tgt_latency)
 * @param[in] tgt_phy           Target PHY (@see enum bap_uc_tgt_phy)
 * @param[in] cfg_len           Length of packed Codec Configuration
 * @param[in] add_cfg_len       Length of packed additional Codec Configuration
 * @param[in] p_cfg             Pointer to packed Codec Configuration
 * @param[in] p_add_cfg         Pointer to packed additional Codec Configuration
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_buf_prepare_cp_codec(co_buf_t** pp_buf, bap_uc_cli_ase_t* p_ase_info,
                                                  uint8_t direction, gaf_codec_id_t* p_codec_id, uint8_t tgt_latency,
                                                  uint8_t tgt_phy, uint8_t cfg_len, uint8_t add_cfg_len,
                                                  uint8_t* p_cfg, uint8_t* p_add_cfg)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to buffer
        co_buf_t* p_buf = *pp_buf;
        // Pointer to Buffer metadata structure
        bap_uc_cli_buf_metadata_t* p_buf_metadata;
        // Pointer to data
        uint8_t* p_data;

        // Check if a buffer is already prepared
        if (p_buf == NULL)
        {
            // Allocate a buffer
            status = prf_buf_alloc(&p_buf, BAP_UC_CP_LEN_MIN + BAP_UC_CP_CODEC_LEN_MIN + cfg_len + add_cfg_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Initialize the buffer
            p_data = co_buf_data(p_buf);
            *(p_data + BAP_UC_CP_OPCODE_POS) = BAP_UC_OPCODE_CFG_CODEC;
            *(p_data + BAP_UC_CP_NB_ASES_POS) = 1;
            p_data += BAP_UC_CP_LEN_MIN;

            // Update metadata
            p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);
            p_buf_metadata->nb_ases = 0;
        }
        else
        {
            p_data = co_buf_data(p_buf);
            p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);

            if (p_buf_metadata->nb_ases == BAP_UC_CLI_WR_CP_NB_ASES_MAX)
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Check if tail part is large enough to contain the added information
            if (co_buf_tail_len(p_buf) >= (BAP_UC_CP_CODEC_LEN_MIN + cfg_len + add_cfg_len))
            {
                // Update the buffer
                (*(p_data + BAP_UC_CP_NB_ASES_POS))++;
                p_data = co_buf_tail(p_buf);
                co_buf_tail_reserve(p_buf, BAP_UC_CP_CODEC_LEN_MIN + cfg_len + add_cfg_len);
            }
            else
            {
                // A larger buffer is required
                co_buf_t* p_buf_new;

                // Allocate a buffer
                status = prf_buf_alloc(&p_buf_new, p_buf->data_len + BAP_UC_CP_CODEC_LEN_MIN + cfg_len + add_cfg_len);

                if (status != CO_BUF_ERR_NO_ERROR)
                {
                    break;
                }

                // Copy the data part
                co_buf_copy(p_buf, p_buf_new, p_buf->data_len, sizeof(bap_uc_cli_buf_metadata_t));

                p_data = co_buf_data(p_buf_new);
                p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf_new);
                (*(p_data + BAP_UC_CP_NB_ASES_POS))++;
                p_data += p_buf->data_len;

                // Release the old buffer
                co_buf_release(p_buf);
                p_buf = p_buf_new;
            }
        }

        // Fill the buffer with the per-ASE part
        *(p_data + BAP_UC_CP_CODEC_ASE_ID_POS) = p_ase_info->ase_id;
        *(p_data + BAP_UC_CP_CODEC_DIRECTION_POS) = direction + 1;
        *(p_data + BAP_UC_CP_CODEC_TGT_LATENCY_POS) = tgt_latency;
        *(p_data + BAP_UC_CP_CODEC_TGT_PHY_POS) = tgt_phy;
        memcpy(p_data + BAP_UC_CP_CODEC_ID_POS, p_codec_id, sizeof(gaf_codec_id_t));
        *(p_data + BAP_UC_CP_CODEC_SPEC_CFG_LEN_POS) = cfg_len + add_cfg_len;
        memcpy(p_data + BAP_UC_CP_CODEC_SPEC_CFG_POS, p_cfg, cfg_len);
        memcpy(p_data + BAP_UC_CP_CODEC_SPEC_CFG_POS + cfg_len, p_add_cfg, add_cfg_len);

        // Update Buffer Metadata
        p_buf_metadata->ase_lid[p_buf_metadata->nb_ases] = p_ase_info->ase_lid;
        p_buf_metadata->nb_ases++;

        *pp_buf = p_buf;
        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer for write of ASE Control Point characteristic with Configured QoS operation code
 *
 * @param[in|out] pp_buf        Pointer to Buffer structure
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] p_stream_info     Pointer to Stream information structure
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_buf_prepare_cp_qos(co_buf_t** pp_buf, bap_uc_cli_ase_t* p_ase_info,
                                                bap_uc_cli_stream_t* p_stream_info)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Group information structure
        bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[p_stream_info->grp_lid];
        // Get group parameters
        iap_ug_param_t* p_ug_param = iap_ug_get_param(p_grp_info->iap_group_lid);
        // Pointer to buffer
        co_buf_t* p_buf = *pp_buf;
        // Pointer to data
        uint8_t* p_data;
        // Pointer to Buffer metadata structure
        bap_uc_cli_buf_metadata_t* p_buf_metadata;

        if (p_buf == NULL)
        {
            // Allocate a buffer
            status = prf_buf_alloc(&p_buf, BAP_UC_CP_LEN_MIN + BAP_UC_CP_QOS_LEN);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Initialize the buffer
            p_data = co_buf_data(p_buf);
            *(p_data + BAP_UC_CP_OPCODE_POS) = BAP_UC_OPCODE_CFG_QOS;
            *(p_data + BAP_UC_CP_NB_ASES_POS) = 1;
            p_data += BAP_UC_CP_LEN_MIN;

            // Initialize the buffer metadata
            p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);
            p_buf_metadata->nb_ases = 0;
        }
        else
        {
            p_data = co_buf_data(p_buf);
            p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);

            // Check if tail part is large enough to contain the added information
            if (co_buf_tail_len(p_buf) >= BAP_UC_CP_QOS_LEN)
            {
                // Update the buffer
                (*(p_data + BAP_UC_CP_NB_ASES_POS))++;
                p_data = co_buf_tail(p_buf);
                co_buf_tail_reserve(p_buf, BAP_UC_CP_QOS_LEN);
            }
            else
            {
                // A larger buffer is required
                co_buf_t* p_buf_new;

                // Allocate a buffer
                status = prf_buf_alloc(&p_buf_new, p_buf->data_len + BAP_UC_CP_QOS_LEN);

                if (status != CO_BUF_ERR_NO_ERROR)
                {
                    break;
                }

                // Copy the data part
                co_buf_copy(p_buf, p_buf_new, p_buf->data_len, sizeof(bap_uc_cli_buf_metadata_t));

                p_data = co_buf_data(p_buf_new);
                p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf_new);
                (*(p_data + BAP_UC_CP_NB_ASES_POS))++;
                p_data += p_buf->data_len;

                // Release the old buffer
                co_buf_release(p_buf);
                p_buf = p_buf_new;
            }
        }

        *(p_data + BAP_UC_CP_QOS_ASE_ID_POS) = p_ase_info->ase_id;
        *(p_data + BAP_UC_CP_QOS_CIG_ID_POS) = p_grp_info->cig_id;
        *(p_data + BAP_UC_CP_QOS_CIS_ID_POS) = p_stream_info->cis_id;
        *(p_data + BAP_UC_CP_QOS_FRAMING_POS) = p_ug_param->common.framing;
        *(p_data + BAP_UC_CP_QOS_PHY_POS) = p_ase_info->qos_cfg.phy;
        co_write16p(p_data + BAP_UC_CP_QOS_MAX_SDU_SIZE_POS, co_htobs(p_ase_info->qos_cfg.max_sdu_size));
        *(p_data + BAP_UC_CP_QOS_RETX_NB_POS) = p_ase_info->qos_cfg.retx_nb;
        co_write24p(p_data + BAP_UC_CP_QOS_PRES_DELAY_POS, co_htob24(p_ase_info->qos_cfg.pres_delay_us));

        if (p_ase_info->direction == GAF_DIRECTION_SINK)
        {
            co_write24p(p_data + BAP_UC_CP_QOS_SDU_INTV_POS, co_htob24(p_ug_param->common.sdu_intv_m2s_us));
            co_write16p(p_data + BAP_UC_CP_QOS_MAX_TRANS_LATENCY_POS, co_htobs(p_ug_param->tlatency_m2s_ms));
        }
        else
        {
            co_write24p(p_data + BAP_UC_CP_QOS_SDU_INTV_POS, co_htob24(p_ug_param->common.sdu_intv_s2m_us));
            co_write16p(p_data + BAP_UC_CP_QOS_MAX_TRANS_LATENCY_POS, co_htobs(p_ug_param->tlatency_s2m_ms));
        }

        // Update metadata
        p_buf_metadata->ase_lid[p_buf_metadata->nb_ases] = p_ase_info->ase_lid;
        p_buf_metadata->nb_ases++;

        *pp_buf = p_buf;
        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer for write of ASE Control Point characteristic with Enable or Update Metadata operation code
 *
 * @param[in|out] pp_buf        Pointer to Buffer structure
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] opcode            Operation code (@see enum bap_uc_opcode)
 * @param[in] p_metadata        Pointer to Metadata structure
 * @param[in] metadata_len      Length of packed Metadata value
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_buf_prepare_cp_metadata(co_buf_t** pp_buf, bap_uc_cli_ase_t* p_ase_info, uint8_t opcode,
                                                     bap_metadata_cfg_t* p_metadata)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to buffer
        co_buf_t* p_buf = *pp_buf;
        // Pointer to data
        uint8_t* p_data;
        // Pointer to Buffer metadata structure
        bap_uc_cli_buf_metadata_t* p_buf_metadata;
        // Length of packed Metadata value
        uint8_t metadata_len = bap_codec_get_ltv_len_metadata_cfg(p_metadata);

        if (p_buf == NULL)
        {
            // Allocate a buffer
            status = prf_buf_alloc(&p_buf, BAP_UC_CP_LEN_MIN + BAP_UC_CP_METADATA_LEN_MIN + metadata_len);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Initialize the buffer
            p_data = co_buf_data(p_buf);
            *(p_data + BAP_UC_CP_OPCODE_POS) = opcode;
            *(p_data + BAP_UC_CP_NB_ASES_POS) = 1;
            p_data += BAP_UC_CP_LEN_MIN;

            // Initialize the buffer metadata
            p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);
            p_buf_metadata->nb_ases = 1;
            p_buf_metadata->ase_lid[0] = p_ase_info->ase_lid;
        }
        else
        {
            p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);

            if (p_buf_metadata->nb_ases == BAP_UC_CLI_WR_CP_NB_ASES_MAX)
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Check if tail part is large enough to contain the added packed metadata
            if (co_buf_tail_len(p_buf) >= (BAP_UC_CP_METADATA_LEN_MIN + metadata_len))
            {
                // Update the buffer
                p_data = co_buf_data(p_buf);
                (*(p_data + BAP_UC_CP_NB_ASES_POS))++;
                p_data = co_buf_tail(p_buf);
                co_buf_tail_reserve(p_buf, BAP_UC_CP_METADATA_LEN_MIN + metadata_len);
            }
            else
            {
                // A larger buffer is required
                co_buf_t* p_buf_new;

                // Allocate a buffer
                status = prf_buf_alloc(&p_buf_new, p_buf->data_len + BAP_UC_CP_METADATA_LEN_MIN + metadata_len);

                if (status != CO_BUF_ERR_NO_ERROR)
                {
                    break;
                }

                // Copy the data part
                co_buf_copy(p_buf, p_buf_new, p_buf->data_len, sizeof(bap_uc_cli_buf_metadata_t));

                p_data = co_buf_data(p_buf_new);
                p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf_new);
                (*(p_data + BAP_UC_CP_NB_ASES_POS))++;
                p_data += p_buf->data_len;

                // Release the old buffer
                co_buf_release(p_buf);
                p_buf = p_buf_new;
            }

            // Initialize the buffer metadata
            p_buf_metadata->ase_lid[p_buf_metadata->nb_ases] = p_ase_info->ase_lid;
            p_buf_metadata->nb_ases++;
        }

        // Fill the buffer with the per-ASE part
        *(p_data + BAP_UC_CP_METADATA_ASE_ID_POS) = p_ase_info->ase_id;
        *(p_data + BAP_UC_CP_METADATA_METADATA_LEN_POS) = metadata_len;

        // Pack the Metadata
        bap_codec_pack_cfg_metadata(p_metadata, p_data + BAP_UC_CP_METADATA_METADATA_POS,
                                    p_data + BAP_UC_CP_METADATA_METADATA_LEN_POS);

        *pp_buf = p_buf;
        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare a buffer in order to write ASE Control Point request for Disable or Receiver Start Ready or
 * Receiver Stop Ready or Release operation code
 *
 * @param[in|out] pp_buf        Pointer to allocated Buffer
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] opcode            Operation code (@see enum bap_uc_opcode)
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_buf_prepare_cp_ase_id(co_buf_t** pp_buf, bap_uc_cli_ase_t* p_ase_info, uint8_t opcode)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to buffer
        co_buf_t* p_buf = *pp_buf;
        // Pointer to data
        uint8_t* p_data;
        // Pointer to Buffer metadata structure
        bap_uc_cli_buf_metadata_t* p_buf_metadata;

        // Check if a buffer is already used for the stream
        if (p_buf == NULL)
        {
            // Allocate a buffer
            status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, BAP_UC_CP_LEN_MIN + 1,
                                  BAP_UC_CLI_WR_CP_NB_ASES_MAX - 1);

            if (status != CO_BUF_ERR_NO_ERROR)
            {
                break;
            }

            // Initialize the buffer data
            p_data = co_buf_data(p_buf);
            *(p_data + BAP_UC_CP_OPCODE_POS) = opcode;
            *(p_data + BAP_UC_CP_NB_ASES_POS) = 1;
            *(p_data + BAP_UC_CP_LEN_MIN) = p_ase_info->ase_id;

            // Initialize the buffer metadata
            p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);
            p_buf_metadata->nb_ases = 1;
            p_buf_metadata->ase_lid[0] = p_ase_info->ase_lid;
        }
        else
        {
            // Update the buffer metadata
            p_buf_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);

            if (p_buf_metadata->nb_ases == BAP_UC_CLI_WR_CP_NB_ASES_MAX)
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
                break;
            }

            p_buf_metadata->ase_lid[p_buf_metadata->nb_ases] = p_ase_info->ase_lid;
            p_buf_metadata->nb_ases++;

            // Update the buffer data
            p_data = co_buf_data(p_buf);
            (*(p_data + BAP_UC_CP_NB_ASES_POS))++;
            p_data = co_buf_tail(p_buf);
            *p_data = p_ase_info->ase_id;
            co_buf_tail_reserve(p_buf, 1);
        }

        *pp_buf = p_buf;
        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Client Characteristic
 * Configuration descriptor.
 *
 * @param[in] p_con_info        Pointer to connection environment
 * @param[in] p_buf             Pointer to the buffer
 * @param[in] char_type         Characteristic type (@see enum bap_uc_char_type)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_extract_cli_cfg(bap_uc_cli_con_t* p_con_info, co_buf_t* p_buf, uint8_t char_type)
{
    do
    {
        // Check length of received data
        if (p_buf->data_len == PRF_CCC_DESC_LEN)
        {
            // Pointer to buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Client configuration value
            uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));

            // Check extracted value
            if ((cli_cfg_val == PRF_CLI_STOP_NTFIND)
                    || (cli_cfg_val == PRF_CLI_START_NTF))
            {
                // Pointer to set of callback functions for communication with upper layers
                const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;
                // ASE instance index
                uint8_t ase_instance_idx = 0;

                if (char_type >= BAP_UC_CHAR_TYPE_ASE)
                {
                    ase_instance_idx = char_type - BAP_UC_CHAR_TYPE_ASE;
                    char_type = BAP_UC_CHAR_TYPE_ASE;
                }

                // Inform the upper layer about the received value
                p_cb->cb_cfg(p_con_info->con_lid, char_type, ase_instance_idx,
                             (cli_cfg_val == PRF_CLI_START_NTF) ? true : false);
                break;
            }
        }

        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_ERROR, 1);
    } while (0);
}
#endif //(GAF_DBG)

/**
 ****************************************************************************************
 * @brief Read an ASE characteristic
 *
 * @param[in] p_con_info        Pointer to Connection information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_read_ase(bap_uc_cli_con_t* p_con_info, uint8_t char_type, uint8_t cmd_type,
                                      bool timeout, bool local)
{
    // Status
    uint16_t status;
    // Pointer to Audio Stream Control Service content description structure
    bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;
    // Handle of attribute to read
    uint16_t hdl = p_ascs_info->char_info[char_type].val_hdl;
    // Dummy parameter provided to GATT
    uint16_t dummy = 0;

    SETF(dummy, BAP_UC_CLI_GATT_DUMMY_CMD_TYPE, cmd_type);
    SETF(dummy, BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE, char_type);
    SETB(dummy, BAP_UC_CLI_GATT_DUMMY_READ_LOCAL, local);
    SETB(dummy, BAP_UC_CLI_GATT_DUMMY_READ_TIMEOUT, timeout);

    // Inform GATT that an attribute needs to be read
    status = gatt_cli_read(p_con_info->con_lid, p_uc_cli_env->user_lid, dummy, hdl, 0, 0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Free memory allocated to store Codec Configuration
 *
 * @param[in] p_ase_info     Pointer to ASE information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_free_codec_cfg(bap_uc_cli_ase_t* p_ase_info)
{
    if (p_ase_info->dp_cfg.p_cfg != NULL)
    {
        ke_free((void*)(p_ase_info->dp_cfg.p_cfg));
        p_ase_info->dp_cfg.p_cfg = NULL;
    }

    #if (GAF_API_MSG)
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        if (p_ase_info->dp_cfg.p_add_cfg != NULL)
        {
            ke_free((void*)(p_ase_info->dp_cfg.p_add_cfg));
            p_ase_info->dp_cfg.p_add_cfg = NULL;
        }

        if (p_ase_info->u.p_codec_params != NULL)
        {
            ke_free((void*)(p_ase_info->u.p_codec_params));
            p_ase_info->u.p_codec_params = NULL;
        }
    }
    #endif //(GAF_API_MSG)
}

/**
 ****************************************************************************************
 * @brief Free Connection information structure
 *
 * @param[in] p_con_info     Pointer to Connection environment structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_free_con_info(bap_uc_cli_con_t* p_con_info)
{
    if (p_con_info->p_ascs_info != NULL)
    {
        // Free the Service content description structure
        ke_free(p_con_info->p_ascs_info);
    }

    // Free the Connection environment structure
    ke_free(p_con_info);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 *
 * @param[in] p_stream_info        Pointer to Stream information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_check_stream_busy(bap_uc_cli_stream_t* p_stream_info)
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
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
            {
                break;
            }
        }
    }

    if (direction == GAF_DIRECTION_MAX)
    {
        // Stream is no more busy
        SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 0);
        p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_NONE;
    }
}

/**
 ****************************************************************************************
 * @brief Check if CIS will be disconnected during current stream procedure
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 *
 * @return Next procedure state for the ASE
 ****************************************************************************************
 */
__STATIC uint8_t bap_uc_cli_check_stream_disconnect(bap_uc_cli_stream_t* p_stream_info)
{
    // Direction
    uint8_t direction;
    // Next state
    uint8_t next_proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_CIS_DISC;
    // Indicate if CIS can be disconnected
    bool can_disconnect = true;

    for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
    {
        // ASE local index
        uint8_t ase_lid = p_stream_info->ase_lid[direction];

        if (ase_lid != GAF_INVALID_LID)
        {
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            if ((p_ase_info->ase_state > BAP_UC_ASE_STATE_QOS_CONFIGURED)
                    || GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_DP_SETUP))
            {
                // Check if ASE is being disabled
                if (!GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
                {
                    // CIS won't be disconnected
                    next_proc_state = BAP_UC_CLI_ASE_DISABLE_FINISHED;
                    break;
                }
                else
                {
                    can_disconnect = false;
                }
            }
        }
    }

    if (can_disconnect)
    {
        // Insert the Stream information structure in the IAP access queue
        co_list_push_back(&p_uc_cli_env->queue_iap, &p_stream_info->hdr);

        // Delay handling of IAP queue content
        co_djob_reg(&p_uc_cli_env->djob_iap);
    }

    return (next_proc_state);
}

/**
 ****************************************************************************************
 * @brief State machine for Disable procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_ase_proc_continue_configure_codec(bap_uc_cli_ase_t* p_ase_info, uint16_t status,
                                                           uint8_t event)
{
    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
    {
        // Indicate if Enable procedure is finished
        bool finished = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            if (p_ase_info->proc_state == BAP_UC_CLI_ASE_CONFIGURE_CODEC_WAIT_WR_CP)
            {
                if (event == BAP_UC_CLI_EVT_WR_READY)
                {
                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_CONFIGURE_CODEC_WAIT_CODEC_CONFIGURED;
                    // Start timeout timer
                    co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                }
            }
            else // if (p_ase_info->proc_state == BAP_UC_CLI_ASE_CONFIGURE_CODEC_WAIT_CODEC_CONFIGURED)
            {
                if (event == BAP_UC_CLI_EVT_RX_STATE)
                {
                    if (p_ase_info->ase_state == BAP_UC_ASE_STATE_CODEC_CONFIGURED)
                    {
                        // Procedure is finished for the ASE
                        finished = true;
                    }
                }
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // Pointer to set of callback for communication with upper layer
            const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

            // Stop timeout timer
            co_time_timer_stop(&p_ase_info->timeout_tmr);

            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 0);
            p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_NONE;

            // Inform upper layer about end of procedure for the ASE
            p_cb->cb_cmp_evt(BAP_UC_CLI_CONFIGURE_CODEC, status, p_ase_info->con_lid, p_ase_info->ase_lid, 0);
        }
    }
}

/**
 ****************************************************************************************
 * @brief State machine for Configure QoS procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_ase_proc_continue_configure_qos(bap_uc_cli_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    // Check that a procedure is well is progress for the ASE
    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
    {
        // Indicate if Enable procedure is finished
        bool finished = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            switch (p_ase_info->proc_state)
            {
                case (BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_CIS_ADDED):
                {
                    if (event == BAP_UC_CLI_EVT_CIS_ADDED)
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_WR_CP;
                    }
                } break;

                case (BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_WR_CP):
                {
                    if (event == BAP_UC_CLI_EVT_WR_READY)
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_QOS_CONFIGURED;
                        // Start timeout timer
                        co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                    }
                } break;

                // case (BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_QOS_CONFIGURED):
                default:
                {
                    if (event == BAP_UC_CLI_EVT_RX_STATE)
                    {
                        if (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)
                        {
                            // Procedure is finished for the ASE
                            finished = true;
                        }
                    }
                } break;
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // Pointer to Stream information structure
            bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];
            // Pointer to set of callback for communication with upper layer
            const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

            // Stop timeout timer
            co_time_timer_stop(&p_ase_info->timeout_tmr);

            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 0);
            p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_NONE;

            // Check if stream is still busy
            bap_uc_cli_check_stream_busy(p_stream_info);

            // Inform upper layer about end of procedure for the ASE
            p_cb->cb_cmp_evt(BAP_UC_CLI_CONFIGURE_QOS, status, 0, p_ase_info->ase_lid, 0);
        }
    }
}

/**
 ****************************************************************************************
 * @brief State machine for Enable procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_ase_proc_continue_enable(bap_uc_cli_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
    {
        // Indicate if Enable procedure is finished
        bool finished = false;
        // Pointer to Stream information structure
        bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

        if (status == GAF_ERR_NO_ERROR)
        {
            while (1)
            {
                if (p_ase_info->proc_state == BAP_UC_CLI_ASE_ENABLE_WAIT_WR_CP_ENABLE)
                {
                    if (event != BAP_UC_CLI_EVT_WR_READY)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_ENABLE_WAIT_ENABLING;
                    // Start timeout timer
                    co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                    break;
                }
                else if (p_ase_info->proc_state == BAP_UC_CLI_ASE_ENABLE_WAIT_ENABLING)
                {
                    if (event != BAP_UC_CLI_EVT_RX_STATE)
                    {
                        break;
                    }

                    if (p_ase_info->ase_state != BAP_UC_ASE_STATE_ENABLING)
                    {
                        break;
                    }

                    // Stop timeout timer
                    co_time_timer_stop(&p_ase_info->timeout_tmr);

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_ENABLE_WAIT_CIS_ESTAB;

                    // Check if CIS has been already established
                    if (!GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB))
                    {
                        // Insert the Stream information structure in the IAP queue
                        co_list_push_back(&p_uc_cli_env->queue_iap, &p_stream_info->hdr);

                        // Delay handling of IAP queue content
                        co_djob_reg(&p_uc_cli_env->djob_iap);
                        break;
                    }

                    event = BAP_UC_CLI_EVT_CIS_ESTABLISHED;
                }
                else if (p_ase_info->proc_state == BAP_UC_CLI_ASE_ENABLE_WAIT_CIS_ESTAB)
                {
                    if (event != BAP_UC_CLI_EVT_CIS_ESTABLISHED)
                    {
                        break;
                    }

                    if (p_ase_info->direction == GAF_DIRECTION_SINK)
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_ENABLE_WAIT_STREAMING;
                        // Start timeout timer
                        co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                    }
                    else // if (p_ase_info->direction == GAF_DIRECTION_SRC)
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_ENABLE_WAIT_DP_SETUP;

                        // Configure data path
                        status = iap_dp_config(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_OUTPUT,
                                &p_ase_info->dp_cfg);

                        if (status != IAP_ERR_NO_ERROR)
                        {
                            break;
                        }

                        // Setup the data path
                        status = iap_dp_setup(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_OUTPUT);
                    }

                    break;
                }
                else if (p_ase_info->proc_state == BAP_UC_CLI_ASE_ENABLE_WAIT_DP_SETUP)
                {
                    if (event != BAP_UC_CLI_EVT_DP_SETUP)
                    {
                        break;
                    }

                    if (p_ase_info->direction == GAF_DIRECTION_SINK)
                    {
                        finished = true;
                    }
                    else // if (p_ase_info->direction == GAF_DIRECTION_SRC)
                    {
                        // Pointer to Buffer structure
                        co_buf_t* p_buf = NULL;

                        // Inform server that it can start streaming
                        status = bap_uc_cli_buf_prepare_cp_ase_id(&p_buf, p_ase_info, BAP_UC_OPCODE_RX_START_READY);

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            // Pointer to Connection information structure
                            bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[p_stream_info->con_lid];

                            // Update procedure state
                            p_ase_info->proc_state = BAP_UC_CLI_ASE_ENABLE_WAIT_WR_CP_RX_READY;

                            // Insert the buffer in the write queue
                            co_list_push_back(&p_con_info->queue_write, &p_buf->hdr);

                            // Delay handling of write queue content
                            co_djob_reg(&p_con_info->djob_write);
                        }
                    }

                    break;
                }
                else if (p_ase_info->proc_state == BAP_UC_CLI_ASE_ENABLE_WAIT_WR_CP_RX_READY)
                {
                    if (event != BAP_UC_CLI_EVT_WR_READY)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_ENABLE_WAIT_STREAMING;
                    // Start timeout timer
                    co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                    break;
                }
                else // if (p_ase_info->proc_state == BAP_UC_CLI_ASE_ENABLE_WAIT_STREAMING)
                {
                    if (event != BAP_UC_CLI_EVT_RX_STATE)
                    {
                        break;
                    }

                    if (p_ase_info->ase_state != BAP_UC_ASE_STATE_STREAMING)
                    {
                        break;
                    }

                    // Stop timeout timer
                    co_time_timer_stop(&p_ase_info->timeout_tmr);

                    if (p_ase_info->direction == GAF_DIRECTION_SRC)
                    {
                        finished = true;
                    }
                    else
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_ENABLE_WAIT_DP_SETUP;

                        // Configure data path
                        status = iap_dp_config(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_INPUT,
                                               &p_ase_info->dp_cfg);

                        if (status != IAP_ERR_NO_ERROR)
                        {
                            break;
                        }

                        // Setup the data path
                        status = iap_dp_setup(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_INPUT);
                    }

                    break;
                }
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // Pointer to set of callback for communication with upper layer
            const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 0);
            p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_NONE;

            // Stop timeout timer
            co_time_timer_stop(&p_ase_info->timeout_tmr);

            // Check if Stream is still busy
            bap_uc_cli_check_stream_busy(p_stream_info);

            // Inform upper layer about end of procedure for the ASE
            p_cb->cb_cmp_evt(BAP_UC_CLI_ENABLE, status, 0, p_ase_info->ase_lid, 0);
        }
    }
}

/**
 ****************************************************************************************
 * @brief State machine for Update Metadata procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_ase_proc_continue_update_metadata(bap_uc_cli_ase_t* p_ase_info, uint16_t status,
                                                           uint8_t event)
{
    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
    {
        // Indicate if Enable procedure is finished
        bool finished = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            if (p_ase_info->proc_state == BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_WR_CP)
            {
                if (event == BAP_UC_CLI_EVT_WR_READY)
                {
                    // Update procedure state accordlingly with current state
                    if (p_ase_info->ase_state == BAP_UC_ASE_STATE_ENABLING)
                    {
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_ENABLING;
                    }
                    else if (p_ase_info->ase_state == BAP_UC_ASE_STATE_STREAMING)
                    {
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_STREAMING;
                    }
                }

                // Start timeout timer
                co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
            }
            else
            {
                if (event == BAP_UC_CLI_EVT_RX_STATE)
                {
                    if (p_ase_info->proc_state == BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_ENABLING)
                    {
                        if (p_ase_info->ase_state == BAP_UC_ASE_STATE_ENABLING)
                        {
                            // Procedure is finished
                            finished = true;
                        }
                    }
                    else if (p_ase_info->proc_state == BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_STREAMING)
                    {
                        if (p_ase_info->ase_state == BAP_UC_ASE_STATE_STREAMING)
                        {
                            // Procedure is finished
                            finished = true;
                        }
                    }
                }
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // Pointer to set of callback for communication with upper layer
            const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

            // Stop timeout timer
            co_time_timer_stop(&p_ase_info->timeout_tmr);

            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 0);
            p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_NONE;

            // Inform upper layer about end of procedure for the ASE
            p_cb->cb_cmp_evt(BAP_UC_CLI_UPDATE_METADATA, status, 0, p_ase_info->ase_lid, 0);
        }
    }
}

/**
 ****************************************************************************************
 * @brief State machine for Disable procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_ase_proc_continue_disable(bap_uc_cli_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
    {
        // Indicate if Enable procedure is finished
        bool finished = false;
        // Pointer to Stream information structure
        bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

        if (status == GAF_ERR_NO_ERROR)
        {
            switch (p_ase_info->proc_state)
            {
                case (BAP_UC_CLI_ASE_DISABLE_WAIT_WR_CP_DISABLE):
                {
                    if (event == BAP_UC_CLI_EVT_WR_READY)
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_DISABLING;
                        // Start timeout timer
                        co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                    }
                } break;

                case (BAP_UC_CLI_ASE_DISABLE_WAIT_DISABLING):
                {
                    if (event == BAP_UC_CLI_EVT_RX_STATE)
                    {
                        if (p_ase_info->ase_state == BAP_UC_ASE_STATE_DISABLING)
                        {
                            // Stop timeout timer
                            co_time_timer_stop(&p_ase_info->timeout_tmr);

                            if (p_ase_info->direction == GAF_DIRECTION_SINK)
                            {
                                // Update procedure state
                                p_ase_info->proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_QOS_CONFIGURED;
                                // Start timeout timer
                                co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                            }
                            else // if (p_ase_info->direction == GAF_DIRECTION_SRC)
                            {
                                // Update procedure state
                                p_ase_info->proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_DP_REMOVE;

                                // Remove the data path
                                iap_dp_remove(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_OUT_BIT);
                            }
                        }
                    }
                } break;

                case (BAP_UC_CLI_ASE_DISABLE_WAIT_DP_REMOVE):
                {
                    // Check if data path has been setup
                    if (event == BAP_UC_CLI_EVT_DP_REMOVED)
                    {
                        if (p_ase_info->direction == GAF_DIRECTION_SINK)
                        {
                            // Update procedure state
                            p_ase_info->proc_state = bap_uc_cli_check_stream_disconnect(p_stream_info);

                            if (p_ase_info->proc_state == BAP_UC_CLI_ASE_DISABLE_FINISHED)
                            {
                                finished = true;
                            }
                        }
                        else // if (p_ase_info->direction == GAF_DIRECTION_SRC)
                        {
                            // Pointer to buffer used to write ASE Control Point characteristic
                            co_buf_t* p_buf = NULL;

                            // Inform server that it can stop streaming
                            status = bap_uc_cli_buf_prepare_cp_ase_id(&p_buf, p_ase_info,
                                                                      BAP_UC_OPCODE_RX_STOP_READY);

                            if (status == GAF_ERR_NO_ERROR)
                            {
                                // Pointer to Connection information structure
                                bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[p_stream_info->con_lid];

                                // Insert the buffer in the write queue
                                co_list_push_back(&p_con_info->queue_write, &p_buf->hdr);

                                // Update procedure state
                                p_ase_info->proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_WR_CP_RX_READY;

                                // Delay handling of write queue content
                                co_djob_reg(&p_con_info->djob_write);
                            }
                        }
                    }
                } break;

                case (BAP_UC_CLI_ASE_DISABLE_WAIT_QOS_CONFIGURED):
                {
                    if (event == BAP_UC_CLI_EVT_RX_STATE)
                    {
                        if (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)
                        {
                            // Stop timeout timer
                            co_time_timer_stop(&p_ase_info->timeout_tmr);

                            if (p_ase_info->direction == GAF_DIRECTION_SINK)
                            {
                                // Update procedure state
                                p_ase_info->proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_DP_REMOVE;

                                // Remove the data path
                                iap_dp_remove(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_IN_BIT);
                            }
                            else // if (p_ase_info->direction == GAF_DIRECTION_SRC)
                            {
                                // Update procedure state
                                p_ase_info->proc_state =  bap_uc_cli_check_stream_disconnect(p_stream_info);

                                if (p_ase_info->proc_state == BAP_UC_CLI_ASE_DISABLE_FINISHED)
                                {
                                    finished = true;
                                }
                            }
                        }
                    }
                } break;

                case (BAP_UC_CLI_ASE_DISABLE_WAIT_WR_CP_RX_READY):
                {
                    if (event == BAP_UC_CLI_EVT_WR_READY)
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_QOS_CONFIGURED;
                        // Start timeout timer
                        co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                    }
                } break;

                // case (BAP_UC_CLI_ASE_DISABLE_WAIT_CIS_DISC):
                default:
                {
                    if (event == BAP_UC_CLI_EVT_CIS_DISCONNECTED)
                    {
                        // CIS has been disconnected
                        finished = true;
                    }
                } break;
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 0);
            p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_NONE;

            // Stop timeout timer
            co_time_timer_stop(&p_ase_info->timeout_tmr);

            // Check if Stream is still busy
            bap_uc_cli_check_stream_busy(p_stream_info);

            if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_LOCAL))
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

                // Clear the local bit
                SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_LOCAL, 0);

                // Inform upper layer about end of procedure for the ASE
                p_cb->cb_cmp_evt(BAP_UC_CLI_DISABLE, status, 0, p_ase_info->ase_lid, 0);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief State machine for Disable procedure for an ASE
 *
 * @param[in] p_ase_info        Pointer to ASE information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_ase_proc_continue_release(bap_uc_cli_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
    {
        // Indicate if Enable procedure is finished
        bool finished = false;
        // Pointer to Stream information structure
        bap_uc_cli_stream_t* p_stream_info;

        if (p_ase_info->stream_lid != GAF_INVALID_LID)
        {
            p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];
        }
        else
        {
            p_stream_info = NULL;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            while (1)
            {
                if (p_ase_info->proc_state == BAP_UC_CLI_ASE_RELEASE_WAIT_WR_CP)
                {
                    if (event != BAP_UC_CLI_EVT_WR_READY)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_RELEASE_WAIT_RELEASING;
                    // Start timeout timer
                    co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                    break;
                }
                else if (p_ase_info->proc_state == BAP_UC_CLI_ASE_RELEASE_WAIT_RELEASING)
                {
                    if (event != BAP_UC_CLI_EVT_RX_STATE)
                    {
                        break;
                    }

                    if (p_ase_info->ase_state != BAP_UC_ASE_STATE_RELEASING)
                    {
                        break;
                    }

                    // Stop timeout timer
                    co_time_timer_stop(&p_ase_info->timeout_tmr);

                    // Check if data path has been setup
                    if ((p_stream_info != NULL)
                            && GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_DP_SETUP))
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_RELEASE_WAIT_DP_REMOVE;

                        // Remove the data path
                        iap_dp_remove(p_stream_info->iap_stream_lid,
                                      (p_ase_info->direction == GAF_DIRECTION_SINK)
                                                  ? IAP_DP_DIRECTION_IN_BIT: IAP_DP_DIRECTION_OUT_BIT);
                        break;
                    }

                    event = BAP_UC_CLI_EVT_DP_REMOVED;
                }
                else if (p_ase_info->proc_state == BAP_UC_CLI_ASE_RELEASE_WAIT_DP_REMOVE)
                {
                    if (event != BAP_UC_CLI_EVT_DP_REMOVED)
                    {
                        break;
                    }

                    // Check if CIS has been established
                    if ((p_stream_info != NULL)
                            && GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB))
                    {
                        // Update procedure state
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_RELEASE_WAIT_CIS_DISC;

                        // If the Release procedure has been initiated by the Server, the Server must initiate the
                        // disconnection
                        if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_LOCAL))
                        {
                            // Insert the Stream information structure in the IAP access queue
                            co_list_push_back(&p_uc_cli_env->queue_iap, &p_stream_info->hdr);

                            // Delay handling of IAP queue content
                            co_djob_reg(&p_uc_cli_env->djob_iap);
                        }

                        break;
                    }

                    event = BAP_UC_CLI_EVT_CIS_DISCONNECTED;
                }
                else if (p_ase_info->proc_state == BAP_UC_CLI_ASE_RELEASE_WAIT_CIS_DISC)
                {
                    if (event != BAP_UC_CLI_EVT_CIS_DISCONNECTED)
                    {
                        break;
                    }

                    // Update procedure state
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_RELEASE_WAIT_RELEASED;
                    // Start timeout timer
                    co_time_timer_set(&p_ase_info->timeout_tmr, BAP_UC_CLI_TIMEOUT_TMR_DUR_MS);
                    break;
                }
                else // if (p_ase_info->proc_state == BAP_UC_CLI_ASE_RELEASE_WAIT_RELEASED)
                {
                    if (event != BAP_UC_CLI_EVT_RX_STATE)
                    {
                        break;
                    }

                    if ((p_ase_info->ase_state == BAP_UC_ASE_STATE_IDLE)
                            || (p_ase_info->ase_state == BAP_UC_ASE_STATE_CODEC_CONFIGURED))
                    {
                        finished = true;
                    }

                    break;
                }
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (finished == true))
        {
            // ASE is no longer busy
            SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 0);
            p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_NONE;

            // Stop timeout timer
            co_time_timer_stop(&p_ase_info->timeout_tmr);

            if (p_stream_info != NULL)
            {
                // Check if Stream is still busy
                bap_uc_cli_check_stream_busy(p_stream_info);

                // Unbind the ASE and the Stream it belongs to
                bap_uc_cli_ase_unbind(p_ase_info);
            }

            if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_LOCAL))
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

                // Clear the local bit
                SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_LOCAL, 0);

                // Inform upper layer about end of procedure for the ASE
                p_cb->cb_cmp_evt(BAP_UC_CLI_RELEASE, status, 0, p_ase_info->ase_lid, 0);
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
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_ase_proc_continue(bap_uc_cli_ase_t* p_ase_info, uint16_t status, uint8_t event)
{
    switch (p_ase_info->proc_type)
    {
        case (BAP_UC_CLI_PROC_TYPE_CONFIGURE_CODEC):
        {
            bap_uc_cli_ase_proc_continue_configure_codec(p_ase_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_CONFIGURE_QOS):
        {
            bap_uc_cli_ase_proc_continue_configure_qos(p_ase_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_ENABLE):
        {
            bap_uc_cli_ase_proc_continue_enable(p_ase_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_UPDATE_METADATA):
        {
            bap_uc_cli_ase_proc_continue_update_metadata(p_ase_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_DISABLE):
        {
            bap_uc_cli_ase_proc_continue_disable(p_ase_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_RELEASE):
        {
            bap_uc_cli_ase_proc_continue_release(p_ase_info, status, event);
        } break;

        default:
        {
            // Nothing to do
        } break;
    }
}

/**
 ****************************************************************************************
 * @brief Continue Configure QoS procedure for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_stream_proc_continue_configure_qos(bap_uc_cli_stream_t* p_stream_info, uint16_t status,
                                                            uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
    {
        // Indicate if procedure must be continued for ASEs
        bool continue_proc_ase = false;
        // Pointer to ASE information structure
        bap_uc_cli_ase_t* p_ase_info;
        // Direction
        uint8_t direction;

        if (status == GAF_ERR_NO_ERROR)
        {
            switch (p_stream_info->proc_state)
            {
                case (BAP_UC_CLI_STREAM_CONFIGURE_QOS_WAIT_IAP):
                {
                    if (event == BAP_UC_CLI_EVT_IAP_ACCESS)
                    {
                        // Pointer to Group information structure
                        bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[p_stream_info->grp_lid];
                        // IAP unicast stream parameters
                        iap_us_param_t us_param;
                        // PHY
                        uint8_t phy = 0;

                        // Initialize stream parameters
                        memset(&us_param, 0, sizeof(iap_us_param_t));

                        for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
                        {
                            // ASE local index
                            uint8_t ase_lid = p_stream_info->ase_lid[direction];

                            if (ase_lid != GAF_INVALID_LID)
                            {
                                p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                                if (direction == GAF_DIRECTION_SINK)
                                {
                                    us_param.rtn_m2s = p_ase_info->qos_cfg.retx_nb;
                                    us_param.common.max_sdu_m2s = p_ase_info->qos_cfg.max_sdu_size;
                                    us_param.common.phy_m2s = p_ase_info->qos_cfg.phy;
                                    phy = us_param.common.phy_m2s;
                                }
                                else
                                {
                                    us_param.rtn_s2m = p_ase_info->qos_cfg.retx_nb;
                                    us_param.common.max_sdu_s2m = p_ase_info->qos_cfg.max_sdu_size;
                                    us_param.common.phy_s2m = p_ase_info->qos_cfg.phy;
                                    phy = us_param.common.phy_s2m;
                                }
                            }
                        }

                        if (us_param.common.phy_m2s == 0)
                        {
                            us_param.common.phy_m2s = phy;
                        }
                        else if (us_param.common.phy_s2m == 0)
                        {
                            us_param.common.phy_s2m = phy;
                        }

                        // Provide configuration to IAP
                        status = iap_us_config(p_grp_info->iap_group_lid, &us_param,
                                               p_stream_info->cis_id, &p_stream_info->iap_stream_lid);

                        if (status == IAP_ERR_NO_ERROR)
                        {
                            // Request IAP to configure the stream
                            status = iap_ug_update(p_grp_info->iap_group_lid);

                            if (status == IAP_ERR_NO_ERROR)
                            {
                                // Update procedure state
                                p_stream_info->proc_state = BAP_UC_CLI_STREAM_CONFIGURE_QOS_WAIT_ADD_CIS;

                                // IAP is now busy
                                SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 1);
                            }
                        }
                    }
                } break;

                // case (BAP_UC_CLI_STREAM_CONFIGURE_QOS_WAIT_ADD_CIS):
                default:
                {
                    if (event == BAP_UC_CLI_EVT_CIS_ADDED)
                    {
                        // Pointer to Buffer
                        co_buf_t* p_buf = NULL;

                        for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
                        {
                            // ASE local index
                            uint8_t ase_lid = p_stream_info->ase_lid[direction];

                            if (ase_lid != GAF_INVALID_LID)
                            {
                                p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                                if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
                                {
                                    // Prepare the Buffer used to write ASE Control Point characteristic
                                    status = bap_uc_cli_buf_prepare_cp_qos(&p_buf, p_ase_info, p_stream_info);

                                    if (status != GAF_ERR_NO_ERROR)
                                    {
                                        break;
                                    }
                                }
                            }
                        }

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            // Pointer to Connection information structure
                            bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[p_stream_info->con_lid];

                            // Insert the buffer in the write queue
                            co_list_push_back(&p_con_info->queue_write, &p_buf->hdr);

                            // Delay handling of write queue content
                            co_djob_reg(&p_con_info->djob_write);
                        }

                        // Update procedure state
                        continue_proc_ase = true;
                    }
                } break;
            }
        }

        if ((status != GAF_ERR_NO_ERROR)
                || (continue_proc_ase))
        {
            for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
            {
                // ASE local index
                uint8_t ase_lid = p_stream_info->ase_lid[direction];

                if (ase_lid != GAF_INVALID_LID)
                {
                    p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                    // Continue ASE procedure
                    bap_uc_cli_ase_proc_continue_configure_qos(p_ase_info, status, event);
                }
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue Enable procedure for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_stream_proc_continue_enable(bap_uc_cli_stream_t* p_stream_info, uint16_t status,
                                                     uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
    {
        // Indicate if procedure must be continued for ASEs
        bool continue_proc_ase = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            switch (p_stream_info->proc_state)
            {
                case (BAP_UC_CLI_STREAM_ENABLE_WAIT_IAP_ACCESS):
                {
                    if (event == BAP_UC_CLI_EVT_IAP_ACCESS)
                    {
                        // Inform IAP about BLE connection on which the stream must be started
                        status = iap_us_bind(p_stream_info->iap_stream_lid, p_stream_info->con_lid);

                        if (status == IAP_ERR_NO_ERROR)
                        {
                            // Pointer to Group information structure
                            bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[p_stream_info->grp_lid];

                            // Enable the stream
                            status = iap_us_enable(p_grp_info->iap_group_lid);

                            if (status == IAP_ERR_NO_ERROR)
                            {
                                // Update procedure state
                                p_stream_info->proc_state = BAP_UC_CLI_STREAM_ENABLE_WAIT_CIS_ESTAB;

                                // IAP is now busy
                                SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 1);
                            }
                        }
                    }
                } break;

                // case (BAP_UC_CLI_STREAM_ENABLE_WAIT_CIS_ESTAB):
                default:
                {
                    if (event == BAP_UC_CLI_EVT_CIS_ESTABLISHED)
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
                    bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                    // Continue ASE procedure
                    bap_uc_cli_ase_proc_continue_enable(p_ase_info, status, event);
                }
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue Disable procedure for a Stream
 *
 * @param[in] p_stream_info     Pointer to Stream information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_stream_proc_continue_disable(bap_uc_cli_stream_t* p_stream_info, uint16_t status,
                                                      uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
    {
        // Indicate if procedure must be continued for ASEs
        bool continue_proc_ase = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            switch (p_stream_info->proc_state)
            {
                case (BAP_UC_CLI_STREAM_DISABLE_WAIT_IAP_ACCESS):
                {
                    if (event == BAP_UC_CLI_EVT_IAP_ACCESS)
                    {
                        // Disconnect the CIS
                        status = iap_us_disable(p_stream_info->iap_stream_lid);

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            // Update procedure state
                            p_stream_info->proc_state = BAP_UC_CLI_STREAM_DISABLE_WAIT_CIS_DISC;

                            // IAP is now busy
                            SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 1);

                            // Disconnection is expected
                            SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_DISC_EXPECTED, 1);
                        }
                    }
                } break;

                // case (BAP_UC_CLI_STREAM_DISABLE_WAIT_CIS_DISC):
                default:
                {
                    if (event == BAP_UC_CLI_EVT_CIS_DISCONNECTED)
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
                    bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                    // End procedure
                    bap_uc_cli_ase_proc_continue_disable(p_ase_info, status, event);
                }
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
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_stream_proc_continue_release(bap_uc_cli_stream_t* p_stream_info, uint16_t status,
                                                      uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
    {
        // Indicate if procedure must be continued for ASEs
        bool continue_proc_ase = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            switch (p_stream_info->proc_state)
            {
                case (BAP_UC_CLI_STREAM_RELEASE_WAIT_IAP_ACCESS):
                {
                    if (event == BAP_UC_CLI_EVT_IAP_ACCESS)
                    {
                        // Disconnect the CIS
                        status = iap_us_disable(p_stream_info->iap_stream_lid);

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            // Update procedure state
                            p_stream_info->proc_state = BAP_UC_CLI_STREAM_RELEASE_WAIT_CIS_DISC;

                            // IAP is now busy
                            SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 1);

                            // Disconnection is expected
                            SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_DISC_EXPECTED, 1);
                        }
                    }
                } break;

                // case (BAP_UC_CLI_STREAM_RELEASE_WAIT_CIS_DISC):
                default:
                {
                    if (event == BAP_UC_CLI_EVT_CIS_DISCONNECTED)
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
                    bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                    // End procedure
                    bap_uc_cli_ase_proc_continue_release(p_ase_info, status, event);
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
__STATIC void bap_uc_cli_stream_proc_continue_get_quality(bap_uc_cli_stream_t* p_stream_info, uint16_t status,
                                                          uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
    {
        // Indicate if procedure is finished
        bool finished = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            if (p_stream_info->proc_state == BAP_UC_CLI_STREAM_GET_QUALITY_WAIT_IAP)
            {
                if (event == BAP_UC_CLI_EVT_IAP_ACCESS)
                {
                    status = iap_gen_get_quality(p_stream_info->iap_stream_lid);

                    if (status == IAP_ERR_NO_ERROR)
                    {
                        // Update procedure state
                        p_stream_info->proc_state = BAP_UC_CLI_STREAM_GET_QUALITY_WAIT_QUALITY;

                        // IAP is now busy
                        SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 1);
                    }
                }
            }
            else // if (p_stream_info->proc_state == BAP_UC_CLI_STREAM_GET_QUALITY_WAIT_QUALITY)
            {
                finished = true;
            }
        }

        if ((finished = true)
                || (status != GAF_ERR_NO_ERROR))
        {
            // Stream is no longer busy
            SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 0);

            if (finished == false)
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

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
 * @param[in] event             Event
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_stream_proc_continue_vs_set_trigger(bap_uc_cli_stream_t* p_stream_info, uint16_t status,
                                                             uint8_t event)
{
    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
    {
        // Indicate if procedure is finished
        bool finished = false;

        if (status == GAF_ERR_NO_ERROR)
        {
            if (p_stream_info->proc_state == BAP_UC_CLI_STREAM_VS_SET_TRIGGER_WAIT_IAP)
            {
                if (event == BAP_UC_CLI_EVT_IAP_ACCESS)
                {
                    // Update procedure state
                    p_stream_info->proc_state = BAP_UC_CLI_STREAM_VS_SET_TRIGGER_WAIT_END;

                    // Start IAP VS Set Trigger procedure
                    status = iap_dp_vs_set_trigger(p_stream_info->iap_stream_lid, IAP_DP_DIRECTION_OUTPUT,
                                                   GETB(p_stream_info->status_bf,
                                                        BAP_UC_CLI_STREAM_STATUS_VS_SET_TRIGGER_ENABLE),
                                                   p_stream_info->vs_trigger_offset_us);

                    if (status == IAP_ERR_NO_ERROR)
                    {
                        // IAP is now busy
                        SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 1);
                    }
                }
            }
            else // if (p_stream_info->proc_state == BAP_UC_CLI_STREAM_VS_SET_TRIGGER_WAIT_END)
            {
                finished = true;
            }
        }

        if ((finished == true)
                || (status != GAF_ERR_NO_ERROR))
        {
            // Pointer to set of callback for communication with upper layer
            const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

            // Stream is no longer busy
            SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 0);

            // Inform upper layer about end of procedure for the ASE
            p_cb->cb_cmp_evt(BAP_UC_CLI_VS_SET_TRIGGER, status, 0, p_stream_info->cmd_ase_lid, 0);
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
__STATIC void bap_uc_cli_stream_proc_continue(bap_uc_cli_stream_t* p_stream_info, uint16_t status, uint8_t event)
{
    switch (p_stream_info->proc_type)
    {
        case (BAP_UC_CLI_PROC_TYPE_CONFIGURE_QOS):
        {
            bap_uc_cli_stream_proc_continue_configure_qos(p_stream_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_ENABLE):
        {
            bap_uc_cli_stream_proc_continue_enable(p_stream_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_DISABLE):
        {
            bap_uc_cli_stream_proc_continue_disable(p_stream_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_RELEASE):
        {
            bap_uc_cli_stream_proc_continue_release(p_stream_info, status, event);
        } break;

        case (BAP_UC_CLI_PROC_TYPE_GET_QUALITY):
        {
            bap_uc_cli_stream_proc_continue_get_quality(p_stream_info, status, event);
        } break;

        #if (GAF_VS)
        case (BAP_UC_CLI_PROC_TYPE_VS_SET_TRIGGER):
        {
            bap_uc_cli_stream_proc_continue_vs_set_trigger(p_stream_info, status, event);
        } break;
        #endif //(GAF_VS)

        default:
        {
            // Nothing to do
        } break;
    }
}

/**
 ****************************************************************************************
 * @brief Continue Remove Group procedure for a Group
 *
 * @param[in] p_grp_info        Pointer to Group information structure
 * @param[in] status            Status
 * @param[in] event             Event (@see enum bap_uc_cli_evt)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_grp_proc_continue_remove(bap_uc_cli_grp_t* p_grp_info, uint16_t status, uint8_t event)
{
    // Indicate if procedure is finished
    bool finished = false;

    if (status == GAF_ERR_NO_ERROR)
    {
        // Procedure state
        uint8_t proc_state = GETF(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_PROC_STATE);

        if (proc_state == BAP_UC_CLI_GRP_REMOVE_WAIT_IAP)
        {
            if (event == BAP_UC_CLI_EVT_IAP_ACCESS)
            {
                status = iap_ug_remove(p_grp_info->iap_group_lid);

                if (status == IAP_ERR_NO_ERROR)
                {
                    // Update procedure state
                    SETF(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_PROC_STATE, BAP_UC_CLI_GRP_REMOVE_WAIT_REMOVE);

                    // IAP is now busy
                    SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 1);
                }
            }
        }
        else // if (proc_state == BAP_UC_CLI_GRP_REMOVE_WAIT_REMOVE)
        {
            if (event == BAP_UC_CLI_EVT_GRP_REMOVED)
            {
                finished = true;
            }
        }
    }

    if ((finished = true)
            || (status != GAF_ERR_NO_ERROR))
    {
        // Group is no longer busy
        SETB(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_BUSY, 0);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Group is no longer used
            SETB(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_USED, 0);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for ASE characteristic
 *
 * @param[in] p_con_info        Pointer to connection environment
 * @param[in] p_buf             Pointer to the buffer
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] event             Indicate if value has been receive through an event or through the read procedure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_extract_ase(bap_uc_cli_con_t* p_con_info, co_buf_t* p_buf, uint8_t ase_instance_idx,
                                     bool event)
{
    // Indicate if an error has been raised
    bool error = true;

    // Check length of received data
    if (p_buf->data_len >= BAP_UC_ASE_LEN_MIN)
    {
        do
        {
            // Pointer to set of callback functions for communication with upper layers
            const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = NULL;
            // Pointer to buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Extract mandatory parameters
            uint8_t ase_id = *(p_data + BAP_UC_ASE_ID_POS);
            uint8_t ase_state = *(p_data + BAP_UC_ASE_STATE_POS);

            if ((ase_id == 0)
                    || (ase_state >= BAP_UC_ASE_STATE_MAX))
            {
                break;
            }

            if (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE) == BAP_UC_CLI_CON_STATE_DISCOVERING)
            {
                // Pointer to Audio Stream Control Service content description structure
                bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;

                // Keep ASE ID
                p_ascs_info->char_info[BAP_UC_CHAR_TYPE_ASE + ase_instance_idx].ase_id = ase_id;
            }
            else
            {
                // ASE local index
                uint8_t ase_lid;

                for (ase_lid = 0; ase_lid < p_uc_cli_env->nb_ases_cfg; ase_lid++)
                {
                    // Pointer to ASE information structure
                    bap_uc_cli_ase_t* p_ase_info_loop = &p_uc_cli_env->p_ase_info[ase_lid];

                    if (GETB(p_ase_info_loop->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                            && (p_ase_info_loop->con_lid == p_con_info->con_lid)
                            && (p_ase_info_loop->ase_id == ase_id))
                    {
                        p_ase_info = p_ase_info_loop;
                        break;
                    }
                }
            }

            switch (ase_state)
            {
                case (BAP_UC_ASE_STATE_IDLE):
                {
                    if (p_buf->data_len != BAP_UC_ASE_LEN_MIN)
                    {
                        break;
                    }

                    // Inform upper layer about the received state
                    p_cb->cb_state_empty(p_con_info->con_lid, ase_instance_idx,
                                         (p_ase_info != NULL) ? p_ase_info->ase_lid : GAF_INVALID_LID, ase_state);

                    // No error detected
                    error = false;
                } break;

                case (BAP_UC_ASE_STATE_CODEC_CONFIGURED):
                {
                    if (p_buf->data_len >= (BAP_UC_ASE_LEN_MIN + BAP_UC_ASE_CODEC_LEN_MIN))
                    {
                        // QoS requirement structure
                        bap_qos_req_t qos_req;
                        // Pointer to Codec ID
                        gaf_codec_id_t* p_codec_id;
                        // Length of Codec Specific Configuration
                        uint8_t cfg_len;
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
                        uint8_t direction;

                        // Extract received parameters
                        direction = *(p_data + BAP_UC_ASE_CODEC_DIRECTION_POS);
                        direction--;

                        if (direction >= GAF_DIRECTION_MAX)
                        {
                            break;
                        }

                        qos_req.sdu_intv_min_us
                                        = co_btoh24(co_read24p(p_data + BAP_UC_ASE_CODEC_PREF_SDU_INTV_MIN_POS));
                        qos_req.sdu_intv_max_us
                                        = co_btoh24(co_read24p(p_data + BAP_UC_ASE_CODEC_PREF_SDU_INTV_MAX_POS));
                        qos_req.framing = *(p_data + BAP_UC_ASE_CODEC_PREF_FRAMING_POS);
                        qos_req.phy_bf = *(p_data + BAP_UC_ASE_CODEC_PREF_PHY_POS);
                        qos_req.max_sdu_size = co_btohs(co_read16p(p_data + BAP_UC_ASE_CODEC_PREF_MAX_SDU_SIZE_POS));
                        qos_req.trans_latency_max_ms
                                        = co_btohs(co_read16p(p_data + BAP_UC_ASE_CODEC_PREF_MAX_TRANS_LATENCY_POS));
                        qos_req.retx_nb = *(p_data + BAP_UC_ASE_CODEC_PREF_RETX_NB_POS);
                        qos_req.pres_delay_min_us
                                        = co_btoh24(co_read24p(p_data + BAP_UC_ASE_CODEC_PRES_DELAY_MIN_POS));
                        qos_req.pres_delay_max_us
                                        = co_btoh24(co_read24p(p_data + BAP_UC_ASE_CODEC_PRES_DELAY_MAX_POS));

                        if (bap_codec_check_qos_req(&qos_req) != GAF_ERR_NO_ERROR)
                        {
                            break;
                        }

                        cfg_len = *(p_data + BAP_UC_ASE_CODEC_SPEC_CFG_LEN_POS);

                        if (p_buf->data_len != (BAP_UC_ASE_LEN_MIN + BAP_UC_ASE_CODEC_LEN_MIN + cfg_len))
                        {
                            break;
                        }

                        p_codec_id = (gaf_codec_id_t*)(p_data + BAP_UC_ASE_CODEC_ID_POS);

                        if (bap_codec_unpack_cfg(p_codec_id, cfg_len,
                                                 p_data + BAP_UC_ASE_CODEC_SPEC_CFG_POS, &u_params.lc3_params,
                                                 &u_cfg.lc3_cfg) != GAF_ERR_NO_ERROR)
                        {
                            break;
                        }

                        // Inform upper layer about the received state
                        p_cb->cb_state_codec(p_con_info->con_lid, ase_instance_idx,
                                             (p_ase_info != NULL) ? p_ase_info->ase_lid : GAF_INVALID_LID,
                                             direction, p_codec_id, &qos_req, &u_cfg.lc3_cfg);

                        // No error detected
                        error = false;
                    }
                } break;

                case (BAP_UC_ASE_STATE_QOS_CONFIGURED):
                {
                    if (p_ase_info != NULL)
                    {
                        if (p_buf->data_len == (BAP_UC_ASE_LEN_MIN + BAP_UC_ASE_QOS_LEN))
                        {
                            // QoS configuration structure
                            bap_qos_cfg_t qos_cfg;
                            // Pointer to Stream information structure
                            bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];
                            // Pointer to Group information structure
                            bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[p_stream_info->grp_lid];
                            // CIS ID
                            uint8_t cis_id = *(p_data + BAP_UC_ASE_QOS_CIG_ID_POS);
                            // CIG ID
                            uint8_t cig_id = *(p_data + BAP_UC_ASE_QOS_CIS_ID_POS);

                            // Check CIS ID and CIG ID
                            if ((p_stream_info->cis_id != cis_id)
                                    || (p_grp_info->cig_id != cig_id))
                            {
                                break;
                            }

                            // Extract received parameters
                            qos_cfg.framing = *(p_data + BAP_UC_ASE_QOS_FRAMING_POS);
                            qos_cfg.retx_nb = *(p_data + BAP_UC_ASE_QOS_RETX_NB_POS);
                            qos_cfg.phy = *(p_data + BAP_UC_ASE_QOS_PHY_POS);
                            qos_cfg.max_sdu_size = co_btohs(co_read16p(p_data + BAP_UC_ASE_QOS_MAX_SDU_SIZE_POS));
                            qos_cfg.trans_latency_ms = co_btohs(co_read16p(p_data + BAP_UC_ASE_QOS_TRANS_LATENCY_POS));
                            qos_cfg.pres_delay_us = co_btoh24(co_read24p(p_data + BAP_UC_ASE_QOS_PRES_DELAY_POS));
                            qos_cfg.sdu_intv_us = co_btoh24(co_read24p(p_data + BAP_UC_ASE_QOS_SDU_INTV_POS));

                            // Check received parameters
                            if (bap_codec_check_qos_cfg(&qos_cfg) != GAF_ERR_NO_ERROR)
                            {
                                break;
                            }

                            // Inform upper layer about the received state
                            p_cb->cb_state_qos(p_ase_info->ase_lid, &qos_cfg);

                            // No error detected
                            error = false;
                        }
                    }
                } break;

                case (BAP_UC_ASE_STATE_ENABLING):
                case (BAP_UC_ASE_STATE_STREAMING):
                case (BAP_UC_ASE_STATE_DISABLING):
                {
                    if (p_ase_info != NULL)
                    {
                        if (p_buf->data_len >= (BAP_UC_ASE_LEN_MIN + BAP_UC_ASE_METADATA_LEN_MIN))
                        {
                            // Metadata configuration structure
                            bap_metadata_cfg_ptr_t metadata_cfg;
                            // Pointer to Stream information structure
                            bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];
                            // Pointer to Group information structure
                            bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[p_stream_info->grp_lid];
                            // CIS ID
                            uint8_t cis_id = *(p_data + BAP_UC_ASE_METADATA_CIG_ID_POS);
                            // CIG ID
                            uint8_t cig_id = *(p_data + BAP_UC_ASE_METADATA_CIS_ID_POS);
                            // Length of Codec Specific Configuration
                            uint8_t metadata_len = *(p_data + BAP_UC_ASE_METADATA_METADATA_LEN_POS);

                            // Check CIS ID and CIG ID
                            if ((p_stream_info->cis_id != cis_id)
                                    || (p_grp_info->cig_id != cig_id))
                            {
                                error = true;
                                break;
                            }

                            if (p_buf->data_len != (BAP_UC_ASE_LEN_MIN + BAP_UC_ASE_METADATA_LEN_MIN + metadata_len))
                            {
                                break;
                            }

                            if (bap_codec_unpack_cfg_metadata(&metadata_cfg, metadata_len,
                                                              p_data + BAP_UC_ASE_METADATA_METADATA_POS)
                                                                                        != GAF_ERR_NO_ERROR)
                            {
                                break;
                            }

                            // Inform upper layer about the received state
                            p_cb->cb_state_metadata(p_ase_info->ase_lid, ase_state, &metadata_cfg);

                            if (ase_state == BAP_UC_ASE_STATE_DISABLING)
                            {
                                if ((p_ase_info->ase_state == BAP_UC_ASE_STATE_ENABLING)
                                        || (p_ase_info->ase_state == BAP_UC_ASE_STATE_STREAMING))
                                {
                                    if (!GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY)
                                            && !GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                                    {
                                        // Start Disable procedure
                                        p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_DISABLE;
                                        p_stream_info->proc_state = BAP_UC_CLI_STREAM_DISABLE_WAIT_IAP_ACCESS;
                                        SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 1);
                                        p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_DISABLE;
                                        p_ase_info->proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_DISABLING;
                                        SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);
                                    }
                                }
                            }
                        }

                        error = false;
                    }
                } break;

                //case (BAP_UC_ASE_STATE_RELEASING):
                default:
                {
                    if (p_buf->data_len != BAP_UC_ASE_LEN_MIN)
                    {
                        break;
                    }

                    // Inform upper layer about the received state
                    p_cb->cb_state_empty(p_con_info->con_lid, ase_instance_idx,
                                         (p_ase_info != NULL) ? p_ase_info->ase_lid : GAF_INVALID_LID, ase_state);

                    if (p_ase_info == NULL)
                    {
                        break;
                    }

                    if (!GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
                    {
                        // Pointer to Stream information structure
                        bap_uc_cli_stream_t* p_stream_info = NULL;

                        if (p_ase_info->ase_state >= BAP_UC_ASE_STATE_QOS_CONFIGURED)
                        {
                            p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                            if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                            {
                                break;
                            }

                            p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_RELEASE;
                            p_stream_info->proc_state = BAP_UC_CLI_STREAM_RELEASE_WAIT_IAP_ACCESS;
                            SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 1);
                        }

                        // Start Release procedure
                        p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_RELEASE;
                        p_ase_info->proc_state = BAP_UC_CLI_ASE_RELEASE_WAIT_RELEASING;
                        SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);
                    }

                    // No error detected
                    error = false;
                } break;
            }

            if (error == false)
            {
                if (p_ase_info != NULL)
                {
                    // Store the received state
                    p_ase_info->ase_state = ase_state;

                    // Continue ASE procedure
                    bap_uc_cli_ase_proc_continue(p_ase_info, GAF_ERR_NO_ERROR, BAP_UC_CLI_EVT_RX_STATE);
                }
            }
        } while (0);
    }

    if (error && !event)
    {
        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_ERROR, 1);
    }
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for ASE Control Point characteristic
 *
 * @param[in] p_con_info     Pointer to connection environment
 * @param[in] p_buf          Pointer to the buffer
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_extract_cp(bap_uc_cli_con_t* p_con_info, co_buf_t* p_buf)
{
    // Check length of received data
    if (p_buf->data_len >= (BAP_UC_CP_NTF_LEN_MIN + BAP_UC_CP_NTF_PER_ASE_LEN))
    {
        do
        {
            // Pointer to buffer data part
            uint8_t* p_data = co_buf_data(p_buf);
            // Extract mandatory parameters
            uint8_t opcode = *(p_data + BAP_UC_CP_NTF_OPCODE_POS);
            uint8_t nb_ases = *(p_data + BAP_UC_CP_NTF_NB_ASES_POS);
            // Counter
            uint8_t cnt;

            if ((opcode < BAP_UC_OPCODE_MIN)
                    || (opcode >= BAP_UC_OPCODE_MAX)
                    || (nb_ases == 0)
                    || (nb_ases > p_con_info->nb_ases)
                    || (p_buf->data_len < (BAP_UC_CP_NTF_LEN_MIN + (nb_ases * BAP_UC_CP_NTF_PER_ASE_LEN))))
            {
                break;
            }

            p_data += BAP_UC_CP_NTF_LEN_MIN;

            for (cnt = 0; cnt < nb_ases; cnt++)
            {
                // Response code
                uint8_t rsp_code = *(p_data + BAP_UC_CP_NTF_RSP_CODE_POS);

                if (rsp_code != BAP_UC_CP_RSP_CODE_SUCCESS)
                {
                    // ASE ID
                    uint8_t ase_id = *(p_data + BAP_UC_CP_NTF_ASE_ID_POS);

                    if (ase_id != 0)
                    {
                        // Reason
                        uint8_t reason = *(p_data + BAP_UC_CP_NTF_REASON_POS);
                        // ASE instance index
                        uint8_t ase_instance_idx = 0;
                        // Pointer to ASE information structure
                        bap_uc_cli_ase_t* p_ase_info = NULL;

                        if (bap_uc_cli_ase_seek_id(p_con_info, ase_id, &ase_instance_idx,
                                                   &p_ase_info) == GAF_ERR_NO_ERROR)
                        {
                            // Pointer to set of callback functions for communication with upper layers
                            const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

                            // Inform the upper layer about the error
                            p_cb->cb_error(p_ase_info->ase_lid, opcode, rsp_code, reason);

                            if (p_ase_info != NULL)
                            {
                                // Continue ASE procedure
                                bap_uc_cli_ase_proc_continue(p_ase_info, GAF_ERR_FAILED, BAP_UC_CLI_EVT_CP_ERR);
                            }
                        }
                    }
                }

                p_data += BAP_UC_CP_NTF_PER_ASE_LEN;
            }
        } while (0);
    }
}

/**
 ****************************************************************************************
 * @brief Check if BAP Unicast Client module can be enabled for a connection
 *
 * @param[in] con_lid      Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_check_enable(uint8_t con_lid)
{
    // Check that provided connection index is valid
    uint16_t status;

    if (p_uc_cli_env != NULL)
    {
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Get pointer to environment for the indicated connection
            bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

            // Check that module is not already enabled for this connection
            if (p_con_info != NULL)
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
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
 * @brief Check if a command can be handled for a connection
 *
 * @param[in] con_lid        Connection local index
 * @param[out] pp_con_info   Pointer at which Connection environment structure is returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_check_command(uint8_t con_lid, bap_uc_cli_con_t** pp_con_info)
{
    // Check that provided connection index is valid
    uint16_t status;

    if (p_uc_cli_env != NULL)
    {
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Get pointer to environment for the indicated connection
            bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

            // Check that module is not already enabled for this connection
            if ((p_con_info != NULL)
                    && (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE) == BAP_UC_CLI_CON_STATE_READY))
            {
                *pp_con_info = p_con_info;
            }
            else
            {
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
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
 * @brief Check if provided service information for Audio Stream Control service are valid
 *
 * @param[in] p_ascs_info       Pointer to structure describing content of discovered Audio Stream Control Service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_check_ascs(bap_uc_cli_ascs_t* p_ascs_info)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    do
    {
        // Characteristic type
        uint8_t char_type;

        // Check service information
        if ((p_ascs_info->svc_info.shdl == GATT_INVALID_HDL)
                || (p_ascs_info->svc_info.ehdl == GATT_INVALID_HDL)
                || (p_ascs_info->svc_info.ehdl <= p_ascs_info->svc_info.shdl)
                || (p_ascs_info->nb_ases == 0))
        {
            status = PRF_ERR_STOP_DISC_CHAR_MISSING;
            break;
        }

        // Check characteristic information
        for (char_type = 0; char_type < (BAP_UC_CHAR_TYPE_ASE + p_ascs_info->nb_ases); char_type++)
        {
            if (p_ascs_info->char_info[char_type].val_hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                break;
            }

            if (p_ascs_info->char_info[char_type].desc_hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_STOP_DISC_WRONG_CHAR_PROP;
                break;
            }
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check if provided ASE information for Audio Stream Control service are valid
 *
 * @param[in] p_ascs_info       Pointer to structure describing content of discovered Audio Stream Control Service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_check_ases(bap_uc_cli_ascs_t* p_ascs_info)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Characteristic type
    uint8_t char_type;

    // Check characteristic information
    for (char_type = BAP_UC_CHAR_TYPE_ASE; char_type < (BAP_UC_CHAR_TYPE_ASE + p_ascs_info->nb_ases); char_type++)
    {
        if (p_ascs_info->char_info[char_type].ase_id == 0)
        {
            status = GAF_ERR_INVALID_ASE_ID;
            break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle discovery of a new instance of the ASE characteristic
 *
 * @param[in] con_lid       Connection local index
 * @param[in] val_hdl       Characteristic value attribute handle
 * @param[in] desc_hdl      Client Characteristic Configuration descriptor handle
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_discovery_ase_found(uint8_t con_lid, uint16_t val_hdl, uint16_t desc_hdl)
{
    do
    {
        // Pointer environment for the indicated connection
        bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];
        // Pointer to Audio Stream Control Service content structure
        bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;
        // Pointer to characteristic information structure to fill
        bap_uc_cli_ascs_char_t* p_char_info;

        // Check if a ASE characteristic has already been found
        if (p_ascs_info->nb_ases != 0)
        {
            // Old size of content description structure
            uint16_t old_size = sizeof(bap_uc_cli_ascs_t)
                            + ((BAP_UC_CHAR_TYPE_ASE + p_ascs_info->nb_ases) * sizeof(bap_uc_cli_ascs_char_t));
            // Size of content structure to allocate
            uint16_t size = old_size + sizeof(bap_uc_cli_ascs_char_t);
            // Allocate a new content structure
            bap_uc_cli_ascs_t* p_ascs_info_new = (bap_uc_cli_ascs_t*)ke_malloc(size, KE_MEM_ENV);

            if (p_ascs_info_new == NULL)
            {
                break;
            }
            else
            {
                // Copy content of the old structure in the new structure
                memcpy(p_ascs_info_new, p_ascs_info, old_size);

                // Get Characteristic information structure to fill
                p_char_info = &p_ascs_info_new->char_info[BAP_UC_CHAR_TYPE_ASE + p_ascs_info->nb_ases];

                // Replace the old content structure
                ke_free(p_ascs_info);
                p_ascs_info = p_ascs_info_new;
                p_con_info->p_ascs_info = p_ascs_info;
            }
        }
        else
        {
            // Get Characteristic information structure to fill
            p_char_info = &p_ascs_info->char_info[BAP_UC_CHAR_TYPE_ASE];
        }

        // Update number of found ASEs
        p_ascs_info->nb_ases++;

        // Keep information
        p_char_info->val_hdl = val_hdl;
        p_char_info->desc_hdl = desc_hdl;
        p_char_info->ase_id = 0;
    } while (0);
}

/**
 ****************************************************************************************
 * @brief Seek for instances of ASE characteristic in attributes exposed by a server device
 *
 * @param[in] con_lid       Connection local index
 * @param[in] hdl           First handle value of provided list of attributes
 * @param[in] nb_att        Number of attributes
 * @param[in] p_atts        Pointer to attribute information
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_discovery_seek_ase(uint8_t con_lid, uint16_t hdl, uint8_t nb_att,
                                            const gatt_svc_att_t *p_atts)
{
    // Counter
    uint8_t att_idx;

    // Loop over all attributes and seek for instances of ASE characteristic
    for (att_idx = 0; att_idx < nb_att ; att_idx++)
    {
        if (p_atts[att_idx].att_type == GATT_ATT_CHAR)
        {
            // Keep attribute
            uint16_t val_hdl = p_atts[att_idx].info.charac.val_hdl;
            uint8_t  prop = p_atts[att_idx].info.charac.prop;
            uint16_t desc_hdl = GATT_INVALID_HDL;

            if (!gatt_uuid16_comp(p_atts[att_idx].uuid, p_atts[att_idx].uuid_type, GATT_CHAR_ASE))
            {
                continue;
            }

            // Check properties
            if ((prop & (PROP(N) & PROP(RD))) != (PROP(N) & PROP(RD)))
            {
                continue;
            }

            // Discover Client Characteristic Configuration descriptor
            do
            {
                // Move to the next attribute
                att_idx++;

                if (p_atts[att_idx].att_type == GATT_ATT_DESC)
                {
                    if (gatt_uuid16_comp(p_atts[att_idx].uuid,
                                         p_atts[att_idx].uuid_type, GATT_DESC_CLIENT_CHAR_CFG))
                    {
                        desc_hdl = hdl + att_idx;
                        break;
                    }
                }
            } while ((att_idx < (nb_att - 1))
                        && (p_atts[att_idx].att_type != GATT_ATT_CHAR)
                        && (p_atts[att_idx].att_type != GATT_ATT_INCL_SVC));

            if (desc_hdl != GATT_INVALID_HDL)
            {
                // Handle discovery of a new ASE characteristic
                bap_uc_cli_discovery_ase_found(con_lid, val_hdl, desc_hdl);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue discovery procedure
 *
 * @param[in] p_con_info    Pointer to Connection information structure
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_discovery_continue(bap_uc_cli_con_t* p_con_info, uint16_t status)
{
    // Indicate if procedure is finished or not
    bool finished = false;
    // Pointer to Audio Stream Control Service description structure
    bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;

    if (GETB(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_ERROR))
    {
        status = GAF_ERR_DISC_ERROR;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        do
        {
            // Discovery state
            uint8_t disc_state = GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_DISC_STATE);

            if (disc_state == BAP_UC_CLI_DISC_STATE_SVC)
            {
                // Jump to next state
                SETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_DISC_STATE, BAP_UC_CLI_DISC_STATE_READ);
                p_con_info->char_type = BAP_UC_CHAR_TYPE_ASE;
            }
            else if (disc_state == BAP_UC_CLI_DISC_STATE_READ)
            {
                if (p_con_info->char_type < (BAP_UC_CHAR_TYPE_ASE + p_ascs_info->nb_ases))
                {
                    // Read ASE characteristic
                    status = bap_uc_cli_read_ase(p_con_info, p_con_info->char_type, BAP_UC_CLI_CMD_TYPE_GET_STATE,
                                                 false, true);
                    p_con_info->char_type++;
                    break;
                }
                else
                {
                    // Check ASE IDs
                    status = bap_uc_cli_check_ases(p_ascs_info);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Jump to next state
                        SETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_DISC_STATE, BAP_UC_CLI_DISC_STATE_CFG);
                        p_con_info->char_type = BAP_UC_CHAR_TYPE_CP;
                    }
                }
            }
            else // if (disc_state == BAP_UC_CLI_DISC_STATE_CFG)
            {
                if (p_con_info->char_type < (BAP_UC_CHAR_TYPE_ASE + p_ascs_info->nb_ases))
                {
                    // Client configuration
                    uint16_t cli_cfg = co_htobs(PRF_CLI_START_NTF);
                    // Handle of attribute to write
                    uint16_t hdl = p_ascs_info->char_info[p_con_info->char_type].desc_hdl;
                    // Dummy parameter provided to GATT
                    uint16_t dummy = 0;

                    SETF(dummy, BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE, p_con_info->char_type);
                    SETF(dummy, BAP_UC_CLI_GATT_DUMMY_CMD_TYPE, BAP_UC_CLI_CMD_TYPE_DISCOVER);

                    // Inform GATT that an attribute needs to be written
                    status = prf_gatt_write(p_con_info->con_lid, p_uc_cli_env->user_lid, dummy,
                                            GATT_WRITE, hdl, PRF_CCC_DESC_LEN, (uint8_t *)&cli_cfg);
                    p_con_info->char_type++;
                }
                else
                {
                    finished = true;
                }
                break;
            }
        } while (1);
    }

    if ((finished == true)
            || (status != GAF_ERR_NO_ERROR))
    {
        // Keep connection local index
        uint8_t con_lid = p_con_info->con_lid;
        // Pointer to set of callback for communication with upper layer
        const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to READY state for the connection
            SETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE, BAP_UC_CLI_CON_STATE_READY);

            // Register for reception of events
            gatt_cli_event_register(con_lid, p_uc_cli_env->user_lid,
                                    p_ascs_info->svc_info.shdl, p_ascs_info->svc_info.ehdl);

            // Set total number of discovered ASEs
            p_con_info->nb_ases = p_ascs_info->nb_ases;

            // Inform upper layer about content of service with ASE IDs
            p_cb->cb_bond_data(con_lid, p_con_info->p_ascs_info);
        }
        else
        {
            // Free the connection environment
            bap_uc_cli_free_con_info(p_con_info);
            p_uc_cli_env->p_con_info[con_lid] = NULL;
        }

        // Inform upper layer about command handling completion
        p_cb->cb_cmp_evt(BAP_UC_CLI_DISCOVER, status, con_lid, 0, 0);
    }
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
__STATIC void bap_uc_cli_gatt_cb_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Get Connection information structure
    bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if ((p_con_info != NULL)
            && (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE) == BAP_UC_CLI_CON_STATE_DISCOVERING)
            && (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_DISC_STATE) == BAP_UC_CLI_DISC_STATE_SVC))
    {
        if (status == GAF_ERR_NO_ERROR)
        {
            // Check content of service
            status = bap_uc_cli_check_ascs(p_con_info->p_ascs_info);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

                // Inform upper layer about content of service without ASE IDs
                p_cb->cb_bond_data(con_lid, p_con_info->p_ascs_info);
            }
        }

        // Continue discovery procedure
        bap_uc_cli_discovery_continue(p_con_info, status);
    }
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
__STATIC void bap_uc_cli_gatt_cb_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Get Connection information structure
    bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info != NULL)
    {
        if ((status == CO_ERROR_NO_ERROR)
                && GETB(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_ERROR))
        {
            status = GAF_ERR_READ_ERROR;
        }

        // Clear read error bit
        SETB(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_ERROR, 0);

        if (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE) == BAP_UC_CLI_CON_STATE_DISCOVERING)
        {
            // Continue discovery procedure
            bap_uc_cli_discovery_continue(p_con_info, status);
        }
        else
        {
            // Characteristic type
            uint8_t char_type = GETF(dummy, BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE);

            #if (GAF_DBG)
            if (!GETB(dummy, BAP_UC_CLI_GATT_DUMMY_READ_LOCAL))
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;
                // Command code
                uint16_t cmd_code;

                #if (GAF_DBG)
                if (GETF(dummy, BAP_UC_CLI_GATT_DUMMY_CMD_TYPE) == BAP_UC_CLI_CMD_TYPE_GET_CFG)
                {
                    cmd_code = BAP_UC_CLI_GET_CFG;

                    // Use of attribute is no more busy
                    p_con_info->desc_busy_bf &= ~CO_BIT(char_type);
                }
                else
                #endif //(GAF_DBG)
                {
                    cmd_code = BAP_UC_CLI_GET_STATE;

                    // Use of attribute is no more busy
                    p_con_info->char_busy_bf &= ~CO_BIT(char_type);
                }

                // Inform upper layer about command handling completion
                p_cb->cb_cmp_evt(cmd_code, status, con_lid, char_type - BAP_UC_CHAR_TYPE_ASE, 0);
            }
            else
            #endif //(GAF_DBG)
            {
                if ((status != GAF_ERR_NO_ERROR)
                        && GETB(dummy, BAP_UC_CLI_GATT_DUMMY_READ_TIMEOUT))
                {
                    // ASE instance index
                    uint8_t ase_instance_idx = char_type - BAP_UC_CHAR_TYPE_ASE;
                    // ASE local index
                    uint8_t ase_lid;

                    for (ase_lid = 0; ase_lid < p_uc_cli_env->nb_ases_cfg; ase_lid++)
                    {
                        // Pointer to ASE information structure
                        bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                        if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                                && (p_ase_info->con_lid == con_lid)
                                && (p_ase_info->ase_instance_idx == ase_instance_idx))
                        {
                            // Continue ASE procedure, ASE state won't be updated
                            bap_uc_cli_ase_proc_continue(p_ase_info, status, BAP_UC_CLI_EVT_RX_STATE);
                            break;
                        }
                    }
                }
            }
        }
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
__STATIC void bap_uc_cli_gatt_cb_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Get Connection information structure
    bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info != NULL)
    {
        if (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE) == BAP_UC_CLI_CON_STATE_DISCOVERING)
        {
            // Continue the Discovery procedure
            bap_uc_cli_discovery_continue(p_con_info, status);
        }
        else
        {
            #if (GAF_DBG)
            // Command type
            uint16_t cmd_type = GETF(dummy, BAP_UC_CLI_GATT_DUMMY_CMD_TYPE);

            if (cmd_type == BAP_UC_CLI_CMD_TYPE_SET_CFG)
            {
                // Pointer to set of callback for communication with upper layer
                const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;
                // Characteristic type
                uint8_t char_type = GETF(dummy, BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE);

                // Use of attribute is no more busy
                p_con_info->desc_busy_bf &= ~CO_BIT(char_type);

                // Inform upper layer about command completion
                p_cb->cb_cmp_evt(BAP_UC_CLI_SET_CFG, status, con_lid, 0, char_type);
            }
            else
            #endif //(GAF_DBG)
            {
                // ASE local index
                uint8_t ase_lid;

                for (ase_lid = 0; ase_lid < p_uc_cli_env->nb_ases_cfg; ase_lid++)
                {
                    // Pointer to ASE information structure
                    bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                            && (p_ase_info->con_lid == con_lid)
                            && GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_WR_CP))
                    {
                        // ASE Control Point characteristic has been written for the ASE
                        SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_WR_CP, 0);

                        if (status != GAF_ERR_NO_ERROR)
                        {
                            // Continue ASE procedure, ASE state won't be updated
                            bap_uc_cli_ase_proc_continue(p_ase_info, status, BAP_UC_CLI_EVT_RX_STATE);
                        }
                    }
                }

                // ASE Control Point characteristic is no more being written
                SETB(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_WR_CP, 0);

                // Delay handling of write queue content
                co_djob_reg(&p_con_info->djob_write);
            }
        }
    }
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
__STATIC void bap_uc_cli_gatt_cb_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                     uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Get Connection information structure
    bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

    // Also check that reception of service information was expected
    if ((p_con_info != NULL)
            && (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE) == BAP_UC_CLI_CON_STATE_DISCOVERING)
            && (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_DISC_STATE) == BAP_UC_CLI_DISC_STATE_SVC))
    {
        // Parsed discovery information for the service
        prf_char_t char_info[BAP_UC_CHAR_TYPE_ASE];
        prf_desc_t desc_info[BAP_UC_DESC_TYPE_CCC_ASE];
        // Pointer to Audio Stream Control Service description structure
        bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;
        // Characteristic type
        uint8_t char_type;

        // Initialize discovery information structures
        memset(&char_info[0], 0, BAP_UC_CHAR_TYPE_ASE * sizeof(prf_char_t));
        memset(&desc_info[0], 0, BAP_UC_DESC_TYPE_CCC_ASE * sizeof(prf_desc_t));

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_START))
        {
            // Keep start handle of the service
            p_ascs_info->svc_info.shdl = hdl;
        }

        // Extract service content information
        prf_extract_svc_info(hdl, nb_att, p_atts,
                             BAP_UC_CHAR_TYPE_ASE, &bap_uc_cli_ascs_char[0], &char_info[0],
                             BAP_UC_DESC_TYPE_CCC_ASE, &bap_uc_cli_ascs_desc[0], &desc_info[0]);

        // Reorganize found information
        for (char_type = 0; char_type < BAP_UC_CHAR_TYPE_ASE; char_type++)
        {
            if (char_info[char_type].val_hdl != GATT_INVALID_HDL)
            {
                // Keep characteristic value attribute handle
                p_ascs_info->char_info[char_type].val_hdl = char_info[char_type].val_hdl;
                p_ascs_info->char_info[char_type].desc_hdl = desc_info[char_type].desc_hdl;
            }
        }

        // Seek for instances of ASE characteristic
        bap_uc_cli_discovery_seek_ase(con_lid, hdl, nb_att, p_atts);
        // Service content description structure might have changed
        p_ascs_info = p_con_info->p_ascs_info;

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_END))
        {
            // Update service end handle
            p_ascs_info->svc_info.ehdl = hdl + nb_att - 1;
        }
    }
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
__STATIC void bap_uc_cli_gatt_cb_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                         uint16_t offset, co_buf_t* p_buf)
{
    // Get Connection information structure
    bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

    // Also check that reception of attribute value is expected
    if (p_con_info != NULL)
    {
        // Characteristic type
        uint8_t char_type = GETF(dummy, BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE);
        #if (GAF_DBG)
        // Command type
        uint8_t cmd_type = GETF(dummy, BAP_UC_CLI_GATT_DUMMY_CMD_TYPE);

        if (cmd_type == BAP_UC_CLI_CMD_TYPE_GET_STATE)
        #endif //(GAF_DBG)
        {
            // If local read, process value as if it was an event
            bool event = GETB(dummy, BAP_UC_CLI_GATT_DUMMY_READ_LOCAL) ? true : false;

            // ASE characteristic
            bap_uc_cli_extract_ase(p_con_info, p_buf, char_type - BAP_UC_CHAR_TYPE_ASE, event);
        }
        #if (GAF_DBG)
        else // if (cmd_type == BAP_UC_CLI_CMD_TYPE_GET_CFG)
        {
            // Client Characteristic Configuration descriptor
            bap_uc_cli_extract_cli_cfg(p_con_info, p_buf, char_type);
        }
        #endif //(GAF_DBG)
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called upon reception of an event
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
__STATIC void bap_uc_cli_gatt_cb_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                             uint8_t event_type, bool complete, uint16_t hdl, co_buf_t* p_buf)
{
    // Get Connection information structure
    bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

    // Also check that connection state is correct and that an indication has well been received
    if ((p_con_info != NULL)
            && (GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE) == BAP_UC_CLI_CON_STATE_READY)
            && (event_type == GATT_NOTIFY))
    {
        // Pointer to Audio Stream Control Service content description structure
        bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;

        if (hdl == p_ascs_info->char_info[BAP_UC_CHAR_TYPE_CP].val_hdl)
        {
            // Extract value for ASE Control Point characteristic
            bap_uc_cli_extract_cp(p_con_info, p_buf);
        }
        else
        {
            // ASE instance index
            uint8_t ase_instance_idx;

            for (ase_instance_idx = 0; ase_instance_idx < p_con_info->nb_ases; ase_instance_idx++)
            {
                if (hdl == p_ascs_info->char_info[BAP_UC_CHAR_TYPE_ASE + ase_instance_idx].val_hdl)
                {
                    if (complete)
                    {
                        // Extract value for ASE characteristic
                        bap_uc_cli_extract_ase(p_con_info, p_buf, ase_instance_idx, true);
                    }
                    else
                    {
                        // Read ASE characteristic
                        bap_uc_cli_read_ase(p_con_info, ase_instance_idx, BAP_UC_CLI_CMD_TYPE_GET_STATE,
                                            false, true);
                    }

                    break;
                }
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
__STATIC void bap_uc_cli_gatt_cb_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                             uint16_t shdl, uint16_t ehdl)
{
    do
    {
        // Check that environment for the indicated connection exists
        bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];
        // Pointer to Audio Stream Control Service content description structure
        bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;
        // Pointer to set of callback for communication with upper layer
        const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

        if (p_con_info == NULL)
        {
            break;
        }

        if ((GETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE) == BAP_UC_CLI_CON_STATE_DISCOVERING))
        {
            // Discovery is in progress, cancel it
            gatt_cli_discover_cancel(con_lid, p_uc_cli_env->user_lid, 0);
        }
        else if ((p_ascs_info->svc_info.shdl >= shdl)
                    && (p_ascs_info->svc_info.shdl <= ehdl))
        {
            // Audio Stream Control Service is in the indicating range, unregister from reception of events
            gatt_cli_event_unregister(con_lid, p_uc_cli_env->user_lid,
                                      p_ascs_info->svc_info.shdl, p_ascs_info->svc_info.ehdl);
        }
        else
        {
            break;
        }

        // Act as if a disconnection had occurred on the link
        bap_uc_cli_disconnect(con_lid);

        // Inform the upper layer that a new discovery is needed
        p_cb->cb_svc_changed(p_con_info->con_lid);
    } while (0);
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
__STATIC void bap_uc_cli_iap_cb_cmp_evt(uint8_t intf_lid, uint16_t cmd_code, uint16_t status,
                                        uint8_t group_lid, uint8_t stream_lid)
{
    if (cmd_code == IAP_UG_REMOVE)
    {
        // Pointer to Group information structure
        bap_uc_cli_grp_t* p_grp_info = bap_uc_cli_grp_seek_iap_lid(group_lid);

        if (p_grp_info != NULL)
        {
            // Continue the Remove Group procedure
            bap_uc_cli_grp_proc_continue_remove(p_grp_info, status, BAP_UC_CLI_EVT_GRP_REMOVED);
        }
    }
    else
    {
        // Pointer to Stream information structure
        bap_uc_cli_stream_t* p_stream_info = bap_uc_cli_seek_stream_with_iap_lid(stream_lid);

        if (p_stream_info != NULL)
        {
            // Event
            uint8_t event = 0;

            switch (cmd_code)
            {
                case (IAP_UG_UPDATE):
                {
                    event = BAP_UC_CLI_EVT_CIS_ADDED;
                } break;

                case (IAP_US_ENABLE):
                {
                    event = BAP_UC_CLI_EVT_CIS_ESTABLISHED;
                } break;

                case (IAP_US_DISABLE):
                {
                    event = BAP_UC_CLI_EVT_CIS_DISCONNECTED;
                } break;

                default:
                {
                } break;
            }

            // Continue procedure for the stream
            bap_uc_cli_stream_proc_continue(p_stream_info, status, event);
        }
    }

    // IAP is no more busy
    SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 0);

    // Delay handling of IAP queue content
    co_djob_reg(&p_uc_cli_env->djob_iap);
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
__STATIC void bap_uc_cli_iap_cb_us_enabled(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid,
                                           iap_ug_config_t* p_ug_cfg, iap_us_config_t* p_us_cfg)
{
    // Seek for Stream information structure
    bap_uc_cli_stream_t* p_stream_info = bap_uc_cli_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        // Keep in mind that CIS has been established
        SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB, 1);

        // Inform upper layer about stream establishment
        bap_uc_cli_send_cis_state(p_stream_info);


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
__STATIC void bap_uc_cli_iap_cb_us_disabled(uint8_t intf_lid, uint8_t stream_lid, uint8_t reason)
{
    // Seek for Stream information structure
    bap_uc_cli_stream_t* p_stream_info = bap_uc_cli_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        // Keep in mind that CIS has been disconnected
        SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB, 0);

        // Inform upper layer about stream disconnect
        bap_uc_cli_send_cis_state(p_stream_info);

        // Check if disconnection was expected (meaning locally initiated)
        if (!GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_DISC_EXPECTED))
        {
            // Direction
            uint8_t direction;

            // Start Release procedure for all ASEs belonging to the Stream
            for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
            {
                // ASE local index
                uint8_t ase_lid = p_stream_info->ase_lid[direction];

                if (ase_lid != GAF_INVALID_LID)
                {
                    // Pointer to ASE information structure
                    bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                    // Act as if the ASE had entered in Releasing state and start the Release procedure
                    p_ase_info->ase_state = BAP_UC_ASE_STATE_RELEASING;
                    p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_RELEASE;
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_RELEASE_WAIT_RELEASING;
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);

                    // Continue the Release procedure for the ASE
                    bap_uc_cli_ase_proc_continue_release(p_ase_info, GAF_ERR_NO_ERROR, BAP_UC_CLI_EVT_RX_STATE);
                }
            }
        }

        // Disconnection no more expected
        SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_DISC_EXPECTED, 0);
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
__STATIC void bap_uc_cli_iap_cb_quality(uint8_t intf_lid, uint16_t status, uint8_t stream_lid,
                                        uint32_t tx_unacked_packets, uint32_t tx_flushed_packets,
                                        uint32_t tx_last_subevent_packets, uint32_t retransmitted_packets,
                                        uint32_t crc_error_packets, uint32_t rx_unreceived_packets,
                                        uint32_t duplicate_packets)
{
    // Seek for Stream information structure
    bap_uc_cli_stream_t* p_stream_info = bap_uc_cli_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        // Pointer to set of callback functions for communication with upper layers
        const bap_uc_cli_cb_t* p_cb = p_uc_cli_env->p_cb;

        // Continue the procedure
        bap_uc_cli_stream_proc_continue_get_quality(p_stream_info, status, 0);

        // Inform upper layers about the received quality information
        p_cb->cb_quality_cmp_evt(status, p_stream_info->cmd_ase_lid, tx_unacked_packets, tx_flushed_packets,
                                 tx_last_subevent_packets, retransmitted_packets, crc_error_packets,
                                 rx_unreceived_packets, duplicate_packets);
    }

    // IAP is no more busy
    SETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY, 0);

    // Delay handling of IAP queue content
    co_djob_reg(&p_uc_cli_env->djob_iap);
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
__STATIC void bap_uc_cli_iap_cb_dp_update(uint8_t intf_lid, uint8_t group_lid, uint8_t stream_lid, uint8_t dp_update,
                                          uint8_t direction, uint16_t status)
{
    // Seek for Stream information structure
    bap_uc_cli_stream_t* p_stream_info = bap_uc_cli_seek_stream_with_iap_lid(stream_lid);

    if (p_stream_info != NULL)
    {
        if (dp_update == IAP_DP_UPDATE_SETUP)
        {
            // ASE local index
            uint8_t ase_lid = (direction == IAP_DP_DIRECTION_OUTPUT) ? p_stream_info->ase_lid[GAF_DIRECTION_SRC]
                                                                     : p_stream_info->ase_lid[GAF_DIRECTION_SINK];
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            // Keep in mind that data path has been setup
            SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_DP_SETUP, 1);

            // Continue current procedure
            bap_uc_cli_ase_proc_continue(p_ase_info, status, BAP_UC_CLI_EVT_DP_SETUP);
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
                            ? p_stream_info->ase_lid[GAF_DIRECTION_SRC] : p_stream_info->ase_lid[GAF_DIRECTION_SINK];
                    // Pointer to ASE information structure
                    bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

                    // Keep in mind that data path has been removed
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_DP_SETUP, 0);

                    // Continue current procedure
                    bap_uc_cli_ase_proc_continue(p_ase_info, status, BAP_UC_CLI_EVT_DP_REMOVED);
                }
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function for delayed job used for procedures
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_cb_djob_proc(void* p_env)
{
    // Pointer to Connection information structure
    bap_uc_cli_con_t* p_con_info = (bap_uc_cli_con_t*)p_env;

    if (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_CONFIGURE_QOS)
    {
        // ASE local index
        uint8_t ase_lid;

        for (ase_lid = 0; ase_lid < p_uc_cli_env->nb_ases_cfg; ase_lid++)
        {
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                    && GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY)
                    && GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_START_QOS))
            {
                // Pointer to Stream information structure
                bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_START_QOS, 0);

                if (!GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                {
                    SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 1);

                    // Insert the Stream information structure in the IAP access queue
                    co_list_push_back(&p_uc_cli_env->queue_iap, &p_stream_info->hdr);

                    // Delay handling of IAP queue content
                    co_djob_reg(&p_uc_cli_env->djob_iap);
                }
            }
        }
    }
    else
    {
        // Pointer to prepared buffer
        co_buf_t* p_buf = p_uc_cli_env->p_buf_cp;
        // Pointer to Metadata structure
        bap_uc_cli_buf_metadata_t* p_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);
        // Counter
        uint8_t cnt;

        for (cnt = 0; cnt < p_metadata->nb_ases; cnt++)
        {
            // ASE local index
            uint8_t ase_lid = p_metadata->ase_lid[cnt];
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            if (p_ase_info->stream_lid != GAF_INVALID_LID)
            {
                // Pointer to Stream information structure
                bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                if (!GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                {
                    SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 1);
                }
            }
        }

        // Insert the buffer in the write queue
        co_list_push_back(&p_con_info->queue_write, &p_buf->hdr);

        // Delay handling of write queue content
        co_djob_reg(&p_con_info->djob_write);
    }

    // Clear the procedure type for the delayed job
    p_uc_cli_env->proc_type = BAP_UC_CLI_PROC_TYPE_NONE;
    p_uc_cli_env->p_buf_cp = NULL;
}

/**
 ****************************************************************************************
 * @brief Callback function for delayed job used for IAP queue management
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_cb_djob_iap(void* p_env)
{
    // Check if IAP interface is available
    while (!GETB(p_uc_cli_env->status_bf, BAP_UC_CLI_STATUS_IAP_BUSY)
               && (co_list_pick(&p_uc_cli_env->queue_iap) != NULL))
    {
        struct co_list_hdr *p_hdr = co_list_pop_front(&p_uc_cli_env->queue_iap);

        // Check if structure is a Stream information structure or a Group information structure
        if ((uint32_t)p_hdr < (uint32_t)(p_uc_cli_env->p_grp_info))
        {
            // Pointer to Stream information structure
            bap_uc_cli_stream_t* p_stream_info = (bap_uc_cli_stream_t*)p_hdr;

            // Continue procedure for the stream
            bap_uc_cli_stream_proc_continue(p_stream_info, GAF_ERR_NO_ERROR, BAP_UC_CLI_EVT_IAP_ACCESS);
        }
        else
        {
            // Pointer to Group information structure
            bap_uc_cli_grp_t* p_grp_info = (bap_uc_cli_grp_t*)p_hdr;

            // Continue procedure for the group
            bap_uc_cli_grp_proc_continue_remove(p_grp_info, GAF_ERR_NO_ERROR, BAP_UC_CLI_EVT_IAP_ACCESS);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function for delayed job used for write queue management
 *
 * @param[in] p_env     Pointer to Connection information structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_cb_djob_write(void* p_env)
{
    // Pointer to Connection information structure
    bap_uc_cli_con_t* p_con_info = (bap_uc_cli_con_t*)p_env;

    // Check if IAP interface is available
    while (!GETB(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_WR_CP)
               && (co_list_pick(&p_con_info->queue_write) != NULL))
    {
        // Pointer to Buffer structure
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_con_info->queue_write);
        // Pointer to Metadata structure
        bap_uc_cli_buf_metadata_t* p_metadata = (bap_uc_cli_buf_metadata_t*)co_buf_metadata(p_buf);
        // Counter
        uint8_t cnt;
        // Pointer to Audio Stream Control Service content description structure
        bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;
        // Handle of attribute to read
        uint16_t hdl = p_ascs_info->char_info[BAP_UC_CHAR_TYPE_CP].val_hdl;
        // Dummy parameter provided to GATT
        uint16_t dummy = 0;
        // Status
        uint16_t status;
        // Indicate kind of write that must be used
        bool reliable;

        // Select kind of write
        if (p_buf->data_len <= (gatt_bearer_mtu_min_get(p_con_info->con_lid) - GATT_WRITE_NO_RESP_HEADER_LEN))
        {
            if (GETB(p_uc_cli_env->cfg_bf, BAP_UC_CLI_CFG_RELIABLE_WR))
            {
                reliable = true;
            }
            else
            {
                reliable = false;
            }
        }
        else
        {
            reliable = true;
        }

        // Inform GATT that an attribute needs to be written
        status = gatt_cli_write(p_con_info->con_lid, p_uc_cli_env->user_lid, dummy,
                                (reliable) ? GATT_WRITE : GATT_WRITE_NO_RESP, hdl, 0, p_buf);

        if (status == GAF_ERR_NO_ERROR)
        {
            SETB(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_WR_CP, 1);
        }

        // Release the buffer
        co_buf_release(p_buf);

        for (cnt = 0; cnt < p_metadata->nb_ases; cnt++)
        {
            // ASE local index
            uint8_t ase_lid = p_metadata->ase_lid[cnt];
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            // Continue ASE procedure
            bap_uc_cli_ase_proc_continue(p_ase_info, status, BAP_UC_CLI_EVT_WR_READY);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when timeout timer for an ASE is raised
 *
 * @param[in] p_env     Pointer to ASE information structure for which timer has been programmed
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_cb_timer(void* p_env)
{
    // Pointer to ASE information structure
    bap_uc_cli_ase_t* p_ase_info = (bap_uc_cli_ase_t*)p_env;
    // Pointer to Connection information structure
    bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[p_ase_info->con_lid];
    // Status
    uint16_t status = bap_uc_cli_read_ase(p_con_info, BAP_UC_CHAR_TYPE_ASE + p_ase_info->ase_instance_idx,
                                          BAP_UC_CLI_CMD_TYPE_GET_STATE, true, true);

    if (status != GAF_ERR_NO_ERROR)
    {
        // Continue ASE procedure
        bap_uc_cli_ase_proc_continue(p_ase_info, status, BAP_UC_CLI_EVT_TIMEOUT);
    }
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t bap_uc_cli_gatt_cb = {
    .cb_discover_cmp = bap_uc_cli_gatt_cb_discover_cmp,
    .cb_read_cmp = bap_uc_cli_gatt_cb_read_cmp,
    .cb_write_cmp = bap_uc_cli_gatt_cb_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = bap_uc_cli_gatt_cb_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = bap_uc_cli_gatt_cb_att_val,
    .cb_att_val_evt = bap_uc_cli_gatt_cb_att_val_evt,
    .cb_svc_changed = bap_uc_cli_gatt_cb_svc_changed,
};

/// Set of callback functions for communication with IAP
__STATIC const iap_cb_t bap_uc_cli_iap_cb = {
    .cb_cmp_evt = bap_uc_cli_iap_cb_cmp_evt,
    .cb_us_enabled = bap_uc_cli_iap_cb_us_enabled,
    .cb_us_disabled = bap_uc_cli_iap_cb_us_disabled,
    .cb_bg_enabled = NULL,
    .cb_bg_disabled = NULL,
    .cb_dp_update = bap_uc_cli_iap_cb_dp_update,
    .cb_tm_cnt = NULL,
    .cb_quality_cmp_evt = bap_uc_cli_iap_cb_quality,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void bap_uc_cli_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_uc_cli_env != NULL)
        {
            // Local index
            uint8_t lid;

            for (lid = 0; lid < BLE_CONNECTION_MAX; lid++)
            {
                // Pointer to Connection environment structure
                bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[lid];

                if (p_con_info != NULL)
                {
                    // Free the Connection information structure
                    bap_uc_cli_free_con_info(p_con_info);
                }
            }

            for (lid = 0; lid < p_uc_cli_env->nb_ases_cfg; lid++)
            {
                // Pointer to ASE information structure
                bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[lid];

                // Free memory allocated to store current Codec Configuration
                bap_uc_cli_free_codec_cfg(p_ase_info);
            }

            // Free the environment
            ke_free(p_uc_cli_env);
        }
    }

    // Reset pointer to environment
    p_uc_cli_env = NULL;
}

void bap_uc_cli_disconnect(uint8_t con_lid)
{
    if (p_uc_cli_env != NULL)
    {
        // Pointer to Connection environment structure
        bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[con_lid];

        if (p_con_info != NULL)
        {
            // Stream local index
            uint8_t stream_lid;

            // Release all buffers in the write queue
            while (co_list_pick(&p_con_info->queue_write))
            {
                // Extract the buffer
                co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_con_info->queue_write);

                // Release it
                co_buf_release(p_buf);
            }

            for (stream_lid = 0; stream_lid < p_uc_cli_env->nb_ases_cfg; stream_lid++)
            {
                // Pointer to Stream information structure
                bap_uc_cli_stream_t* p_stream_info = &(p_uc_cli_env->p_stream_info[stream_lid]);

                if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_USED)
                        && (p_stream_info->con_lid == con_lid))
                {
                    // Direction
                    uint8_t direction;

                    // Stop the current Stream procedure
                    bap_uc_cli_stream_proc_continue(p_stream_info, GAF_ERR_DISCONNECTED, 0);

                    for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
                    {
                        // ASE local index
                        uint8_t ase_lid = p_stream_info->ase_lid[direction];

                        if (ase_lid != GAF_INVALID_LID)
                        {
                            // Pointer to ASE information structure
                            bap_uc_cli_ase_t* p_ase_info = &(p_uc_cli_env->p_ase_info[ase_lid]);

                            // Stop the current ASE procedure
                            bap_uc_cli_ase_proc_continue(p_ase_info, GAF_ERR_DISCONNECTED, 0);

                            // Free memory allocated to store current Codec Configuration
                            bap_uc_cli_free_codec_cfg(p_ase_info);

                            // ASE is no more used
                            SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED, 0);
                            p_stream_info->ase_lid[direction] = GAF_INVALID_LID;
                        }
                    }

                    // Stream is no more used
                    SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_USED, 0);
                }
            }

            // Free the Connection information structure
            bap_uc_cli_free_con_info(p_con_info);
            p_uc_cli_env->p_con_info[con_lid] = NULL;
        }
    }
}

uint16_t bap_uc_cli_configure(const bap_uc_cli_cb_t* p_cb, bap_uc_cli_cfg_t* p_cfg)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that BAP Unicast Client block is not already configured
    if (p_uc_cli_env == NULL)
    {
        // Check provided callback function
        if ((p_cb != NULL)
                && (p_cfg != NULL)
                && (p_cb->cb_cmp_evt != NULL)
                && (p_cb->cb_quality_cmp_evt != NULL)
                && (p_cb->cb_bond_data != NULL)
                && (p_cb->cb_error != NULL)
                && (p_cb->cb_cfg != NULL)
                && (p_cb->cb_cis_state != NULL)
                && (p_cb->cb_state_empty != NULL)
                && (p_cb->cb_state_codec != NULL)
                && (p_cb->cb_state_qos != NULL)
                && (p_cb->cb_state_metadata != NULL)
                && (p_cb->cb_svc_changed != NULL)
                && (p_cfg->nb_ases_cfg != 0))
        {
            // Size of environment to allocated
            uint16_t size = sizeof(bap_uc_cli_env_t);

            // Add size of ASE/Group/Stream information structure
            size += (p_cfg->nb_ases_cfg * sizeof(bap_uc_cli_ase_t));
            size += (p_cfg->nb_ases_cfg * sizeof(bap_uc_cli_stream_t));
            size += (p_cfg->nb_ases_cfg * sizeof(bap_uc_cli_grp_t));

            // Allocate environment
            p_uc_cli_env = (bap_uc_cli_env_t*)ke_malloc(size, KE_MEM_ENV);

            if (p_uc_cli_env != NULL)
            {
                // Offset
                uint16_t offset = sizeof(bap_uc_cli_env_t);
                // Local index
                uint8_t lid;

                // Initialize environment
                memset(p_uc_cli_env, 0, size);
                p_uc_cli_env->p_ase_info = (bap_uc_cli_ase_t*)((uint32_t)p_uc_cli_env + offset);
                offset += (p_cfg->nb_ases_cfg * sizeof(bap_uc_cli_ase_t));
                p_uc_cli_env->p_stream_info = (bap_uc_cli_stream_t*)((uint32_t)p_uc_cli_env + offset);
                offset += (p_cfg->nb_ases_cfg * sizeof(bap_uc_cli_stream_t));
                p_uc_cli_env->p_grp_info = (bap_uc_cli_grp_t*)((uint32_t)p_uc_cli_env + offset);

                // Keep provided information
                p_uc_cli_env->p_cb = p_cb;
                p_uc_cli_env->nb_ases_cfg = p_cfg->nb_ases_cfg;
                p_uc_cli_env->cfg_bf = p_cfg->cfg_bf;

                // Prepare delayed job
                p_uc_cli_env->djob_proc.cb = bap_uc_cli_cb_djob_proc;
                p_uc_cli_env->djob_iap.cb = bap_uc_cli_cb_djob_iap;

                // Prepare ASE information structures
                for (lid = 0; lid < p_cfg->nb_ases_cfg; lid++)
                {
                    // Pointer to ASE information structure
                    bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[lid];

                    p_ase_info->ase_lid = lid;
                    p_ase_info->timeout_tmr.cb = bap_uc_cli_cb_timer;
                    p_ase_info->timeout_tmr.p_env = p_ase_info;
                }

                // Prepare Stream information structures
                for (lid = 0; lid < p_cfg->nb_ases_cfg; lid++)
                {
                    // Pointer to Stream information structure
                    bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[lid];

                    p_stream_info->stream_lid = lid;
                    p_stream_info->ase_lid[GAF_DIRECTION_SINK] = GAF_INVALID_LID;
                    p_stream_info->ase_lid[GAF_DIRECTION_SRC] = GAF_INVALID_LID;
                }

                // Prepare Group information structures
                for (lid = 0; lid < p_cfg->nb_ases_cfg; lid++)
                {
                    // Pointer to Group information structure
                    bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[lid];

                    p_grp_info->grp_lid = lid;
                }

                // Connect to IAP module
                status = iap_intf_register(&p_uc_cli_env->iap_intf_lid, &bap_uc_cli_iap_cb);

                if (status == IAP_ERR_NO_ERROR)
                {
                    // Register as GATT User Client
                    status = gatt_user_cli_register(co_max(L2CAP_COC_MTU_MIN, p_cfg->pref_mtu), 0,
                                                    &bap_uc_cli_gatt_cb, &p_uc_cli_env->user_lid);
                }

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_uc_cli_env);
                    p_uc_cli_env = NULL;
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

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t bap_uc_cli_discover(uint8_t con_lid)
{
    // Check if use of the module can be enabled for the indicated connection
    uint16_t status = bap_uc_cli_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Allocate Connection information structure
        bap_uc_cli_con_t* p_con_info = (bap_uc_cli_con_t*)ke_malloc(sizeof(bap_uc_cli_con_t), KE_MEM_ENV);
        // Size of Audio Stream Control Service content description structure
        uint16_t size_ascs_info = sizeof(bap_uc_cli_ascs_t)
                                                 + (BAP_UC_CHAR_TYPE_MAX * sizeof(bap_uc_cli_ascs_char_t));
        // Allocate Audio Stream Control Service content description structure
        bap_uc_cli_ascs_t* p_ascs_info = (bap_uc_cli_ascs_t*)ke_malloc(size_ascs_info, KE_MEM_ENV);

        if ((p_con_info != NULL)
                && (p_ascs_info != NULL))
        {
            // Service UUID
            uint16_t svc_uuid = GATT_SVC_AUDIO_STREAM_CTRL;

            // Start the discovery
            status = gatt_cli_discover_svc(con_lid, p_uc_cli_env->user_lid, 0, GATT_DISCOVER_SVC_PRIMARY_BY_UUID,
                                           true, GATT_MIN_HDL, GATT_MAX_HDL, GATT_UUID_16, (uint8_t*)&svc_uuid);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Keep address of Connection information
                p_uc_cli_env->p_con_info[con_lid] = p_con_info;

                // Initialize allocated structures
                memset(p_con_info, 0, sizeof(bap_uc_cli_con_t));
                memset(p_ascs_info, 0, size_ascs_info);

                // Fill the Connection information structure
                p_con_info->con_lid = con_lid;
                p_con_info->p_ascs_info = p_ascs_info;
                p_con_info->djob_write.cb = bap_uc_cli_cb_djob_write;
                p_con_info->djob_write.p_env = p_con_info;
            }
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }

        if (status != GAF_ERR_NO_ERROR)
        {
            if (p_con_info != NULL)
            {
                ke_free(p_con_info);
            }

            if (p_ascs_info != NULL)
            {
                ke_free(p_ascs_info);
            }
        }
    }

    return (status);
}

uint16_t bap_uc_cli_restore_bond_data(uint8_t con_lid, bap_uc_cli_ascs_t* p_ascs_info)
{
    // Check if use of the module can be enabled for the indicated connection
    uint16_t status = bap_uc_cli_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (p_ascs_info != NULL)
        {
            // Check provided service content
            status = bap_uc_cli_check_ascs(p_ascs_info);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Check ASE IDs
                status = bap_uc_cli_check_ases(p_ascs_info);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Allocate Connection information structure
                    bap_uc_cli_con_t* p_con_info = (bap_uc_cli_con_t*)ke_malloc(sizeof(bap_uc_cli_con_t), KE_MEM_ENV);
                    // Size of Audio Stream Control Service content description structure
                    uint16_t size_ascs_info = sizeof(bap_uc_cli_ascs_t)
                                 + ((BAP_UC_CHAR_TYPE_ASE + p_ascs_info->nb_ases) * sizeof(bap_uc_cli_ascs_char_t));
                    // Allocate Audio Stream Control Service content description structure
                    bap_uc_cli_ascs_t* p_ascs_info_loc = (bap_uc_cli_ascs_t*)ke_malloc(size_ascs_info, KE_MEM_ENV);

                    if ((p_con_info != NULL)
                            && (p_ascs_info_loc != NULL))
                    {
                        // Register for reception of events
                        status = gatt_cli_event_register(con_lid, p_uc_cli_env->user_lid,
                                                         p_ascs_info->svc_info.shdl, p_ascs_info->svc_info.ehdl);

                        if (status == GAP_ERR_NO_ERROR)
                        {
                            // Keep address of Connection information
                            p_uc_cli_env->p_con_info[con_lid] = p_con_info;

                            // Initialize allocated structures
                            memset(p_con_info, 0, sizeof(bap_uc_cli_con_t));
                            memcpy(p_ascs_info_loc, p_ascs_info, size_ascs_info);

                            // Fill the Connection information structure
                            p_con_info->con_lid = con_lid;
                            p_con_info->nb_ases = p_ascs_info->nb_ases;
                            p_con_info->p_ascs_info = p_ascs_info_loc;
                            SETF(p_con_info->status_bf, BAP_UC_CLI_CON_STATUS_STATE, BAP_UC_CLI_CON_STATE_READY);
                        }
                    }
                    else
                    {
                        status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    }

                    if (status != GAF_ERR_NO_ERROR)
                    {
                        if (p_con_info != NULL)
                        {
                            ke_free(p_con_info);
                        }

                        if (p_ascs_info != NULL)
                        {
                            ke_free(p_ascs_info);
                        }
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

uint16_t bap_uc_cli_restore_bond_data_codec(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid,
                                            uint8_t direction, uint8_t dp_id, gaf_codec_id_t* p_codec_id,
                                            uint32_t ctl_delay_us, void* p_cfg)
{
    // Pointer to Connection information structure
    bap_uc_cli_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_uc_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((ase_instance_idx < p_con_info->nb_ases)
                && (ase_lid < p_uc_cli_env->nb_ases_cfg)
                && (p_codec_id != NULL)
                && (direction < GAF_DIRECTION_MAX))
        {
            // Get ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            // Check if ASE is already used
            if (!GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED))
            {
                // Length of packed Codec Configuration
                uint8_t codec_cfg_len = 0;
                // Pointer to packed Codec Configuration
                uint8_t* p_codec_cfg = NULL;

                // Check provided Codec Configuration
                status = bap_codec_check_cfg(p_codec_id, p_cfg);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Pack provided Codec parameters
                    status = bap_codec_pack_cfg(p_codec_id, p_cfg, &p_codec_cfg, &codec_cfg_len);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Pointer to Audio Stream Control Service description structure
                        bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;

                        // Keep provided information
                        p_ase_info->stream_lid = GAF_INVALID_LID;
                        p_ase_info->direction = direction;
                        p_ase_info->ase_instance_idx = ase_instance_idx;
                        p_ase_info->direction = direction;
                        p_ase_info->con_lid = 0;
                        p_ase_info->ase_id = p_ascs_info->char_info[BAP_UC_CHAR_TYPE_ASE + ase_instance_idx].ase_id;
                        p_ase_info->ase_state = BAP_UC_ASE_STATE_CODEC_CONFIGURED;
                        p_ase_info->dp_cfg.ctl_delay_us = ctl_delay_us;
                        p_ase_info->dp_cfg.dp_id = dp_id;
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

                        // ASE information structure is now used
                        SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED, 1);
                    }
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

    return (status);
}

uint16_t bap_uc_cli_create_group(uint8_t cig_id, bap_uc_cli_grp_param_t* p_param, uint8_t* p_grp_lid)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check if BAP Unicast Client module has been configured
    if (p_uc_cli_env != NULL)
    {
        // Check provided parameters
        if ((p_param != NULL)
                && (p_grp_lid != NULL))
        {
            // Link Group local index
            uint8_t grp_lid;
            // Available Link Group local index
            uint8_t ava_grp_lid = GAF_INVALID_LID;
            // Pointer to Group information structure
            bap_uc_cli_grp_t* p_grp_info;

            // Check that a group with same CIG ID does not already exists
            for (grp_lid = 0; grp_lid < p_uc_cli_env->nb_ases_cfg; grp_lid++)
            {
                // Pointer to Group information structure
                p_grp_info = &p_uc_cli_env->p_grp_info[grp_lid];

                if (GETB(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_USED))
                {
                    if (p_grp_info->cig_id == cig_id)
                    {
                        status = GAF_ERR_LINK_GROUP_EXISTS;
                        break;
                    }
                }
                else if (ava_grp_lid == GAF_INVALID_LID)
                {
                    ava_grp_lid = grp_lid;
                }
            }

            if (status == GAF_ERR_NO_ERROR)
            {
                if (ava_grp_lid != GAF_INVALID_LID)
                {
                    // IAP Group local index
                    uint8_t iap_group_lid;
                    // Parameters for IAP
                    iap_ug_param_t ug_param;

                    ug_param.tlatency_m2s_ms = p_param->tlatency_m2s_ms;
                    ug_param.tlatency_s2m_ms = p_param->tlatency_s2m_ms;
                    ug_param.common.framing = p_param->framing;
                    ug_param.common.packing = p_param->packing;
                    ug_param.common.sca = p_param->sca;
                    ug_param.common.sdu_intv_m2s_us = p_param->sdu_intv_m2s_us;
                    ug_param.common.sdu_intv_s2m_us = p_param->sdu_intv_s2m_us;

                    // Inform IAP about the new group
                    status = iap_ug_add(&ug_param, cig_id, p_uc_cli_env->iap_intf_lid, &iap_group_lid);

                    if (status == IAP_ERR_NO_ERROR)
                    {
                        p_grp_info = &p_uc_cli_env->p_grp_info[ava_grp_lid];
                        p_grp_info->cig_id = cig_id;
                        p_grp_info->nb_streams = 0;
                        p_grp_info->iap_group_lid = iap_group_lid;
                        p_grp_info->status_bf = 0;
                        SETB(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_USED, 1);

                        // Return the local index
                        *p_grp_lid = ava_grp_lid;
                    }
                }
                else
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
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

uint16_t bap_uc_cli_remove_group(uint8_t grp_lid)
{
    // Status
    uint16_t status;

    // Check if BAP Unicast Client module has been configured
    if (p_uc_cli_env != NULL)
    {
        // Check provided parameters
        if (grp_lid < p_uc_cli_env->nb_ases_cfg)
        {
            // Pointer to Group information structure
            bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[grp_lid];

            // Check that indicated group is used and can be removed
            if (GETB(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_USED)
                    && (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE)
                    && (p_grp_info->nb_streams == 0))
            {
                if (!GETB(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_BUSY))
                {
                    // Initialize procedure
                    SETF(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_PROC_TYPE, BAP_UC_CLI_PROC_TYPE_REMOVE_GROUP);
                    SETF(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_PROC_STATE, BAP_UC_CLI_GRP_REMOVE_WAIT_IAP);
                    SETB(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_BUSY, 1);

                    // Insert the Group information structure in the IAP queue
                    co_list_push_back(&p_uc_cli_env->queue_iap, &p_grp_info->hdr);

                    // Delay handling of IAP queue content
                    co_djob_reg(&p_uc_cli_env->djob_iap);

                    // No error detected
                    status = GAF_ERR_NO_ERROR;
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

uint16_t bap_uc_cli_configure_codec(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid, uint8_t direction,
                                    uint8_t dp_id, gaf_codec_id_t* p_codec_id, uint8_t tgt_latency,
                                    uint8_t tgt_phy, uint32_t ctl_delay_us, void* p_cfg)
{
    // Pointer to Connection information structure
    bap_uc_cli_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_uc_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((ase_instance_idx < p_con_info->nb_ases)
                && (ase_lid < p_uc_cli_env->nb_ases_cfg)
                && (p_codec_id != NULL)
                && (direction < GAF_DIRECTION_MAX)
                && (tgt_latency >= BAP_UC_TGT_LATENCY_MIN)
                && (tgt_latency < BAP_UC_TGT_LATENCY_MAX)
                && (tgt_phy >= BAP_UC_TGT_PHY_MIN)
                && (tgt_phy < BAP_UC_TGT_PHY_MAX)
                && (p_cfg != NULL))
        {
            do
            {
                // Get ASE information structure
                bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];
                // Length of packed Codec Configuration
                uint8_t codec_cfg_len = 0;
                uint8_t add_codec_cfg_len = 0;
                // Pointer to packed Codec Configuration
                uint8_t* p_codec_cfg = NULL;
                uint8_t* p_add_codec_cfg = NULL;
                // Pointer to Codec Parameters
                void* p_params = NULL;

                // Check provided Codec Configuration
                status = bap_codec_check_cfg(p_codec_id, p_cfg);

                if (status != GAF_ERR_NO_ERROR)
                {
                    break;
                }

                if (p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_NONE)
                {
                    // Procedure can be started for several ASEs bound with the same connection
                    if ((p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_CONFIGURE_CODEC)
                            || (p_uc_cli_env->djob_proc.p_env != p_con_info))
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                        break;
                    }
                }

                // Check if ASE is already used
                if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED))
                {
                    // ASE cannot be bound with another connection or another ASE characteristic instance
                    if ((p_ase_info->con_lid != con_lid)
                            || (p_ase_info->ase_instance_idx != ase_instance_idx)
                            || (p_ase_info->ase_state > BAP_UC_ASE_STATE_QOS_CONFIGURED))
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                        break;
                    }

                    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
                    {
                        status = GAF_ERR_BUSY;
                        break;
                    }

                    if (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)
                    {
                        // Pointer to Stream information structure
                        bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                        // Check that the Stream is not busy
                        if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                        {
                            status = GAF_ERR_BUSY;
                            break;
                        }

                        // Check that the Stream is not established
                        if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB))
                        {
                            status = GAF_ERR_COMMAND_DISALLOWED;
                            break;
                        }

                        // Unbind the ASE and the Stream it belongs to
                        bap_uc_cli_ase_unbind(p_ase_info);
                    }

                    // Free memory allocated to store current Codec Configuration
                    bap_uc_cli_free_codec_cfg(p_ase_info);
                }
                else
                {
                    // Pointer to Audio Stream Control Service description structure
                    bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;

                    // Bind the ASE with the indicated Connection and the indicated ASE characteristic instance
                    p_ase_info->con_lid = con_lid;
                    p_ase_info->ase_instance_idx = ase_instance_idx;
                    p_ase_info->ase_id = p_ascs_info->char_info[BAP_UC_CHAR_TYPE_ASE + ase_instance_idx].ase_id;
                }

                // Pack provided Codec parameters
                status = bap_codec_pack_cfg(p_codec_id, p_cfg, &p_codec_cfg, &codec_cfg_len);

                if (status != GAF_ERR_NO_ERROR)
                {
                    break;
                }

                if (bap_codec_is_lc3(p_codec_id))
                {
                    // Cast provided configuration
                    bap_lc3_cfg_ptr_t* p_lc3_cfg = (bap_lc3_cfg_ptr_t*)p_cfg;

                    p_params = p_lc3_cfg->p_params;
                    add_codec_cfg_len = p_lc3_cfg->cfg_len;
                    p_add_codec_cfg = p_lc3_cfg->p_cfg;
                }
                else
                {
                    // Cast provided configuration
                    bap_vendor_codec_cfg_ptr_t* p_vendor_cfg = (bap_vendor_codec_cfg_ptr_t*)p_cfg;

                    p_params = NULL;
                    add_codec_cfg_len = p_vendor_cfg->cfg_len;
                    p_add_codec_cfg = p_vendor_cfg->p_cfg;
                }

                // Prepare the Buffer used to write ASE Control Point characteristic
                status = bap_uc_cli_buf_prepare_cp_codec(&p_uc_cli_env->p_buf_cp, p_ase_info, direction, p_codec_id,
                                                         tgt_latency, tgt_phy, codec_cfg_len, add_codec_cfg_len,
                                                         p_codec_cfg, p_add_codec_cfg);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Keep ASE configuration
                    p_ase_info->direction = direction;
                    p_ase_info->u.p_codec_params = p_params;
                    p_ase_info->dp_cfg.ctl_delay_us = ctl_delay_us;
                    p_ase_info->dp_cfg.dp_id = dp_id;
                    p_ase_info->dp_cfg.cfg_len = codec_cfg_len;
                    p_ase_info->dp_cfg.add_cfg_len = add_codec_cfg_len;
                    p_ase_info->dp_cfg.p_cfg = p_codec_cfg;
                    p_ase_info->dp_cfg.p_add_cfg = p_add_codec_cfg;
                    memcpy(&p_ase_info->dp_cfg.codec_id, p_codec_id, sizeof(gaf_codec_id_t));
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED, 1);

                    // Prepare for procedure
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);
                    p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_CONFIGURE_CODEC;
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_CONFIGURE_CODEC_WAIT_WR_CP;

                    if (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE)
                    {
                        // Delay start of procedure (@see bap_uc_cli_cb_djob_proc)
                        p_uc_cli_env->proc_type = BAP_UC_CLI_PROC_TYPE_CONFIGURE_CODEC;
                        p_uc_cli_env->djob_proc.p_env = p_con_info;
                        co_djob_reg(&p_uc_cli_env->djob_proc);
                    }
                }
                else
                {
                    // Free the allocated structure
                    if (p_codec_cfg != NULL)
                    {
                        ke_free(p_codec_cfg);
                    }
                }
            } while (0);
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t bap_uc_cli_configure_qos(uint8_t ase_lid, uint8_t grp_lid, uint8_t cis_id, bap_uc_cli_qos_cfg_t* p_qos_cfg)
{
    // Status
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    // Check that BAP Unicast Client module has been configured
    if (p_uc_cli_env != NULL)
    {
        // Check provided parameters
        if ((ase_lid < p_uc_cli_env->nb_ases_cfg)
                && (grp_lid < p_uc_cli_env->nb_ases_cfg)
                && (cis_id < BLE_CIS_MAX_ID)
                && (p_qos_cfg != NULL))
        {
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];
            // Pointer to Group information structure
            bap_uc_cli_grp_t* p_grp_info = &p_uc_cli_env->p_grp_info[grp_lid];

            // Check that command can be handled for the ASE
            if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                    && GETB(p_grp_info->status_bf, BAP_UC_CLI_GRP_STATUS_USED)
                    && ((p_ase_info->ase_state == BAP_UC_ASE_STATE_CODEC_CONFIGURED)
                            || (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)))
            {
                do
                {
                    // Pointer to Connection information structure
                    bap_uc_cli_con_t* p_con_info = p_uc_cli_env->p_con_info[p_ase_info->con_lid];
                    // Pointer to Stream information structure
                    bap_uc_cli_stream_t* p_stream_info;

                    if (p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_NONE)
                    {
                        // Procedure can be started for several ASEs bound with the same connection
                        if ((p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_CONFIGURE_QOS)
                                || (p_uc_cli_env->djob_proc.p_env != p_con_info))
                        {
                            break;
                        }
                    }

                    // Check that the ASE is not busy
                    if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
                    {
                        status = GAF_ERR_BUSY;
                        break;
                    }

                    if (p_ase_info->ase_state == BAP_UC_ASE_STATE_CODEC_CONFIGURED)
                    {
                        // Check if a Stream with indicated CIS ID already exists
                        p_stream_info = bap_uc_cli_stream_seek_cis_id(cis_id);

                        if (p_stream_info != NULL)
                        {
                            // The Stream must belong to the indicated Group
                            // An ASE must not be bound with the Stream for the same direction
                            if ((p_stream_info->grp_lid != grp_lid)
                                    || (p_stream_info->ase_lid[p_ase_info->direction] != GAF_INVALID_LID))
                            {
                                break;
                            }

                            // Bind the Stream with the ASE
                            p_stream_info->ase_lid[p_ase_info->direction] = p_ase_info->ase_lid;
                            p_ase_info->stream_lid = p_stream_info->stream_lid;
                        }
                        else
                        {
                            // Allocate a new Stream information structure
                            // Bind the Stream with the ASE, the Stream with the Group
                            status = bap_uc_cli_stream_alloc(p_ase_info, cis_id, grp_lid);

                            if (status != GAF_ERR_NO_ERROR)
                            {
                                break;
                            }

                            p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];
                        }
                    }
                    else // if (p_ase_info->ase_state == BAP_UC_ASE_STATE_QOS_CONFIGURED)
                    {
                        // ASE is already bound with a Stream
                        p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                        // Stream must be the indicated one
                        if ((p_stream_info->grp_lid != grp_lid)
                                || (p_stream_info->cis_id != cis_id))
                        {
                            break;
                        }
                    }

                    // Check that the Stream is not busy
                    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                    {
                        status = GAF_ERR_BUSY;
                        break;
                    }

                    // Check that the Stream is not established
                    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB))
                    {
                        break;
                    }

                    // Keep provided QoS Configuration
                    p_ase_info->qos_cfg.max_sdu_size = p_qos_cfg->max_sdu_size;
                    p_ase_info->qos_cfg.phy = p_qos_cfg->phy;
                    p_ase_info->qos_cfg.retx_nb = p_qos_cfg->retx_nb;
                    p_ase_info->qos_cfg.pres_delay_us = p_qos_cfg->pres_delay_us;

                    // Start procedure for the ASE and the Stream
                    p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_CONFIGURE_QOS;
                    p_stream_info->proc_state = BAP_UC_CLI_STREAM_CONFIGURE_QOS_WAIT_IAP;
                    p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_CONFIGURE_QOS;
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_CONFIGURE_QOS_WAIT_CIS_ADDED;
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_START_QOS, 1);

                    if (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE)
                    {
                        // Delay start of procedure (@see bap_uc_cli_cb_djob_proc)
                        p_uc_cli_env->proc_type = BAP_UC_CLI_PROC_TYPE_CONFIGURE_QOS;
                        p_uc_cli_env->djob_proc.p_env = p_con_info;
                        co_djob_reg(&p_uc_cli_env->djob_proc);
                    }

                    // No error has been detected
                    status = GAF_ERR_NO_ERROR;
                } while (0);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t bap_uc_cli_enable(uint8_t ase_lid, bap_metadata_cfg_t *p_metadata)
{
    // Status
    uint16_t status;

    // Check that BAP Unicast Client module has been configured
    if (p_uc_cli_env != NULL)
    {
        // Check provided parameters
        if ((ase_lid < p_uc_cli_env->nb_ases_cfg)
                && (p_metadata != NULL))
        {
            do
            {
                // Pointer to ASE information structure
                bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];
                // Pointer to Stream information structure
                bap_uc_cli_stream_t* p_stream_info;
                // Pointer to Connection information structure
                bap_uc_cli_con_t* p_con_info;

                // Check if provided Metadata is valid
                status = bap_codec_check_cfg_metadata(p_metadata);

                if (status != GAF_ERR_NO_ERROR)
                {
                    break;
                }

                // Check that the command can be handled for the ASE
                if (!GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                        || (p_ase_info->ase_state != BAP_UC_ASE_STATE_QOS_CONFIGURED))
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                p_con_info = p_uc_cli_env->p_con_info[p_ase_info->con_lid];

                if (p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_NONE)
                {
                    // Procedure can be started for several ASEs bound with the same connection
                    if ((p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_ENABLE)
                            || (p_uc_cli_env->djob_proc.p_env != p_con_info))
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                        break;
                    }
                }

                p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                // Check that neither the ASE nor the Stream is busy
                if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY)
                        || GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                {
                    status = GAF_ERR_BUSY;
                    break;
                }

                // Prepare the Buffer used to write ASE Control Point characteristic
                status = bap_uc_cli_buf_prepare_cp_metadata(&p_uc_cli_env->p_buf_cp, p_ase_info, BAP_UC_OPCODE_ENABLE,
                                                            p_metadata);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Start procedure for the ASE and the stream
                    p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_ENABLE;
                    p_stream_info->proc_state = BAP_UC_CLI_STREAM_ENABLE_WAIT_IAP_ACCESS;
                    p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_ENABLE;
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_ENABLE_WAIT_WR_CP_ENABLE;
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);

                    // Delay start of procedure
                    if (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE)
                    {
                        // Delay start of procedure (@see bap_uc_cli_cb_djob_proc)
                        p_uc_cli_env->proc_type = BAP_UC_CLI_PROC_TYPE_ENABLE;
                        p_uc_cli_env->djob_proc.p_env = p_con_info;
                        co_djob_reg(&p_uc_cli_env->djob_proc);
                    }
                }
            } while (0);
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

uint16_t bap_uc_cli_update_metadata(uint8_t ase_lid, bap_metadata_cfg_t *p_metadata)
{
    // Status
    uint16_t status;

    // Check that BAP Unicast Client module has been configured
    if (p_uc_cli_env != NULL)
    {
        // Check provided parameters
        if ((ase_lid < p_uc_cli_env->nb_ases_cfg)
                && (p_metadata != NULL))
        {
            do
            {
                // Pointer to ASE information structure
                bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];
                // Pointer to Connection information structure
                bap_uc_cli_con_t* p_con_info;

                // Check if provided Metadata is valid
                status = bap_codec_check_cfg_metadata(p_metadata);

                if (status != GAF_ERR_NO_ERROR)
                {
                    break;
                }

                // Check that the command can be handled for the ASE
                if (!GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                        || ((p_ase_info->ase_state != BAP_UC_ASE_STATE_ENABLING)
                                && (p_ase_info->ase_state != BAP_UC_ASE_STATE_STREAMING)))
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                p_con_info = p_uc_cli_env->p_con_info[p_ase_info->con_lid];

                if (p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_NONE)
                {
                    // Procedure can be started for several ASEs bound with the same connection
                    if ((p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_UPDATE_METADATA)
                            || (p_uc_cli_env->djob_proc.p_env != p_con_info))
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                        break;
                    }
                }

                if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
                {
                    status = GAF_ERR_BUSY;
                    break;
                }

                // Prepare the Buffer used to write ASE Control Point characteristic
                status = bap_uc_cli_buf_prepare_cp_metadata(&p_uc_cli_env->p_buf_cp, p_ase_info,
                                                            BAP_UC_OPCODE_UPDATE_METADATA, p_metadata);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Start procedure for the ASE
                    p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_UPDATE_METADATA;
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_UPDATE_METADATA_WAIT_WR_CP;
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);

                    if (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE)
                    {
                        // Delay start of procedure (@see bap_uc_cli_cb_djob_proc)
                        p_uc_cli_env->proc_type = BAP_UC_CLI_PROC_TYPE_UPDATE_METADATA;
                        p_uc_cli_env->djob_proc.p_env = p_con_info;
                        co_djob_reg(&p_uc_cli_env->djob_proc);
                    }
                }
            } while (0);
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

uint16_t bap_uc_cli_disable(uint8_t ase_lid)
{
    // Status
    uint16_t status;

    if (p_uc_cli_env != NULL)
    {
        // Check provided parameters
        if (ase_lid < p_uc_cli_env->nb_ases_cfg)
        {
            do
            {
                // Pointer to ASE information structure
                bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];
                // Pointer to Connection information structure
                bap_uc_cli_con_t* p_con_info;
                // Pointer to Stream information structure
                bap_uc_cli_stream_t* p_stream_info;

                // Check that the command can be handled for the ASE
                if (!GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                        || ((p_ase_info->ase_state != BAP_UC_ASE_STATE_ENABLING)
                                && (p_ase_info->ase_state != BAP_UC_ASE_STATE_STREAMING)))
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                p_con_info = p_uc_cli_env->p_con_info[p_ase_info->con_lid];

                if (p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_NONE)
                {
                    // Procedure can be started for several ASEs bound with the same connection
                    if ((p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_DISABLE)
                            || (p_uc_cli_env->djob_proc.p_env != p_con_info))
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                        break;
                    }
                }

                p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                // Check that neither the ASE nor the Stream is busy
                if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY)
                        || GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                {
                    status = GAF_ERR_BUSY;
                    break;
                }

                // Prepare the Buffer used to write ASE Control Point characteristic
                status = bap_uc_cli_buf_prepare_cp_ase_id(&p_uc_cli_env->p_buf_cp, p_ase_info, BAP_UC_OPCODE_DISABLE);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Start procedure for the ASE and the Stream
                    p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_DISABLE;
                    p_stream_info->proc_state = BAP_UC_CLI_STREAM_DISABLE_WAIT_IAP_ACCESS;
                    p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_DISABLE;
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_DISABLE_WAIT_WR_CP_DISABLE;
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_LOCAL, 1);

                    if (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE)
                    {
                        // Delay start of procedure (@see bap_uc_cli_cb_djob_proc)
                        p_uc_cli_env->proc_type = BAP_UC_CLI_PROC_TYPE_DISABLE;
                        p_uc_cli_env->djob_proc.p_env = p_con_info;
                        co_djob_reg(&p_uc_cli_env->djob_proc);
                    }
                }
            } while (0);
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

uint16_t bap_uc_cli_release(uint8_t ase_lid)
{
    // Status
    uint16_t status;

    if (p_uc_cli_env != NULL)
    {
        // Check provided parameters
        if (ase_lid < p_uc_cli_env->nb_ases_cfg)
        {
            do
            {
                // Pointer to ASE information structure
                bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];
                // Pointer to Connection information structure
                bap_uc_cli_con_t* p_con_info;
                // Pointer to Stream information structure
                bap_uc_cli_stream_t* p_stream_info = NULL;

                // Check that the command can be handled for the ASE
                if (!GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED))
                {
                    status = GAF_ERR_COMMAND_DISALLOWED;
                    break;
                }

                p_con_info = p_uc_cli_env->p_con_info[p_ase_info->con_lid];

                if (p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_NONE)
                {
                    // Procedure can be started for several ASEs bound with the same connection
                    if ((p_uc_cli_env->proc_type != BAP_UC_CLI_PROC_TYPE_RELEASE)
                            || (p_uc_cli_env->djob_proc.p_env != p_con_info))
                    {
                        status = GAF_ERR_COMMAND_DISALLOWED;
                        break;
                    }
                }

                // Check that the ASE is not busy
                if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY))
                {
                    status = GAF_ERR_BUSY;
                    break;
                }

                if (p_ase_info->ase_state > BAP_UC_ASE_STATE_CODEC_CONFIGURED)
                {
                    p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                    // Check that the Stream is not busy
                    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                    {
                        status = GAF_ERR_BUSY;
                        break;
                    }
                }

                // Prepare the Buffer used to write ASE Control Point characteristic
                status = bap_uc_cli_buf_prepare_cp_ase_id(&p_uc_cli_env->p_buf_cp, p_ase_info, BAP_UC_OPCODE_RELEASE);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Start procedure for the ASE and the Stream
                    if (p_stream_info != NULL)
                    {
                        p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_RELEASE;
                        p_stream_info->proc_state = BAP_UC_CLI_STREAM_RELEASE_WAIT_IAP_ACCESS;
                    }
                    p_ase_info->proc_type = BAP_UC_CLI_PROC_TYPE_RELEASE;
                    p_ase_info->proc_state = BAP_UC_CLI_ASE_RELEASE_WAIT_WR_CP;
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_BUSY, 1);
                    SETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_LOCAL, 1);

                    if (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE)
                    {
                        // Delay start of procedure (@see bap_uc_cli_cb_djob_proc)
                        p_uc_cli_env->proc_type = BAP_UC_CLI_PROC_TYPE_RELEASE;
                        p_uc_cli_env->djob_proc.p_env = p_con_info;
                        co_djob_reg(&p_uc_cli_env->djob_proc);
                    }
                }
            } while (0);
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

uint16_t bap_uc_cli_get_quality(uint8_t ase_lid)
{
    // Status
    uint16_t status;

    if (p_uc_cli_env != NULL)
    {
        // Check provided parameter
        if (ase_lid < p_uc_cli_env->nb_ases_cfg)
        {
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                    && (p_ase_info->ase_state >= BAP_UC_ASE_STATE_QOS_CONFIGURED)
                    && (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE))
            {
                // Pointer to Stream information
                bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                // Check if Stream is established and not busy
                if (!GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                {
                    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB))
                    {
                        // Initialize procedure
                        p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_GET_QUALITY;
                        p_stream_info->proc_state = BAP_UC_CLI_STREAM_GET_QUALITY_WAIT_IAP;
                        p_stream_info->cmd_ase_lid = ase_lid;
                        SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 1);

                        // Insert the Stream information structure in the IAP queue
                        co_list_push_back(&p_uc_cli_env->queue_iap, &p_stream_info->hdr);

                        // Delay handling of IAP queue content
                        co_djob_reg(&p_uc_cli_env->djob_iap);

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
uint16_t bap_uc_cli_vs_set_trigger(uint8_t ase_lid, uint8_t enable, uint32_t trigger_offset_us)
{
    // Status
    uint16_t status;

    if (p_uc_cli_env != NULL)
    {
        // Check provided parameter
        if (ase_lid < p_uc_cli_env->nb_ases_cfg)
        {
            // Pointer to ASE information structure
            bap_uc_cli_ase_t* p_ase_info = &p_uc_cli_env->p_ase_info[ase_lid];

            if (GETB(p_ase_info->status_bf, BAP_UC_CLI_ASE_STATUS_USED)
                    && (p_ase_info->direction == GAF_DIRECTION_SRC)
                    && (p_ase_info->ase_state >= BAP_UC_ASE_STATE_QOS_CONFIGURED)
                    && (p_uc_cli_env->proc_type == BAP_UC_CLI_PROC_TYPE_NONE))
            {
                // Pointer to Stream information
                bap_uc_cli_stream_t* p_stream_info = &p_uc_cli_env->p_stream_info[p_ase_info->stream_lid];

                // Check if Stream is established and not busy
                if (!GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY))
                {
                    if (GETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_ESTAB))
                    {
                        // Initialize procedure
                        p_stream_info->proc_type = BAP_UC_CLI_PROC_TYPE_VS_SET_TRIGGER;
                        p_stream_info->proc_state = BAP_UC_CLI_STREAM_VS_SET_TRIGGER_WAIT_IAP;
                        p_stream_info->cmd_ase_lid = ase_lid;
                        SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_BUSY, 1);
                        p_stream_info->vs_trigger_offset_us = trigger_offset_us;
                        SETB(p_stream_info->status_bf, BAP_UC_CLI_STREAM_STATUS_VS_SET_TRIGGER_ENABLE, enable);

                        // Insert the Stream information structure in the IAP queue
                        co_list_push_back(&p_uc_cli_env->queue_iap, &p_stream_info->hdr);

                        // Delay handling of IAP queue content
                        co_djob_reg(&p_uc_cli_env->djob_iap);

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

#if (GAF_DBG)
uint16_t bap_uc_cli_get_state(uint8_t con_lid, uint8_t ase_instance_idx)
{
    // Pointer to Connection information structure
    bap_uc_cli_con_t* p_con_info;
    // Get information structure for the indicated connection
    uint16_t status = bap_uc_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (ase_instance_idx < p_con_info->nb_ases)
        {
            // Characteristic type
            uint8_t char_type = BAP_UC_CHAR_TYPE_ASE + ase_instance_idx;

            // Check if indicated characteristic can be used
            if ((p_con_info->char_busy_bf & CO_BIT(char_type)) == 0)
            {
                // Read ASE characteristic
                status = bap_uc_cli_read_ase(p_con_info, char_type, BAP_UC_CLI_CMD_TYPE_GET_STATE, false, false);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Use of characteristic is busy
                    p_con_info->char_busy_bf |= CO_BIT(char_type);
                }
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t bap_uc_cli_get_cfg(uint8_t con_lid, uint8_t char_type, uint8_t ase_instance_idx)
{
    // Pointer to Connection information structure
    bap_uc_cli_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_uc_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type < BAP_UC_CHAR_TYPE_MAX)
                && !((char_type == BAP_UC_CHAR_TYPE_ASE)
                        && (ase_instance_idx >= p_con_info->nb_ases)))
        {
            if (char_type == BAP_UC_CHAR_TYPE_ASE)
            {
                char_type += ase_instance_idx;
            }

            // Check if indicated descriptor can be used
            if ((p_con_info->desc_busy_bf & CO_BIT(char_type)) == 0)
            {
                // Pointer to Audio Stream Control Service content description structure
                bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;
                // Handle of attribute to read
                uint16_t hdl = p_ascs_info->char_info[char_type].desc_hdl;
                // Dummy parameter provided to GATT
                uint16_t dummy = 0;

                SETF(dummy, BAP_UC_CLI_GATT_DUMMY_CMD_TYPE, BAP_UC_CLI_CMD_TYPE_GET_CFG);
                SETF(dummy, BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE, char_type);

                // Inform GATT that an attribute needs to be read
                status = gatt_cli_read(p_con_info->con_lid, p_uc_cli_env->user_lid, dummy, hdl, 0, 0);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Use of descriptor attribute is busy
                    p_con_info->desc_busy_bf |= CO_BIT(char_type);
                }
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t bap_uc_cli_set_cfg(uint8_t con_lid, uint8_t char_type, uint8_t ase_instance_idx, uint8_t enable)
{
    // Pointer to Connection information structure
    bap_uc_cli_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_uc_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type < BAP_UC_CHAR_TYPE_MAX)
                && !((char_type == BAP_UC_CHAR_TYPE_ASE)
                        && (ase_instance_idx >= p_con_info->nb_ases)))
        {
            if (char_type == BAP_UC_CHAR_TYPE_ASE)
            {
                char_type += ase_instance_idx;
            }

            // Check if indicated descriptor can be used
            if ((p_con_info->desc_busy_bf & CO_BIT(char_type)) == 0)
            {
                // Pointer to Audio Stream Control Service content description structure
                bap_uc_cli_ascs_t* p_ascs_info = p_con_info->p_ascs_info;
                // Handle of attribute to read
                uint16_t hdl = p_ascs_info->char_info[char_type].desc_hdl;
                // Dummy value
                uint16_t dummy = 0;
                // Client configuration
                uint16_t cli_cfg = co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND);

                // Set dummy value
                SETF(dummy, BAP_UC_CLI_GATT_DUMMY_CMD_TYPE, BAP_UC_CLI_CMD_TYPE_SET_CFG);
                SETF(dummy, BAP_UC_CLI_GATT_DUMMY_CHAR_TYPE, char_type);

                // Inform GATT that an attribute needs to be written
                status = prf_gatt_write(p_con_info->con_lid, p_uc_cli_env->user_lid, dummy,
                                        GATT_WRITE, hdl, PRF_CCC_DESC_LEN, (uint8_t *)&cli_cfg);

                if (status == GAF_ERR_NO_ERROR)
                {
                    // Use of descriptor attribute is busy
                    p_con_info->desc_busy_bf |= CO_BIT(char_type);
                }
            }
            else
            {
                status = GAF_ERR_BUSY;
            }
        }
        else
        {
            status = GAF_ERR_INVALID_PARAM;
        }
    }

    return (status);
}
#endif //(GAF_DBG)

#endif //(GAF_BAP_UC_CLI)

/// @} BAP_UC_CLI
