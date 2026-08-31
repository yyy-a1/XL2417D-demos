/**
 ****************************************************************************************
 *
 * @file csisc.c
 *
 * @brief CSISC Coordinated Set Identification Service Set Coordinator
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CSISC Coordinated Set Identification Service Set Coordinator
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

#if (BLE_CSIS_COORD)

#include "csisc.h"              // CSISC Definitions
#include "gatt.h"               // GATT Definitions
#include "prf_utils.h"          // Profile Utilities Definitions
#include "ke_mem.h"             // Kernel Memory Definitions
#include "co_list.h"            // Common List Definitions
#include "co_time.h"            // Common Timer Definitions
#include "co_endian.h"          // Common Endiannes Definitions
#include <string.h>             // String Library

#if (BLE_CSISC_MSG_API)
#include "csisc_msg.h"          // Kernel Message API Definitions
#endif //(BLE_CSISC_MSG_API)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// State values for a connection
enum csisc_con_state
{
    /// Discovering
    CSISC_CON_STATE_DISCOVERING = 0,
    /// Idle
    CSISC_CON_STATE_IDLE,
};

/// Coordinated Set status bit field meaning
enum csisc_set_status_bf
{
    /// Indicate if a read error has been detected
    CSISC_SET_STATUS_READ_ERR_POS = 0,
    CSISC_SET_STATUS_READ_ERR_BIT = CO_BIT(CSISC_SET_STATUS_READ_ERR_POS),
};

/// General status bit field meaning
enum csisc_status_bf
{
    /// Indicate if module is resolving is PSRI
    CSISC_STATUS_RESOLVING_POS = 0,
    CSISC_STATUS_RESOLVING_BIT = CO_BIT(CSISC_STATUS_RESOLVING_POS),

    /// Indicate if SIRK value allowing to resolve PSRI has been found
    CSISC_STATUS_SIRK_FOUND_POS = 1,
    CSISC_STATUS_SIRK_FOUND_BIT = CO_BIT(CSISC_STATUS_SIRK_FOUND_POS),
};

/// Connection status bit field meaning
enum csisc_con_status_bf
{
    /// State
    CSISC_CON_STATUS_STATE_LSB = 0,
    CSISC_CON_STATUS_STATE_MASK = 0x03,

    /// Indicate if a discovery error has been detected
    CSISC_CON_STATUS_DISC_ERR_POS = 2,
    CSISC_CON_STATUS_DISC_ERR_BIT = CO_BIT(CSISC_CON_STATUS_DISC_ERR_POS),
};

/// Dummy value provided to GATT for a procedure
enum csisc_gatt_dummy
{
    /// Set local index
    CSISC_GATT_DUMMY_SET_LID_LSB = 0,
    CSISC_GATT_DUMMY_SET_LID_MASK = 0x00FF,

    /// Characteristic type or notification-capable characteristic type
    CSISC_GATT_DUMMY_CHAR_TYPE_LSB = 8,
    CSISC_GATT_DUMMY_CHAR_TYPE_MASK = 0x0F00,

    /// Command code
    CSISC_GATT_DUMMY_CMD_CODE_LSB = 12,
    CSISC_GATT_DUMMY_CMD_CODE_MASK = 0xF000,
};

/// Dummy value provided to GATT for service discovery procedure
enum csisc_gatt_dummy_disc
{
    /// Maximum number of instances
    CSISC_GATT_DUMMY_DISC_NB_SET_MAX_LSB = 0,
    CSISC_GATT_DUMMY_DISC_NB_SET_MAX_MASK = 0x00FF,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Coordinated Set information structure
typedef struct csisc_set
{
    /// Coordinated Set local index
    uint8_t set_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Descriptor busy bit field
    uint8_t desc_busy_bf;
    /// Characteristic busy bit field
    uint8_t char_busy_bf;
    /// Content description structures
    csisc_csis_info_t csis_info;
} csisc_set_t;

/// Connection environment structure
typedef struct csisc_con
{
    /// Connection local index
    uint8_t con_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Number of instances of the Coordinated Set Identification Service
    uint8_t nb_sets;
    /// Pointer to Coordinated Set information structures
    csisc_set_t* p_set_info;
} csisc_con_t;

/// Coordinated Set Identification Service Set Coordinator environment structure
typedef struct csisc_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const csisc_cb_t* p_cb;
    /// Pointer to Connection environment structures
    csisc_con_t* p_con_env[BLE_CONNECTION_MAX];
    /// PSRI being resolved
    csis_psri_t psri;
    /// GATT User local index
    uint8_t user_lid;
    /// Status bit field
    uint8_t status_bf;
    /// Number of SIRK values that can be added
    uint8_t nb_sirk;
    /// Key local index for which hash value is generated
    uint8_t key_lid_hash;
    /// List of SIRK values
    csis_sirk_t sirk[__ARRAY_EMPTY];
} csisc_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// State machine used to retrieve Coordinated Set Identification Service characteristics information
__STATIC const prf_char_def_t csisc_csis_char[CSIS_CHAR_TYPE_MAX] =
{
    /// Set Identity Resolving Key characteristic
    [CSIS_CHAR_TYPE_SIRK] = {GATT_CHAR_CSIS_SIRK, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Size characteristic
    [CSIS_CHAR_TYPE_SIZE] = {GATT_CHAR_CSIS_SIZE, ATT_REQ(PRES, OPT),  PROP(RD)},
    /// Lock characteristic
    [CSIS_CHAR_TYPE_LOCK] = {GATT_CHAR_CSIS_LOCK, ATT_REQ(PRES, OPT), PROP(RD) | PROP(WR) | PROP(N)},
    /// Rank characteristic
    [CSIS_CHAR_TYPE_RANK] = {GATT_CHAR_CSIS_RANK, ATT_REQ(PRES, OPT), PROP(RD)},
};

/// State machine used to retrieve Coordinated Set Identification Service descriptors information
__STATIC const prf_desc_def_t csisc_csis_desc[CSIS_DESC_TYPE_MAX] =
{
    /// Client Characteristic Configuration descriptor for Set Identity Resolving Key characteristic
    [CSIS_DESC_TYPE_CCC_SIRK] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), CSIS_CHAR_TYPE_SIRK},
    /// Client Characteristic Configuration descriptor for Size characteristic
    [CSIS_DESC_TYPE_CCC_SIZE] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), CSIS_CHAR_TYPE_SIZE},
    /// Client Characteristic Configuration descriptor for Lock characteristic
    [CSIS_DESC_TYPE_CCC_LOCK] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), CSIS_CHAR_TYPE_LOCK},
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
__STATIC void csisc_con_env_free(uint8_t con_lid)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
    // Pointer to Connection environement structure
    csisc_con_t* p_con_env = p_csisc_env->p_con_env[con_lid];

    if (p_con_env != NULL)
    {
        // Free the Coordiated Set information structures
        ke_free(p_con_env->p_set_info);
        // Free the Connection environment
        ke_free(p_con_env);

        p_csisc_env->p_con_env[con_lid] = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief Get pointer to Connection environment structure for a given connection and optionally
 * pointer to Coordinated Set information structure for a Coordinated Set exposed by a Server
 * device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] set_lid           Coordinated Set local index. Meaningful only if pp_set_info is
 * not NULL
 * @param[out] pp_con_env       Pointer at which pointer to found Connection environment
 * structure will be returned
 * @param[out] pp_set_info      Pointer at which pointer to found Coordinated Set information
 * structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csisc_get_con_env(uint8_t con_lid, uint8_t set_lid,
                                    csisc_con_t** pp_con_env, csisc_set_t** pp_set_info)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
    // Status
    uint16_t status;

    if (p_csisc_env != NULL)
    {
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Pointer to Connection environment structure
            csisc_con_t* p_con_env = p_csisc_env->p_con_env[con_lid];

            if (p_con_env != NULL)
            {
                // Check state for the connection
                if (GETF(p_con_env->status_bf, CSISC_CON_STATUS_STATE) == CSISC_CON_STATE_IDLE)
                {
                    // Return the found Connection environment structure
                    *pp_con_env = p_con_env;

                    if (pp_set_info != NULL)
                    {
                        if (set_lid < p_con_env->nb_sets)
                        {
                            // Return the found Coordinated Set information structure
                            *pp_set_info = &p_con_env->p_set_info[set_lid];
                            status = GAP_ERR_NO_ERROR;
                        }
                        else
                        {
                            status = GAP_ERR_INVALID_PARAM;
                        }
                    }
                    else
                    {
                        status = GAP_ERR_NO_ERROR;
                    }
                }
                else
                {
                    status = GAP_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = PRF_ERR_DISCONNECTED;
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
 * @brief Check content of Coordinated Set Identification Service
 *
 * @param[in] p_csis_info   Pointer to Content description structures
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csisc_check_svc(csisc_csis_info_t* p_csis_info)
{
    // Check validity of found characteristics
    uint16_t status;

    do
    {
        // Check characteristics
        status = prf_check_svc_validity(CSIS_CHAR_TYPE_MAX, &p_csis_info->char_info[0], &csisc_csis_char[0],
                                        CSIS_DESC_TYPE_MAX, &p_csis_info->desc_info[0], &csisc_csis_desc[0]);

        if (status != GAP_ERR_NO_ERROR)
        {
            break;
        }

        // Rank characteristic is mandatory if Lock characteristic is supported
        if (p_csis_info->char_info[CSIS_CHAR_TYPE_LOCK].val_hdl != GATT_INVALID_HDL)
        {
            if (p_csis_info->char_info[CSIS_CHAR_TYPE_RANK].val_hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                break;
            }
        }

        // If sending of notifications supported for Set Identity Resolving Key characteristic,
        // check that Client Characteristic Configuration descriptor has been found
        if ((p_csis_info->char_info[CSIS_CHAR_TYPE_SIRK].prop & PROP(N)) != 0)
        {
            if (p_csis_info->desc_info[CSIS_DESC_TYPE_CCC_SIRK].desc_hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                break;
            }
        }

        // If sending of notifications supported for Size characteristic,
        // check that Client Characteristic Configuration descriptor has been found
        if ((p_csis_info->char_info[CSIS_CHAR_TYPE_SIZE].prop & PROP(N)) != 0)
        {
            if (p_csis_info->desc_info[CSIS_DESC_TYPE_CCC_SIZE].desc_hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                break;
            }
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Continue PSRI resolution procedure
 *
 * @param[in] status        Status
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csisc_psri_resol_continue(uint16_t status)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (!GETB(p_csisc_env->status_bf, CSISC_STATUS_SIRK_FOUND))
    {
        // Null SIRK value
        uint8_t null_sirk[CSIS_SIRK_LEN] = {0};
        // Key local index
        uint8_t key_lid;
        // First Key local index to check
        uint8_t first_key_lid;

        if (GETB(p_csisc_env->status_bf, CSISC_STATUS_RESOLVING))
        {
            first_key_lid = p_csisc_env->key_lid_hash + 1;
        }
        else
        {
            first_key_lid = 0;
        }

        // Get first valid key
        for (key_lid = first_key_lid; key_lid < p_csisc_env->nb_sirk; key_lid++)
        {
            if (memcmp(&null_sirk[0], &p_csisc_env->sirk[key_lid], CSIS_SIRK_LEN))
            {
                break;
            }
        }

        if (key_lid != p_csisc_env->nb_sirk)
        {
            // Allocate a GAPM_GEN_RAND_NB_IND message
            struct gapm_use_enc_block_cmd *p_cmd = KE_MSG_ALLOC(GAPM_USE_ENC_BLOCK_CMD, TASK_GAPM,
                                                                PRF_SRC_TASK(CSISC), gapm_use_enc_block_cmd);

            if (p_cmd != NULL)
            {
                // Fill the message
                p_cmd->operation = GAPM_USE_ENC_BLOCK;
                memcpy(&p_cmd->operand_1[0], &p_csisc_env->sirk[key_lid], CSIS_SIRK_LEN);
                memset(&p_cmd->operand_2[0], 0, GAP_KEY_LEN);
                memcpy(&p_cmd->operand_2[0], &p_csisc_env->psri.psri[CSIS_PRAND_POS], CSIS_PRAND_LEN);

                // Send the message
                ke_msg_send(p_cmd);

                // Keep Key local index
                p_csisc_env->key_lid_hash = key_lid;
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }
        }
        else
        {
            status = GAP_ERR_NOT_FOUND;
        }
    }

    if (GETB(p_csisc_env->status_bf, CSISC_STATUS_SIRK_FOUND)
            || (status != GAP_ERR_NO_ERROR))
    {
        if (GETB(p_csisc_env->status_bf, CSISC_STATUS_RESOLVING))
        {
            // Pointer to set of callback for communication with upper layer
            const csisc_cb_t* p_cb = p_csisc_env->p_cb;

            // Resolution procedure is finished
            SETB(p_csisc_env->status_bf, CSISC_STATUS_RESOLVING, 0);

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(CSISC_RESOLVE, status, p_csisc_env->key_lid_hash, 0, 0);
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check if a SIRK value is known
 *
 * @param[in] p_sirk        Pointer to SIRK value
 * @param[out] p_key_lid    Pointer at which Key local index is returned if SIRK value is
 * known
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t csisc_is_sirk_used(csis_sirk_t* p_sirk, uint8_t* p_key_lid)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
    // Status
    uint16_t status = GAP_ERR_NOT_FOUND;

    if (p_csisc_env->nb_sirk != 0)
    {
        // Key local index
        uint8_t key_lid;

        for (key_lid = 0; key_lid < p_csisc_env->nb_sirk; key_lid++)
        {
            if (!memcmp(&p_sirk->sirk[0], &p_csisc_env->sirk[key_lid].sirk[0], sizeof(csis_sirk_t)))
            {
                // SIRK value is known
                status = GAP_ERR_NO_ERROR;
                *p_key_lid = key_lid;
                break;
            }
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check if a PRAND value (part of PSRI value) is well formated
 *
 * @param[in] p_prand   Pointer to PRAND value
 *
 * @return True if value is valid, else false
 ****************************************************************************************
 */
bool csisc_check_prand(uint8_t* p_prand)
{
    // Indicate if provided prand value is valid
    bool valid = false;

    // The two most significant bits of prand part of PSRI value shall be equal to 0 and 1
    // At least one bit of the random part of prand part of PSRI shall be 0
    // At least one bit of the random part of prand part of PSRI shall be 1
    if ((p_prand[CSIS_PRAND_LEN - 1] & 0xC0) == 0x40)
    {
        do
        {
            if (p_prand[0] == 0x00)
            {
                if ((p_prand[1] == 0x00)
                        && (p_prand[2] == 0x40))
                {
                    break;
                }
            }
            else if (p_prand[0] == 0xFF)
            {
                if ((p_prand[1] == 0xFF)
                        && (p_prand[2] == 0x7F))
                {
                    break;
                }
            }

            valid = true;
        } while (0);
    }

    return (valid);
}

/**
 ****************************************************************************************
 * @brief Extract received Client Characteristic Configuration descriptor value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_set_info        Pointer to Coordinated Set information structure
 * @param[in] p_buf             Pointer to buffer containing the received value
 * @param[in] char_type     Characteristic type
 ****************************************************************************************
 */
__STATIC void csisc_extract_cli_cfg(uint8_t con_lid, csisc_set_t* p_set_info,
                                    co_buf_t* p_buf, uint8_t char_type)
{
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
            // Pointer to Environment structure
            csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
            // Pointer to set of callback for communication with upper layer
            const csisc_cb_t* p_cb = p_csisc_env->p_cb;

            // Inform upper layers about the new client configuration
            p_cb->cb_cfg(con_lid, p_set_info->set_lid, char_type,
                         (cli_cfg != PRF_CLI_STOP_NTFIND));
        }
    }
}

/**
 ****************************************************************************************
 * @brief Extract received characteristic value
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_set_info        Pointer to Coordinated Set information structure
 * @param[in] p_buf             Pointer to buffer containing the received value
 * @param[in] char_type         Characteristic type
 * @param[in] event             Indicate if value has been received in a notification or as
 * a read response
 ****************************************************************************************
 */
__STATIC void csisc_extract_val(uint8_t con_lid, csisc_set_t* p_set_info,
                                co_buf_t* p_buf, uint8_t char_type, bool event)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
    // Pointer to set of callback for communication with upper layer
    const csisc_cb_t* p_cb = p_csisc_env->p_cb;
    // Pointer to Data part
    uint8_t* p_data = co_buf_data(p_buf);
    // Data length
    uint16_t length = co_buf_data_len(p_buf);

    if (char_type == CSIS_CHAR_TYPE_SIRK)
    {
        // Check written length
        if (length == CSIS_SIRK_LEN)
        {
            // Pointer to SIRK value
            csis_sirk_t* p_sirk = (csis_sirk_t*)p_data;
            // Key local index
            uint8_t key_lid = CSIS_INVALID_LID;

            // Check if SIRK value is known
            csisc_is_sirk_used(p_sirk, &key_lid);

            // Inform upper layers about the received SIRK value
            p_cb->cb_sirk(con_lid, p_set_info->set_lid, key_lid, p_sirk);
        }
    }
    else
    {
        // Check written length (same length for Size, Lock and Rank characteristics)
        if (length == CSIS_SIZE_LEN)
        {
            do
            {
                // Value
                uint8_t val = *p_data;

                // Check the received value
                if (char_type == CSIS_CHAR_TYPE_LOCK)
                {
                    if ((val < CSIS_LOCK_MIN)
                            || (val >= CSIS_LOCK_MAX))
                    {
                        break;
                    }
                }
                else if (char_type == CSIS_CHAR_TYPE_SIZE)
                {
                    if (val < CSIS_SIZE_MIN)
                    {
                        break;
                    }
                }
                else // if (char_type == CSIS_CHAR_TYPE_RANK)
                {
                    if (val == 0)
                    {
                        break;
                    }
                }

                // Inform upper layers about the received value
                p_cb->cb_info(con_lid, p_set_info->set_lid, char_type, val);
            } while (0);
        }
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
__STATIC void csisc_cb_gatt_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                         uint16_t status)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Pointer to Connection environment structure
        csisc_con_t* p_con_env = p_csisc_env->p_con_env[con_lid];

        if (p_con_env)
        {
            // Pointer to set of callback for communication with upper layer
            const csisc_cb_t* p_cb = p_csisc_env->p_cb;
            // Set local index
            uint8_t set_lid;

            if (status == GAP_ERR_NO_ERROR)
            {
                if (GETB(p_con_env->status_bf, CSISC_CON_STATUS_DISC_ERR))
                {
                    // An error has been raised during discovery
                    status = GAP_ERR_UNEXPECTED;
                }
                else if (p_con_env->nb_sets == 0)
                {
                    // No instance of the Coordinated Set Identification Service has been found
                    status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                }
            }

            if (status == GAP_ERR_NO_ERROR)
            {
                // Go to IDLE state for the connection
                SETF(p_con_env->status_bf, CSISC_CON_STATUS_STATE, CSISC_CON_STATE_IDLE);

                // Fill the Coordinated Set information structures
                for (set_lid = 0; set_lid < p_con_env->nb_sets; set_lid++)
                {
                    // Pointer to Coordinated Set information structures
                    csisc_set_t* p_set_info = &p_con_env->p_set_info[set_lid];

                    // Register for reception of events
                    status = gatt_cli_event_register(con_lid, p_csisc_env->user_lid,
                                                     p_set_info->csis_info.svc_info.shdl,
                                                     p_set_info->csis_info.svc_info.ehdl);

                    if ((status != GAP_ERR_NO_ERROR)
                            && (set_lid != 0))
                    {
                        // Last local index
                        uint8_t last_lid = set_lid - 1;

                        for (set_lid = 0; set_lid < last_lid; set_lid++)
                        {
                            gatt_cli_event_unregister(con_lid, p_csisc_env->user_lid,
                                                      p_set_info->csis_info.svc_info.shdl,
                                                      p_set_info->csis_info.svc_info.ehdl);
                        }

                        break;
                    }
                }
            }

            if (status != GAP_ERR_NO_ERROR)
            {
                // Free the Connection environment
                csisc_con_env_free(con_lid);
            }

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(CSISC_DISCOVER, status, con_lid, 0, 0);
        }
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
__STATIC void csisc_cb_gatt_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Pointer to Connection environment structure
        csisc_con_t* p_con_env = p_csisc_env->p_con_env[con_lid];

        // Also check that connection state is correct and that a notification has well been received
        if (p_con_env)
        {
            // Pointer to set of callback for communication with upper layer
            const csisc_cb_t* p_cb = p_csisc_env->p_cb;
            // Set local index
            uint8_t set_lid = GETF(dummy, CSISC_GATT_DUMMY_SET_LID);
            // Command code
            uint8_t cmd_code = GETF(dummy, CSISC_GATT_DUMMY_CMD_CODE);
            // Characteristic type
            uint8_t char_type = GETF(dummy, CSISC_GATT_DUMMY_CHAR_TYPE);
            // Pointer to Coordinated Set information structure
            csisc_set_t* p_set_info = &p_con_env->p_set_info[set_lid];

            if (cmd_code == CSISC_GET_CFG)
            {
                // Use of descriptor attribute is no more busy
                p_set_info->desc_busy_bf &= ~CO_BIT(char_type);
            }
            else // if (cmd_code == CSISC_GET)
            {
                // Use of characteristic value attribute is no more busy
                p_set_info->char_busy_bf &= ~CO_BIT(char_type);
            }

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(cmd_code, status, con_lid, set_lid, char_type);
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
__STATIC void csisc_cb_gatt_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Pointer to Connection environment structure
        csisc_con_t* p_con_env = p_csisc_env->p_con_env[con_lid];

        // Also check that connection state is correct and that a notification has well been received
        if (p_con_env)
        {
            // Pointer to set of callback for communication with upper layer
            const csisc_cb_t* p_cb = p_csisc_env->p_cb;
            // Set local index
            uint8_t set_lid = GETF(dummy, CSISC_GATT_DUMMY_SET_LID);
            // Command code
            uint8_t cmd_code = GETF(dummy, CSISC_GATT_DUMMY_CMD_CODE);
            // Characteristic type
            uint8_t char_type = GETF(dummy, CSISC_GATT_DUMMY_CHAR_TYPE);
            // Pointer to Coordinated Set information structure
            csisc_set_t* p_set_info = &p_con_env->p_set_info[set_lid];

            if (cmd_code == CSISC_SET_CFG)
            {
                // Use of descriptor attribute is no more busy
                p_set_info->desc_busy_bf &= ~CO_BIT(char_type);
            }
            else // if (cmd_code == CSISC_LOCK)
            {
                // Use of characteristic value attribute is no more busy
                p_set_info->char_busy_bf &= ~CO_BIT(char_type);
            }

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(cmd_code, status, con_lid, set_lid, char_type);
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
__STATIC void csisc_cb_gatt_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Pointer to Connection environment structure
        csisc_con_t* p_con_env = p_csisc_env->p_con_env[con_lid];

        if (p_con_env
                && !GETB(p_con_env->status_bf, CSISC_CON_STATUS_DISC_ERR))
        {
            do
            {
                // Pointer to Coordinated Set information structure
                csisc_set_t* p_set_info = &p_con_env->p_set_info[p_con_env->nb_sets];

                if ((disc_info == GATT_SVC_CMPLT)
                        || (disc_info == GATT_SVC_START))
                {
                    // A new service instance has been discovered
                    if (p_con_env->nb_sets != 0)
                    {
                        // Maximum number of service instances
                        uint8_t nb_sets_max = GETF(dummy, CSISC_GATT_DUMMY_DISC_NB_SET_MAX);

                        if ((nb_sets_max != 0)
                                && (p_con_env->nb_sets == nb_sets_max))
                        {
                            // Ignore the new service
                            break;
                        }

                        // Need to stored information for one more instance
                        p_set_info = ke_malloc((p_con_env->nb_sets + 1) * sizeof(csisc_set_t), KE_MEM_ENV);

                        if (p_set_info != NULL)
                        {
                            // Copy information about the previously discovered services
                            memcpy(p_set_info,
                                   p_con_env->p_set_info, p_con_env->nb_sets * sizeof(csisc_set_t));

                            // Replace the Coordinated Set information structures
                            ke_free(p_con_env->p_set_info);
                            p_con_env->p_set_info = p_set_info;

                            // Get structure for the newly discovered service
                            p_set_info = &p_con_env->p_set_info[p_con_env->nb_sets];

                            // Initialize information structure
                            memset(p_set_info, 0, sizeof(csisc_set_t));
                            p_set_info->set_lid = p_con_env->nb_sets;
                        }
                        else
                        {
                            SETB(p_con_env->status_bf, CSISC_CON_STATUS_DISC_ERR, 1);
                            break;
                        }
                    }

                    // Keep start handle of the service
                    p_set_info->csis_info.svc_info.shdl = hdl;
                }

                // Extract service content information
                prf_extract_svc_info(hdl, nb_att, p_atts,
                                     CSIS_CHAR_TYPE_MAX, &csisc_csis_char[0], &p_set_info->csis_info.char_info[0],
                                     CSIS_DESC_TYPE_MAX, &csisc_csis_desc[0], &p_set_info->csis_info.desc_info[0]);

                if ((disc_info == GATT_SVC_CMPLT)
                        || (disc_info == GATT_SVC_END))
                {
                    // Status
                    uint16_t status;

                    // Update service end handle
                    p_set_info->csis_info.svc_info.ehdl = hdl + nb_att -1;

                    // Check service content
                    status = csisc_check_svc(&p_set_info->csis_info);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Pointer to set of callback for communication with upper layer
                        const csisc_cb_t* p_cb = p_csisc_env->p_cb;

                        // Update number of discovered instances
                        p_con_env->nb_sets++;

                        // Inform upper layer about the found service instance
                        p_cb->cb_bond_data(con_lid, p_set_info->set_lid, &p_set_info->csis_info);
                    }
                    else
                    {
                        SETB(p_con_env->status_bf, CSISC_CON_STATUS_DISC_ERR, 1);
                    }
                }
            } while (0);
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
__STATIC void csisc_cb_gatt_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                    uint16_t offset, co_buf_t* p_buf)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Pointer to Connection environment structure
        csisc_con_t* p_con_env = p_csisc_env->p_con_env[con_lid];

        // Also check that connection state is correct and that a notification has well been received
        if (p_con_env)
        {
            // Set local index
            uint8_t set_lid = GETF(dummy, CSISC_GATT_DUMMY_SET_LID);
            // Command code
            uint8_t cmd_code = GETF(dummy, CSISC_GATT_DUMMY_CMD_CODE);
            // Pointer to Coordinated Set information structure
            csisc_set_t* p_set_info = &p_con_env->p_set_info[set_lid];

            if (cmd_code == CSISC_GET)
            {
                // Characteristic type
                uint8_t char_type = GETF(dummy, CSISC_GATT_DUMMY_CHAR_TYPE);

                if (hdl == p_set_info->csis_info.char_info[char_type].val_hdl)
                {
                    // Extract the received value
                    csisc_extract_val(p_con_env->con_lid, p_set_info, p_buf, char_type, false);
                }
            }
            else if (cmd_code == CSISC_GET_CFG)
            {
                // Characteristic type
                uint8_t char_type = GETF(dummy, CSISC_GATT_DUMMY_CHAR_TYPE);

                if (hdl == p_set_info->csis_info.desc_info[char_type].desc_hdl)
                {
                    // Set Identity Resolving Key characteristic
                    csisc_extract_cli_cfg(p_con_env->con_lid, p_set_info, p_buf, char_type);
                }
            }
        }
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
__STATIC void csisc_cb_gatt_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                        uint8_t event_type, bool complete, uint16_t hdl,
                                        co_buf_t* p_buf)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Pointer to Connection environment structure
        csisc_con_t* p_con_env = p_csisc_env->p_con_env[con_lid];

        // Also check that connection state is correct and that a notification has well been received
        if (p_con_env
               && (event_type == GATT_NOTIFY))
        {
            // Set local index
            uint8_t set_lid;

            for (set_lid = 0; set_lid < p_con_env->nb_sets; set_lid++)
            {
                // Pointer to Coordinated Set information structure
                csisc_set_t* p_set_info = &p_con_env->p_set_info[set_lid];

                if ((hdl >= p_set_info->csis_info.svc_info.shdl)
                        && (hdl <= p_set_info->csis_info.svc_info.ehdl))
                {
                    // Characteristic type
                    uint8_t char_type = CSIS_CHAR_TYPE_MAX;

                    if (hdl == p_set_info->csis_info.char_info[CSIS_CHAR_TYPE_SIRK].val_hdl)
                    {
                        // Set Identity Resolving Key characteristic
                        char_type = CSIS_CHAR_TYPE_SIRK;
                    }
                    else if (hdl == p_set_info->csis_info.char_info[CSIS_CHAR_TYPE_SIZE].val_hdl)
                    {
                       // Size characteristic
                        char_type = CSIS_CHAR_TYPE_SIZE;
                    }
                    else if (hdl == p_set_info->csis_info.char_info[CSIS_CHAR_TYPE_LOCK].val_hdl)
                    {
                        // Lock characteristic
                        char_type = CSIS_CHAR_TYPE_LOCK;
                    }

                    if (char_type != CSIS_CHAR_TYPE_MAX)
                    {
                        // Extract the received value
                        csisc_extract_val(p_con_env->con_lid, p_set_info, p_buf, char_type, true);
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
__STATIC void csisc_cb_gatt_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                        uint16_t shdl, uint16_t ehdl)
{
    // TODO [LT]
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t csisc_cb_gatt = {
    .cb_discover_cmp = csisc_cb_gatt_discover_cmp,
    .cb_read_cmp = csisc_cb_gatt_read_cmp,
    .cb_write_cmp = csisc_cb_gatt_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = csisc_cb_gatt_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = csisc_cb_gatt_att_val,
    .cb_att_val_evt = csisc_cb_gatt_att_val_evt,
    .cb_svc_changed = csisc_cb_gatt_svc_changed,
};

/*
 * NATIVE HANDLERS
 ****************************************************************************************
 */

uint16_t csisc_resolve(csis_psri_t* p_psri)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
    // Status
    uint16_t status;

    if ((p_csisc_env != NULL)
            && (p_csisc_env->nb_sirk != 0))
    {
        if (csisc_check_prand(&p_psri->psri[CSIS_PRAND_POS]))
        {
            // Check that a resolution is not already in progress
            if (!GETB(p_csisc_env->status_bf, CSISC_STATUS_RESOLVING))
            {
                // Keep the provided PSRI value
                memcpy(&p_csisc_env->psri.psri[0], &p_psri->psri[0], CSIS_PSRI_LEN);

                // Initialize found status
                SETB(p_csisc_env->status_bf, CSISC_STATUS_SIRK_FOUND, 0);

                // Continue resolution procedure
                status = csisc_psri_resol_continue(GAP_ERR_NO_ERROR);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Resolution procedure has been started
                    SETB(p_csisc_env->status_bf, CSISC_STATUS_RESOLVING, 1);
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

uint16_t csisc_discover(uint8_t con_lid, uint8_t nb_sets_max, uint16_t shdl, uint16_t ehdl)
{
    // Status
    uint16_t status;
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Check provided parameters
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Pointer to Connection environment structure
            csisc_con_t* p_con_env = NULL;
            // Pointer to Coordinated Set information structure
            csisc_set_t* p_set_info = NULL;

            do
            {
                // Service UUID
                uint16_t svc_uuid = GATT_SVC_COORD_SET_IDENTIFICATION;
                // Dummy
                uint16_t dummy = 0;

                if (p_csisc_env->p_con_env[con_lid] != NULL)
                {
                    // Module is already used for the connection
                    status = GAP_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAP_ERR_DISCONNECTED;
                    break;
                }

                // Check provided handles
                if ((shdl != GATT_INVALID_HDL)
                        || (ehdl != GATT_INVALID_HDL))
                {
                    if (shdl >= ehdl)
                    {
                        status = GAP_ERR_INVALID_PARAM;
                        break;
                    }
                }
                else
                {
                    shdl = GATT_MIN_HDL;
                    ehdl = GATT_MAX_HDL;
                }

                // Allocate Connection environment structure
                p_con_env = (csisc_con_t*)ke_malloc(sizeof(csisc_con_t), KE_MEM_ENV);
                // Allocate memory for one Coordinated Set information structure
                p_set_info = (csisc_set_t*)ke_malloc(sizeof(csisc_set_t), KE_MEM_ENV);

                if ((p_con_env == NULL)
                        || (p_set_info == NULL))
                {
                    status = GAP_ERR_INSUFF_RESOURCES;
                    break;
                }

                // Set dummy value
                SETF(dummy, CSISC_GATT_DUMMY_DISC_NB_SET_MAX, nb_sets_max);

                // Start the discovery
                status = gatt_cli_discover_svc(con_lid, p_csisc_env->user_lid, dummy,
                                               GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true, shdl,
                                               ehdl, GATT_UUID_16, (uint8_t*)&svc_uuid);

                if (status == GAP_ERR_NO_ERROR)
                {
                    // Keep address of Connection environment
                    p_csisc_env->p_con_env[con_lid] = p_con_env;

                    // Initialize Coordinated Set information structure
                    memset(p_set_info, 0, sizeof(csisc_set_t));

                    // Fill the Connection environment structure
                    p_con_env->con_lid = con_lid;
                    p_con_env->nb_sets = 0;
                    p_con_env->status_bf = 0;
                    p_con_env->p_set_info = p_set_info;

                    // Go to DISCOVERING state
                    SETF(p_con_env->status_bf, CSISC_CON_STATUS_STATE, CSISC_CON_STATE_DISCOVERING);
                }
            } while (0);

            if (status != GAP_ERR_NO_ERROR)
            {
                // Free the allocated structures
                if (p_con_env != NULL)
                {
                    ke_free(p_con_env);
                }

                if (p_set_info != NULL)
                {
                    ke_free(p_set_info);
                }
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

uint16_t csisc_lock(uint8_t con_lid, uint8_t set_lid, uint8_t lock)
{
    // Pointer to Coordinated Set information structure
    csisc_set_t* p_set_info;
    // Pointer to Connection environment structure
    csisc_con_t* p_con_env;
    // Status
    uint16_t status = csisc_get_con_env(con_lid, set_lid, &p_con_env, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((lock >= CSIS_LOCK_MIN)
                && (lock < CSIS_LOCK_MAX))
        {
            // Handle
            uint16_t hdl = p_set_info->csis_info.char_info[CSIS_CHAR_TYPE_LOCK].val_hdl;

            // Check if Lock characteristic is supported by the Server device
            if (hdl != GATT_INVALID_HDL)
            {
                // Check if Lock characteristic can be used
                if ((p_set_info->char_busy_bf & CO_BIT(CSIS_CHAR_TYPE_LOCK)) == 0)
                {
                    // Pointer to Environment structure
                    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
                    // Dummy value
                    uint16_t dummy = 0;

                    // Set dummy value
                    SETF(dummy, CSISC_GATT_DUMMY_SET_LID, set_lid);
                    SETF(dummy, CSISC_GATT_DUMMY_CHAR_TYPE, CSIS_CHAR_TYPE_LOCK);
                    SETF(dummy, CSISC_GATT_DUMMY_CMD_CODE, CSISC_LOCK);

                    // Provide the buffer to GATT
                    status = prf_gatt_write(p_con_env->con_lid, p_csisc_env->user_lid, dummy, GATT_WRITE,
                                            hdl, CSIS_LOCK_LEN, &lock);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Use of characteristic value attribute is busy
                        p_set_info->char_busy_bf |= CO_BIT(CSIS_CHAR_TYPE_LOCK);
                    }
                }
                else
                {
                    status = GAP_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t csisc_get(uint8_t con_lid, uint8_t set_lid, uint8_t char_type)
{
    // Pointer to Coordinated Set information structure
    csisc_set_t* p_set_info;
    // Pointer to Connection environment structure
    csisc_con_t* p_con_env;
    // Status
    uint16_t status = csisc_get_con_env(con_lid, set_lid, &p_con_env, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (char_type < CSIS_CHAR_TYPE_MAX)
        {
            // Handle
            uint16_t hdl = p_set_info->csis_info.char_info[char_type].val_hdl;

            // Check if indicated characteristic is supported
            if (hdl != GATT_INVALID_HDL)
            {
                // Check if indicated characteristic can be used
                if ((p_set_info->char_busy_bf & CO_BIT(char_type)) == 0)
                {
                    // Pointer to Environment structure
                    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
                    // Dummy value
                    uint16_t dummy = 0;

                    // Set dummy value
                    SETF(dummy, CSISC_GATT_DUMMY_SET_LID, set_lid);
                    SETF(dummy, CSISC_GATT_DUMMY_CHAR_TYPE, char_type);
                    SETF(dummy, CSISC_GATT_DUMMY_CMD_CODE, CSISC_GET);

                    // Inform GATT that an attribute needs to be read
                    status = gatt_cli_read(con_lid, p_csisc_env->user_lid, dummy, hdl, 0, 0);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Use of characteristic value attribute is busy
                        p_set_info->char_busy_bf |= CO_BIT(char_type);
                    }
                }
                else
                {
                    status = GAP_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t csisc_get_cfg(uint8_t con_lid, uint8_t set_lid, uint8_t char_type)
{
    // Pointer to Coordinated Set information structure
    csisc_set_t* p_set_info;
    // Pointer to Connection environment structure
    csisc_con_t* p_con_env;
    // Status
    uint16_t status = csisc_get_con_env(con_lid, set_lid, &p_con_env, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (char_type < CSIS_NTF_CHAR_TYPE_MAX)
        {
            // Handle
            uint16_t hdl = p_set_info->csis_info.desc_info[char_type].desc_hdl;

            // Check if sending of notifications is well supported for the indicated characteristic
            if (hdl != GATT_INVALID_HDL)
            {
                // Check if indicated descriptor can be used
                if ((p_set_info->desc_busy_bf & CO_BIT(char_type)) == 0)
                {
                    // Pointer to Environment structure
                    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
                    // Dummy value
                    uint16_t dummy = 0;

                    // Set dummy value
                    SETF(dummy, CSISC_GATT_DUMMY_SET_LID, set_lid);
                    SETF(dummy, CSISC_GATT_DUMMY_CHAR_TYPE, char_type);
                    SETF(dummy, CSISC_GATT_DUMMY_CMD_CODE, CSISC_GET_CFG);

                    // Inform GATT that an attribute needs to be read
                    status = gatt_cli_read(con_lid, p_csisc_env->user_lid, dummy, hdl, 0, 0);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Use of descriptor attribute is busy
                        p_set_info->desc_busy_bf |= CO_BIT(char_type);
                    }
                }
                else
                {
                    status = GAP_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t csisc_set_cfg(uint8_t con_lid, uint8_t set_lid, uint8_t char_type, uint8_t enable)
{
    // Pointer to Coordinated Set information structure
    csisc_set_t* p_set_info;
    // Pointer to Connection environment structure
    csisc_con_t* p_con_env;
    // Status
    uint16_t status = csisc_get_con_env(con_lid, set_lid, &p_con_env, &p_set_info);

    if (status == GAP_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (char_type < CSIS_NTF_CHAR_TYPE_MAX)
        {
            // Handle
            uint16_t hdl = p_set_info->csis_info.desc_info[char_type].desc_hdl;

            // Check if sending of notifications is well supported for the indicated characteristic
            if (hdl != GATT_INVALID_HDL)
            {
                // Check if indicated descriptor can be used
                if ((p_set_info->desc_busy_bf & CO_BIT(char_type)) == 0)
                {
                    // Pointer to Environment structure
                    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);
                    // Dummy value
                    uint16_t dummy = 0;
                    // Client configuration
                    uint16_t cli_cfg = co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND);

                    // Set dummy value
                    SETF(dummy, CSISC_GATT_DUMMY_SET_LID, set_lid);
                    SETF(dummy, CSISC_GATT_DUMMY_CHAR_TYPE, char_type);
                    SETF(dummy, CSISC_GATT_DUMMY_CMD_CODE, CSISC_SET_CFG);

                    // Provide the buffer to GATT
                    status = prf_gatt_write(p_con_env->con_lid, p_csisc_env->user_lid, dummy, GATT_WRITE,
                                            hdl, sizeof(uint16_t), (uint8_t *)&cli_cfg);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Use of descriptor attribute is busy
                        p_set_info->desc_busy_bf |= CO_BIT(char_type);
                    }
                }
                else
                {
                    status = GAP_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        }
        else
        {
            status = GAP_ERR_INVALID_PARAM;
        }
    }

    return (status);
}

uint16_t csisc_restore_bond_data(uint8_t con_lid, uint8_t nb_sets, csisc_csis_info_t* p_csis_info)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Check provided parameters
        if ((con_lid < BLE_CONNECTION_MAX)
                && (nb_sets != 0)
                && (p_csis_info != NULL))
        {
            // Pointer to Connection environment structure
            csisc_con_t* p_con_env = NULL;
            // Pointer to Coordinated Set information structure
            csisc_set_t* p_set_info = NULL;

            do
            {
                // Coordinated Set local index
                uint8_t set_lid;

                if (p_csisc_env->p_con_env[con_lid] != NULL)
                {
                    // Module is not already used for the connection
                    status = GAP_ERR_COMMAND_DISALLOWED;
                    break;
                }

                // Check that the indicated connection well exists
                if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
                {
                    status = GAP_ERR_DISCONNECTED;
                    break;
                }

                // Check content of provided services
                for (set_lid = 0; set_lid < nb_sets; set_lid++)
                {
                    status = csisc_check_svc(&p_csis_info[set_lid]);

                    if (status != GAP_ERR_NO_ERROR)
                    {
                        break;
                    }
                }

                if (set_lid != nb_sets)
                {
                    break;
                }

                // Allocate Connection environment structure
                p_con_env = (csisc_con_t*)ke_malloc(sizeof(csisc_con_t), KE_MEM_ENV);
                // Allocate memory for one Coordinated Set information structure
                p_set_info = (csisc_set_t*)ke_malloc(nb_sets * sizeof(csisc_set_t), KE_MEM_ENV);

                if ((p_con_env == NULL)
                        || (p_set_info == NULL))
                {
                    status = GAP_ERR_INSUFF_RESOURCES;
                    break;
                }

                // Fill the Connection environment structure
                p_con_env->con_lid = con_lid;
                p_con_env->nb_sets = nb_sets;
                p_con_env->status_bf = 0;
                p_con_env->p_set_info = p_set_info;

                // Go to IDLE state for the connection
                SETF(p_con_env->status_bf, CSISC_CON_STATUS_STATE, CSISC_CON_STATE_IDLE);

                // Fill the Coordinated Set information structures
                for (set_lid = 0; set_lid < p_con_env->nb_sets; set_lid++)
                {
                    p_set_info = &p_con_env->p_set_info[set_lid];

                    // Keep provided service content
                    memcpy(&p_set_info->csis_info, &p_csis_info[set_lid], sizeof(csisc_csis_info_t));
                    p_set_info->set_lid = set_lid;
                    p_set_info->status_bf = 0;
                    p_set_info->desc_busy_bf = 0;
                    p_set_info->char_busy_bf = 0;

                    // Register for reception of events
                    status = gatt_cli_event_register(con_lid, p_csisc_env->user_lid,
                                                     p_set_info->csis_info.svc_info.shdl,
                                                     p_set_info->csis_info.svc_info.ehdl);

                    if ((status != GAP_ERR_NO_ERROR)
                            && (set_lid != 0))
                    {
                        // Last local index
                        uint8_t last_lid = set_lid - 1;

                        for (set_lid = 0; set_lid < last_lid; set_lid++)
                        {
                            gatt_cli_event_unregister(con_lid, p_csisc_env->user_lid,
                                                      p_set_info->csis_info.svc_info.shdl,
                                                      p_set_info->csis_info.svc_info.ehdl);
                        }

                        break;
                    }
                }
            } while (0);

            if (status != GAP_ERR_NO_ERROR)
            {
                // Free the allocated structure
                if (p_con_env != NULL)
                {
                    ke_free(p_con_env);
                }

                if (p_set_info != NULL)
                {
                    ke_free(p_set_info);
                }
            }
            else
            {
                p_csisc_env->p_con_env[con_lid] = p_con_env;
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

uint16_t csisc_add_sirk(csis_sirk_t* p_sirk, uint8_t* p_key_lid)
{
    // Status
    uint16_t status;
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if ((p_csisc_env != NULL)
            && !GETB(p_csisc_env->status_bf, CSISC_STATUS_RESOLVING))
    {
        // Key local index
        uint8_t key_lid;
        // Null SIRK value
        uint8_t null_sirk[CSIS_SIRK_LEN] = {0};

        // Consider by default that the key cannot be added
        status = GAP_ERR_INSUFF_RESOURCES;

        // Seek for an available position for the new key and check that the SIRK value
        // is not already added
        for (key_lid = 0; key_lid < p_csisc_env->nb_sirk; key_lid++)
        {
            // Pointer to SIRK value
            csis_sirk_t* p_sirk_seek = &p_csisc_env->sirk[key_lid];

            if (!memcmp(&p_sirk_seek->sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN))
            {
                // SIRK value is already known
                status = GAP_ERR_COMMAND_DISALLOWED;
                break;
            }

            if (status != GAP_ERR_NO_ERROR)
            {
                if (!memcmp(&null_sirk[0], &p_sirk_seek->sirk[0], CSIS_SIRK_LEN))
                {
                    // An available position has been found
                    status = GAP_ERR_NO_ERROR;
                    *p_key_lid = key_lid;
                }
            }
        }

        if (status == GAP_ERR_NO_ERROR)
        {
            // Pointer to SIRK value
            csis_sirk_t* p_sirk_found = &p_csisc_env->sirk[*p_key_lid];

            // Store the provided key
            memcpy(&p_sirk_found->sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN);
        }
    }
    else
    {
        status = GAP_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t csisc_remove_sirk(uint8_t key_lid)
{
    // Status
    uint16_t status;
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if ((p_csisc_env != NULL)
            && !GETB(p_csisc_env->status_bf, CSISC_STATUS_RESOLVING))
    {
        // Check provided parameter
        if (key_lid < p_csisc_env->nb_sirk)
        {
            // Pointer to SIRK value
            csis_sirk_t* p_sirk = &p_csisc_env->sirk[key_lid];

            // Clear the key
            memset(&p_sirk->sirk[0], 0, CSIS_SIRK_LEN);
            status = GAP_ERR_NO_ERROR;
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

#if (BLE_CSISC_MSG_API)
/**
 ****************************************************************************************
 * @brief Send a CSISC_IND(CSISC_BOND_DATA) message to upper layer
 *
 * @param[in] con_lid       Connection local index
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] p_csis_info   Pointer to Content description structure for the service
 ****************************************************************************************
 */
__STATIC void csisc_msg_cb_bond_data(uint8_t con_lid, uint8_t set_lid, csisc_csis_info_t* p_csis_info)
{
    // Allocate the indication message
    csisc_bond_data_ind_t *p_ind = KE_MSG_ALLOC(CSISC_IND, PRF_DST_TASK(CSISC),
                                            PRF_SRC_TASK(CSISC), csisc_bond_data_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISC_BOND_DATA;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        memcpy(&p_ind->csis_info, p_csis_info, sizeof(csisc_csis_info_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CSISC_IND(CSISC_SIRK) message to upper layer
 *
 * @param[in] con_lid       Connection local index
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] key_lid       Key local index
 * @param[in] p_sirk        Pointer to SIRK value
 ****************************************************************************************
 */
__STATIC void csisc_msg_cb_sirk(uint8_t con_lid, uint8_t set_lid, uint8_t key_lid,
                                csis_sirk_t* p_sirk)
{
    // Allocate the indication message
    csisc_sirk_ind_t *p_ind = KE_MSG_ALLOC(CSISC_IND, PRF_DST_TASK(CSISC),
                                           PRF_SRC_TASK(CSISC), csisc_sirk_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISC_SIRK;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->key_lid = key_lid;
        memcpy(&p_ind->sirk.sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CSISC_IND(CSISC_INFO) message to upper layer
 *
 * @param[in] con_lid       Connection local index
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] char_type     Characteristic type
 * @param[in] val           Value
 ****************************************************************************************
 */
__STATIC void csisc_msg_cb_info(uint8_t con_lid, uint8_t set_lid, uint8_t char_type, uint8_t val)
{
    // Allocate the indication message
    csisc_info_ind_t *p_ind = KE_MSG_ALLOC(CSISC_IND, PRF_DST_TASK(CSISC),
                                           PRF_SRC_TASK(CSISC), csisc_info_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISC_INFO;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->char_type = char_type;
        p_ind->val.val = val;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CSISC_IND(CSISC_CFG) message to upper layer
 *
 * @param[in] con_lid           Connection local index
 * @param[in] set_lid           Coordinated Set local index
 * @param[in] char_type     Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled for the
 * indicated characteristic
 ****************************************************************************************
 */
__STATIC void csisc_msg_cb_cfg(uint8_t con_lid, uint8_t set_lid, uint8_t char_type, uint8_t enabled)
{
    // Allocate the indication message
    csisc_cfg_ind_t *p_ind = KE_MSG_ALLOC(CSISC_IND, PRF_DST_TASK(CSISC),
                                          PRF_SRC_TASK(CSISC), csisc_cfg_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISC_CFG;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->char_type = char_type;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CSISC_IND(CSISC_SVC_CHANGED) message to upper layer
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void csisc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    csisc_svc_changed_ind_t *p_ind = KE_MSG_ALLOC(CSISC_IND, PRF_DST_TASK(CSISC),
                                                  PRF_SRC_TASK(CSISC), csisc_svc_changed_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CSISC_CMP_EVT message to upper layer
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] lid           Connection local index or Key local index
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] char_type     Characteristic type for CSISC_GET command
 *                          Characteristic type for CSISC_GET_CFG
 *                          and CSISC_SET_CFG commands
 ****************************************************************************************
 */
__STATIC void csisc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t lid,
                                   uint8_t set_lid, uint8_t char_type)
{
    // Allocate the command complete event message
    csisc_cmp_evt_t *p_cmp_evt = KE_MSG_ALLOC(CSISC_CMP_EVT, PRF_DST_TASK(CSISC),
                                              PRF_SRC_TASK(CSISC), csisc_cmp_evt);

    if (p_cmp_evt != NULL)
    {
        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->lid.lid = lid;
        p_cmp_evt->set_lid = set_lid;
        p_cmp_evt->type.type = char_type;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

__STATIC const csisc_cb_t csisc_msg_cb =
{
    .cb_bond_data = csisc_msg_cb_bond_data,
    .cb_sirk = csisc_msg_cb_sirk,
    .cb_info = csisc_msg_cb_info,
    .cb_cfg = csisc_msg_cb_cfg,
    .cb_cmp_evt = csisc_msg_cb_cmp_evt,
    .cb_svc_changed = csisc_msg_cb_svc_changed,
};

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a CSISC_RSP message
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] lid               Local index
 ****************************************************************************************
 */
__STATIC void csisc_msg_send_rsp(uint16_t req_code, uint16_t status, uint8_t lid)
{
    // Allocate the response message
    csisc_rsp_t *p_rsp = KE_MSG_ALLOC(CSISC_RSP, PRF_DST_TASK(CSISC),
                                      PRF_SRC_TASK(CSISC), csisc_rsp);

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->lid.lid = lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_CMD(CSISC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_discover_cmd_handler(csisc_discover_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csisc_discover(p_cmd->con_lid, p_cmd->nb_sets_max,
                                     p_cmd->shdl, p_cmd->ehdl);

    if (status != GAP_ERR_NO_ERROR)
    {
        csisc_msg_cb_cmp_evt(CSISC_DISCOVER, status, p_cmd->con_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_CMD(CSISC_RESOLVE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_resolve_cmd_handler(csisc_resolve_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csisc_resolve((csis_psri_t*)&p_cmd->psri);

    if (status != GAP_ERR_NO_ERROR)
    {
        csisc_msg_cb_cmp_evt(CSISC_RESOLVE, status, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_CMD(CSISC_LOCK) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_lock_cmd_handler(csisc_lock_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csisc_lock(p_cmd->con_lid, p_cmd->set_lid, p_cmd->lock);

    if (status != GAP_ERR_NO_ERROR)
    {
        csisc_msg_cb_cmp_evt(CSISC_LOCK, status, p_cmd->con_lid, p_cmd->set_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_CMD(CSISC_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_get_cmd_handler(csisc_get_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csisc_get(p_cmd->con_lid, p_cmd->set_lid, p_cmd->char_type);

    if (status != GAP_ERR_NO_ERROR)
    {
        csisc_msg_cb_cmp_evt(CSISC_GET, status, p_cmd->con_lid, p_cmd->set_lid,
                             p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_CMD(CSISC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_get_cfg_cmd_handler(csisc_get_cfg_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csisc_get_cfg(p_cmd->con_lid, p_cmd->set_lid, p_cmd->char_type);

    if (status != GAP_ERR_NO_ERROR)
    {
        csisc_msg_cb_cmp_evt(CSISC_GET_CFG, status, p_cmd->con_lid, p_cmd->set_lid,
                             p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_CMD(CSISC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_set_cfg_cmd_handler(csisc_set_cfg_cmd_t const* p_cmd)
{
    // Call the native API function
    uint16_t status = csisc_set_cfg(p_cmd->con_lid, p_cmd->set_lid, p_cmd->char_type,
                                    p_cmd->enable);

    if (status != GAP_ERR_NO_ERROR)
    {
        csisc_msg_cb_cmp_evt(CSISC_SET_CFG, status, p_cmd->con_lid, p_cmd->set_lid,
                             p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Default command handler
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_dflt_cmd_handler(csisc_cmd_t const* p_cmd)
{
    csisc_msg_cb_cmp_evt(p_cmd->cmd_code, PRF_ERR_REQ_DISALLOWED, 0, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_REQ(CSISC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_set_bond_req_handler(csisc_restore_bond_data_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = csisc_restore_bond_data(p_req->con_lid, p_req->nb_sets,
                                     (csisc_csis_info_t*)&p_req->csis_info[0]);

    // Send the response
    csisc_msg_send_rsp(CSISC_RESTORE_BOND_DATA, status, p_req->con_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_REQ(CSISC_ADD_SIRK) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_add_sirk_req_handler(csisc_add_sirk_req_t const* p_req)
{
    // Key local index
    uint8_t key_lid;
    // Call the native API function
    uint16_t status = csisc_add_sirk((csis_sirk_t*)&p_req->sirk, &key_lid);

    // Send the response
    csisc_msg_send_rsp(CSISC_ADD_SIRK, status, key_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_REQ(CSISC_REMOVE_SIRK) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_remove_sirk_req_handler(csisc_remove_sirk_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = csisc_remove_sirk(p_req->key_lid);

    // Send the response
    csisc_msg_send_rsp(CSISC_REMOVE_SIRK, status, p_req->key_lid);
}


/**
 ****************************************************************************************
 * @brief Default request handler
 *
 * @param[in] p_req             Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void csisc_msg_dflt_req_handler(csisc_req_t const* p_req)
{
    // Send the response
    csisc_msg_send_rsp(p_req->req_code, PRF_ERR_REQ_DISALLOWED, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_CMD message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_cmd         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int csisc_msg_cmd_handler(ke_msg_id_t const msg_id, csisc_cmd_t const* p_cmd,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_cmd->cmd_code)
    {
        case (CSISC_RESOLVE):
        {
            csisc_msg_resolve_cmd_handler((csisc_resolve_cmd_t const*)p_cmd);
        } break;

        case (CSISC_DISCOVER):
        {
            csisc_msg_discover_cmd_handler((csisc_discover_cmd_t const*)p_cmd);
        } break;

        case (CSISC_LOCK):
        {
            csisc_msg_lock_cmd_handler((csisc_lock_cmd_t const*)p_cmd);
        } break;

        case (CSISC_GET):
        {
            csisc_msg_get_cmd_handler((csisc_get_cmd_t const*)p_cmd);
        } break;

        case (CSISC_GET_CFG):
        {
            csisc_msg_get_cfg_cmd_handler((csisc_get_cfg_cmd_t const*)p_cmd);
        } break;

        case (CSISC_SET_CFG):
        {
            csisc_msg_set_cfg_cmd_handler((csisc_set_cfg_cmd_t const*)p_cmd);
        } break;

        default:
        {
            csisc_msg_dflt_cmd_handler(p_cmd);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handler for CSISC_REQ message
 *
 * @param[in] msg_id        Message ID
 * @param[in] p_cmd         Pointer to message parameter structure
 * @param[in] dest_id       Destination Task ID
 * @param[in] src_id        Source Task ID
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int csisc_msg_req_handler(ke_msg_id_t const msg_id, csisc_req_t const* p_req,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    switch (p_req->req_code)
    {
        case (CSISC_RESTORE_BOND_DATA):
        {
            csisc_msg_set_bond_req_handler((csisc_restore_bond_data_req_t const*)p_req);
        } break;

        case (CSISC_ADD_SIRK):
        {
            csisc_msg_add_sirk_req_handler((csisc_add_sirk_req_t const*)p_req);
        } break;

        case (CSISC_REMOVE_SIRK):
        {
            csisc_msg_remove_sirk_req_handler((csisc_remove_sirk_req_t const*)p_req);
        } break;

        default:
        {
            csisc_msg_dflt_req_handler(p_req);
        } break;
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}
#endif //(BLE_CSISC_MSG_API)

__STATIC int csisc_msg_dflt_handler(ke_msg_id_t const msg_id, void const* p_msg,
                                    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    #if (BLE_CSISC_MSG_API)
    // Allocate the indication message
    csisc_unknown_msg_ind_t *p_ind = KE_MSG_ALLOC(CSISC_IND, src_id,
                                                  PRF_SRC_TASK(CSISC), csisc_unknown_msg_ind);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = CSISC_UNKNOWN_MSG;
        p_ind->msg_id = msg_id;

        // Send the message
        ke_msg_send(p_ind);
    }
    #endif //(BLE_CSISC_MSG_API)

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

__STATIC int csisc_msg_gapm_cmp_evt_handler(ke_msg_id_t const msg_id, struct gapm_cmp_evt* p_cmp_evt,
                                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        switch (p_cmp_evt->operation)
        {
            case (GAPM_USE_ENC_BLOCK):
            {
                // Continue resolution procedure
                csisc_psri_resol_continue(GAP_ERR_NO_ERROR);
            } break;

            default:
            {
                // Do nothing
            } break;
        }
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

__STATIC int csisc_msg_gapm_enc_block_ind_handler(ke_msg_id_t const msg_id, struct gapm_use_enc_block_ind* p_ind,
                                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (p_csisc_env != NULL)
    {
        // Compare the Hash part of the PRSI and the generated value
        if (!memcmp(&p_ind->result[0], &p_csisc_env->psri.psri[CSIS_HASH_POS], CSIS_HASH_LEN))
        {
            // Currently tested SIRK allows to resolve the PSRI value
            SETB(p_csisc_env->status_bf, CSISC_STATUS_SIRK_FOUND, 1);
        }
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/// Default State handlers definition
KE_MSG_HANDLER_TAB(csisc)
{
    // Note: all messages must be sorted in ID ascending order
    {GAPM_CMP_EVT, (ke_msg_func_t)csisc_msg_gapm_cmp_evt_handler},
    {GAPM_USE_ENC_BLOCK_IND, (ke_msg_func_t)csisc_msg_gapm_enc_block_ind_handler},
    #if (BLE_CSISC_MSG_API)
    {CSISC_CMD, (ke_msg_func_t)csisc_msg_cmd_handler},
    {CSISC_REQ, (ke_msg_func_t)csisc_msg_req_handler},
    #endif //(BLE_CSISC_MSG_API)
    {KE_MSG_DEFAULT_HANDLER, (ke_msg_func_t)csisc_msg_dflt_handler},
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
__STATIC uint16_t csisc_cb_prf_init(prf_data_t *p_env, uint16_t *p_start_hdl, uint8_t sec_lvl,
                                    uint8_t user_prio, csisc_cfg_t *p_params, const csisc_cb_t* p_cb)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to Environment structure
        csisc_env_t* p_csisc_env;
        // Size of environment to allocated
        uint16_t size;

        #if (BLE_CSISC_MSG_API)
        if (p_cb == NULL)
        {
            p_cb = &csisc_msg_cb;
        }
        #endif //(BLE_CSISC_MSG_API)

        // Check provided parameters
        if ((p_cb == NULL)
                || (p_params == NULL)
                || (p_cb->cb_bond_data == NULL)
                || (p_cb->cb_sirk == NULL)
                || (p_cb->cb_info == NULL)
                || (p_cb->cb_cfg == NULL)
                || (p_cb->cb_cmp_evt == NULL)
                || (p_cb->cb_svc_changed == NULL)
                || (p_params->nb_sirk == 0))
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // Allocate environment
        size = sizeof(csisc_env_t) + (p_params->nb_sirk * sizeof(csis_sirk_t));
        p_csisc_env = (csisc_env_t*)ke_malloc(size, KE_MEM_ENV);

        if (p_csisc_env == NULL)
        {
            status = GAP_ERR_INSUFF_RESOURCES;
            break;
        }

        // Initialize environment content
        memset(p_csisc_env, 0, size);

        // Register as GATT User
        status = gatt_user_cli_register(L2CAP_LE_MTU_MIN, 0, &csisc_cb_gatt, &p_csisc_env->user_lid);

        if (status == GAP_ERR_NO_ERROR)
        {
            // Keep provided information
            p_csisc_env->p_cb = p_cb;
            p_csisc_env->nb_sirk = p_params->nb_sirk;

            #if (BLE_HL_MSG_API)
            p_env->desc.msg_handler_tab = csisc_msg_handler_tab;
            p_env->desc.msg_cnt = ARRAY_LEN(csisc_msg_handler_tab);
            #endif // (BLE_HL_MSG_API)

            // Keep allocated environment
            p_env->p_env = (prf_hdr_t *)p_csisc_env;
        }
        else
        {
            // Free the environment
            ke_free(p_csisc_env);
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
__STATIC uint16_t csisc_cb_prf_destroy(prf_data_t *p_env, uint8_t reason)
{
    // Status
    uint16_t status = GAP_ERR_NO_ERROR;
    // Pointer to Environment structure
    csisc_env_t* p_csisc_env = PRF_ENV_GET(CSISC, csisc);

    if (reason != PRF_DESTROY_RESET)
    {
        status = gatt_user_unregister(p_csisc_env->user_lid);
    }

    if (status == GAP_ERR_NO_ERROR)
    {
        // Connection local index
        uint8_t con_lid;

        for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
        {
            // Free the Connection environment
            csisc_con_env_free(con_lid);
        }

        p_env->p_env = NULL;
        ke_free(p_csisc_env);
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
__STATIC void csisc_cb_prf_con_create(prf_data_t *p_env, uint8_t con_lid, const gap_con_param_t* p_con_param)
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
__STATIC void csisc_cb_prf_con_cleanup(prf_data_t *p_env, uint8_t con_lid, uint16_t reason)
{
    // Free the Connection environment
    csisc_con_env_free(con_lid);
}

/// Set of callback functions for the Profile Manager
const prf_task_cbs_t csisc_cb_prf =
{
    .cb_init          = (prf_init_cb)csisc_cb_prf_init,
    .cb_destroy       = csisc_cb_prf_destroy,
    .cb_con_create    = csisc_cb_prf_con_create,
    .cb_con_cleanup   = csisc_cb_prf_con_cleanup,
    .cb_con_upd       = NULL,
};

/**
 ****************************************************************************************
 * @brief Get set of callback functions for the Profile Manager
 *
 * @return Pointer to set of callback functions for the Profile Manager
 ****************************************************************************************
 */
const prf_task_cbs_t *csisc_prf_itf_get(void)
{
    return (&csisc_cb_prf);
}

#endif //(BLE_CSIS_COORD)

/// @} CSISC
