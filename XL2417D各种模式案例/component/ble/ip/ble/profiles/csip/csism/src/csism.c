/**
 ****************************************************************************************
 *
 * @file csism.c
 *
 * @brief CSISM Coordinated Set Identification Service Set Member
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CSISM Coordinated Set Identification Service Set Member
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

#if (BLE_CSIS_MEMBER)

#include "csism.h"              // CSISM Definitions
#include "gatt.h"               // GATT Definitions
#include "prf_utils.h"          // Profile Utilities Definitions
#include "ke_mem.h"             // Kernel Memory Definitions
#include "co_list.h"            // Common List Definitions
#include "co_time.h"            // Common Timer Definitions
#include "co_endian.h"          // Common Endiannes Definitions
#include <string.h>             // String Library

#if (BLE_CSISM_MSG_API)
#include "csism_msg.h"          // Kernel Message API Definitions
#endif //(BLE_CSISM_MSG_API)

/*
 * DEFINES
 ****************************************************************************************
 */

/// Mask for Client Configuration bit field value
#define CSISM_CLI_CFG_BF_MASK   (CO_BIT(CSIS_NTF_CHAR_TYPE_SIRK)     \
                                  | CO_BIT(CSIS_NTF_CHAR_TYPE_SIZE)  \
                                  | CO_BIT(CSIS_NTF_CHAR_TYPE_LOCK))

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Index of attributes for Coordinated Set Identification Service
enum csism_att
{
    /// Coordinated Set Identification Service Declaration
    CSISM_ATT_SVC,

    /// Set Identity Resolving Key Characteristic Declaration
    CSISM_ATT_SIRK_CHAR,
    /// Set Identity Resolving Key Characteristic Value
    CSISM_ATT_SIRK_VAL,
    /// Set Identity Resolving Key Client Characteristic Configuration Descriptor
    CSISM_ATT_SIRK_CFG,

    /// Minimum number of attributes in the service
    CSISM_ATT_MIN_NB = CSISM_ATT_SIRK_CFG,

    /// Size Characteristic Declaration
    CSISM_ATT_SIZE_CHAR,
    /// Size Characteristic Value
    CSISM_ATT_SIZE_VAL,
    /// Size Client Characteristic Configuration Descriptor
    CSISM_ATT_SIZE_CFG,

    /// Lock Characteristic Declaration
    CSISM_ATT_LOCK_CHAR,
    /// Lock Characteristic Value
    CSISM_ATT_LOCK_VAL,
    /// Lock Client Characteristic Configuration Descriptor
    CSISM_ATT_LOCK_CFG,

    /// Rank Characteristic Declaration
    CSISM_ATT_RANK_CHAR,
    /// Rank Characteristic Value
    CSISM_ATT_RANK_VAL,

    CSISM_ATT_MAX_NB,
};

/// Coordinated Set status bit field meaning
enum csism_set_status_bf
{
    /// Indicate if Coordinated Set is used or not
    CSISM_SET_STATUS_ADDED_POS = 0,
    CSISM_SET_STATUS_ADDED_BIT = CO_BIT(CSISM_SET_STATUS_ADDED_POS),

    /// Indicate if Coordinated Set is locked or not
    CSISM_SET_STATUS_LOCKED_POS = 1,
    CSISM_SET_STATUS_LOCKED_BIT = CO_BIT(CSISM_SET_STATUS_LOCKED_POS),

    /// Indicate if a notification is being sent
    CSISM_SET_STATUS_SENDING_NTF_POS = 2,
    CSISM_SET_STATUS_SENDING_NTF_BIT = CO_BIT(CSISM_SET_STATUS_SENDING_NTF_POS),
};

/// General status bit field meaning
enum csism_status_bf
{
    /// Indicate if module is busy or not (is adding a Coordinated Set or is updating
    /// SIRK for a Coordinated Set)
    CSISM_STATUS_BUSY_POS = 0,
    CSISM_STATUS_BUSY_BIT = CO_BIT(CSISM_STATUS_BUSY_POS),

    /// Indicate if PSRI is generated has part of Add procedure
    CSISM_STATUS_PSRI_ADD_POS = 1,
    CSISM_STATUS_PSRI_ADD_BIT = CO_BIT(CSISM_STATUS_PSRI_ADD_POS),

    /// Indicate if PSRI is generated has part of Update procedure
    CSISM_STATUS_PSRI_UPDATE_POS = 2,
    CSISM_STATUS_PSRI_UPDATE_BIT = CO_BIT(CSISM_STATUS_PSRI_UPDATE_POS),

    /// State of PSRI generation procedure
    CSISM_STATUS_PSRI_LSB = 4,
    CSISM_STATUS_PSRI_MASK = 0x30,
};

/// Connection status bit field meaning
enum csism_con_status_bf
{
    /// Indicate if authorization from upper layer is expected
    CSISM_CON_STATUS_WAIT_AUTH_POS = 0,
    CSISM_CON_STATUS_WAIT_AUTH_BIT = CO_BIT(CSISM_CON_STATUS_WAIT_AUTH_POS),

    /// Action for which an authorization from upper layer is expected
    CSISM_CON_STATUS_ACTION_LSB = 1,
    CSISM_CON_STATUS_ACTION_MASK = 0x0E,

    /// Indicate if unlimited authorization has been provided for the Client device
    CSISM_CON_STATUS_UNLIMITED_AUTH_POS = 4,
    CSISM_CON_STATUS_UNLIMITED_AUTH_BIT = CO_BIT(CSISM_CON_STATUS_UNLIMITED_AUTH_POS),
};

/// State for PSRI generation procedure
enum csism_psri_gen_state
{
    /// Idle
    CSISM_PSRI_GEN_STATE_IDLE = 0,
    /// Generating a random number
    CSISM_PSRI_GEN_STATE_RAND_NB,
    /// Generating PSRI
    CSISM_PSRI_GEN_STATE_PSRI,
};

/// Dummy value provided to GATT for sending of notifications
enum csism_gatt_dummy_ntf
{
    /// Set local index
    CSISM_GATT_DUMMY_NTF_SET_LID_LSB = 0,
    CSISM_GATT_DUMMY_NTF_SET_LID_MASK = 0x00FF,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure
typedef struct csism_buf_metadata
{
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Characteristic type
    uint8_t char_type;
    /// Notification policy
    uint8_t ntf_policy;
    /// Connection local index
    uint8_t con_lid;
} csism_buf_metadata_t;

/// Connection information structure
typedef struct csism_con
{
    /// Status bit field
    uint8_t status_bf;
    /// Client configuration
    uint8_t cli_cfg_bf;
    /// Token
    uint16_t token;
} csism_con_t;

/// Coordinated Set information structure
typedef struct csism_set
{
    /// Lock timeout timer
    co_time_timer_t timer_lock;
    /// Notification queue
    co_list_t ntf_queue;
    /// Start handle
    uint16_t shdl;
    /// End handle
    uint16_t ehdl;
    /// Offset of characteristic value attribute in the service
    uint8_t offset[CSIS_CHAR_TYPE_MAX];
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Number of devices in the Coordinated Set
    uint8_t size;
    /// Rank in the Coordinated Set
    uint8_t rank;
    /// Configuration bit field
    uint8_t cfg_bf;
    /// Lock timeout in seconds
    uint8_t lock_timeout_s;
    /// Connection handle for which the Coordinated Set is locked
    uint8_t lock_con_lid;
    /// SIRK value
    csis_sirk_t sirk;
    /// PSRI value
    csis_psri_t psri;
    /// Connection information structures
    csism_con_t con_info[BLE_CONNECTION_MAX];
} csism_set_t;

/// Coordinated Set Identification Service Set Member environment structure
typedef struct csism_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const csism_cb_t* p_cb;
    /// GATT User local index
    uint8_t user_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Number of Coordinated Set the device belongs to
    uint8_t nb_sets;
    /// Coordinated Set local index for which PSRI is generated
    uint8_t set_lid_psri;
    /// Coordinated Set information structure
    csism_set_t set_info[__ARRAY_EMPTY];
} csism_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Coordinated Set Identification Service description
__STATIC const gatt_att16_desc_t csism_att[CSISM_ATT_MAX_NB] =
{
    /// Coordinated Set Identification Service Declaration
    [CSISM_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// Set Identity Resolving Key Characteristic Declaration
    [CSISM_ATT_SIRK_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Set Identity Resolving Key Characteristic Value
    [CSISM_ATT_SIRK_VAL] = {GATT_CHAR_CSIS_SIRK, PROP(RD), OPT(NO_OFFSET) | CSIS_SIRK_LEN},
    /// Set Identity Resolving Key Characteristic Client Characteristic Configuration Descriptor
    [CSISM_ATT_SIRK_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET)},

    /// Size Characteristic Declaration
    [CSISM_ATT_SIZE_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Size Characteristic Value
    [CSISM_ATT_SIZE_VAL] = {GATT_CHAR_CSIS_SIZE, PROP(RD), OPT(NO_OFFSET) | CSIS_SIZE_LEN},
    /// Size Characteristic Client Characteristic Configuration Descriptor
    [CSISM_ATT_SIZE_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET)},

    /// Lock Characteristic Declaration
    [CSISM_ATT_LOCK_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Lock Characteristic Value
    [CSISM_ATT_LOCK_VAL] = {GATT_CHAR_CSIS_LOCK, PROP(RD) | PROP(WR) | PROP(N), OPT(NO_OFFSET) | CSIS_LOCK_LEN},
    /// Lock Characteristic Client Characteristic Configuration Descriptor
    [CSISM_ATT_LOCK_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), OPT(NO_OFFSET)},

    /// Rank Characteristic Declaration
    [CSISM_ATT_RANK_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Rank Characteristic Value
    [CSISM_ATT_RANK_VAL] = {GATT_CHAR_CSIS_RANK, PROP(RD), OPT(NO_OFFSET) | CSIS_RANK_LEN},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Add an instance of the Coordinated Set Identification service in the database
 *
 * @param[in] p_set_info        Pointer to Coordinated Set information structure
 * @param[in] nb_att_rsvd       Number of attributes reserved for the service
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csism_csis_add(csism_set_t* p_set_info, uint16_t nb_att_rsvd)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Status
    uint16_t status;
    // Number of attributes in the service
    uint8_t nb_atts = CSISM_ATT_MIN_NB;
    // List of attribute information
    gatt_att16_desc_t csis_att[CSISM_ATT_MAX_NB];

    // Copy information about mandatory attributes
    memcpy(&csis_att[CSISM_ATT_SVC], &csism_att[CSISM_ATT_SVC],
           CSISM_ATT_MIN_NB * sizeof(gatt_att16_desc_t));

    // Check if sending of notifications is supported for Set Identity Resolving Key characteristic
    if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIRK_NTF))
    {
        // Add the Client Characteristic Configuration descriptor
        memcpy(&csis_att[nb_atts], &csism_att[CSISM_ATT_SIRK_CFG], sizeof(gatt_att16_desc_t));
        csis_att[nb_atts - PRF_ATT_OFFSET_CHAR_VAL].info |= PROP(N);

        nb_atts += 1;
    }

    // Keep offset of Set Identity Resolving Key characteristic value
    p_set_info->offset[CSIS_CHAR_TYPE_SIRK] = CSISM_ATT_SIRK_VAL;

    // Check if Size characteristic is supported
    if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIZE))
    {
        // Keep offset of Size characteristic value
        p_set_info->offset[CSIS_CHAR_TYPE_SIZE] = nb_atts + 1;

        // Add attributes for the Size characteristic
        memcpy(&csis_att[nb_atts], &csism_att[CSISM_ATT_SIZE_CHAR], 2 * sizeof(gatt_att16_desc_t));
        nb_atts += 2;

        // Check if sending of notifications is supported for Size characteristic
        if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIZE_NTF))
        {
            // Add the Client Characteristic Configuration descriptor
            memcpy(&csis_att[nb_atts], &csism_att[CSISM_ATT_SIZE_CFG], sizeof(gatt_att16_desc_t));
            csis_att[nb_atts - PRF_ATT_OFFSET_CHAR_VAL].info |= PROP(N);
            nb_atts += 1;
        }
    }

    // Check if Lock characteristic is supported
    if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_LOCK))
    {
        // Keep offset of Lock characteristic value
        p_set_info->offset[CSIS_CHAR_TYPE_LOCK] = nb_atts + 1;
        // Keep offset of Rank characteristic value
        p_set_info->offset[CSIS_CHAR_TYPE_RANK] = nb_atts + 4;

        // Add attributes for the Lock characteristic and the Rank characteristic
        memcpy(&csis_att[nb_atts], &csism_att[CSISM_ATT_LOCK_CHAR], 5 * sizeof(gatt_att16_desc_t));
        nb_atts += 5;
    }

    status = gatt_db_svc16_add(p_csism_env->user_lid, SVC_SEC_LVL(NO_AUTH), GATT_SVC_COORD_SET_IDENTIFICATION,
                               nb_atts, NULL, &csis_att[0], co_max(nb_atts, nb_att_rsvd),
                               &p_set_info->shdl);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Compute service end handle
        p_set_info->ehdl = p_set_info->shdl + nb_atts;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Continue PSRI generation procedure
 *
 * @param[in] p_set_info    Pointer to Coordinated Set information structure
 * @param[in] status        Status
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csism_psri_gen_continue(csism_set_t* p_set_info, uint16_t status)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Get current procedure state
    uint8_t state = GETF(p_csism_env->status_bf, CSISM_STATUS_PSRI);

    if (status == GAP_ERR_NO_ERROR)
    {
        if (state == CSISM_PSRI_GEN_STATE_IDLE)
        {
            // Need to generate a random number, allocate a GAPM_GEN_RAND_NB_IND message
            struct gapm_gen_rand_nb_cmd *p_cmd = KE_MSG_ALLOC(GAPM_GEN_RAND_NB_CMD, TASK_GAPM,
                                                              PRF_SRC_TASK(CSISM), gapm_gen_rand_nb_cmd);

            if (p_cmd != NULL)
            {
                // Fill the message
                p_cmd->operation = GAPM_GEN_RAND_NB;

                // Send the message
                ke_msg_send(p_cmd);

                // Update procedure state
                SETF(p_csism_env->status_bf, CSISM_STATUS_PSRI, CSISM_PSRI_GEN_STATE_RAND_NB);
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }
        }
        else if (state == CSISM_PSRI_GEN_STATE_RAND_NB)
        {
            // Allocate a GAPM_GEN_RAND_NB_IND message
            struct gapm_use_enc_block_cmd *p_cmd = KE_MSG_ALLOC(GAPM_USE_ENC_BLOCK_CMD, TASK_GAPM,
                                                                PRF_SRC_TASK(CSISM), gapm_use_enc_block_cmd);

            if (p_cmd != NULL)
            {
                // Fill the message
                p_cmd->operation = GAPM_USE_ENC_BLOCK;
                memcpy(&p_cmd->operand_1[0], &p_set_info->sirk.sirk[0], CSIS_SIRK_LEN);
                memset(&p_cmd->operand_2[0], 0, GAP_KEY_LEN);
                memcpy(&p_cmd->operand_2[0], &p_set_info->psri.psri[CSIS_PRAND_POS], CSIS_PRAND_LEN);

                // Send the message
                ke_msg_send(p_cmd);

                // Update procedure state
                SETF(p_csism_env->status_bf, CSISM_STATUS_PSRI, CSISM_PSRI_GEN_STATE_PSRI);
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }
        }
        else // if (state == CSISM_PSRI_GEN_STATE_PSRI)
        {
            // Coordinated Set has been added
            SETB(p_set_info->status_bf, CSISM_SET_STATUS_ADDED, 1);
        }
    }

    if ((status != GAP_ERR_NO_ERROR)
            || (state == CSISM_PSRI_GEN_STATE_PSRI))
    {
        // Pointer to set of callback for communication with upper layer
        const csism_cb_t* p_cb = p_csism_env->p_cb;
        // Command code
        uint16_t cmd_code;

        if (GETB(p_csism_env->status_bf, CSISM_STATUS_PSRI_ADD))
        {
            cmd_code = CSISM_ADD;
            SETB(p_csism_env->status_bf, CSISM_STATUS_PSRI_ADD, 0);
        }
        else if (GETB(p_csism_env->status_bf, CSISM_STATUS_PSRI_UPDATE))
        {
            cmd_code = CSISM_UPDATE_PSRI;
            SETB(p_csism_env->status_bf, CSISM_STATUS_PSRI_UPDATE, 0);
        }
        else
        {
            cmd_code = CSISM_SET_SIRK;
        }

        // Escape from Busy state
        SETB(p_csism_env->status_bf, CSISM_STATUS_BUSY, 0);

        // Call the command complete event callback
        p_cb->cb_cmp_evt(cmd_code, status, p_set_info->set_lid, &p_set_info->psri);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check if an SIRK value is used for one of the Coordinated Sets the device belongs
 * to
 *
 * @param[in] p_sirk    Pointer to SIRK value
 *
 * @return True if SIRK value is used, else False
 ****************************************************************************************
 */
__STATIC bool csism_is_sirk_used(csis_sirk_t* p_sirk)
{
    // Indicate if SIRK value is used or not
    bool is_used = false;
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Coordinated Set local index
    uint8_t set_lid;

    for (set_lid = 0; set_lid < p_csism_env->nb_sets; set_lid++)
    {
        // Pointer to Coordinated Set information structure
        csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];

        if (GETB(p_set_info->status_bf, CSISM_SET_STATUS_ADDED))
        {
            if (!memcmp(&p_set_info->sirk.sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN))
            {
                // SIRK is already used
                is_used = true;
                break;
            }
        }
    }

    return (is_used);
}

/**
 ****************************************************************************************
 * @brief Get information structure for a Coordinated Set
 *
 * @param[in] set_lid           Coordinated Set local index
 * @param[out] pp_set_info      Pointer at which found Coordinated Set information structure
 * will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csism_get_set_info(uint8_t set_lid, csism_set_t** pp_set_info)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Status
    uint16_t status;

    if (p_csism_env != NULL)
    {
        if (set_lid < p_csism_env->nb_sets)
        {
            // Pointer to Coordinated Set information structure
            csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];

            if (GETB(p_set_info->status_bf, CSISM_SET_STATUS_ADDED))
            {
                *pp_set_info = p_set_info;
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
 * @brief Seek for a non-already added Coordinated Set
 *
 * @return Pointer to found available Coordinated Set information structure, else NULL
 ****************************************************************************************
 */
__STATIC csism_set_t* csism_seek_available_set(void)
{
    // Pointer to found Coordinated Set information structure
    csism_set_t* p_set_info_found = NULL;
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Coordinated Set local index
    uint8_t set_lid;

    for (set_lid = 0; set_lid < p_csism_env->nb_sets; set_lid++)
    {
        // Pointer to Coordinated Set information structure
        csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];

        if (!GETB(p_set_info->status_bf, CSISM_SET_STATUS_ADDED))
        {
            p_set_info_found = p_set_info;
            break;
        }
    }

    return (p_set_info_found);
}

/**
 ****************************************************************************************
 * @brief Request an authorization from upper layer
 ****************************************************************************************
 */
__STATIC uint16_t csism_send_authorization_req_ind(csism_set_t* p_set_info, uint8_t con_lid,
                                                   uint8_t action, uint16_t token)
{
    // Status
    uint16_t status;
    // Pointer to Connection information structure
    csism_con_t* p_con_info = &p_set_info->con_info[con_lid];

    // Check that an authorization is not already expected
    if (!GETB(p_con_info->status_bf, CSISM_CON_STATUS_WAIT_AUTH))
    {
        // Pointer to Environment structure
        csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
        // Pointer to set of callback for communication with upper layer
        const csism_cb_t* p_cb = p_csism_env->p_cb;

        SETB(p_con_info->status_bf, CSISM_CON_STATUS_WAIT_AUTH, 1);
        SETF(p_con_info->status_bf, CSISM_CON_STATUS_ACTION, action);
        p_con_info->token = token;

        // Request authorization from upper layer
        p_cb->cb_auth_req(p_set_info->set_lid, con_lid, action);

        status = GAP_ERR_NO_ERROR;
    }
    else
    {
        status = ATT_ERR_INSUFF_AUTHOR;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint16_t csism_cli_cfg_written_sirk_auth(csism_set_t* p_set_info, uint8_t con_lid,
                                                  co_buf_t* p_buf, uint16_t token)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    do
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Pointer to Connection information structure
        csism_con_t* p_con_info = &p_set_info->con_info[con_lid];
        // Extract the written configuration
        uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));
        // Action
        uint8_t action = CSISM_ACTION_NTF_EN;

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            if (!(p_con_info->cli_cfg_bf & CO_BIT(CSIS_CHAR_TYPE_SIRK)))
            {
                // Sending of notification is already disabled
                break;
            }
            else
            {
                action = CSISM_ACTION_NTF_DIS;
            }
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            if (p_con_info->cli_cfg_bf & CO_BIT(CSIS_CHAR_TYPE_SIRK))
            {
                // Sending of notification is already enabled
                break;
            }
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
            break;
        }

        status = csism_send_authorization_req_ind(p_set_info, con_lid, action, token);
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
 * @param[in] char_type     Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csism_prepare_buf_cfg(co_buf_t** pp_buf, uint8_t cli_cfg_bf, uint8_t char_type)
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
 * @brief Allocate and prepare a buffer containing value of Set Identity Resolving Key
 * characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 * @param[in] p_set_info    Pointer to Coordinated Set information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csism_prepare_buf_sirk(co_buf_t** pp_buf, csism_set_t* p_set_info)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, CSIS_SIRK_LEN, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);

        // Fill the buffer
        memcpy(p_data, &p_set_info->sirk.sirk[0], CSIS_SIRK_LEN);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Size or Rank or Lock characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 * @param[in] p_set_info    Pointer to Coordinated Set information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csism_prepare_buf(co_buf_t** pp_buf, csism_set_t* p_set_info, uint8_t char_type)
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
            case (CSIS_CHAR_TYPE_SIZE):
            {
                *p_data = p_set_info->size;
            } break;

            case (CSIS_CHAR_TYPE_LOCK):
            {
                *p_data = GETB(p_set_info->status_bf, CSISM_SET_STATUS_LOCKED)
                                                ? CSIS_LOCK_LOCKED : CSIS_LOCK_UNLOCKED;
            } break;

            // case (CSIS_CHAR_TYPE_RANK)
            default:
            {
                *p_data = p_set_info->rank;
            } break;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check content of notification queue for a Coordinated Set
 *
 * @param[in] p_set_info        Pointer to Coordinated Set information structure
 * @param[in] sent              Indicate if function is called after indication that a
 * notification has been sent
 ****************************************************************************************
 */
__STATIC void csism_check_ntf_queue(csism_set_t* p_set_info, bool sent)
{
    if (sent)
    {
        // Clear the bit indicating that a notification is being sent
        SETB(p_set_info->status_bf, CSISM_SET_STATUS_SENDING_NTF, 0);
    }

    // Check if a notification must and be can be sent
    while (!GETB(p_set_info->status_bf, CSISM_SET_STATUS_SENDING_NTF)
                && co_list_pick(&p_set_info->ntf_queue))
    {
        // Extract the first buffer from the list
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_set_info->ntf_queue);
        // Pointer to Buffer Metadata structure
        csism_buf_metadata_t* p_metadata = (csism_buf_metadata_t*)co_buf_metadata(p_buf);
        // Connection bit field
        uint32_t conidx_bf = 0;

        // Prepare bit field indicating to which Client device, notification must be sent
        if (p_metadata->ntf_policy == PRF_EVT_POLICY_SINGLE)
        {
            if (p_set_info->con_info[p_metadata->con_lid].cli_cfg_bf & CO_BIT(p_metadata->char_type))
            {
                conidx_bf |= CO_BIT(p_metadata->con_lid);
            }
        }
        else
        {
            // Connection local index
            uint8_t con_lid;

            for (con_lid = 0 ; con_lid < BLE_CONNECTION_MAX ; con_lid++)
            {
                if (p_metadata->ntf_policy == PRF_EVT_POLICY_ALL_BUT)
                {
                    if (con_lid == p_metadata->con_lid)
                    {
                        continue;
                    }
                }

                if (p_set_info->con_info[con_lid].cli_cfg_bf & CO_BIT(p_metadata->char_type))
                {
                    conidx_bf |= CO_BIT(con_lid);
                }
            }
        }

        // Check if notification must be sent to at least one Client device
        if (conidx_bf != 0)
        {
            // Pointer to Environment structure
            csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
            // Handle
            uint16_t hdl = p_set_info->shdl + p_set_info->offset[p_metadata->char_type];
            // Dummy value
            uint16_t dummy = 0;

            // Prepare dummy value
            SETF(dummy, CSISM_GATT_DUMMY_NTF_SET_LID, p_set_info->set_lid);

            // Send the notification
            if (gatt_srv_event_mtp_send(conidx_bf, p_csism_env->user_lid, dummy,
                                        GATT_NOTIFY, hdl, p_buf, true) == GAP_ERR_NO_ERROR)
            {
                // Set the bit indicating that a notification is being sent
                SETB(p_set_info->status_bf, CSISM_SET_STATUS_SENDING_NTF, 1);
            }
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Send a notification for a characteristic
 *
 * @param[in] p_set_info        Pointer to Coordinated Set information structure
 * @param[in] char_type         Characteristic type
 * @param[in] ntf_policy        Notification policy
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void csism_send_ntf(csism_set_t* p_set_info, uint8_t char_type, uint8_t ntf_policy, uint8_t con_lid)
{
    // Buffer containing the message to be sent
    co_buf_t* p_buf = NULL;
    // Status
    uint16_t status;

    // Prepare the buffer
    if (char_type == CSIS_NTF_CHAR_TYPE_SIRK)
    {
        char_type = CSIS_CHAR_TYPE_SIRK;
        status = csism_prepare_buf_sirk(&p_buf, p_set_info);
    }
    else // if ((char_type == CSIS_NTF_CHAR_TYPE_SIZE) || (char_type == CSIS_NTF_CHAR_TYPE_LOCK))
    {
        if (char_type == CSIS_NTF_CHAR_TYPE_SIZE)
        {
            char_type = CSIS_CHAR_TYPE_SIZE;
        }
        else // if (char_type == CSIS_NTF_CHAR_TYPE_LOCK)
        {
            char_type = CSIS_CHAR_TYPE_LOCK;
        }

        status = csism_prepare_buf(&p_buf, p_set_info, char_type);
    }

    if (status == GAP_ERR_NO_ERROR)
    {
        // Pointer to Buffer Metadata structure
        csism_buf_metadata_t* p_metadata = (csism_buf_metadata_t*)co_buf_metadata(p_buf);

        // Fill the structure
        p_metadata->set_lid = p_set_info->set_lid;
        p_metadata->char_type = char_type;
        p_metadata->char_type = char_type;
        p_metadata->ntf_policy = ntf_policy;
        p_metadata->con_lid = con_lid;

        // Put buffer in the notification queue
        co_list_push_back(&p_set_info->ntf_queue, &p_buf->hdr);

        // Check notification queue
        csism_check_ntf_queue(p_set_info, false);
    }
}

/**
 ****************************************************************************************
 * @brief Handle write of a Client Characteristic Configuration descriptor
 *
 * @param[in] p_set_info        Pointer to Coordinated Set information structure
 * @param[in] con_lid           Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csism_cli_cfg_written(csism_set_t* p_set_info, uint8_t con_lid,
                                        uint8_t char_type, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Get pointer to data
    uint8_t *p_data = co_buf_data(p_buf);
    // Pointer to Connection information structure
    csism_con_t* p_con_info = &p_set_info->con_info[con_lid];
    // Extract the written configuration
    uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));
    // Keep current client configuration
    uint8_t cur_cli_cfg = p_con_info->cli_cfg_bf;

    if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
    {
        // Disable sending of notifications for this connection
        p_con_info->cli_cfg_bf &= ~CO_BIT(char_type);
    }
    else if (cli_cfg_val == PRF_CLI_START_NTF)
    {
        // Enable sending of notifications for this connection
        p_con_info->cli_cfg_bf |= CO_BIT(char_type);
    }
    else
    {
        status = ATT_ERR_VALUE_NOT_ALLOWED;
    }

    if ((status == GAP_ERR_NO_ERROR)
            && (cur_cli_cfg != p_con_info->cli_cfg_bf))
    {
        // Pointer to Environment structure
        csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
        // Pointer to set of callback for communication with upper layer
        const csism_cb_t* p_cb = p_csism_env->p_cb;

        // Inform upper layers about the new client configuration
        p_cb->cb_bond_data(p_set_info->set_lid, con_lid, p_con_info->cli_cfg_bf);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handle write of Lock characteristic value
 *
 * @param[in] p_set_info        Pointer to Coordinated Set information structure
 * @param[in] con_lid           Connection local index
 * @param[in] p_buf             Pointer to buffer containing the received data
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csism_lock_written(csism_set_t* p_set_info, uint8_t con_lid, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;

    if (co_buf_data_len(p_buf) == sizeof(uint8_t))
    {
        // Pointer to Buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract written Lock state
        uint8_t lock = *p_data;
        // Current Lock state
        uint8_t cur_lock = GETB(p_set_info->status_bf, CSISM_SET_STATUS_LOCKED);

        // Check the written value
        if ((lock >= CSIS_LOCK_MIN)
                && (lock < CSIS_LOCK_MAX))
        {
            if (lock == CSIS_LOCK_LOCKED)
            {
                if (!cur_lock)
                {
                    // Lock
                    SETB(p_set_info->status_bf, CSISM_SET_STATUS_LOCKED, 1);
                    p_set_info->lock_con_lid = con_lid;
                }
                else
                {
                    status = CSIS_ERR_LOCK_DENIED;
                }
            }
            else // if (lock == CSIS_LOCK_UNLOCKED)
            {
                if (cur_lock)
                {
                    // Check if the Client device releasing the lock is well the Client device
                    // that has locked
                    if (con_lid == p_set_info->lock_con_lid)
                    {
                        // Unlock
                        SETB(p_set_info->status_bf, CSISM_SET_STATUS_LOCKED, 0);
                    }
                    else
                    {
                        status = CSIS_ERR_LOCK_RELEASE_DISALLOWED;
                    }
                }
                // else nothing to do
            }

            // Check if Lock state has been updated
            if (cur_lock != GETB(p_set_info->status_bf, CSISM_SET_STATUS_LOCKED))
            {
                // Pointer to Environment structure
                csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
                // Pointer to set of callback for communication with upper layer
                const csism_cb_t* p_cb = p_csism_env->p_cb;
                // Lock state
                uint8_t lock = GETB(p_set_info->status_bf, CSISM_SET_STATUS_LOCKED)
                                                            ? CSIS_LOCK_LOCKED : CSIS_LOCK_UNLOCKED;

                if (lock == CSIS_LOCK_LOCKED)
                {
                    // Start lock timeout timer
                    co_time_timer_set(&p_set_info->timer_lock, (uint32_t)p_set_info->lock_timeout_s * 1000);
                }

                // Inform upper layers about the new Lock state
                p_cb->cb_lock(p_set_info->set_lid, lock, con_lid, CSISM_UNLOCK_REASON_PEER_REQ);

                // Send a notification for the characteristic
                csism_send_ntf(p_set_info, CSIS_CHAR_TYPE_LOCK, PRF_EVT_POLICY_ALL_BUT, con_lid);
            }
        }
        else
        {
            status = CSIS_ERR_INVALID_LOCK_VALUE;
        }
    }
    else
    {
        status = GATT_ERR_INVALID_ATT_LEN;
    }

    return (status);
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called when lock timeout timer expires for a Coordinated Set.
 *
 * @param[in] p_env     Pointer to Coordinated Set information structure
 ****************************************************************************************
 */
__STATIC void csism_cb_timer_lock(void* p_env)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info = (csism_set_t*)p_env;
    // Pointer to set of callback for communication with upper layer
    const csism_cb_t* p_cb = p_csism_env->p_cb;

    // Sanity check
    ASSERT_WARN(GETB(p_set_info->status_bf, CSISM_SET_STATUS_LOCKED), p_set_info->set_lid, 0);

    // Device is not locked anymore
    SETB(p_set_info->status_bf, CSISM_SET_STATUS_LOCKED, 0);

    // Inform upper layers about the new Lock state
    p_cb->cb_lock(p_set_info->set_lid, CSIS_LOCK_UNLOCKED,
                  p_set_info->lock_con_lid, CSISM_UNLOCK_REASON_TIMEOUT);

    // Send a notification for the characteristic
    csism_send_ntf(p_set_info, CSIS_CHAR_TYPE_LOCK, PRF_EVT_POLICY_ALL, 0);
}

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
__STATIC void csism_cb_gatt_event_sent(uint8_t con_lid, uint8_t user_lid,
                                       uint16_t dummy, uint16_t status)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Coordinated Set local index
    uint8_t set_lid = GETF(dummy, CSISM_GATT_DUMMY_NTF_SET_LID);
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];

    // Check notification queue
    csism_check_ntf_queue(p_set_info, true);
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
__STATIC void csism_cb_gatt_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                         uint16_t hdl, uint16_t offset, uint16_t max_length)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Status
    uint16_t status = CSIS_ERR_UNEXPECTED;
    // Coordinated Set local index
    uint8_t set_lid;
    // Pointer to buffer containing the read response
    co_buf_t* p_buf = NULL;
    // Send confirmation to GATT
    bool send_cfm = true;

    for (set_lid = 0; set_lid < p_csism_env->nb_sets; set_lid++)
    {
        // Pointer to Coordinated Set information structure
        csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];

        // Check if the read attribute belongs to the service
        if ((hdl > p_set_info->shdl)
                && (hdl <= p_set_info->ehdl))
        {
            // Attribute offset in the service
            uint8_t att_offset = hdl - p_set_info->shdl;
            // Pointer to Connection information structure
            csism_con_t* p_con_info = &p_set_info->con_info[con_lid];

            if (att_offset == p_set_info->offset[CSIS_CHAR_TYPE_SIRK])
            {
                // Check if authorization is required
                if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIRK_AUTH)
                        && !GETB(p_con_info->status_bf, CSISM_CON_STATUS_UNLIMITED_AUTH))
                {
                    status = csism_send_authorization_req_ind(p_set_info, con_lid,
                                                              CSISM_ACTION_READ_SIRK, token);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        send_cfm = false;
                    }
                }
                else
                {
                    // Read for Set Identity Resolving Key characteristic
                    status = csism_prepare_buf_sirk(&p_buf, p_set_info);
                }
            }
            else if (att_offset == (p_set_info->offset[CSIS_CHAR_TYPE_SIRK] + 1))
            {
                // Check if authorization is required
                if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIRK_AUTH))
                {
                    if (!GETB(p_con_info->status_bf, CSISM_CON_STATUS_WAIT_AUTH)
                            && !GETB(p_con_info->status_bf, CSISM_CON_STATUS_UNLIMITED_AUTH))
                    {
                        status = csism_send_authorization_req_ind(p_set_info, con_lid,
                                                                  CSISM_ACTION_READ_SIRK_CFG, token);

                        if (status == GAP_ERR_NO_ERROR)
                        {
                            send_cfm = false;
                        }
                    }
                    else
                    {
                        status = ATT_ERR_INSUFF_AUTHOR;
                    }
                }
                else
                {
                    // Read for Client Characteristic Configuration descriptor for Set Identity
                    // Resolving Key characteristic
                    status = csism_prepare_buf_cfg(&p_buf, p_con_info->cli_cfg_bf,
                                                   CSIS_NTF_CHAR_TYPE_SIRK);
                }
            }
            else if (att_offset == p_set_info->offset[CSIS_CHAR_TYPE_SIZE])
            {
                // Read for Size characteristic
                status = csism_prepare_buf(&p_buf, p_set_info, CSIS_CHAR_TYPE_SIZE);
            }
            else if (att_offset == (p_set_info->offset[CSIS_CHAR_TYPE_SIZE] + 1))
            {
                // Read for Client Characteristic Configuration descriptor for Size characteristic
                status = csism_prepare_buf_cfg(&p_buf, p_con_info->cli_cfg_bf, CSIS_NTF_CHAR_TYPE_SIZE);
            }
            else if (att_offset == p_set_info->offset[CSIS_CHAR_TYPE_LOCK])
            {
                // Read for Lock characteristic
                status = csism_prepare_buf(&p_buf, p_set_info, CSIS_CHAR_TYPE_LOCK);
            }
            else if (att_offset == (p_set_info->offset[CSIS_CHAR_TYPE_LOCK] + 1))
            {
                // Read for Client Characteristic Configuration descriptor for Lock characteristic
                status = csism_prepare_buf_cfg(&p_buf, p_con_info->cli_cfg_bf, CSIS_NTF_CHAR_TYPE_LOCK);
            }
            else if (att_offset == p_set_info->offset[CSIS_CHAR_TYPE_RANK])
            {
                // Read for Lock characteristic
                status = csism_prepare_buf(&p_buf, p_set_info, CSIS_CHAR_TYPE_RANK);
            }

            break;
        }
    }

    if (send_cfm)
    {
        // Provide the prepared buffer to GATT
        gatt_srv_att_read_get_cfm(con_lid, user_lid, token, status,
                                  (p_buf) ? p_buf->data_len : 0, p_buf);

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
__STATIC void csism_cb_gatt_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token, uint16_t hdl,
                                        uint16_t offset, co_buf_t* p_buf)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Status
    uint16_t status = CSIS_ERR_UNEXPECTED;
    // Coordinated Set local index
    uint8_t set_lid;
    // Send confirmation to GATT
    bool send_cfm = true;

    for (set_lid = 0; set_lid < p_csism_env->nb_sets; set_lid++)
    {
        // Pointer to Coordinated Set information structure
        csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];

        // Check if the written attribute belongs to the service
        if ((hdl > p_set_info->shdl)
                && (hdl <= p_set_info->ehdl))
        {
            // Attribute offset in the service
            uint8_t att_offset = hdl - p_set_info->shdl;

            if (att_offset == (p_set_info->offset[CSIS_CHAR_TYPE_SIRK] + 1))
            {
                // Check if authorization is required
                if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIRK_AUTH)
                        && !GETB(p_set_info->con_info[con_lid].status_bf, CSISM_CON_STATUS_UNLIMITED_AUTH))
                {
                    // Check if authorization is needed
                    status = csism_cli_cfg_written_sirk_auth(p_set_info, con_lid, p_buf, token);

                    if ((status == GAP_ERR_NO_ERROR)
                            && GETB(p_set_info->con_info[con_lid].status_bf, CSISM_CON_STATUS_WAIT_AUTH))
                    {
                        send_cfm = false;
                    }
                }
                else
                {
                    // Update of Client Characteristic Configuration value for Set Identity Resolving
                    // Key characteristic
                    status = csism_cli_cfg_written(p_set_info, con_lid, CSIS_NTF_CHAR_TYPE_SIRK, p_buf);
                }
            }
            else if (att_offset == (p_set_info->offset[CSIS_CHAR_TYPE_SIZE] + 1))
            {
                // Update of Client Characteristic Configuration value for Size characteristic
                status = csism_cli_cfg_written(p_set_info, con_lid, CSIS_NTF_CHAR_TYPE_SIZE, p_buf);
            }
            else if (att_offset == p_set_info->offset[CSIS_CHAR_TYPE_LOCK])
            {
                // Lock characteristic has been written
                status = csism_lock_written(p_set_info, con_lid, p_buf);
            }
            else if (att_offset == (p_set_info->offset[CSIS_CHAR_TYPE_LOCK] + 1))
            {
                // Update of Client Characteristic Configuration value for Lock characteristic
                status = csism_cli_cfg_written(p_set_info, con_lid, CSIS_NTF_CHAR_TYPE_LOCK, p_buf);
            }

            break;
        }
    }

    if (send_cfm)
    {
        // Inform GATT about handling
        gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
    }
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t csism_cb_gatt = {
    .cb_event_sent = csism_cb_gatt_event_sent,
    .cb_att_read_get = csism_cb_gatt_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = csism_cb_gatt_att_val_set,
};

/*
 * NATIVE HANDLERS
 ****************************************************************************************
 */

uint16_t csism_add(uint8_t cfg_bf, uint8_t size, uint8_t rank, uint8_t lock_timeout_s,
                   uint8_t nb_att_rsvd, csis_sirk_t* p_sirk)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Status
    uint16_t status;

    if (p_csism_env != NULL)
    {
        // Null SIRK value
        uint8_t null_sirk[CSIS_SIRK_LEN] = {0};

        // Check provided parameters
        if ((size >= CSIS_SIZE_MIN)
                && (rank > 0) && (rank <= size)
                && (lock_timeout_s != 0)
                && (p_sirk != NULL)
                && memcmp(&null_sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN))
        {
            if (!GETB(p_csism_env->status_bf, CSISM_STATUS_BUSY))
            {
                // Check that the provided SIRK is not already used
                if (!csism_is_sirk_used(p_sirk))
                {
                    // Pointer to Coordinated Set information structure
                    csism_set_t* p_set_info = csism_seek_available_set();

                    if (p_set_info != NULL)
                    {
                        // Keep provided parameters and fill structure
                        p_set_info->cfg_bf = cfg_bf;
                        p_set_info->size = size;
                        p_set_info->rank = rank;
                        p_set_info->lock_timeout_s = lock_timeout_s;
                        memcpy(&p_set_info->sirk.sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN);

                        // Initialize the lock timer
                        p_set_info->timer_lock.p_env = p_set_info;
                        p_set_info->timer_lock.cb = csism_cb_timer_lock;

                        // Add the Service
                        status = csism_csis_add(p_set_info, nb_att_rsvd);

                        if (status == GAP_ERR_NO_ERROR)
                        {
                            // Initialize PSRI generation procedure
                            SETB(p_csism_env->status_bf, CSISM_STATUS_PSRI_ADD, 1);
                            SETF(p_csism_env->status_bf, CSISM_STATUS_PSRI, CSISM_PSRI_GEN_STATE_IDLE);
                            p_csism_env->set_lid_psri = p_set_info->set_lid;

                            // Generate PSRI for the provided SIRK
                            status = csism_psri_gen_continue(p_set_info, GAP_ERR_NO_ERROR);

                            if (status == GAP_ERR_NO_ERROR)
                            {
                                // Go to BUSY state
                                SETB(p_csism_env->status_bf, CSISM_STATUS_BUSY, 1);
                            }
                        }
                    }
                    else
                    {
                        status = GAP_ERR_INSUFF_RESOURCES;
                    }
                }
                else
                {
                    status = GAP_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = PRF_PROC_IN_PROGRESS;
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

uint16_t csism_restore_bond_data(uint8_t con_lid, uint8_t set_lid, uint8_t cli_cfg_bf, uint8_t evt_cfg_bf)
{
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info;
    // Status
    uint16_t status = csism_get_set_info(set_lid, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check that connection has well been established
        if (gapc_get_conhdl(con_lid) != GAP_INVALID_CONHDL)
        {
            // Mask the provided bit field values
            cli_cfg_bf &= CSISM_CLI_CFG_BF_MASK;
            evt_cfg_bf &= cli_cfg_bf;

            // Keep the provided configuration
            p_set_info->con_info[con_lid].cli_cfg_bf = cli_cfg_bf;

            if (evt_cfg_bf != 0)
            {
                // Check if sending of notifications is supported for Set Identity Resolving Key
                // characteristic
                if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIRK_NTF)
                        && ((evt_cfg_bf & CO_BIT(CSIS_NTF_CHAR_TYPE_SIRK)) != 0))
                {
                    // Send a notification for the characteristic
                    csism_send_ntf(p_set_info, CSIS_NTF_CHAR_TYPE_SIRK,
                                   PRF_EVT_POLICY_SINGLE, con_lid);
                }

                // Check if Size characteristic is supported and if sending of notifications is
                // supported for this characteristic
                if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIZE)
                        && GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIZE_NTF)
                        && ((evt_cfg_bf & CO_BIT(CSIS_NTF_CHAR_TYPE_SIZE)) != 0))
                {
                    // Send a notification for the characteristic
                    csism_send_ntf(p_set_info, CSIS_NTF_CHAR_TYPE_SIZE,
                                   PRF_EVT_POLICY_SINGLE, con_lid);
                }

                // Check if Lock characteristic is supported
                if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_LOCK)
                        && ((evt_cfg_bf & CO_BIT(CSIS_NTF_CHAR_TYPE_LOCK)) != 0))
                {
                    // Send a notification for the characteristic
                    csism_send_ntf(p_set_info, CSIS_NTF_CHAR_TYPE_LOCK,
                                   PRF_EVT_POLICY_SINGLE, con_lid);
                }
            }
        }
    }

    return (status);
}

uint16_t csism_set_sirk(uint8_t set_lid, csis_sirk_t* p_sirk)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info;
    // Status
    uint16_t status = csism_get_set_info(set_lid, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Null SIRK value
        uint8_t null_sirk[CSIS_SIRK_LEN] = {0};

        // Check provided parameters
        if ((p_sirk != NULL)
                && memcmp(&null_sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN))
        {
            if (!GETB(p_csism_env->status_bf, CSISM_STATUS_BUSY))
            {
                // Check that the provided SIRK is not already used and if sending of notifications
                // is allowed for Set Identity Resolving Key characteristic
                if (!csism_is_sirk_used(p_sirk)
                        && GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIRK_NTF))
                {
                    // Keep the provided SIRK
                    memcpy(&p_set_info->sirk.sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN);

                    // Initialize PSRI generation procedure
                    SETF(p_csism_env->status_bf, CSISM_STATUS_PSRI, CSISM_PSRI_GEN_STATE_IDLE);
                    p_csism_env->set_lid_psri = p_set_info->set_lid;

                    // Generate PSRI for the provided SIRK
                    status = csism_psri_gen_continue(p_set_info, GAP_ERR_NO_ERROR);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Go to BUSY state
                        SETB(p_csism_env->status_bf, CSISM_STATUS_BUSY, 1);
                    }

                    // Check if sending of notifications is supported for Set Identity Resolving
                    // Key characteristic
                    if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIRK_NTF))
                    {
                        // Send a notification for the characteristic
                        csism_send_ntf(p_set_info, CSIS_CHAR_TYPE_SIRK, PRF_EVT_POLICY_ALL, 0);
                    }
                }
                else
                {
                    status = GAP_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = PRF_PROC_IN_PROGRESS;
            }
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t csism_update_psri(uint8_t set_lid)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info;
    // Status
    uint16_t status = csism_get_set_info(set_lid, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        if (!GETB(p_csism_env->status_bf, CSISM_STATUS_BUSY))
        {
            // Initialize PSRI generation procedure
            SETB(p_csism_env->status_bf, CSISM_STATUS_PSRI_UPDATE, 1);
            SETF(p_csism_env->status_bf, CSISM_STATUS_PSRI, CSISM_PSRI_GEN_STATE_IDLE);
            p_csism_env->set_lid_psri = p_set_info->set_lid;

            // Generate PSRI for the provided SIRK
            status = csism_psri_gen_continue(p_set_info, GAP_ERR_NO_ERROR);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Go to BUSY state
                SETB(p_csism_env->status_bf, CSISM_STATUS_BUSY, 1);
            }
        }
        else
        {
            status = PRF_PROC_IN_PROGRESS;
        }
    }

    return (status);
}

uint16_t csism_set_size(uint8_t set_lid, uint8_t size)
{
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info;
    // Status
    uint16_t status = csism_get_set_info(set_lid, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (size >= CSIS_SIZE_MIN)
        {
            // Check that the Size characteristic is supported and if value can be updated
            if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIZE)
                    && GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIZE_NTF))
            {
                // Keep the provided value
                p_set_info->size = size;

                // Check if sending of notifications is supported for Size characteristic
                if (GETB(p_set_info->cfg_bf, CSISM_ADD_CFG_SIZE_NTF))
                {
                    // Send a notification for the characteristic
                    csism_send_ntf(p_set_info, CSIS_CHAR_TYPE_SIZE, PRF_EVT_POLICY_ALL, 0);
                }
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

    return (status);
}

void csism_authorization_cfm(uint16_t cfm_status, uint8_t set_lid, uint8_t con_lid, uint8_t dont_ask)
{
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info;

    if (csism_get_set_info(set_lid, &p_set_info) == GAP_ERR_NO_ERROR)
    {
        // Check if indicated connection exists
        if (gapc_get_conhdl(con_lid) != GAP_INVALID_CONHDL)
        {
            // Pointer to Connection information structure
            csism_con_t* p_con_info = &p_set_info->con_info[con_lid];

            // Check if authorization is expected
            if (GETB(p_con_info->status_bf, CSISM_CON_STATUS_WAIT_AUTH))
            {
                // Pointer to Environment structure
                csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
                // Action
                uint8_t action = GETF(p_con_info->status_bf, CSISM_CON_STATUS_ACTION);
                // Pointer to Buffer
                co_buf_t *p_buf = NULL;

                // Authorization is no more expected
                SETB(p_con_info->status_bf, CSISM_CON_STATUS_WAIT_AUTH, 0);

                if (cfm_status == GAP_ERR_NO_ERROR)
                {
                    if (dont_ask != 0)
                    {
                        SETB(p_con_info->status_bf, CSISM_CON_STATUS_UNLIMITED_AUTH, 1);
                    }

                    switch (action)
                    {
                        case (CSISM_ACTION_READ_SIRK):
                        {
                            csism_prepare_buf_sirk(&p_buf, p_set_info);
                        } break;

                        case (CSISM_ACTION_READ_SIRK_CFG):
                        {
                            csism_prepare_buf_cfg(&p_buf, p_con_info->cli_cfg_bf,
                                                  CSIS_NTF_CHAR_TYPE_SIRK);
                        } break;

                        case (CSISM_ACTION_NTF_EN):
                        {
                            // Enable sending of notifications for this connection
                            p_con_info->cli_cfg_bf |= CO_BIT(CSIS_NTF_CHAR_TYPE_SIRK);
                        } break;

                        //case (CSISM_ACTION_NTF_DIS):
                        default:
                        {
                            // Enable sending of notifications for this connection
                            p_con_info->cli_cfg_bf &= ~CO_BIT(CSIS_NTF_CHAR_TYPE_SIRK);
                        } break;
                    }
                }
                else
                {
                    cfm_status = ATT_ERR_INSUFF_AUTHOR;
                }

                if (action < CSISM_ACTION_NTF_EN)
                {
                    // Provide the prepared buffer to GATT
                    gatt_srv_att_read_get_cfm(con_lid, p_csism_env->user_lid, p_con_info->token, cfm_status,
                                              (p_buf) ? p_buf->data_len : 0, p_buf);
                }
                else
                {
                    // Pointer to set of callback for communication with upper layer
                    const csism_cb_t* p_cb = p_csism_env->p_cb;

                    // Inform upper layers about the new client configuration
                    p_cb->cb_bond_data(p_set_info->set_lid, con_lid, p_con_info->cli_cfg_bf);

                    // Inform GATT about handling
                    gatt_srv_att_val_set_cfm(con_lid, p_csism_env->user_lid, p_con_info->token, cfm_status);
                }

                if (p_buf != NULL)
                {
                    // Release the allocated buffer
                    co_buf_release(p_buf);
                }
            }
        }
    }
}

uint16_t csism_get_shdl(uint8_t set_lid, uint16_t* p_shdl)
{
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info;
    // Status
    uint16_t status = csism_get_set_info(set_lid, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        if (p_shdl != NULL)
        {
            *p_shdl = p_set_info->shdl;
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

#if (BLE_CSISM_MSG_API)
/**
 ****************************************************************************************
 * @brief Send a CSISM_IND(CSISM_LOCK) message to upper layer
 *
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] lock          New lock state
 * @param[in] con_lid       Connection local index of connection for which Coordinated Set
 * has been locked or was locked
 * @param[in] reason        Reason why Coordinated Set is not locked anymore
 ****************************************************************************************
 */
__STATIC void csism_msg_cb_lock(uint8_t set_lid, uint8_t lock, uint8_t con_lid, uint8_t reason)
{
    // Allocate the indication message
    csism_lock_ind_t *p_ind = KE_MSG_ALLOC(CSISM_IND, PRF_DST_TASK(CSISM),
                                           PRF_SRC_TASK(CSISM), csism_lock_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISM_LOCK;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->lock = lock;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CSISM_IND(CSISM_BOND_DATA) message to upper layer
 *
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] lock          New lock state
 * @param[in] con_lid       Connection local index of connection for which Coordinated Set
 * has been locked or was locked
 * @param[in] reason        Reason why Coordinated Set is not locked anymore
 ****************************************************************************************
 */
__STATIC void csism_msg_cb_bond_data(uint8_t set_lid, uint8_t con_lid, uint8_t cli_cfg_bf)
{
    // Allocate the indication message
    csism_bond_data_ind_t *p_ind = KE_MSG_ALLOC(CSISM_IND, PRF_DST_TASK(CSISM),
                                                PRF_SRC_TASK(CSISM), csism_bond_data_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISM_BOND_DATA;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CSISM_REQ_IND(CSISM_AUTHORIZATION) message to upper layer
 *
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] con_lid       Connection local index
 * @param[in] action        Action for which authorization is required
 ****************************************************************************************
 */
__STATIC void csism_msg_cb_auth_req(uint8_t set_lid, uint8_t con_lid, uint8_t action)
{
    // Allocate the indication message
    csism_authorization_req_ind_t *p_req_ind = KE_MSG_ALLOC(CSISM_REQ_IND, PRF_DST_TASK(CSISM),
                                                            PRF_SRC_TASK(CSISM), csism_authorization_req_ind);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = CSISM_AUTHORIZATION;
        p_req_ind->set_lid = set_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->action = action;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CSISM_CMP_EVT message to upper layer
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] p_psri        Pointer to generated PSRI value
 ****************************************************************************************
 */
__STATIC void csism_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t set_lid, csis_psri_t* p_psri)
{
    // Allocate the command complete event message
    csism_cmp_evt_t *p_cmp_evt = KE_MSG_ALLOC(CSISM_CMP_EVT, PRF_DST_TASK(CSISM),
                                              PRF_SRC_TASK(CSISM), csism_cmp_evt);

    if (p_cmp_evt != NULL)
    {
        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->set_lid = set_lid;

        if (p_psri != NULL)
        {
            memcpy(&p_cmp_evt->psri.psri[0], &p_psri->psri[0], CSIS_PSRI_LEN);
        }

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

__STATIC const csism_cb_t csism_msg_cb =
{
    .cb_lock = csism_msg_cb_lock,
    .cb_bond_data = csism_msg_cb_bond_data,
    .cb_auth_req = csism_msg_cb_auth_req,
    .cb_cmp_evt = csism_msg_cb_cmp_evt,
};

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a CSISM_RSP message
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] set_lid           Coordinated Set Local index
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void csism_msg_send_rsp(uint16_t req_code, uint16_t status, uint8_t set_lid, uint8_t con_lid)
{
    // Allocate the response message
    csism_rsp_t *p_rsp = KE_MSG_ALLOC(CSISM_RSP, PRF_DST_TASK(CSISM),
                                      PRF_SRC_TASK(CSISM), csism_rsp);

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->set_lid = set_lid;
        p_rsp->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_CMD(CSISM_ADD) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_add_cmd_handler(csism_add_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csism_add(p_cmd->cfg_bf, p_cmd->size, p_cmd->rank, p_cmd->lock_timeout_s,
                                p_cmd->nb_att_rsvd, (csis_sirk_t*)&p_cmd->sirk);

    if (status != GAP_ERR_NO_ERROR)
    {
        csism_msg_cb_cmp_evt(CSISM_ADD, status, 0, NULL);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_CMD(CSISM_SET_SIRK) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_set_sirk_cmd_handler(csism_set_sirk_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csism_set_sirk(p_cmd->set_lid, (csis_sirk_t*)&p_cmd->sirk);

    if (status != GAP_ERR_NO_ERROR)
    {
        csism_msg_cb_cmp_evt(CSISM_SET_SIRK, status, p_cmd->set_lid, NULL);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_CMD(CSISM_UPDATE_PSRI) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_update_psri_cmd_handler(csism_update_psri_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csism_update_psri(p_cmd->set_lid);

    if (status != GAP_ERR_NO_ERROR)
    {
        csism_msg_cb_cmp_evt(CSISM_UPDATE_PSRI, status, p_cmd->set_lid, NULL);
    }
}

/**
 ****************************************************************************************
 * @brief Default command handler
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_dflt_cmd_handler(csism_cmd_t const* p_cmd)
{
    csism_msg_cb_cmp_evt(p_cmd->cmd_code, PRF_ERR_REQ_DISALLOWED, 0, NULL);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_REQ(CSISM_RESTORE_BOND_DATA) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_set_bond_req_handler(csism_restore_bond_data_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = csism_restore_bond_data(p_req->con_lid, p_req->set_lid, p_req->cli_cfg_bf,
                                     p_req->evt_cfg_bf);

    // Send the response
    csism_msg_send_rsp(CSISM_RESTORE_BOND_DATA, status, p_req->set_lid, p_req->con_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_REQ(CSISM_SET_SIZE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_set_size_req_handler(csism_set_size_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = csism_set_size(p_req->set_lid, p_req->size);

    // Send the response
    csism_msg_send_rsp(CSISM_SET_SIZE, status, p_req->set_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Default request handler
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_dflt_req_handler(csism_req_t const* p_req)
{
    // Send the response
    csism_msg_send_rsp(p_req->req_code, PRF_ERR_REQ_DISALLOWED, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_CFM(CSISM_AUTHORIZATION) message
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_authorization_cfm_handler(csism_authorization_cfm_t const* p_cfm)
{
    // Call the native API function
    csism_authorization_cfm(p_cfm->status, p_cfm->set_lid, p_cfm->con_lid, p_cfm->dont_ask);
}

/**
 ****************************************************************************************
 * @brief Default confirmation handler
 *
 * @param[in] p_cfm             Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void csism_msg_dflt_cfm_handler(csism_cfm_t const* p_cfm)
{
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_CMD message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_cmd         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int csism_msg_cmd_handler(ke_msg_id_t const msg_id, csism_cmd_t const* p_cmd,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_cmd->cmd_code)
    {
        case (CSISM_ADD):
        {
            csism_msg_add_cmd_handler((csism_add_cmd_t const*)p_cmd);
        } break;

        case (CSISM_SET_SIRK):
        {
            csism_msg_set_sirk_cmd_handler((csism_set_sirk_cmd_t const*)p_cmd);
        } break;

        case (CSISM_UPDATE_PSRI):
        {
            csism_msg_update_psri_cmd_handler((csism_update_psri_cmd_t const*)p_cmd);
        } break;

        default:
        {
            csism_msg_dflt_cmd_handler(p_cmd);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_REQ message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_cmd         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int csism_msg_req_handler(ke_msg_id_t const msg_id, csism_req_t const* p_req,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_req->req_code)
    {
        case (CSISM_RESTORE_BOND_DATA):
        {
            csism_msg_set_bond_req_handler((csism_restore_bond_data_req_t const*)p_req);
        } break;

        case (CSISM_SET_SIZE):
        {
            csism_msg_set_size_req_handler((csism_set_size_req_t const*)p_req);
        } break;

        default:
        {
            csism_msg_dflt_req_handler(p_req);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISM_CFM message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_cmd         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int csism_msg_cfm_handler(ke_msg_id_t const msg_id, csism_cfm_t const* p_cfm,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_cfm->req_ind_code)
    {
        case (CSISM_AUTHORIZATION):
        {
            csism_msg_authorization_cfm_handler((csism_authorization_cfm_t const*)p_cfm);
        } break;

        default:
        {
            csism_msg_dflt_cfm_handler(p_cfm);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}
#endif //(BLE_CSISM_MSG_API)

__STATIC int csism_msg_dflt_handler(ke_msg_id_t const msg_id, void const* p_msg,
                                    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    #if (BLE_CSISM_MSG_API)
    // Allocate the indication message
    csism_unknown_msg_ind_t *p_ind = KE_MSG_ALLOC(CSISM_IND, src_id,
                                                  PRF_SRC_TASK(CSISM), csism_unknown_msg_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISM_UNKNOWN_MSG;
        p_ind->msg_id = msg_id;

        // Send the message
        ke_msg_send(p_ind);
    }
    #endif //(BLE_CSISM_MSG_API)

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

__STATIC int csism_msg_gapm_cmp_evt_handler(ke_msg_id_t const msg_id, struct gapm_cmp_evt* p_cmp_evt,
                                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info = &p_csism_env->set_info[p_csism_env->set_lid_psri];

    switch (p_cmp_evt->operation)
    {
        case (GAPM_GEN_RAND_NB):
        {
            // Continue PSRI generation procedure
            csism_psri_gen_continue(p_set_info, p_cmp_evt->status);
        } break;

        case (GAPM_USE_ENC_BLOCK):
        {
            // Continue PSRI generation procedure
            csism_psri_gen_continue(p_set_info, p_cmp_evt->status);
        } break;

        default:
        {
            // Do nothing
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

__STATIC int csism_msg_gapm_enc_block_ind_handler(ke_msg_id_t const msg_id, struct gapm_use_enc_block_ind* p_ind,
                                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info = &p_csism_env->set_info[p_csism_env->set_lid_psri];

    // Keep the first bytes of the received value
    memcpy(&p_set_info->psri.psri[CSIS_HASH_POS], &p_ind->result[0], CSIS_HASH_LEN);

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

__STATIC int csism_msg_gapm_rand_nb_ind_handler(ke_msg_id_t const msg_id, struct gapm_gen_rand_nb_ind* p_ind,
                                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Pointer to Coordinated Set information structure
    csism_set_t* p_set_info = &p_csism_env->set_info[p_csism_env->set_lid_psri];
    // Pointer to PRAND value
    uint8_t* p_prand = &p_ind->randnb.nb[0];

    // The two most significant bits of prand part of PSRI value shall be equal to 0 and 1
    // At least one bit of the random part of prand part of PSRI shall be 0
    // At least one bit of the random part of prand part of PSRI shall be 1
    p_prand[CSIS_PRAND_LEN - 1] &= 0x3F;
    p_prand[CSIS_PRAND_LEN - 1] |= 0x40;

    if ((p_prand[0] == 0x00)
            && (p_prand[1] == 0x00)
            && (p_prand[2] == 0x40))
    {
        p_prand[0] = 0x01;
    }
    else if ((p_prand[0] == 0xFF)
                && (p_prand[0] == 0xFF)
                && (p_prand[0] == 0x7F))
    {
        p_prand[0] = 0xFE;
    }

    // Keep the first bytes of the received random number
    memcpy(&p_set_info->psri.psri[CSIS_PRAND_POS], p_prand, CSIS_PRAND_LEN);

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/// Default State handlers definition
KE_MSG_HANDLER_TAB(csism)
{
    // Note: all messages must be sorted in ID ascending order
    {GAPM_CMP_EVT, (ke_msg_func_t)csism_msg_gapm_cmp_evt_handler},
    {GAPM_USE_ENC_BLOCK_IND, (ke_msg_func_t)csism_msg_gapm_enc_block_ind_handler},
    {GAPM_GEN_RAND_NB_IND, (ke_msg_func_t)csism_msg_gapm_rand_nb_ind_handler},
    #if (BLE_CSISM_MSG_API)
    {CSISM_CMD, (ke_msg_func_t)csism_msg_cmd_handler},
    {CSISM_REQ, (ke_msg_func_t)csism_msg_req_handler},
    {CSISM_CFM, (ke_msg_func_t)csism_msg_cfm_handler},
    #endif //(BLE_CSISM_MSG_API)
    {KE_MSG_DEFAULT_HANDLER, (ke_msg_func_t)csism_msg_dflt_handler},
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
__STATIC uint16_t csism_cb_prf_init(prf_data_t *p_env, uint16_t *p_start_hdl, uint8_t sec_lvl,
                                    uint8_t user_prio, csism_cfg_t *p_params, const csism_cb_t* p_cb)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Environment structure
        csism_env_t* p_csism_env;
        // Size of environment to allocated
        uint16_t size;

        #if (BLE_CSISM_MSG_API)
        if (p_cb == NULL)
        {
            p_cb = &csism_msg_cb;
        }
        #endif //(BLE_CSISM_MSG_API)

        // Check provided parameters
        if ((p_cb == NULL)
                || (p_params == NULL)
                || (p_cb->cb_lock == NULL)
                || (p_cb->cb_bond_data == NULL)
                || (p_cb->cb_auth_req == NULL)
                || (p_cb->cb_cmp_evt == NULL)
                || (p_params->nb_sets == 0))
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // Allocate environment
        size = sizeof(csism_env_t) + (p_params->nb_sets * sizeof(csism_set_t));
        p_csism_env = (csism_env_t*)ke_malloc(size, KE_MEM_ENV);

        if (p_csism_env == NULL)
        {
            status = GAP_ERR_INSUFF_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_csism_env, 0, size);

        // Register as GATT User
        status = gatt_user_srv_register(L2CAP_LE_MTU_MIN, 0, &csism_cb_gatt, &p_csism_env->user_lid);

        if (status == GAP_ERR_NO_ERROR)
        {
            // Coordinated Set local index
            uint8_t set_lid;

            // Keep provided information
            p_csism_env->p_cb = p_cb;
            p_csism_env->nb_sets = p_params->nb_sets;

            #if (BLE_HL_MSG_API)
            p_env->desc.msg_handler_tab = csism_msg_handler_tab;
            p_env->desc.msg_cnt = ARRAY_LEN(csism_msg_handler_tab);
            #endif // (BLE_HL_MSG_API)

            for (set_lid = 0; set_lid < p_csism_env->nb_sets; set_lid++)
            {
                // Pointer to Coordinated Set information structure
                csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];

                // Set local index
                p_set_info->set_lid = set_lid;
            }

            // Keep allocated environment
            p_env->p_env = (prf_hdr_t *)p_csism_env;
        }
        else
        {
            // Free the environment
            ke_free(p_csism_env);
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
__STATIC uint16_t csism_cb_prf_destroy(prf_data_t *p_env, uint8_t reason)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);

    if (reason != PRF_DESTROY_RESET)
    {
        status = gatt_user_unregister(p_csism_env->user_lid);
    }

    if (status == GAP_ERR_NO_ERROR)
    {
        // Coordinated Set local index
        uint8_t set_lid;

        for (set_lid = 0; set_lid < p_csism_env->nb_sets; set_lid++)
        {
            // Pointer to Coordinated Set information structure
            csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];

            if (GETB(p_set_info->status_bf, CSISM_SET_STATUS_ADDED))
            {
                // Release all buffer in notification queue
                while (!co_list_is_empty(&p_set_info->ntf_queue))
                {
                    co_buf_release((co_buf_t*)co_list_pop_front(&p_set_info->ntf_queue));
                }
            }
        }

        p_env->p_env = NULL;
        ke_free(p_csism_env);
    }

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback function called when an ACL connection has been established
 *
 * @param[in|out] p_env        Pointer to Environment data structure
 * @param[in]     con_lid      Connection local index
 * @param[in]     p_con_param  Pointer to connection parameters information
 ****************************************************************************************
 */
__STATIC void csism_cb_prf_con_create(prf_data_t *p_env, uint8_t con_lid, const gap_con_param_t* p_con_param)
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
__STATIC void csism_cb_prf_con_cleanup(prf_data_t *p_env, uint8_t con_lid, uint16_t reason)
{
    // Pointer to Environment structure
    csism_env_t* p_csism_env = PRF_ENV_GET(CSISM, csism);
    // Set local index
    uint8_t set_lid;

    for (set_lid = 0; set_lid < p_csism_env->nb_sets; set_lid++)
    {
        // Pointer to Coordinated Set information structure
        csism_set_t* p_set_info = &p_csism_env->set_info[set_lid];
        // Pointer to Connection information structure
        csism_con_t* p_con_info = &p_set_info->con_info[con_lid];

        // Clear information for the connection
        p_con_info->cli_cfg_bf = 0;
        p_con_info->status_bf = 0;
    }
}

/// Set of callback functions for the Profile Manager
const prf_task_cbs_t csism_cb_prf =
{
    .cb_init          = (prf_init_cb)csism_cb_prf_init,
    .cb_destroy       = csism_cb_prf_destroy,
    .cb_con_create    = csism_cb_prf_con_create,
    .cb_con_cleanup   = csism_cb_prf_con_cleanup,
    .cb_con_upd       = NULL,
};

/**
 ****************************************************************************************
 * @brief Get set of callback functions for the Profile Manager
 *
 * @return Pointer to set of callback functions for the Profile Manager
 ****************************************************************************************
 */
const prf_task_cbs_t *csism_prf_itf_get(void)
{
    return (&csism_cb_prf);
}

#endif //(BLE_CSIS_MEMBER)

/// @} CSISM
