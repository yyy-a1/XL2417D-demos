/**
 ****************************************************************************************
 *
 * @file bap_capa_cli.c
 *
 * @brief Basic Audio Profile - Capabilities Client
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA_CLI Basic Audio Profile - Capabilities Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_capa_cli.h"           // BAP Capabilities Client Definitions

#if (GAF_BAP_CAPA_CLI)

#include "bap_capa_pacs_int.h"      // Published Audio Capabilities Service Definitions
#include "gaf_int.h"                // Generic Audio Framework Internal Definitions
#include "../codec/bap_codec.h"     // BAP Codec Definitions
/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Connection state values
enum bap_capa_cli_con_state
{
    /// Discovering
    BAP_CAPA_CLI_CON_STATE_DISCOVERING = 0,
    /// Ready
    BAP_CAPA_CLI_CON_STATE_READY,
};

/// Discovery state values
enum bap_capa_cli_disc_state
{
    /// Discovering service
    BAP_CAPA_CLI_DISC_STATE_SVC = 0,
    /// Read characteristic values
    BAP_CAPA_CLI_DISC_STATE_READ,
    /// Enable sending of notifications
    BAP_CAPA_CLI_DISC_STATE_CFG,
};

/// Connection status bit field meaning
enum bap_capa_cli_con_status_bf
{
    /// State
    BAP_CAPA_CLI_CON_STATUS_STATE_LSB = 0,
    BAP_CAPA_CLI_CON_STATUS_STATE_MASK = 0x01,

    /// Discovery State
    BAP_CAPA_CLI_CON_STATUS_DISC_STATE_LSB = 1,
    BAP_CAPA_CLI_CON_STATUS_DISC_STATE_MASK = 0x06,

    /// Indicate if an error has been detected during a read or discovery procedure
    BAP_CAPA_CLI_CON_STATUS_ERROR_POS = 7,
    BAP_CAPA_CLI_CON_STATUS_ERROR_BIT = CO_BIT(BAP_CAPA_CLI_CON_STATUS_ERROR_POS),
};

/// GATT dummy parameter bit field meaning
enum bap_capa_cli_gatt_dummy_bf
{
    /// Characteristic type
    BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE_LSB = 0,
    BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE_MASK = 0x00FF,

    /// Command type
    BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE_LSB = 8,
    BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE_MASK = 0x0F00,

    /// Indicate if read has been requested by upper layers and if a complete event must
    /// be sent
    BAP_CAPA_CLI_GATT_DUMMY_READ_LOCAL_POS = 15,
    BAP_CAPA_CLI_GATT_DUMMY_READ_LOCAL_BIT = CO_BIT(BAP_CAPA_CLI_GATT_DUMMY_READ_LOCAL_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Per-connection Published Audio Capabilities Client environment structure
typedef struct bap_capa_cli_con
{
    /// Published Audio Capabilities Service description structure
    bap_capa_cli_pacs_t* p_pacs_info;
    /// Characteristic busy bit field
    uint32_t char_busy_bf;
    #if (GAF_DBG)
    /// Descriptor busy bit field
    uint32_t desc_busy_bf;
    #endif //(GAF_DBG)
    /// Status bit field (@see enum bap_capa_cli_con_status_bf)
    uint8_t status_bf;
    /// Connection local index
    uint8_t con_lid;
    /// Number of PAC Groups
    uint8_t nb_pacs;
    /// Characteristic type (for discovery) (@see enum bap_capa_char_type)
    uint8_t char_type;
} bap_capa_cli_con_t;

/// Published Audio Capabilities Client environment structure
typedef struct bap_capa_cli_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const bap_capa_cli_cb_t* p_cb;
    /// Pointer to per-connection environments
    bap_capa_cli_con_t* p_con_info[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
} bap_capa_cli_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// BAP Capabilities Client environment
__STATIC bap_capa_cli_env_t* p_capa_cli_env;

/// State machine used to retrieve Published Audio Capabilities Service characteristics information
__STATIC const prf_char_def_t bap_capa_cli_pacs_char[BAP_CAPA_CHAR_TYPE_PAC] =
{
    /// Available Audio Contexts characteristic
    [BAP_CAPA_CHAR_TYPE_CONTEXT_AVA] = {GATT_CHAR_CONTEXT_AVA, ATT_REQ(PRES, MAND), PROP(RD) | PROP(N)},
    /// Supported Audio Contexts characteristic
    [BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP] = {GATT_CHAR_CONTEXT_SUPP, ATT_REQ(PRES, MAND), PROP(RD)},
    /// Sink Audio Locations characteristic characteristic
    [BAP_CAPA_CHAR_TYPE_LOC_SINK] = {GATT_CHAR_LOC_SINK, ATT_REQ(PRES, OPT), PROP(RD)},
    /// Source Audio Locations characteristic characteristic
    [BAP_CAPA_CHAR_TYPE_LOC_SRC] = {GATT_CHAR_LOC_SRC, ATT_REQ(PRES, OPT), PROP(RD)},
};

/// State machine used to retrieve Published Audio Capabilities Service descriptors information
__STATIC const prf_desc_def_t bap_capa_cli_pacs_desc[BAP_CAPA_DESC_TYPE_CCC_PAC] =
{
    /// Client Characteristic Configuration descriptor for Available Audio Contexts characteristic
    [BAP_CAPA_DESC_TYPE_CCC_CONTEXT_AVA]
                            = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), BAP_CAPA_CHAR_TYPE_CONTEXT_AVA},
    /// Client Characteristic Configuration descriptor for Supported Audio Content characteristic
    [BAP_CAPA_DESC_TYPE_CCC_CONTEXT_SUPP]
                            = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP},
    /// Client Characteristic Configuration descriptor for Sink Audio Locations characteristic
    [BAP_CAPA_DESC_TYPE_CCC_LOC_SINK] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), BAP_CAPA_CHAR_TYPE_LOC_SINK},
    /// Client Characteristic Configuration descriptor for Source Audio Locations characteristic
    [BAP_CAPA_DESC_TYPE_CCC_LOC_SRC] = {GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, OPT), BAP_CAPA_CHAR_TYPE_LOC_SRC},
};

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

void bap_capa_cli_disconnect(uint8_t con_lid);

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Client Characteristic Configuration descriptor.
 *
 * @param[in] p_con_info        Pointer to Connection information structure
 * @param[in] p_buf             Pointer to the buffer
 * @param[in] char_type         Characteristic type (@see enum bap_capa_char_type)
 * @param[in] pac_lid           PAC local index
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_extract_cli_cfg(bap_capa_cli_con_t* p_con_info, co_buf_t* p_buf, uint8_t char_type,
                                           uint8_t pac_lid)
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
                // Pointer to set of callback for communication with upper layer
                const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;

                if (char_type >= BAP_CAPA_CHAR_TYPE_PAC)
                {
                    char_type = BAP_CAPA_CHAR_TYPE_PAC;
                }

                // Inform the upper layer about the received value
                p_cb->cb_cfg(p_con_info->con_lid, char_type, pac_lid,
                             (cli_cfg_val == PRF_CLI_START_NTF) ? true : false);
                break;
            }
        }

        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_ERROR, 1);
    } while (0);
}
#endif //(GAF_DBG)

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for either Sink Audio Locations or Source Audio Locations
 * characteristic
 *
 * @param[in] p_con_info    Pointer to Connection information structure
 * @param[in] p_buf         Pointer to the buffer
 * @param[in] direction     Direction (@see enum gaf_direction)
 * @param[in] event         Indicate if value has been receive through an event or through the read procedure
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_extract_loc(bap_capa_cli_con_t* p_con_info, co_buf_t* p_buf, uint8_t direction, bool event)
{
    // Check length of received data
    if (p_buf->data_len == BAP_CAPA_LOCATION_LEN)
    {
        // Pointer to set of callback for communication with upper layer
        const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract Audio Locations value
        uint32_t location = co_btohl(co_read32p(p_data));

        // Inform the upper layer about the received value
        p_cb->cb_location(p_con_info->con_lid, direction, location);
    }
    else if (!event)
    {
        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_ERROR, 1);
    }
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for Available Audio Contexts or Supported Audio Contexts
 * characteristic
 *
 * @param[in] p_con_info    Pointer to Connection information structure
 * @param[in] p_buf         Pointer to the buffer
 * @param[in] context_type  Context type (@see enum bap_capa_context_type)
 * @param[in] event         Indicate if value has been receive through an event or through the read procedure
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_extract_context(bap_capa_cli_con_t* p_con_info, co_buf_t* p_buf, uint8_t context_type,
                                           bool event)
{
    // Check length of received data
    if (p_buf->data_len == BAP_CAPA_CONTEXT_LEN)
    {
        // Pointer to set of callback for communication with upper layer
        const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract Context bit field values
        uint16_t content_bf_sink = co_btohs(co_read16p(p_data + BAP_CAPA_CONTEXT_SINK_POS));
        uint16_t content_bf_src = co_btohs(co_read16p(p_data + BAP_CAPA_CONTEXT_SRC_POS));

        // Inform the upper layer about the received values
        p_cb->cb_context(p_con_info->con_lid, context_type, content_bf_sink, content_bf_src);
    }
    else if (!event)
    {
        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_ERROR, 1);
    }
}

/**
 ****************************************************************************************
 * @brief Extract information from a buffer containing value for either Sink PAC or Source PAC characteristic
 *
 * @param[in] p_con_info    Pointer to Connection information structure
 * @param[in] p_buf         Pointer to the buffer
 * @param[in] pac_lid       PAC local index
 * @param[in] event         Indicate if value has been receive through an event or through the read procedure
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_extract_pac(bap_capa_cli_con_t* p_con_info, co_buf_t* p_buf, uint8_t pac_lid, bool event)
{
    // Indicate if an error has been raised
    bool error = true;

    // Check length of received data
    if (p_buf->data_len >= BAP_CAPA_PAC_LEN_MIN)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(p_buf);
        // Extract number of records
        uint8_t nb_records = *(p_data++);
        // Pointer to set of callback for communication with upper layer
        const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;

        if (nb_records != 0)
        {
            // Record local index
            uint8_t record_lid;
            // Remaining length of data to parse
            uint16_t rem_data_len = p_buf->data_len - BAP_CAPA_PAC_LEN_MIN;

            for (record_lid = 0; record_lid < nb_records; record_lid++)
            {
                if (rem_data_len >= BAP_CAPA_PAC_LEN_MIN)
                {
                    // Status
                    uint16_t status;
                    // Pointer to Codec ID
                    gaf_codec_id_t* p_codec_id = (gaf_codec_id_t*)(p_data + BAP_CAPA_PAC_CODEC_ID_POS);
                    // Length of Codec Specific Capabilities value
                    uint8_t codec_capa_len;
                    // Length of Metadata value
                    uint8_t metadata_len;
                    // Pointer to Codec Specific Capabilities value
                    uint8_t* p_codec_capa;
                    // Pointer to Metadata value
                    uint8_t* p_metadata;
                    // Codec Capabilities structure
                    union
                    {
                        // LC3 Capabilities
                        bap_lc3_capa_ptr_t lc3_capa;
                        // Vendor Codec Capabilities
                        bap_vendor_codec_capa_ptr_t vendor_capa;
                    } u;

                    p_data += GAF_CODEC_ID_LEN;
                    codec_capa_len = *(p_data + BAP_CAPA_PAC_CODEC_CAPA_LEN_POS);
                    p_codec_capa = p_data + BAP_CAPA_PAC_CODEC_CAPA_POS;
                    p_data += (BAP_CAPA_PAC_CODEC_CAPA_POS + codec_capa_len);
                    metadata_len = *(p_data + BAP_CAPA_PAC_METADATA_LEN_POS);
                    p_metadata = p_data + BAP_CAPA_PAC_METADATA_POS;
                    p_data += (BAP_CAPA_PAC_METADATA_POS + metadata_len);

                    // Unpack Codec Specific Capabilities
                    status = bap_codec_unpack_capa(p_codec_id, &u.lc3_capa, codec_capa_len, p_codec_capa);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Unpack Metadata
                        status = bap_codec_unpack_capa_metadata(p_codec_id, &u.lc3_capa, metadata_len, p_metadata);

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            // Inform the upper layer about the received record
                            p_cb->cb_record(p_con_info->con_lid, pac_lid, record_lid, nb_records, p_codec_id,
                                            (void*)&u.lc3_capa);
                        }
                    }

                    // Decrease remaining length of data to parse
                    rem_data_len -= (BAP_CAPA_PAC_RECORD_LEN_MIN + codec_capa_len + metadata_len);
                }
                else
                {
                    break;
                }
            }

            if (record_lid == nb_records)
            {
                error = false;
            }
        }
        else
        {
            // Inform the upper layer about the received record
            p_cb->cb_record(p_con_info->con_lid, pac_lid, 0, 0, NULL, NULL);

            error = false;
        }
    }

    if (error && !event)
    {
        // Keep in mind that requested value has been received with an error
        SETB(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_ERROR, 1);
    }
}

/**
 ****************************************************************************************
 * @brief Free a Connection information structure
 *
 * @param[in] p_con_info     Pointer to Connection information structure
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_free_con_info(bap_capa_cli_con_t* p_con_info)
{
    // Free the Published Audio Capabilities Service content description structure
    ke_free(p_con_info->p_pacs_info);
    // Free the Connection information structure
    ke_free(p_con_info);
}

/**
 ****************************************************************************************
 * @brief Check if a received command can be handled
 *
 * @param[in] con_lid        Connection local index
 * @param[out] pp_con_info   Pointer at which pointer to Connection information structure will be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_cli_check_command(uint8_t con_lid, bap_capa_cli_con_t** pp_con_info)
{
    // Status
    uint16_t status;

    // Check that module has been initialized
    if (p_capa_cli_env != NULL)
    {
        // Check provided connection index
        if (con_lid < BLE_CONNECTION_MAX)
        {
            // Get pointer to environment for the indicated connection
            bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

            // Check if command can be performed for the indicated connection
            if (p_con_info != NULL)
            {
                if (GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE) == BAP_CAPA_CLI_CON_STATE_READY)
                {
                    // Return the connection environment
                    *pp_con_info = p_con_info;

                    // Command can be handled now
                    status = GAF_ERR_NO_ERROR;
                }
                else
                {
                    status = GAF_ERR_BUSY;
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
 * @brief Check if Capabilities Client module can be enabled for a connection
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_cli_check_enable(uint8_t con_lid)
{
    // Status
    uint16_t status;

    // Check that Capabilities Client module has been configured
    if (p_capa_cli_env != NULL)
    {
        // Check that provided connection index is valid
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check that module is not already enabled for this connection
            if (p_capa_cli_env->p_con_info[con_lid] == NULL)
            {
                status = GAF_ERR_NO_ERROR;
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
 * @brief Check if provided service information for Published Audio Capabilities Service are valid
 *
 * @param[in] p_pacs_info   Pointer to Published Audio Capabilities Service content description structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_cli_check_pacs(bap_capa_cli_pacs_t* p_pacs_info)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    do
    {
        // PAC local index
        uint8_t pac_lid;

        if ((p_pacs_info->svc_info.shdl == GATT_INVALID_HDL)
                || (p_pacs_info->svc_info.ehdl <= p_pacs_info->svc_info.shdl)
                || ((p_pacs_info->nb_pacs_sink == 0) && (p_pacs_info->nb_pacs_src == 0))
                || (p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_CONTEXT_AVA].val_hdl == GATT_INVALID_HDL)
                || (p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP].val_hdl == GATT_INVALID_HDL))
        {
            status = PRF_ERR_STOP_DISC_CHAR_MISSING;
            break;
        }

        if (p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_CONTEXT_AVA].desc_hdl == GATT_INVALID_HDL)
        {
            status = PRF_ERR_STOP_DISC_WRONG_CHAR_PROP;
            break;
        }

        if (p_pacs_info->nb_pacs_sink != 0)
        {
            if (p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_LOC_SINK].val_hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                break;
            }
        }

        if (p_pacs_info->nb_pacs_src != 0)
        {
            if (p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_LOC_SRC].val_hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_STOP_DISC_CHAR_MISSING;
                break;
            }
        }

        for (pac_lid = BAP_CAPA_CHAR_TYPE_PAC;
             pac_lid < (BAP_CAPA_CHAR_TYPE_PAC + p_pacs_info->nb_pacs_sink + p_pacs_info->nb_pacs_src); pac_lid++)
        {
            if (p_pacs_info->char_info[pac_lid].val_hdl == GATT_INVALID_HDL)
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
 * @brief Handle discovery of a new instance of the Sink PAC or Source PAC characteristic
 *
 * @param[in] con_lid       Connection local index
 * @param[in] val_hdl       Characteristic value attribute handle
 * @param[in] prop          Properties
 * @param[in] desc_hdl      Client Characteristic Configuration descriptor handle
 * @param[in] direction     Direction (@see enum gaf_direction)
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_pac_found(uint8_t con_lid, uint16_t val_hdl, uint8_t prop, uint16_t desc_hdl,
                                     uint8_t direction)
{
    do
    {
        // Pointer environment for the indicated connection
        bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];
        // Pointer to PACS content description structure
        bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;
        // Pointer to characteristic information structure to fill
        bap_capa_cli_pacs_char_t* p_char_info = NULL;

        if ((prop & PROP(RD)) != PROP(RD))
        {
            // Characteristic is not valid, drop it
            break;
        }

        if ((prop & PROP(N)) == PROP(N))
        {
            if (desc_hdl == GATT_INVALID_HDL)
            {
                // Characteristic is not valid, drop it
                break;
            }
        }
        else
        {
            desc_hdl = GATT_INVALID_HDL;
        }

        // Check if a Sink/Source PAC characteristic has already been found
        if (p_con_info->nb_pacs != 0)
        {
            // Initial number of characteristic
            uint8_t char_nb = BAP_CAPA_CHAR_TYPE_PAC + p_con_info->nb_pacs;
            // Size of content description structure to allocate
            uint16_t size = sizeof(bap_capa_cli_pacs_t) + ((char_nb + 1) * sizeof(bap_capa_cli_pacs_char_t));
            // Allocate a new content description structure
            bap_capa_cli_pacs_t* p_pacs_info_new = (bap_capa_cli_pacs_t*)ke_malloc(size, KE_MEM_ENV);

            if (p_pacs_info_new == NULL)
            {
                break;
            }
            else
            {
                // Indexes for copy of Sink/Source PAC characteristics information
                uint8_t char_idx_src = BAP_CAPA_CHAR_TYPE_PAC;
                uint8_t char_idx_dest = BAP_CAPA_CHAR_TYPE_PAC;

                // Copy content of the old structure in the new structure (PAC characteristic information excluded)
                memcpy(p_pacs_info_new, p_pacs_info,
                       sizeof(bap_capa_cli_pacs_t) + (BAP_CAPA_CHAR_TYPE_PAC * sizeof(bap_capa_cli_pacs_char_t)));

                // Copy information about discovered Sink PAC characteristics
                if (p_pacs_info->nb_pacs_sink != 0)
                {
                    memcpy(&p_pacs_info_new->char_info[char_idx_dest], &p_pacs_info->char_info[char_idx_src],
                           p_pacs_info->nb_pacs_sink * sizeof(bap_capa_cli_pacs_char_t));

                    char_idx_src += p_pacs_info->nb_pacs_sink;
                    char_idx_dest += p_pacs_info->nb_pacs_sink;
                }

                if (direction == GAF_DIRECTION_SINK)
                {
                    p_char_info = &p_pacs_info_new->char_info[char_idx_dest];
                    char_idx_dest += 1;
                }

                if (p_pacs_info->nb_pacs_src != 0)
                {
                    memcpy(&p_pacs_info_new->char_info[char_idx_dest], &p_pacs_info->char_info[char_idx_src],
                           p_pacs_info->nb_pacs_src * sizeof(bap_capa_cli_pacs_char_t));

                    char_idx_dest += p_pacs_info->nb_pacs_src;
                }

                if (direction == GAF_DIRECTION_SRC)
                {
                    p_char_info = &p_pacs_info_new->char_info[char_idx_dest];
                }

                // Free the old service content descriptor structure
                ke_free(p_pacs_info);
                p_pacs_info = p_pacs_info_new;
                p_con_info->p_pacs_info = p_pacs_info;
            }
        }
        else
        {
            p_char_info = &p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_PAC];
        }

        // Update number of PAC Groups
        p_con_info->nb_pacs++;

        if (direction == GAF_DIRECTION_SINK)
        {
            p_pacs_info->nb_pacs_sink++;
        }
        else
        {
            p_pacs_info->nb_pacs_src++;
        }

        if (p_char_info != NULL)
        {
            // Keep information
            p_char_info->val_hdl = val_hdl;
            p_char_info->desc_hdl = desc_hdl;
        }
    } while (0);
}

/**
 ****************************************************************************************
 * @brief Seek for an instance of the Sink/Source PAC characteristic in received list of attributes
 *
 * @param[in] con_lid       Connection local index
 * @param[in] hdl           Handle
 * @param[in] nb_att        Number of attributes
 * @param[in] p_atts        Pointer to attribute information (nb_att elements)
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_seek_pac(uint8_t con_lid, uint16_t hdl, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Counter
    uint8_t att_idx;

    // Loop over all attributes and seek for instances of Sink/Source PAC characteristic
    for (att_idx = 0; att_idx < nb_att ; att_idx++)
    {
        if (p_atts[att_idx].att_type == GATT_ATT_CHAR)
        {
            // Keep attribute
            uint16_t val_hdl = p_atts[att_idx].info.charac.val_hdl;
            uint8_t  prop = p_atts[att_idx].info.charac.prop;
            uint16_t desc_hdl = 0;
            // Direction
            uint8_t direction;

            if (gatt_uuid16_comp(p_atts[att_idx].uuid, p_atts[att_idx].uuid_type, GATT_CHAR_PAC_SINK))
            {
                // Instance of Sink PAC characteristic found
                direction = GAF_DIRECTION_SINK;
            }
            else if (gatt_uuid16_comp(p_atts[att_idx].uuid, p_atts[att_idx].uuid_type, GATT_CHAR_PAC_SRC))
            {
                // Instance of Source PAC characteristic found
                direction = GAF_DIRECTION_SRC;
            }
            else
            {
                continue;
            }

            // Discover Client Characteristic Configuration descriptor if needed
            if ((prop & PROP(N)) == PROP(N))
            {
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
            }

            // Handle discovery of a new Sink/Source PAC characteristic
            bap_capa_cli_pac_found(con_lid, val_hdl, prop, desc_hdl, direction);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Continue Discovery procedure
 *
 * @param[in] p_con_info    Pointer to Connection information structure
 * @param[in] status        Procedure status
 ****************************************************************************************
 */
__STATIC void bap_capa_cli_continue_discovery(bap_capa_cli_con_t* p_con_info, uint16_t status)
{
    // Indicate if procedure is finished or not
    bool finished = false;
    // Pointer to Published Audio Capabilities Service description structure
    bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;

    if (GETB(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_ERROR))
    {
        status = GAF_ERR_DISC_ERROR;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Dummy parameter provided to GATT
        uint16_t dummy = 0;

        do
        {
            // Discovery state
            uint8_t disc_state = GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_DISC_STATE);

            if (disc_state == BAP_CAPA_CLI_DISC_STATE_SVC)
            {
                // Jump to next state
                SETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_DISC_STATE, BAP_CAPA_CLI_DISC_STATE_READ);
                p_con_info->char_type = BAP_CAPA_CHAR_TYPE_CONTEXT_AVA;
            }
            else if (disc_state == BAP_CAPA_CLI_DISC_STATE_READ)
            {
                // Characteristic type
                uint8_t char_type;

                // Read next characteristic value
                for (char_type = p_con_info->char_type;
                     char_type < (BAP_CAPA_CHAR_TYPE_PAC + p_con_info->nb_pacs); char_type++)
                {
                    p_con_info->char_type = char_type + 1;

                    if (p_pacs_info->char_info[char_type].val_hdl)
                    {
                        SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE, char_type);
                        SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE, BAP_CAPA_CLI_CMD_TYPE_GET);

                        // Read characteristic value
                        status = gatt_cli_read(p_con_info->con_lid, p_capa_cli_env->user_lid, dummy,
                                               p_pacs_info->char_info[char_type].val_hdl, 0, 0);
                        break;
                    }
                }

                if (char_type == (BAP_CAPA_CHAR_TYPE_PAC + p_con_info->nb_pacs))
                {
                    // Jump to next state
                    SETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_DISC_STATE, BAP_CAPA_CLI_DISC_STATE_CFG);
                    p_con_info->char_type = BAP_CAPA_CHAR_TYPE_CONTEXT_AVA;
                }
                else
                {
                    break;
                }
            }
            else // if (disc_state == BAP_CAPA_CLI_DISC_STATE_CFG)
            {
                // Characteristic type
                uint8_t char_type;

                // Enable sending of notification for the next characteristic
                for (char_type = p_con_info->char_type;
                     char_type < (BAP_CAPA_CHAR_TYPE_PAC + p_con_info->nb_pacs); char_type++)
                {
                    p_con_info->char_type = char_type + 1;

                    if (p_pacs_info->char_info[char_type].desc_hdl != GATT_INVALID_HDL)
                    {
                        // Client configuration
                        uint16_t cli_cfg = co_htobs(PRF_CLI_START_NTF);
                        // Handle of attribute to write
                        uint16_t hdl = p_pacs_info->char_info[char_type].desc_hdl;

                        SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE, BAP_CAPA_CHAR_TYPE_CONTEXT_AVA);

                        // Inform GATT that an attribute needs to be written
                        status = prf_gatt_write(p_con_info->con_lid, p_capa_cli_env->user_lid, dummy,
                                                GATT_WRITE, hdl, sizeof(uint16_t), (uint8_t *)&cli_cfg);
                        break;
                    }
                }

                if (char_type == (BAP_CAPA_CHAR_TYPE_PAC + p_con_info->nb_pacs))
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
        // Pointer to set of callback function for communication with upper layers
        const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;

        if (status == GAF_ERR_NO_ERROR)
        {
            // Go to READY state for the connection
            SETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE, BAP_CAPA_CLI_CON_STATE_READY);

            // Register for reception of events
            gatt_cli_event_register(con_lid, p_capa_cli_env->user_lid, p_pacs_info->svc_info.shdl,
                                    p_pacs_info->svc_info.ehdl);

            // Set total number of discovered PAC Groups
            p_con_info->nb_pacs = p_pacs_info->nb_pacs_sink + p_pacs_info->nb_pacs_src;
        }
        else
        {
            // Free the connection environment
            bap_capa_cli_free_con_info(p_con_info);
            p_capa_cli_env->p_con_info[con_lid] = NULL;
        }

        // Inform upper layer about command handling completion
        p_cb->cb_cmp_evt(BAP_CAPA_CLI_DISCOVER, status, con_lid, 0, 0);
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
__STATIC void bap_capa_cli_gatt_cb_discover_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                                uint16_t status)
{
    // Check that environment for the indicated connection exists
    bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if ((p_con_info != NULL)
            && (GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE) == BAP_CAPA_CLI_CON_STATE_DISCOVERING)
            && (GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_DISC_STATE) == BAP_CAPA_CLI_DISC_STATE_SVC))
    {
        if (status == GAF_ERR_NO_ERROR)
        {
            // Check content of service
            status = bap_capa_cli_check_pacs(p_con_info->p_pacs_info);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Pointer to set of callback for communication with upper layer
                const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;

                // Inform upper layer about content of service
                p_cb->cb_bond_data(con_lid, p_con_info->p_pacs_info);
            }
        }

        // Continue discovery procedure
        bap_capa_cli_continue_discovery(p_con_info, status);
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
__STATIC void bap_capa_cli_gatt_cb_read_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if ((p_con_info != NULL)
            && !GETB(dummy, BAP_CAPA_CLI_GATT_DUMMY_READ_LOCAL))
    {
        if ((status == CO_ERROR_NO_ERROR)
                && GETB(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_ERROR))
        {
            status = GAF_ERR_READ_ERROR;
        }

        // Clear read error bit
        SETB(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_ERROR, 0);

        if (GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE) == BAP_CAPA_CLI_CON_STATE_DISCOVERING)
        {
            // Continue discovery procedure
            bap_capa_cli_continue_discovery(p_con_info, status);
        }
        else
        {
            // Pointer to set of callback for communication with upper layer
            const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;
            // Command code
            uint16_t cmd_code;
            // Characteristic type
            uint8_t char_type = GETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE);
            // PAC local index
            uint8_t pac_lid = 0;

            #if (GAF_DBG)
            if (GETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE) == BAP_CAPA_CLI_CMD_TYPE_GET_CFG)
            {
                cmd_code = BAP_CAPA_CLI_GET_CFG;

                // Use of attribute is no more busy
                p_con_info->desc_busy_bf &= ~CO_BIT(char_type);
            }
            else
            #endif //(GAF_DBG)
            {
                cmd_code = BAP_CAPA_CLI_GET;

                // Use of attribute is no more busy
                p_con_info->char_busy_bf &= ~CO_BIT(char_type);
            }

            if (char_type >= BAP_CAPA_CHAR_TYPE_PAC)
            {
                pac_lid = char_type - BAP_CAPA_CHAR_TYPE_PAC;
                char_type = BAP_CAPA_CHAR_TYPE_PAC;
            }

            // Inform upper layer about command handling completion
            p_cb->cb_cmp_evt(cmd_code, status, con_lid, char_type, pac_lid);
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
__STATIC void bap_capa_cli_gatt_cb_write_cmp(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Check that environment still exists for this connection
    bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

    // Check that reception of complete event is expected
    if (p_con_info != NULL)
    {
        if (GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE) == BAP_CAPA_CLI_CON_STATE_DISCOVERING)
        {
            // Continue the Discovery procedure
            bap_capa_cli_continue_discovery(p_con_info, status);
        }
        else
        {
            // Command code
            uint16_t cmd_code;
            // Characteristic type
            uint8_t char_type = GETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE);
            // PAC local index
            uint8_t pac_lid = 0;
            // Pointer to set of callback for communication with upper layer
            const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;

            #if (GAF_DBG)
            if (GETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE) == BAP_CAPA_CLI_CMD_TYPE_SET_CFG)
            {
                cmd_code = BAP_CAPA_CLI_SET_CFG;

                // Use of attribute is no more busy
                p_con_info->desc_busy_bf &= ~CO_BIT(char_type);

                if (char_type >= BAP_CAPA_CHAR_TYPE_PAC)
                {
                    pac_lid = char_type - BAP_CAPA_CHAR_TYPE_PAC;
                    char_type = BAP_CAPA_CHAR_TYPE_PAC;
                }
            }
            else
            #endif //(GAF_DBG)
            {
                cmd_code = BAP_CAPA_CLI_SET_LOCATION;

                // Use of attribute is no more busy
                p_con_info->char_busy_bf &= ~CO_BIT(char_type);
            }

            // Inform upper layer about command completion
            p_cb->cb_cmp_evt(cmd_code, status, con_lid, char_type, pac_lid);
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
__STATIC void bap_capa_cli_gatt_cb_svc(uint8_t con_lid, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                       uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    // Check that environment still exists for this connection
    bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

    // Also check that reception of service information was expected
    if ((p_con_info != NULL)
            && (GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE) == BAP_CAPA_CLI_CON_STATE_DISCOVERING)
            && (GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_DISC_STATE) == BAP_CAPA_CLI_DISC_STATE_SVC))
    {
        // Parsed discovery information for the service
        prf_char_t char_info[BAP_CAPA_CHAR_TYPE_PAC];
        prf_desc_t desc_info[BAP_CAPA_DESC_TYPE_CCC_PAC];
        // Pointer to Published Audio Capabilities Service description structure
        bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;
        // Characteristic type
        uint8_t char_type;

        // Initialize discovery information structures
        memset(&char_info[0], 0, BAP_CAPA_CHAR_TYPE_PAC * sizeof(prf_char_t));
        memset(&desc_info[0], 0, BAP_CAPA_DESC_TYPE_CCC_PAC * sizeof(prf_desc_t));

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_START))
        {
            // Keep start handle of the service
            p_pacs_info->svc_info.shdl = hdl;
        }

        // Extract service content information
        prf_extract_svc_info(hdl, nb_att, p_atts,
                             BAP_CAPA_CHAR_TYPE_PAC, &bap_capa_cli_pacs_char[0], &char_info[0],
                             BAP_CAPA_DESC_TYPE_CCC_PAC, &bap_capa_cli_pacs_desc[0], &desc_info[0]);

        // Reorganize found information
        for (char_type = 0; char_type < BAP_CAPA_CHAR_TYPE_PAC; char_type++)
        {
            if (char_info[char_type].val_hdl != GATT_INVALID_HDL)
            {
                // Keep characteristic value attribute handle
                p_pacs_info->char_info[char_type].val_hdl = char_info[char_type].val_hdl;

                if ((char_info[char_type].prop & PROP(N)) == PROP(N))
                {
                    p_pacs_info->char_info[char_type].desc_hdl = desc_info[char_type].desc_hdl;
                }
                else
                {
                    p_pacs_info->char_info[char_type].desc_hdl = GATT_INVALID_HDL;
                }

                if ((char_info[char_type].prop & PROP(WR)) == PROP(WR))
                {
                    if (char_type == BAP_CAPA_CHAR_TYPE_LOC_SINK)
                    {
                        SETB(p_pacs_info->opt_feat_bf, BAP_CAPA_CLI_FEAT_SINK_LOC_WR, 1);
                    }
                    else if (char_type == BAP_CAPA_CHAR_TYPE_LOC_SRC)
                    {
                        SETB(p_pacs_info->opt_feat_bf, BAP_CAPA_CLI_FEAT_SRC_LOC_WR, 1);
                    }
                }
            }
        }

        //

        // Seek for PAC characteristic
        bap_capa_cli_seek_pac(con_lid, hdl, nb_att, p_atts);
        // Service content description structure might have changed
        p_pacs_info = p_con_info->p_pacs_info;

        if ((disc_info == GATT_SVC_CMPLT)
                || (disc_info == GATT_SVC_END))
        {
            // Update service end handle
            p_pacs_info->svc_info.ehdl = hdl + nb_att - 1;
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
__STATIC void bap_capa_cli_gatt_cb_att_val(uint8_t con_lid, uint8_t user_lid, uint16_t dummy,
                                           uint16_t hdl, uint16_t offset, co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

    // Also check that reception of attribute value is expected
    if (p_con_info != NULL)
    {
        // Characteristic type
        uint8_t char_type = GETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE);
        #if (GAF_DBG)
        // Command type
        uint8_t cmd_type = GETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE);

        if (cmd_type == BAP_CAPA_CLI_CMD_TYPE_GET)
        #endif //(GAF_DBG)
        {
            if (char_type == BAP_CAPA_CHAR_TYPE_CONTEXT_AVA)
            {
                // Available Audio Contexts characteristic
                bap_capa_cli_extract_context(p_con_info, p_buf, BAP_CAPA_CONTEXT_TYPE_AVA, false);
            }
            else if (char_type == BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP)
            {
                // Supported Audio Content characteristic
                bap_capa_cli_extract_context(p_con_info, p_buf, BAP_CAPA_CONTEXT_TYPE_SUPP, false);
            }
            else if (char_type == BAP_CAPA_CHAR_TYPE_LOC_SINK)
            {
                // Sink Audio Locations characteristic
                bap_capa_cli_extract_loc(p_con_info, p_buf, GAF_DIRECTION_SINK, false);
            }
            else if (char_type == BAP_CAPA_CHAR_TYPE_LOC_SRC)
            {
                // Source Audio Locations characteristic
                bap_capa_cli_extract_loc(p_con_info, p_buf, GAF_DIRECTION_SRC, false);
            }
            else // if (char_type == BAP_CAPA_CHAR_TYPE_PAC)
            {
                // If local read, process value as if it was an event
                bool event = GETB(dummy, BAP_CAPA_CLI_GATT_DUMMY_READ_LOCAL) ? true : false;

                // Sink PAC or Source PAC characteristic
                bap_capa_cli_extract_pac(p_con_info, p_buf, char_type - BAP_CAPA_CHAR_TYPE_PAC, event);
            }
        }
        #if (GAF_DBG)
        else // if (cmd_type == BAP_CAPA_CLI_CMD_TYPE_GET_CFG)
        {
            // Client Characteristic Configuration descriptor
            bap_capa_cli_extract_cli_cfg(p_con_info, p_buf, char_type, char_type - BAP_CAPA_CHAR_TYPE_PAC);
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
__STATIC void bap_capa_cli_gatt_cb_att_val_evt(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                               uint8_t event_type, bool complete, uint16_t hdl,
                                               co_buf_t* p_buf)
{
    // Check that environment for the indicated connection exists
    bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

    // Also check that connection state is correct and that an indication has well been received
    if ((p_con_info != NULL)
            && (GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE) == BAP_CAPA_CLI_CON_STATE_READY)
            && (event_type == GATT_NOTIFY))
    {
        // Pointer to Published Audio Capabilities Service content description structure
        bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;

        if (hdl == p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_CONTEXT_AVA].val_hdl)
        {
            // Available Audio Contexts characteristic
            bap_capa_cli_extract_context(p_con_info, p_buf, BAP_CAPA_CONTEXT_TYPE_AVA, true);
        }
        else if (hdl == p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP].val_hdl)
        {
            // Supported Audio Content characteristic
            bap_capa_cli_extract_context(p_con_info, p_buf, BAP_CAPA_CONTEXT_TYPE_SUPP, true);
        }
        else if (hdl == p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_LOC_SINK].val_hdl)
        {
            // Sink Audio Locations characteristic
            bap_capa_cli_extract_loc(p_con_info, p_buf, GAF_DIRECTION_SINK, true);
        }
        else if (hdl == p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_LOC_SRC].val_hdl)
        {
            // Source Audio Locations characteristic
            bap_capa_cli_extract_loc(p_con_info, p_buf, GAF_DIRECTION_SRC, true);
        }
        else
        {
            // PAC local index
            uint8_t pac_lid;

            for (pac_lid = 0; pac_lid < p_con_info->nb_pacs; pac_lid++)
            {
                if (hdl == p_pacs_info->char_info[BAP_CAPA_CHAR_TYPE_PAC + pac_lid].val_hdl)
                {
                    if (complete)
                    {
                        // Sink/Source PAC characteristic
                        bap_capa_cli_extract_pac(p_con_info, p_buf, pac_lid, true);
                    }
                    else
                    {
                        // Dummy parameter provided to GATT
                        uint16_t dummy = 0;

                        SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE, BAP_CAPA_CHAR_TYPE_PAC + pac_lid);
                        SETB(dummy, BAP_CAPA_CLI_GATT_DUMMY_READ_LOCAL, 1);

                        // Inform GATT that an attribute needs to be read
                        gatt_cli_read(p_con_info->con_lid, p_capa_cli_env->user_lid, dummy, hdl, 0, 0);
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
__STATIC void bap_capa_cli_gatt_cb_svc_changed(uint8_t con_lid, uint8_t user_lid, bool out_of_sync,
                                               uint16_t shdl, uint16_t ehdl)
{
    do
    {
        // Check that environment for the indicated connection exists
        bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];
        // Pointer to Published Audio Capabilities Service content description structure
        bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;
        // Pointer to set of callback for communication with upper layer
        const bap_capa_cli_cb_t* p_cb = p_capa_cli_env->p_cb;

        if (p_con_info == NULL)
        {
            break;
        }

        if ((GETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE) == BAP_CAPA_CLI_CON_STATE_DISCOVERING))
        {
            // Discovery is in progress, cancel it
            gatt_cli_discover_cancel(con_lid, p_capa_cli_env->user_lid, 0);
        }
        else if ((p_pacs_info->svc_info.shdl >= shdl)
                    && (p_pacs_info->svc_info.shdl <= ehdl))
        {
            // Published Audio Capabilities Service is in the indicating range,
            // unregister from reception of events
            gatt_cli_event_unregister(con_lid, p_capa_cli_env->user_lid,
                                      p_pacs_info->svc_info.shdl, p_pacs_info->svc_info.ehdl);
        }
        else
        {
            break;
        }

        // Act as if a disconnection had occurred on the link
        bap_capa_cli_disconnect(con_lid);

        // Inform the upper layer that a new discovery is needed
        p_cb->cb_svc_changed(p_con_info->con_lid);
    } while (0);
}

/// Set of callback functions for communication with GATT as a GATT User Client
__STATIC const gatt_cli_cb_t bap_capa_cli_gatt_cb = {
    .cb_discover_cmp = bap_capa_cli_gatt_cb_discover_cmp,
    .cb_read_cmp = bap_capa_cli_gatt_cb_read_cmp,
    .cb_write_cmp = bap_capa_cli_gatt_cb_write_cmp,
    .cb_att_val_get = NULL,
    .cb_svc = bap_capa_cli_gatt_cb_svc,
    .cb_svc_info = NULL,
    .cb_inc_svc = NULL,
    .cb_char = NULL,
    .cb_desc = NULL,
    .cb_att_val = bap_capa_cli_gatt_cb_att_val,
    .cb_att_val_evt = bap_capa_cli_gatt_cb_att_val_evt,
    .cb_svc_changed = bap_capa_cli_gatt_cb_svc_changed,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void bap_capa_cli_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_capa_cli_env != NULL)
        {
            // Connection local index
            uint8_t con_lid;

            for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
            {
                // Get pointer to environment for the connection
                bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

                if (p_con_info != NULL)
                {
                    // Free the indicated connection environment
                    bap_capa_cli_free_con_info(p_con_info);
                }
            }

            // Free the environment
            ke_free(p_capa_cli_env);
        }
    }

    // Reset pointer to environment
    p_capa_cli_env = NULL;
}

void bap_capa_cli_disconnect(uint8_t con_lid)
{
    if (p_capa_cli_env != NULL)
    {
        // Get pointer to environment for the connection
        bap_capa_cli_con_t* p_con_info = p_capa_cli_env->p_con_info[con_lid];

        if (p_con_info != NULL)
        {
            // Free the indicated connection environment
            bap_capa_cli_free_con_info(p_con_info);
            p_capa_cli_env->p_con_info[con_lid] = NULL;
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t bap_capa_cli_configure(const bap_capa_cli_cb_t* p_cb, bap_capa_cli_cfg_t* p_cfg)
{
    // Handling status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that BAP Capabilities Client block is not already configured
    if (p_capa_cli_env == NULL)
    {
        // Check provided callback function
        if ((p_cb != NULL)
                && (p_cfg != NULL)
                && (p_cb->cb_cmp_evt != NULL)
                && (p_cb->cb_bond_data != NULL)
                && (p_cb->cb_record != NULL)
                && (p_cb->cb_location != NULL)
                && (p_cb->cb_context != NULL)
                && (p_cb->cb_cfg != NULL)
                && (p_cb->cb_svc_changed != NULL))
        {
            // Allocate environment
            p_capa_cli_env = (bap_capa_cli_env_t*)ke_malloc(sizeof(bap_capa_cli_env_t), KE_MEM_ENV);

            if (p_capa_cli_env != NULL)
            {
                // Initialize environment
                memset(p_capa_cli_env, 0, sizeof(bap_capa_cli_env_t));

                // Keep pointer to set of callback functions
                p_capa_cli_env->p_cb = p_cb;

                // Register as GATT User Client
                status = gatt_user_cli_register(co_max(L2CAP_COC_MTU_MIN, p_cfg->pref_mtu), 0, &bap_capa_cli_gatt_cb,
                                                &p_capa_cli_env->user_lid);

                if (status != GAF_ERR_NO_ERROR)
                {
                    // Free the allocated environment
                    ke_free(p_capa_cli_env);
                    p_capa_cli_env = NULL;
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

uint16_t bap_capa_cli_discover(uint8_t con_lid)
{
    // Check if use of the module can be enabled for the indicated connection
    uint16_t status = bap_capa_cli_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Allocate environment for the connection
        bap_capa_cli_con_t* p_con_info
                = (bap_capa_cli_con_t*)ke_malloc(sizeof(bap_capa_cli_con_t), KE_MEM_ENV);
        // Size of Published Audio Capabilities Service content description structure
        uint16_t size_pacs_info = sizeof(bap_capa_cli_pacs_t)
                                         + (BAP_CAPA_CHAR_TYPE_MAX * sizeof(bap_capa_cli_pacs_char_t));
        // Allocate Published Audio Capabilities Service content description structure
        bap_capa_cli_pacs_t* p_pacs_info = (bap_capa_cli_pacs_t*)ke_malloc(size_pacs_info, KE_MEM_ENV);

        if ((p_con_info != NULL)
                && (p_pacs_info != NULL))
        {
            // Service UUID
            uint16_t svc_uuid = GATT_SVC_PUBLISHED_AUDIO_CAPA;

            // Start the discovery
            status = gatt_cli_discover_svc(con_lid, p_capa_cli_env->user_lid, 0, GATT_DISCOVER_SVC_PRIMARY_BY_UUID,
                                           true, GATT_MIN_HDL, GATT_MAX_HDL, GATT_UUID_16, (uint8_t*)&svc_uuid);

            if (status == GAP_ERR_NO_ERROR)
            {
                // Keep address of Connection information
                p_capa_cli_env->p_con_info[con_lid] = p_con_info;

                // Initialize allocated structures
                memset(p_con_info, 0, sizeof(bap_capa_cli_con_t));
                memset(p_pacs_info, 0, size_pacs_info);

                // Fill the Connection information structure
                p_con_info->con_lid = con_lid;
                p_con_info->p_pacs_info = p_pacs_info;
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

            if (p_pacs_info != NULL)
            {
                ke_free(p_pacs_info);
            }
        }
    }

    return (status);
}

uint16_t bap_capa_cli_restore_bond_data(uint8_t con_lid, bap_capa_cli_pacs_t* p_pacs_info)
{
    // Check if use of the module can be enabled for the indicated connection
    uint16_t status = bap_capa_cli_check_enable(con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (p_pacs_info != NULL)
        {
            // Check provided service content
            status = bap_capa_cli_check_pacs(p_pacs_info);

            if (status == GAF_ERR_NO_ERROR)
            {
                // Allocate an environment for the connection
                bap_capa_cli_con_t* p_con_info
                        = (bap_capa_cli_con_t*)ke_malloc(sizeof(bap_capa_cli_con_t), KE_MEM_ENV);
                // Size of Published Audio Capabilities Service content description structure
                uint16_t size_pacs_info = sizeof(bap_capa_cli_pacs_t)
                         + ((BAP_CAPA_CHAR_TYPE_PAC + p_pacs_info->nb_pacs_sink
                                                    + p_pacs_info->nb_pacs_src) * sizeof(bap_capa_cli_pacs_char_t));
                // Allocate Published Audio Capabilities Service content description structure
                bap_capa_cli_pacs_t* p_pacs_info_loc = (bap_capa_cli_pacs_t*)ke_malloc(size_pacs_info, KE_MEM_ENV);

                if ((p_con_info != NULL)
                        && (p_pacs_info_loc != NULL))
                {
                    // Register for reception of events
                    status = gatt_cli_event_register(con_lid, p_capa_cli_env->user_lid,
                                                     p_pacs_info->svc_info.shdl, p_pacs_info->svc_info.ehdl);

                    if (status == GAP_ERR_NO_ERROR)
                    {
                        // Keep address of Connection information
                        p_capa_cli_env->p_con_info[con_lid] = p_con_info;

                        // Initialize allocated structures
                        memset(p_con_info, 0, sizeof(bap_capa_cli_con_t));
                        memcpy(p_pacs_info_loc, p_pacs_info, size_pacs_info);

                        // Fill the Connection information structure
                        p_con_info->con_lid = con_lid;
                        p_con_info->nb_pacs = p_pacs_info->nb_pacs_sink + p_pacs_info->nb_pacs_src;
                        SETF(p_con_info->status_bf, BAP_CAPA_CLI_CON_STATUS_STATE, BAP_CAPA_CLI_CON_STATE_READY);
                        p_con_info->p_pacs_info = p_pacs_info_loc;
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

                    if (p_pacs_info != NULL)
                    {
                        ke_free(p_pacs_info);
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

uint16_t bap_capa_cli_set_location(uint8_t con_lid, uint8_t direction, uint32_t location_bf)
{
    // Pointer to Connection information structure
    bap_capa_cli_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_capa_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if (direction < GAF_DIRECTION_MAX)
        {
            // Characteristic type
            uint8_t char_type;

            if (direction == GAF_DIRECTION_SINK)
            {
                char_type = BAP_CAPA_CHAR_TYPE_LOC_SINK;
            }
            else
            {
                char_type = BAP_CAPA_CHAR_TYPE_LOC_SRC;
            }

            // Check if indicated characteristic can be used
            if ((p_con_info->char_busy_bf & CO_BIT(char_type)) == 0)
            {
                // Pointer to Published Audio Capabilities Service content description structure
                bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;
                // Handle of attribute to write
                uint16_t hdl = p_pacs_info->char_info[char_type].val_hdl;

                if (hdl != GATT_INVALID_HDL)
                {
                    if (direction == GAF_DIRECTION_SINK)
                    {
                        if (!GETB(p_pacs_info->opt_feat_bf, BAP_CAPA_CLI_FEAT_SINK_LOC_WR))
                        {
                            status = GAF_ERR_PEER_NOT_SUPPORT;
                        }
                    }
                    else
                    {
                        if (!GETB(p_pacs_info->opt_feat_bf, BAP_CAPA_CLI_FEAT_SRC_LOC_WR))
                        {
                            status = GAF_ERR_PEER_NOT_SUPPORT;
                        }
                    }

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Dummy value
                        uint16_t dummy = 0;

                        // Set dummy value
                        #if (GAF_DBG)
                        SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE, BAP_CAPA_CLI_CMD_TYPE_SET_LOCATION);
                        #endif //(GAF_DBG)
                        SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE, char_type);

                        // Inform GATT that an attribute needs to be written
                        status = prf_gatt_write(p_con_info->con_lid, p_capa_cli_env->user_lid, dummy,
                                                GATT_WRITE, hdl, BAP_CAPA_LOCATION_LEN, (uint8_t *)&location_bf);

                        if (status == GAF_ERR_NO_ERROR)
                        {
                            // Use of characteristic value attribute is busy
                            p_con_info->char_busy_bf |= CO_BIT(char_type);
                        }
                    }
                }
                else
                {
                    status = GAF_ERR_PEER_NOT_SUPPORT;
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

#if (GAF_DBG)
uint16_t bap_capa_cli_get(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid)
{
    // Pointer to Connection information structure
    bap_capa_cli_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_capa_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type < BAP_CAPA_CHAR_TYPE_MAX)
                && !((char_type == BAP_CAPA_CHAR_TYPE_PAC)
                        && (pac_lid >= p_con_info->nb_pacs)))
        {
            if (char_type == BAP_CAPA_CHAR_TYPE_PAC)
            {
                char_type += pac_lid;
            }

            // Check if indicated characteristic can be used
            if ((p_con_info->char_busy_bf & CO_BIT(char_type)) == 0)
            {
                // Pointer to Published Audio Capabilities Service content description structure
                bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;
                // Handle of attribute to read
                uint16_t hdl = p_pacs_info->char_info[char_type].val_hdl;

                if (hdl != GATT_INVALID_HDL)
                {
                    // Dummy parameter provided to GATT
                    uint16_t dummy = 0;

                    #if (GAF_DBG)
                    SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE, BAP_CAPA_CLI_CMD_TYPE_GET);
                    #endif //(GAF_DBG)
                    SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE, char_type);

                    // Inform GATT that an attribute needs to be read
                    status = gatt_cli_read(p_con_info->con_lid, p_capa_cli_env->user_lid, dummy, hdl, 0, 0);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Use of characteristic value attribute is busy
                        p_con_info->char_busy_bf |= CO_BIT(char_type);
                    }
                }
                else
                {
                    status = GAF_ERR_PEER_NOT_SUPPORT;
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

uint16_t bap_capa_cli_get_cfg(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid)
{
    // Pointer to Connection information structure
    bap_capa_cli_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_capa_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type < BAP_CAPA_CHAR_TYPE_MAX)
                && !((char_type == BAP_CAPA_CHAR_TYPE_PAC)
                        && (pac_lid >= p_con_info->nb_pacs)))
        {
            if (char_type == BAP_CAPA_CHAR_TYPE_PAC)
            {
                char_type += pac_lid;
            }

            // Check if indicated descriptor can be used
            if ((p_con_info->desc_busy_bf & CO_BIT(char_type)) == 0)
            {
                // Pointer to Published Audio Capabilities Service content description structure
                bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;
                // Handle of attribute to read
                uint16_t hdl = p_pacs_info->char_info[char_type].desc_hdl;

                if (hdl != GATT_INVALID_HDL)
                {
                    // Dummy parameter provided to GATT
                    uint16_t dummy = 0;

                    SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE, BAP_CAPA_CLI_CMD_TYPE_GET_CFG);
                    SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE, char_type);

                    // Inform GATT that an attribute needs to be read
                    status = gatt_cli_read(p_con_info->con_lid, p_capa_cli_env->user_lid, dummy, hdl, 0, 0);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Use of descriptor attribute is busy
                        p_con_info->desc_busy_bf |= CO_BIT(char_type);
                    }
                }
                else
                {
                    status = GAF_ERR_PEER_NOT_SUPPORT;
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

uint16_t bap_capa_cli_set_cfg(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid, uint8_t enable)
{
    // Pointer to Connection information structure
    bap_capa_cli_con_t* p_con_info;
    // Check if command can be handled now
    uint16_t status = bap_capa_cli_check_command(con_lid, &p_con_info);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Check provided parameters
        if ((char_type < BAP_CAPA_CHAR_TYPE_MAX)
                && !((char_type == BAP_CAPA_CHAR_TYPE_PAC)
                        && (pac_lid >= p_con_info->nb_pacs)))
        {
            if (char_type == BAP_CAPA_CHAR_TYPE_PAC)
            {
                char_type += pac_lid;
            }

            // Check if indicated descriptor can be used
            if ((p_con_info->desc_busy_bf & CO_BIT(char_type)) == 0)
            {
                // Pointer to Published Audio Capabilities Service content description structure
                bap_capa_cli_pacs_t* p_pacs_info = p_con_info->p_pacs_info;
                // Handle of attribute to write
                uint16_t hdl = p_pacs_info->char_info[char_type].desc_hdl;

                if (hdl != GATT_INVALID_HDL)
                {
                    // Dummy value
                    uint16_t dummy = 0;
                    // Client configuration
                    uint16_t cli_cfg = co_htobs((enable) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND);

                    // Set dummy value
                    SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CMD_TYPE, BAP_CAPA_CLI_CMD_TYPE_SET_CFG);
                    SETF(dummy, BAP_CAPA_CLI_GATT_DUMMY_CHAR_TYPE, char_type);

                    // Inform GATT that an attribute needs to be written
                    status = prf_gatt_write(p_con_info->con_lid, p_capa_cli_env->user_lid, dummy,
                                            GATT_WRITE, hdl, sizeof(uint16_t), (uint8_t *)&cli_cfg);

                    if (status == GAF_ERR_NO_ERROR)
                    {
                        // Use of descriptor attribute is busy
                        p_con_info->desc_busy_bf |= CO_BIT(char_type);
                    }
                }
                else
                {
                    status = GAF_ERR_PEER_NOT_SUPPORT;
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
#endif //(GAF_BAP_CAPA_CLI)

/// @} BAP_CAPA_CLI
