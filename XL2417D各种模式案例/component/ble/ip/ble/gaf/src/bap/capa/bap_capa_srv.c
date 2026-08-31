/**
 ****************************************************************************************
 *
 * @file bap_capa_srv.c
 *
 * @brief Basic Audio Profile - Capabilities Server
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA_SRV Basic Audio Profile - Capabilities Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_capa_srv.h"           // BAP Capabilities Server Definitions

#if (GAF_BAP_CAPA_SRV)

#include "bap_capa_pacs_int.h"      // Published Audio Capabilities Service Definitions
#include "gaf_int.h"                // Internal Definitions
#include "../codec/bap_codec.h"     // BAP Codec Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Maximum length of Sink/Source PAC characteristic value
#define BAP_CAPA_SRV_PAC_VAL_LEN_MAX    (CO_BUF_BIG_SIZE - GATT_BUFFER_HEADER_LEN - GATT_BUFFER_TAIL_LEN)

/*
 * ENUMERATION
 ****************************************************************************************
 */

/// Index of attributes for Published Audio Capabilities Service
enum bap_capa_srv_pacs_att
{
    /// Published Audio Capabilities Service Declaration
    BAP_CAPA_SRV_ATT_SVC,

    /// Available Audio Contexts Characteristic Declaration
    BAP_CAPA_SRV_ATT_CONTEXT_AVA_CHAR,
    /// Available Audio Contexts Characteristic Value
    BAP_CAPA_SRV_ATT_CONTEXT_AVA_VAL,
    /// Available Audio Contexts Characteristic Client Characteristic Configuration Descriptor
    BAP_CAPA_SRV_ATT_CONTEXT_AVA_CFG,

    /// Supported Audio Contexts Characteristic Declaration
    BAP_CAPA_SRV_ATT_CONTEXT_SUPP_CHAR,
    /// Supported Audio Contexts Characteristic Value
    BAP_CAPA_SRV_ATT_CONTEXT_SUPP_VAL,

    /// Minimum number of attributes in the service
    BAP_CAPA_SRV_ATT_NB_MIN,

    /// Supported Audio Contexts Characteristic Client Characteristic Configuration Descriptor
    BAP_CAPA_SRV_ATT_CONTEXT_SUPP_CFG = BAP_CAPA_SRV_ATT_NB_MIN,

    /// Sink/Source Audio Locations Characteristic Declaration
    BAP_CAPA_SRV_ATT_LOC_CHAR,
    /// Sink/Source Audio Locations Characteristic Value
    BAP_CAPA_SRV_ATT_LOC_VAL,
    /// Sink/Source Audio Locations Characteristic Client Characteristic Configuration Descriptor
    BAP_CAPA_SRV_ATT_LOC_CFG,

    /// Sink/Source PAC Characteristic Declaration
    BAP_CAPA_SRV_ATT_PAC_CHAR,
    /// Sink/Source PAC Characteristic Value
    BAP_CAPA_SRV_ATT_PAC_VAL,
    /// Sink/Source PAC Characteristic Client Characteristic Configuration Descriptor
    BAP_CAPA_SRV_ATT_PAC_CFG,

    /// Maximum number of attributes in the service
    BAP_CAPA_SRV_ATT_MAX_NB,
};

/// Connection status bit field meaning
enum bap_capa_srv_con_status_bf
{
    /// Indicate that a notification is being sent
    BAP_CAPA_SRV_CON_STATUS_SENDING_NTF_POS = 0,
    BAP_CAPA_SRV_CON_STATUS_SENDING_NTF_BIT = CO_BIT(BAP_CAPA_SRV_CON_STATUS_SENDING_NTF_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer Metadata structure for a buffer containing a notified value
typedef struct bap_capa_srv_buf_metadata_ntf
{
    /// Notification policy
    uint8_t ntf_policy;
    /// Characteristic type
    uint8_t char_type;
    /// Handle
    uint16_t hdl;
    /// Connection local index bit field
    uint32_t con_lid_bf;
} bap_capa_srv_buf_metadata_ntf_t;

/// Record information structure
typedef struct bap_capa_srv_record
{
    /// List header
    co_list_hdr_t hdr;
    /// Length of record in PAC characteristic value
    uint16_t val_len;
    /// Record identifier
    uint8_t record_id;
    /// Codec ID
    gaf_codec_id_t codec_id;
    /// Pointer to Codec Capabilities structure (allocated by upper layers)
    union
    {
        void* p_codec_capa;
        /// LC3
        bap_lc3_capa_t* p_lc3_capa;
        /// Vendor Specific Codec
        bap_vendor_codec_capa_t* p_vendor_capa;
    } u;
} bap_capa_srv_record_t;

/// PAC information structure
typedef struct bap_capa_srv_pac
{
    /// List of records (@see bap_capa_srv_record_t for elements)
    co_list_t list_record;
    /// Total length of PAC characteristic value
    uint16_t val_len;
    /// Number of records
    uint8_t nb_records;
} bap_capa_srv_pac_t;

/// Direction information structure
typedef struct bap_capa_srv_dir
{
    /// Supported Audio Locations for the direction
    uint32_t location_bf;
    /// Available Audio Contexts for the direction (one for each connection)
    uint16_t context_bf_ava[BLE_CONNECTION_MAX];
    /// Supported Audio Contexts for the direction
    uint16_t context_bf_supp;
    /// Number of PACs for the direction
    uint8_t nb_pacs;
} bap_capa_srv_dir_t;

/// Published Audio Capabilities Service Server environment structure
typedef struct bap_capa_srv_env
{
    /// Pointer to set of callback functions for communication with upper layers
    const bap_capa_srv_cb_t* p_cb;
    /// Notification queue
    co_list_t queue_ntf;
    /// Start handle
    uint16_t shdl;
    /// Client configuration bit field for Sink/Source PAC characteristic
    /// Each bit corresponds to an instance of the Sink/Source PAC characteristic (Sink placed first)
    uint16_t pac_cli_cfg_bf[BLE_CONNECTION_MAX];
    /// Client configuration bit field
    /// Each bit corresponds to a characteristic in the range [0, BAP_CAPA_CHAR_TYPE_PAC[
    /// Available Audio Contexts and Supported Audio Contexts characteristics
    uint8_t cli_cfg_bf[BLE_CONNECTION_MAX];
    /// GATT User local index
    uint8_t user_lid;
    /// Configuration bit field
    uint8_t cfg_bf;
    /// Status bit field (@see bap_capa_srv_status_bf)
    uint8_t status_bf;
    /// Total number of PAC Groups
    uint8_t nb_pacs;
    /// Pointer to Direction information structure
    bap_capa_srv_dir_t* p_dir_info[GAF_DIRECTION_MAX];
    /// PAC informations (nb_pacs elements)
    bap_capa_srv_pac_t* p_pac_info;
    /// Offset of characteristics in the service (BAP_CAPA_CHAR_TYPE_PAC + nb_pacs elements)
    uint8_t char_offset[__ARRAY_EMPTY];
} bap_capa_srv_env_t;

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

/// Capabilities Server environment
__STATIC bap_capa_srv_env_t* p_capa_srv_env;

/// Published Audio Capabilities Service description
__STATIC const gatt_att16_desc_t bap_capa_srv_att[BAP_CAPA_SRV_ATT_MAX_NB] =
{
    /// Published Audio Capabilities Service Declaration
    [BAP_CAPA_SRV_ATT_SVC] = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0},

    /// Available Audio Contexts Characteristic Declaration
    [BAP_CAPA_SRV_ATT_CONTEXT_AVA_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Available Audio Contexts Characteristic Value
    [BAP_CAPA_SRV_ATT_CONTEXT_AVA_VAL] = {GATT_CHAR_CONTEXT_AVA, PROP(RD) | PROP(N), BAP_CAPA_CONTEXT_LEN},
    /// Available Audio Contexts Characteristic Client Characteristic Configuration Descriptor
    [BAP_CAPA_SRV_ATT_CONTEXT_AVA_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), PRF_CCC_DESC_LEN},

    /// Supported Audio Contexts Characteristic Declaration
    [BAP_CAPA_SRV_ATT_CONTEXT_SUPP_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Supported Audio Contexts Characteristic Value
    [BAP_CAPA_SRV_ATT_CONTEXT_SUPP_VAL] = {GATT_CHAR_CONTEXT_SUPP, PROP(RD), BAP_CAPA_CONTEXT_LEN},
    /// Supported Audio Contexts Characteristic Client Characteristic Configuration Descriptor
    [BAP_CAPA_SRV_ATT_CONTEXT_SUPP_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), PRF_CCC_DESC_LEN},

    /// Sink/Source Audio Locations Characteristic Declaration
    [BAP_CAPA_SRV_ATT_LOC_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Sink/Source Audio Locations Characteristic Value
    [BAP_CAPA_SRV_ATT_LOC_VAL] = {0, PROP(RD), OPT(NO_OFFSET) | BAP_CAPA_LOCATION_LEN},
    /// Sink/Source Audio Locations Characteristic Client Characteristic Configuration Descriptor
    [BAP_CAPA_SRV_ATT_LOC_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), PRF_CCC_DESC_LEN},

    /// Sink/Source PAC Characteristic Declaration
    [BAP_CAPA_SRV_ATT_PAC_CHAR] = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    /// Sink/Source PAC Characteristic Value
    [BAP_CAPA_SRV_ATT_PAC_VAL] = {0, PROP(RD), 0},
    /// Sink/Source PAC Characteristic Client Characteristic Configuration Descriptor
    [BAP_CAPA_SRV_ATT_PAC_CFG] = {GATT_DESC_CLIENT_CHAR_CFG, PROP(RD) | PROP(WR), PRF_CCC_DESC_LEN},
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Find a Record knowing its Record ID
 *
 * @param[in] record_id     Record ID
 * @param[out] p_pac_lid    Pointer at which local index of PAC Group the found record belongs to will be returned
 *
 * @return Pointer to found Record information structure
 ****************************************************************************************
 */
__STATIC bap_capa_srv_record_t* bap_capa_srv_find_record(uint8_t record_id, uint8_t* p_pac_lid)
{
    // Pointer to found Record information structure
    bap_capa_srv_record_t* p_record_info = NULL;

    for ((*p_pac_lid) = 0; (*p_pac_lid) < p_capa_srv_env->nb_pacs; (*p_pac_lid)++)
    {
        // Pointer to PAC information structure
        bap_capa_srv_pac_t* p_pac_info = &p_capa_srv_env->p_pac_info[(*p_pac_lid)];
        // Pointer to Record information structure
        bap_capa_srv_record_t* p_record_info_loop = (bap_capa_srv_record_t*)co_list_pick(&p_pac_info->list_record);

        while (p_record_info_loop != NULL)
        {
            if (p_record_info_loop->record_id == record_id)
            {
                p_record_info = p_record_info_loop;
                break;
            }

            // Get next Record information structure
            p_record_info_loop = (bap_capa_srv_record_t*)p_record_info_loop->hdr.next;
        }

        if (p_record_info != NULL)
        {
            break;
        }
    }

    return (p_record_info);
}

/**
 ****************************************************************************************
 * @brief Add Published Audio Capabilities Service in the database
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_pacs_add(void)
{
    // Status
    uint16_t status;
    // Number of attributes in the service
    uint8_t nb_atts = BAP_CAPA_SRV_ATT_NB_MIN;
    // List of attribute information
    gatt_att16_desc_t* p_pacs_att;
    // Direction
    uint8_t direction;

    // Compute number of attributes to add in the service
    if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_SUPP_CONTEXT_NTF))
    {
        // A Client Characteristic Configuration descriptor is needed
        nb_atts += 1;
    }

    for (direction = 0; direction < GAF_DIRECTION_MAX; direction++)
    {
        // Pointer to Direction information structure
        bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

        if (p_dir_info != NULL)
        {
            nb_atts += PRF_CHAR_NB_ATT_MIN;
            nb_atts += (PRF_CHAR_NB_ATT_MIN * p_dir_info->nb_pacs);

            if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_LOC_NTF))
            {
                // A Client Characteristic Configuration descriptor is needed
                nb_atts += 1;
            }

            if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_PAC_NTF))
            {
                // A Client Characteristic Configuration descriptor is needed for each instance
                nb_atts += p_dir_info->nb_pacs;
            }
        }
    }

    // Allocate a structure in which attribute information will be set
    p_pacs_att = (gatt_att16_desc_t*)ke_malloc(nb_atts * sizeof(gatt_att16_desc_t), KE_MEM_KE_MSG);

    if (p_pacs_att != NULL)
    {
        // PAC local index
        uint8_t pac_lid = 0;

        // Attribute counter
        uint8_t att_cnt = BAP_CAPA_SRV_ATT_NB_MIN;

        // Copy information about service declaration attribute
        memcpy(&p_pacs_att[BAP_CAPA_SRV_ATT_SVC], &bap_capa_srv_att[BAP_CAPA_SRV_ATT_SVC],
               BAP_CAPA_SRV_ATT_NB_MIN * sizeof(gatt_att16_desc_t));

        // Keep offset of characteristic value attribute
        p_capa_srv_env->char_offset[BAP_CAPA_CHAR_TYPE_CONTEXT_AVA] = BAP_CAPA_SRV_ATT_CONTEXT_AVA_VAL;
        p_capa_srv_env->char_offset[BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP] = BAP_CAPA_SRV_ATT_CONTEXT_SUPP_VAL;

        if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_SUPP_CONTEXT_NTF))
        {
            memcpy(&p_pacs_att[att_cnt],
                   &bap_capa_srv_att[BAP_CAPA_SRV_ATT_CONTEXT_SUPP_CFG], sizeof(gatt_att16_desc_t));
            p_pacs_att[att_cnt - 1].info |= PROP(N);
            att_cnt++;
        }

        for (direction = 0; direction < GAF_DIRECTION_MAX; direction++)
        {
            // Pointer to Direction information structure
            bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

            if (p_dir_info != NULL)
            {
                // PAC index
                uint8_t pac_idx;

                // Copy information about Audio Locations characteristic
                memcpy(&p_pacs_att[att_cnt], &bap_capa_srv_att[BAP_CAPA_SRV_ATT_LOC_CHAR],
                       PRF_CHAR_NB_ATT_MIN * sizeof(gatt_att16_desc_t));

                // Set UUID for the characteristic value attribute
                p_pacs_att[att_cnt + 1].uuid16 = (direction == GAF_DIRECTION_SRC)
                                                ? GATT_CHAR_LOC_SRC : GATT_CHAR_LOC_SINK;

                // Keep offset from service start handle
                if (direction == GAF_DIRECTION_SRC)
                {
                    p_capa_srv_env->char_offset[BAP_CAPA_CHAR_TYPE_LOC_SRC] = att_cnt + 1;
                }
                else
                {
                    p_capa_srv_env->char_offset[BAP_CAPA_CHAR_TYPE_LOC_SINK] = att_cnt + 1;
                }

                if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_LOC_WR))
                {
                    p_pacs_att[att_cnt + 1].info |= PROP(WR);
                }

                // Update number of attributes
                att_cnt += PRF_CHAR_NB_ATT_MIN;

                if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_LOC_NTF))
                {
                    // A Client Characteristic Configuration descriptor is needed
                    memcpy(&p_pacs_att[att_cnt], &bap_capa_srv_att[BAP_CAPA_SRV_ATT_LOC_CFG],
                           sizeof(gatt_att16_desc_t));
                    p_pacs_att[att_cnt - 1].info |= PROP(N);
                    att_cnt += 1;
                }

                for (pac_idx = 0; pac_idx < p_dir_info->nb_pacs; pac_idx++)
                {
                    // Copy information about PAC characteristic
                    memcpy(&p_pacs_att[att_cnt], &bap_capa_srv_att[BAP_CAPA_SRV_ATT_PAC_CHAR],
                           PRF_CHAR_NB_ATT_MIN * sizeof(gatt_att16_desc_t));

                    // Set UUID for the characteristic
                    p_pacs_att[att_cnt + 1].uuid16 = (direction == GAF_DIRECTION_SRC)
                                                ? GATT_CHAR_PAC_SRC : GATT_CHAR_PAC_SINK;

                    // Keep offset from service start handle
                    p_capa_srv_env->char_offset[BAP_CAPA_CHAR_TYPE_PAC + pac_lid] = att_cnt + 1;
                    // Update number of attributes
                    att_cnt += PRF_CHAR_NB_ATT_MIN;

                    if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_PAC_NTF))
                    {
                        // A Client Characteristic Configuration descriptor is needed
                        memcpy(&p_pacs_att[att_cnt], &bap_capa_srv_att[BAP_CAPA_SRV_ATT_PAC_CFG],
                               sizeof(gatt_att16_desc_t));
                        p_pacs_att[att_cnt - 1].info |= PROP(N);
                        att_cnt += 1;
                    }

                    pac_lid++;
                }
            }
        }

        // Add the service in the database
        status = gatt_db_svc16_add(p_capa_srv_env->user_lid, SVC_SEC_LVL(NO_AUTH), GATT_SVC_PUBLISHED_AUDIO_CAPA,
                                   nb_atts, NULL, p_pacs_att, nb_atts, &p_capa_srv_env->shdl);

        // Release the allocated structure
        ke_free(p_pacs_att);
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Prepare buffer containing value for a Client Characteristic Configuration descriptor
 *
 * @param[in] pp_buf            Pointer to address at which pointer to allocated buffer
 * must be returned
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_prepare_buf_cfg(co_buf_t** pp_buf, uint8_t con_lid, uint8_t char_type)
{
    // Status
    uint16_t status = co_buf_alloc(pp_buf, GATT_BUFFER_HEADER_LEN, PRF_CCC_DESC_LEN, GATT_BUFFER_TAIL_LEN);

    if (status == CO_ERROR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Value
        uint16_t value;

        if (char_type >= BAP_CAPA_CHAR_TYPE_PAC)
        {
            // PAC local index
            uint8_t pac_lid = char_type - BAP_CAPA_CHAR_TYPE_PAC;

            value = ((p_capa_srv_env->pac_cli_cfg_bf[con_lid] & CO_BIT(pac_lid)) != 0)
                                                                        ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
        }
        else
        {
            value = ((p_capa_srv_env->cli_cfg_bf[con_lid] & CO_BIT(char_type)) != 0)
                                                                        ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
        }

        // Fill the buffer
        co_write16p(p_data, co_htobs(value));
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of either Sink Audio Locations or
 * Source Audio Locations characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 * @param[in] direction     Direction (@see enum gaf_direction)
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_prepare_buf_loc(co_buf_t** pp_buf, uint8_t direction)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, BAP_CAPA_LOCATION_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Pointer to Direction information structure
        bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

        // Fill the buffer
        co_write32p(p_data, co_htobl(p_dir_info->location_bf));
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Supported Audio Contexts
 * characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_prepare_buf_context_bf_supp(co_buf_t** pp_buf)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, BAP_CAPA_CONTEXT_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Direction
        uint8_t direction;

        for (direction = 0; direction < GAF_DIRECTION_MAX; direction++)
        {
            // Supported Audio Contexts for the direction
            uint16_t context_bf_supp;
            // Pointer to Direction information structure
            bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

            if (p_dir_info != NULL)
            {
                context_bf_supp = p_dir_info->context_bf_supp;
            }
            else
            {
                context_bf_supp = 0;
            }

            // Fill the buffer
            co_write16p(p_data, co_htobs(context_bf_supp));
            p_data += BAP_CAPA_CONTEXT_DIR_LEN;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of Available Audio Contexts
 * characteristic
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_prepare_buf_context_bf_ava(co_buf_t** pp_buf, uint8_t con_lid)
{
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, BAP_CAPA_CONTEXT_LEN);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Direction
        uint8_t direction;

        for (direction = 0; direction < GAF_DIRECTION_MAX; direction++)
        {
            // Available Audio Contexts for the direction
            uint16_t context_bf_ava;
            // Pointer to Direction information structure
            bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

            if (p_dir_info != NULL)
            {
                context_bf_ava = p_dir_info->context_bf_ava[con_lid];
            }
            else
            {
                context_bf_ava = 0;
            }

            // Fill the buffer
            co_write16p(p_data, co_htobs(context_bf_ava));
            p_data += BAP_CAPA_CONTEXT_DIR_LEN;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Allocate and prepare a buffer containing value of either a Sink PAC or a Source
 * PAC characteristic instance
 *
 * @param[out] pp_buf       Pointer at which address of allocated buffer must be returned
 * @param[in] pac_lid       PAC local index
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_prepare_buf_pac(co_buf_t** pp_buf, uint8_t pac_lid)
{
    // Pointer to PAC information structure
    bap_capa_srv_pac_t* p_pac_info = &p_capa_srv_env->p_pac_info[pac_lid];
    // Status
    uint16_t status = prf_buf_alloc(pp_buf, p_pac_info->val_len);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Pointer to buffer data part
        uint8_t* p_data = co_buf_data(*pp_buf);
        // Pointer to Record structure
        bap_capa_srv_record_t* p_record_info = (bap_capa_srv_record_t*)co_list_pick(&p_pac_info->list_record);

        // Write number of PAC records
        *(p_data + BAP_CAPA_PAC_NB_RECORDS_POS) = p_pac_info->nb_records;
        p_data++;

        while (p_record_info != NULL)
        {
            // Length
            uint8_t length;

            // Codec ID
            memcpy(p_data, &p_record_info->codec_id, GAF_CODEC_ID_LEN);
            p_data += GAF_CODEC_ID_LEN;

            // Pack Codec Capabilities
            length = bap_codec_pack_capa(&p_record_info->codec_id, p_data + BAP_CAPA_PAC_CODEC_CAPA_POS,
                                         p_record_info->u.p_codec_capa);
            *(p_data + BAP_CAPA_PAC_CODEC_CAPA_LEN_POS) = length;
            p_data += (BAP_CAPA_PAC_CODEC_CAPA_POS + length);

            // Pack Metadata
            length = bap_codec_pack_capa_metadata(&p_record_info->codec_id, p_data + BAP_CAPA_PAC_METADATA_POS,
                                                  p_record_info->u.p_codec_capa);
            *(p_data + BAP_CAPA_PAC_METADATA_LEN_POS) = length;
            p_data += (BAP_CAPA_PAC_METADATA_POS + length);

            // Get next record
            p_record_info = (bap_capa_srv_record_t*)p_record_info->hdr.next;
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Get bit field indicating Client device to which notification can be sent for
 * a given characteristic
 *
 * @param[in] char_type     Characteristic type
 *
 * @return Connection local index bit field
 ****************************************************************************************
 */
__STATIC uint32_t bap_capa_srv_get_con_lid_bf(uint8_t char_type, uint8_t ntf_policy, uint32_t con_lid_bf)
{
    // Connection local index bit field
    uint32_t conlid_bf = 0;
    // Connection local index
    uint8_t con_lid;

    for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
    {
        // Check that connection is well established
        if (gapc_get_conhdl(con_lid) == GAP_INVALID_CONHDL)
        {
            continue;
        }

        if (ntf_policy == PRF_EVT_POLICY_LIST)
        {
            // Check if sending of notification is required for this direction
            if ((con_lid_bf & CO_BIT(con_lid)) != CO_BIT(con_lid))
            {
                continue;
            }
        }

        // Check that sending of notification is enabled for the characteristic
        if (char_type < BAP_CAPA_CHAR_TYPE_PAC)
        {
            if (p_capa_srv_env->cli_cfg_bf[con_lid] & CO_BIT(char_type))
            {
                conlid_bf |= CO_BIT(con_lid);
            }
        }
        else
        {
            if (p_capa_srv_env->pac_cli_cfg_bf[con_lid] & CO_BIT(char_type - BAP_CAPA_CHAR_TYPE_PAC))
            {
                conlid_bf |= CO_BIT(con_lid);
            }
        }
    }

    return (conlid_bf);
}

/**
 ****************************************************************************************
 * @brief Check content of notification queue
 *
 * @param[in] sent              Indicate if function is called after indication that a
 * notification has been sent
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_check_ntf_queue(bool sent)
{
    if (sent)
    {
        // Clear the bit indicating that a notification is being sent
        SETB(p_capa_srv_env->status_bf, BAP_CAPA_SRV_CON_STATUS_SENDING_NTF, 0);
    }

    // Check if a notification must and be can be sent
    while (!GETB(p_capa_srv_env->status_bf, BAP_CAPA_SRV_CON_STATUS_SENDING_NTF)
                && co_list_pick(&p_capa_srv_env->queue_ntf))
    {
        // Extract the first buffer from the list
        co_buf_t* p_buf = (co_buf_t*)co_list_pop_front(&p_capa_srv_env->queue_ntf);
        // Pointer to Buffer Metadata structure
        bap_capa_srv_buf_metadata_ntf_t* p_metadata = (bap_capa_srv_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
        // Connection local index bit field
        uint32_t conlid_bf = bap_capa_srv_get_con_lid_bf(p_metadata->char_type, p_metadata->ntf_policy,
                                                        p_metadata->con_lid_bf);

        // Check if notification must be sent to at least one client device
        if (conlid_bf != 0)
        {
            // Send the notification
            if (gatt_srv_event_mtp_send(conlid_bf, p_capa_srv_env->user_lid, 0,
                                        GATT_NOTIFY, p_metadata->hdl, p_buf, true) == GAP_ERR_NO_ERROR)
            {
                // Set the bit indicating that a notification is being sent
                SETB(p_capa_srv_env->status_bf, BAP_CAPA_SRV_CON_STATUS_SENDING_NTF, 1);
            }
        }

        // Release the buffer
        co_buf_release(p_buf);
    }
}

/**
 ****************************************************************************************
 * @brief Insert a buffer at end of notification queue
 *
 * @param[in] p_buf                 Pointer to Buffer
 * @param[in] char_type             Characteristic type
 * @param[in] ntf_policy            Notification policy
 * @param[in] con_lid_bf            Connection local index bit field
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_queue_ntf(co_buf_t* p_buf, uint8_t char_type, uint8_t ntf_policy, uint32_t con_lid_bf)
{
    // Pointer to Metadata part of the buffer
    bap_capa_srv_buf_metadata_ntf_t* p_metadata = (bap_capa_srv_buf_metadata_ntf_t*)co_buf_metadata(p_buf);
    //
    // Fill the metadata structure
    p_metadata->ntf_policy = ntf_policy;
    p_metadata->hdl = p_capa_srv_env->shdl + p_capa_srv_env->char_offset[char_type];
    p_metadata->con_lid_bf = con_lid_bf;
    p_metadata->char_type = char_type;

    // Insert the buffer in the notification queue
    co_list_push_back(&p_capa_srv_env->queue_ntf, &p_buf->hdr);

    // Check if notification can be sent
    bap_capa_srv_check_ntf_queue(false);
}

/**
 ****************************************************************************************
 * @brief Send notification for a characteristic which is not the Available Audio Contexts characteristic
 *
 * @param[in] char_type     Characteristic type
 * @param[in] p_conlid_bf   Pointer to Connection local index bit field
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_send_ntf(uint8_t char_type)
{
    // Pointer to Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status;

    // Prepare the buffer
    switch (char_type)
    {
        case (BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP):
        {
            status = bap_capa_srv_prepare_buf_context_bf_supp(&p_buf);
        } break;

        case (BAP_CAPA_CHAR_TYPE_LOC_SINK):
        {
            status = bap_capa_srv_prepare_buf_loc(&p_buf, GAF_DIRECTION_SINK);
        } break;

        case (BAP_CAPA_CHAR_TYPE_LOC_SRC):
        {
            status = bap_capa_srv_prepare_buf_loc(&p_buf, GAF_DIRECTION_SRC);
        } break;

        default:
        {
            status = bap_capa_srv_prepare_buf_pac(&p_buf, char_type - BAP_CAPA_CHAR_TYPE_PAC);
        } break;
    }

    if (status == GAF_ERR_NO_ERROR)
    {
        // Insert the buffer in the notification queue
        bap_capa_srv_queue_ntf(p_buf, char_type, PRF_EVT_POLICY_ALL, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Send notification for the Available Audio Contexts characteristic
 *
 * @param[in] char_type     Characteristic type
 * @param[in] con_lid       Connection local index for which value of Available Audio Contexts characteristic has been
 *                          updated
 * @param[in] con_lid_bf    Connection local index bit field
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_send_ntf_context_bf_ava(uint8_t char_type, uint8_t con_lid, uint32_t con_lid_bf)
{
    // Pointer to Buffer
    co_buf_t* p_buf;
    // Status
    uint16_t status = bap_capa_srv_prepare_buf_context_bf_ava(&p_buf, con_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Insert the buffer in the notification queue
        bap_capa_srv_queue_ntf(p_buf, BAP_CAPA_CHAR_TYPE_CONTEXT_AVA, PRF_EVT_POLICY_LIST, con_lid_bf);
    }
}

/**
 ****************************************************************************************
 * @brief Check if an event must be sent to a peer client device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] evt_bf            Event configuration bit field
 * @param[in] pac_evt_bf        Event configuration bit field for Sink/Source PAC characteristic
 ****************************************************************************************
 */
__STATIC void bap_capa_srv_check_evt(uint8_t con_lid, uint8_t evt_bf, uint16_t pac_evt_bf)
{
    // Characteristic type
    uint8_t char_type;
    // PAC local index
    uint8_t pac_lid;

    if (evt_bf & CO_BIT(BAP_CAPA_CHAR_TYPE_CONTEXT_AVA))
    {
        // Send notification for the Available Audio Context characteristic
        bap_capa_srv_send_ntf_context_bf_ava(BAP_CAPA_CHAR_TYPE_CONTEXT_AVA, con_lid, CO_BIT(con_lid));
    }

    for (char_type = BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP; char_type < BAP_CAPA_CHAR_TYPE_PAC; char_type++)
    {
        if (evt_bf & CO_BIT(char_type))
        {
            // Check that characteristic is supported
            if (p_capa_srv_env->char_offset[char_type] != GATT_INVALID_HDL)
            {
                // Send notification for the characteristic
                bap_capa_srv_send_ntf(char_type);
            }
        }
    }

    for (pac_lid = 0; pac_lid < p_capa_srv_env->nb_pacs; pac_lid++)
    {
        if (pac_evt_bf & CO_BIT(pac_lid))
        {
            char_type = BAP_CAPA_CHAR_TYPE_PAC + pac_lid;

            // Check that characteristic is supported
            if (p_capa_srv_env->char_offset[char_type] != GATT_INVALID_HDL)
            {
                // Send notification for the characteristic
                bap_capa_srv_send_ntf(char_type);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Handle write of Client Characteristic Configuration descriptor
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_buf             Pointer to buffer containing the received PDU
 * @param[in] char_type         Characteristic type
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_cli_cfg_written(uint8_t con_lid, co_buf_t* p_buf, uint8_t char_type)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check written length
    if (p_buf->data_len == PRF_CCC_DESC_LEN)
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract the written configuration
        uint16_t cli_cfg_val = co_btohs(co_read16p(p_data));
        // Keep current client configuration
        uint8_t cur_cli_cfg_bf = p_capa_srv_env->cli_cfg_bf[con_lid];
        uint8_t cur_pac_cli_cfg_bf = p_capa_srv_env->pac_cli_cfg_bf[con_lid];

        if (cli_cfg_val == PRF_CLI_STOP_NTFIND)
        {
            // Disable sending of events for this connection
            if (char_type < BAP_CAPA_CHAR_TYPE_PAC)
            {
                p_capa_srv_env->cli_cfg_bf[con_lid] &= ~CO_BIT(char_type);
            }
            else
            {
                p_capa_srv_env->pac_cli_cfg_bf[con_lid] &= ~CO_BIT(char_type - BAP_CAPA_CHAR_TYPE_PAC);
            }
        }
        else if (cli_cfg_val == PRF_CLI_START_NTF)
        {
            // Enable sending of event for this connection
            if (char_type < BAP_CAPA_CHAR_TYPE_PAC)
            {
                p_capa_srv_env->cli_cfg_bf[con_lid] |= CO_BIT(char_type);
            }
            else
            {
                p_capa_srv_env->pac_cli_cfg_bf[con_lid] |= CO_BIT(char_type - BAP_CAPA_CHAR_TYPE_PAC);
            }
        }
        else
        {
            status = ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if (status == GAF_ERR_NO_ERROR)
        {
            // Check if client configuration has been updated
            if ((cur_cli_cfg_bf != p_capa_srv_env->cli_cfg_bf[con_lid])
                    || (cur_pac_cli_cfg_bf != p_capa_srv_env->pac_cli_cfg_bf[con_lid]))
            {
                // Pointer to set of callback for communication with upper layer
                const bap_capa_srv_cb_t* p_cb = p_capa_srv_env->p_cb;

                // Inform upper layers about the new client configuration
                p_cb->cb_bond_data(con_lid, p_capa_srv_env->cli_cfg_bf[con_lid],
                                   p_capa_srv_env->pac_cli_cfg_bf[con_lid]);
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
 * @brief Handle write of Sink/Source Audio Locations characteristic
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_buf             Pointer to buffer containing the received PDU
 * @param[in] direction         Direction (@see enum gaf_direction)
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_capa_srv_location_written(uint8_t con_lid, co_buf_t* p_buf, uint8_t direction)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check written length
    if (p_buf->data_len == BAP_CAPA_LOCATION_LEN)
    {
        // Get pointer to data
        uint8_t *p_data = co_buf_data(p_buf);
        // Extract the written value
        uint32_t location_bf = co_btohl(co_read32p(p_data));
        // Pointer to Direction information structure
        bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

        // Check if value has been updated
        if (location_bf != p_dir_info->location_bf)
        {
            // Pointer to set of callback for communication with upper layer
            const bap_capa_srv_cb_t* p_cb = p_capa_srv_env->p_cb;
            // Characteristic type
            uint8_t char_type = (direction == GAF_DIRECTION_SINK) ? BAP_CAPA_CHAR_TYPE_LOC_SINK
                                                                  : BAP_CAPA_CHAR_TYPE_LOC_SRC;

            // Keep the written location bit field
            p_dir_info->location_bf = location_bf;

            // Inform upper layers about the written value
            p_cb->cb_location(con_lid, direction, location_bf);

            // Inform clients about the new characteristic value
            bap_capa_srv_send_ntf(char_type);
        }
    }
    else
    {
        status = ATT_ERR_INVALID_ATTRIBUTE_VAL_LEN;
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
__STATIC void bap_capa_srv_gatt_cb_event_sent(uint8_t con_lid, uint8_t user_lid,
                                          uint16_t dummy, uint16_t status)
{
    // Check notification queue
    bap_capa_srv_check_ntf_queue(true);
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
__STATIC void bap_capa_srv_gatt_cb_att_read_get(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                                uint16_t hdl, uint16_t offset, uint16_t max_length)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Buffer
    co_buf_t* p_buf = NULL;
    // Attribute offset in the service
    uint16_t att_offset = hdl - p_capa_srv_env->shdl;
    // Characteristic type
    uint8_t char_type;

    for (char_type = 0; char_type < (BAP_CAPA_CHAR_TYPE_PAC + p_capa_srv_env->nb_pacs); char_type++)
    {
        if (p_capa_srv_env->char_offset[char_type] == 0)
        {
            continue;
        }

        if (att_offset == p_capa_srv_env->char_offset[char_type] + 1)
        {
            // A Client Characteristic Configuration descriptor is being read
            status = bap_capa_srv_prepare_buf_cfg(&p_buf, con_lid, char_type);
            break;
        }
        else if (att_offset == p_capa_srv_env->char_offset[char_type])
        {
            switch (char_type)
            {
                case (BAP_CAPA_CHAR_TYPE_CONTEXT_AVA):
                {
                    // Available Audio Contexts characteristic is being read
                    status = bap_capa_srv_prepare_buf_context_bf_ava(&p_buf, con_lid);
                } break;

                case (BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP):
                {
                    // Supported Audio Contexts characteristic is being read
                    status = bap_capa_srv_prepare_buf_context_bf_supp(&p_buf);
                } break;

                case (BAP_CAPA_CHAR_TYPE_LOC_SINK):
                {
                    // Sink Audio Locations characteristic is being read
                    status = bap_capa_srv_prepare_buf_loc(&p_buf, GAF_DIRECTION_SINK);
                } break;

                case (BAP_CAPA_CHAR_TYPE_LOC_SRC):
                {
                    // Source Audio Locations characteristic is being read
                    status = bap_capa_srv_prepare_buf_loc(&p_buf, GAF_DIRECTION_SRC);
                } break;

                default:
                {
                    // Sink/Source PAC characteristic is being read
                    status = bap_capa_srv_prepare_buf_pac(&p_buf, char_type - BAP_CAPA_CHAR_TYPE_PAC);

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
                } break;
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
__STATIC void bap_capa_srv_gatt_cb_att_val_set(uint8_t con_lid, uint8_t user_lid, uint16_t token,
                                               uint16_t hdl, uint16_t offset, co_buf_t* p_buf)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Attribute offset in the service
    uint16_t att_offset = hdl - p_capa_srv_env->shdl;
    // Characteristic type
    uint8_t char_type;

    for (char_type = 0; char_type < (BAP_CAPA_CHAR_TYPE_PAC + p_capa_srv_env->nb_pacs); char_type++)
    {
        if (p_capa_srv_env->char_offset[char_type] == 0)
        {
            continue;
        }

        if (att_offset == p_capa_srv_env->char_offset[char_type] + 1)
        {
            // A Client Characteristic Configuration descriptor has been written
            status = bap_capa_srv_cli_cfg_written(con_lid, p_buf, char_type);
            break;
        }
        else if (att_offset == p_capa_srv_env->char_offset[char_type])
        {
            // Direction
            uint8_t direction = (char_type == BAP_CAPA_CHAR_TYPE_LOC_SINK) ? GAF_DIRECTION_SINK : GAF_DIRECTION_SRC;

            // Sink/Source Audio Location characteristic has been written
            status = bap_capa_srv_location_written(con_lid, p_buf, direction);
            break;
        }
    }

    // Inform GATT about handling
    gatt_srv_att_val_set_cfm(con_lid, user_lid, token, status);
}

/// Set of callback functions for communication with GATT as a GATT User Server
__STATIC const gatt_srv_cb_t bap_capa_srv_gatt_cb = {
    .cb_event_sent = bap_capa_srv_gatt_cb_event_sent,
    .cb_att_read_get = bap_capa_srv_gatt_cb_att_read_get,
    .cb_att_event_get = NULL,
    .cb_att_info_get = NULL,
    .cb_att_val_set = bap_capa_srv_gatt_cb_att_val_set,
};

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void bap_capa_srv_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        if (p_capa_srv_env != NULL)
        {
            // PAC local index
            uint8_t pac_lid;
            // Direction
            uint8_t direction;

            for (pac_lid = 0; pac_lid < p_capa_srv_env->nb_pacs; pac_lid++)
            {
                // Pointer to PAC information structure
                bap_capa_srv_pac_t* p_pac_info = &p_capa_srv_env->p_pac_info[pac_lid];

                if (p_pac_info->nb_records)
                {
                    // Pointer to Record structure
                    bap_capa_srv_record_t* p_record_info
                            = (bap_capa_srv_record_t*)co_list_pop_front(&p_pac_info->list_record);

                    while (p_record_info)
                    {
                        #if (GAF_API_MSG)
                        if (bap_msg_task_id != KE_TASK_INVALID)
                        {
                            // Free the current Codec Capabilities structure
                            ke_free(p_record_info->u.p_codec_capa);
                        }
                        #endif //(GAF_API_MSG)

                        // Free the Record information structure
                        ke_free(p_record_info);

                        // Get next Record structure
                        p_record_info = (bap_capa_srv_record_t*)co_list_pop_front(&p_pac_info->list_record);
                    }
                }
            }

            for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
            {
                if (p_capa_srv_env->p_dir_info[direction] != NULL)
                {
                    // Free the Direction information structure
                    ke_free(p_capa_srv_env->p_dir_info[direction]);
                }
            }

            // Free the PAC information structures
            ke_free(p_capa_srv_env->p_pac_info);

            // Free the environment
            ke_free(p_capa_srv_env);
        }
    }

    // Reset pointer to environment
    p_capa_srv_env = NULL;
}

void bap_capa_srv_disconnect(uint8_t con_lid)
{
    if (p_capa_srv_env != NULL)
    {
        // Direction
        uint8_t direction;

        p_capa_srv_env->cli_cfg_bf[con_lid] = 0;
        p_capa_srv_env->pac_cli_cfg_bf[con_lid] = 0;

        for (direction = 0; direction < GAF_DIRECTION_MAX; direction++)
        {
            // Pointer to Direction information structure
            bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

            if (p_dir_info != NULL)
            {
                p_dir_info->context_bf_ava[con_lid] = p_dir_info->context_bf_supp;
            }
        }
    }
}

uint16_t bap_capa_srv_configure(const bap_capa_srv_cb_t* p_cb, bap_capa_srv_cfg_t* p_cfg)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Total number of PAC groups
    uint8_t nb_pacs;

    do
    {
        // Check provided parameters
        if ((p_cb == NULL)
                || (p_cb->cb_bond_data == NULL)
                || (p_cfg == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        nb_pacs = p_cfg->nb_pacs_src + p_cfg->nb_pacs_sink;

        if ((nb_pacs == 0)
                || (nb_pacs > BAP_CAPA_SRV_PAC_NB_MAX))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        if (GETB(p_cfg->cfg_bf, BAP_CAPA_SRV_CFG_LOC_WR))
        {
            if (p_cb->cb_location == NULL)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }

        if (p_capa_srv_env != NULL)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
        }
    } while (0);

    if (status == GAF_ERR_NO_ERROR)
    {
        do
        {
            // Environment size
            uint16_t env_size = sizeof(bap_capa_srv_env_t) + (nb_pacs + BAP_CAPA_CHAR_TYPE_PAC);
            // Pointer to PAC information structure
            bap_capa_srv_pac_t* p_pac_info;
            // PAC local index
            uint8_t pac_lid;
            // Connection local index
            uint8_t con_lid;

            // Allocate environment
            p_capa_srv_env = (bap_capa_srv_env_t*)ke_malloc(env_size, KE_MEM_ENV);

            if (p_capa_srv_env == NULL)
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
                break;
            }

            // Initialize environment content
            memset(p_capa_srv_env, 0, env_size);

            // Keep provided information
            p_capa_srv_env->p_cb = p_cb;
            p_capa_srv_env->cfg_bf = p_cfg->cfg_bf;
            p_capa_srv_env->nb_pacs = nb_pacs;
            p_capa_srv_env->shdl = p_cfg->shdl;

            // Set information for each supported direction
            if (p_cfg->nb_pacs_sink != 0)
            {
                // Pointer to Direction information structure
                bap_capa_srv_dir_t* p_dir_info_sink
                                    = (bap_capa_srv_dir_t*)ke_malloc(sizeof(bap_capa_srv_dir_t), KE_MEM_ENV);

                if (p_dir_info_sink == NULL)
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }

                p_capa_srv_env->p_dir_info[GAF_DIRECTION_SINK] = p_dir_info_sink;
                p_dir_info_sink->nb_pacs = p_cfg->nb_pacs_sink;
                p_dir_info_sink->location_bf = p_cfg->location_bf_sink;
                p_dir_info_sink->context_bf_supp = p_cfg->supp_context_bf_sink;

                for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
                {
                    p_dir_info_sink->context_bf_ava[con_lid] = p_cfg->supp_context_bf_sink;
                }
            }

            // Set information for Source direction
            if (p_cfg->nb_pacs_src != 0)
            {
                // Pointer to Direction information structure
                bap_capa_srv_dir_t* p_dir_info_src
                                    = (bap_capa_srv_dir_t*)ke_malloc(sizeof(bap_capa_srv_dir_t), KE_MEM_ENV);

                if (p_dir_info_src == NULL)
                {
                    status = GAF_ERR_INSUFFICIENT_RESOURCES;
                    break;
                }

                p_capa_srv_env->p_dir_info[GAF_DIRECTION_SRC] = p_dir_info_src;
                p_dir_info_src->nb_pacs = p_cfg->nb_pacs_src;
                p_dir_info_src->location_bf = p_cfg->location_bf_src;
                p_dir_info_src->context_bf_supp = p_cfg->supp_context_bf_src;

                for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
                {
                    p_dir_info_src->context_bf_ava[con_lid] = p_cfg->supp_context_bf_src;
                }
            }

            p_pac_info = (bap_capa_srv_pac_t*)ke_malloc(nb_pacs * sizeof(bap_capa_srv_pac_t), KE_MEM_ENV);

            if (p_pac_info == NULL)
            {
                status = GAF_ERR_INSUFFICIENT_RESOURCES;
                break;
            }

            // Iniatialize allocated memory
            memset(p_pac_info, 0, nb_pacs * sizeof(bap_capa_srv_pac_t));

            for (pac_lid = 0; pac_lid < nb_pacs; pac_lid++)
            {
                p_pac_info[pac_lid].val_len = BAP_CAPA_PAC_LEN_MIN;
            }

            // Keep address
            p_capa_srv_env->p_pac_info = p_pac_info;

            // Register as GATT User
            status = gatt_user_srv_register(co_max(L2CAP_COC_MTU_MIN, p_cfg->pref_mtu), 0,
                                            &bap_capa_srv_gatt_cb, &p_capa_srv_env->user_lid);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }

            // Add Published Audio Capabilities Service in the database
            status = bap_capa_srv_pacs_add();
        } while (0);

        if (status != GAF_ERR_NO_ERROR)
        {
            if (p_capa_srv_env != NULL)
            {
                // Direction
                uint8_t direction;

                for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
                {
                    if (p_capa_srv_env->p_dir_info[direction] != NULL)
                    {
                        // Free the Direction information structure
                        ke_free(p_capa_srv_env->p_dir_info[direction]);
                    }
                }

                if (p_capa_srv_env->p_pac_info != NULL)
                {
                    // Free the PAC information structures
                    ke_free(p_capa_srv_env->p_pac_info);
                }

                // Free the environment
                ke_free(p_capa_srv_env);
            }
        }
    }

    return (status);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t bap_capa_srv_set_record(uint8_t pac_lid, uint8_t record_id, gaf_codec_id_t* p_codec_id, void* p_capa)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that use of the module has been configured
    if (p_capa_srv_env != NULL)
    {
        // Check provided parameters
        if ((pac_lid < p_capa_srv_env->nb_pacs)
                && (p_codec_id != NULL)
                && (p_capa != NULL))
        {
            // PAC local index
            uint8_t pac_lid_seek;
            // Seek for a record with the indicated Record ID
            bap_capa_srv_record_t* p_record_info = bap_capa_srv_find_record(record_id, &pac_lid_seek);

            if ((p_record_info != NULL)
                    && (pac_lid_seek != pac_lid))
            {
                // Indicate PAC Group is not the correct one
                status = GAF_ERR_COMMAND_DISALLOWED;
            }
            else
            {
                do
                {
                    // Pointer to PAC information structure
                    bap_capa_srv_pac_t* p_pac_info = &p_capa_srv_env->p_pac_info[pac_lid];
                    // Length of Record
                    uint16_t record_len = 0;

                    // Check provided Codec Capabilities
                    status = bap_codec_check_capa(p_codec_id, p_capa, &record_len);
                    record_len += BAP_CAPA_PAC_RECORD_LEN_MIN;

                    if (status != GAF_ERR_NO_ERROR)
                    {
                        break;
                    }

                    if (p_record_info != NULL)
                    {
                        if ((p_pac_info->val_len + record_len - p_record_info->val_len) > BAP_CAPA_SRV_PAC_VAL_LEN_MAX)
                        {
                            status = GAF_ERR_COMMAND_DISALLOWED;
                            break;
                        }

                        // TODO [LT] - Check if record has been updated

                        // Decrease characteristic length and number of records
                        p_pac_info->val_len -= p_record_info->val_len;
                        p_pac_info->nb_records--;

                        #if (GAF_API_MSG)
                        if (bap_msg_task_id != KE_TASK_INVALID)
                        {
                            // Free the current Codec Capabilities structure
                            ke_free(p_record_info->u.p_codec_capa);
                        }
                        #endif //(GAF_API_MSG)
                    }
                    else
                    {
                        // Allocate a new Record information structure
                        p_record_info = (bap_capa_srv_record_t*)ke_malloc(sizeof(bap_capa_srv_record_t), KE_MEM_ENV);

                        if (p_record_info == NULL)
                        {
                            status = GAF_ERR_INSUFFICIENT_RESOURCES;
                            break;
                        }

                        if ((p_pac_info->val_len + record_len) > BAP_CAPA_SRV_PAC_VAL_LEN_MAX)
                        {
                            status = GAF_ERR_COMMAND_DISALLOWED;
                            break;
                        }

                        // Keep the Record ID
                        p_record_info->record_id = record_id;

                        // Add the Record information structure in the list of records for the PAC Group
                        co_list_push_back(&p_pac_info->list_record, &p_record_info->hdr);
                    }

                    // Keep provided information
                    memcpy(&p_record_info->codec_id, p_codec_id, sizeof(gaf_codec_id_t));
                    p_record_info->u.p_codec_capa = p_capa;
                    p_record_info->val_len = record_len;

                    // Update PAC Group information
                    p_pac_info->val_len += record_len;
                    p_pac_info->nb_records++;

                    // Check that sending of notifications is supported for Sink/Source PAC characteristic
                    if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_PAC_NTF))
                    {
                        // Inform clients about the updated capabilities
                        bap_capa_srv_send_ntf(BAP_CAPA_CHAR_TYPE_PAC + pac_lid);
                    }
                } while (0);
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

uint16_t bap_capa_srv_remove_record(uint8_t record_id)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that use of the module has been configured
    if (p_capa_srv_env != NULL)
    {
        // PAC local index
        uint8_t pac_lid;
        // Seek for a record with the indicated Record ID
        bap_capa_srv_record_t* p_record_info = bap_capa_srv_find_record(record_id, &pac_lid);

        if (p_record_info != NULL)
        {
            // Pointer to PAC information structure
            bap_capa_srv_pac_t* p_pac_info = &p_capa_srv_env->p_pac_info[pac_lid];

            // Remove the Record information structure from the list of records for the PAC Group
            co_list_extract(&p_pac_info->list_record, &p_record_info->hdr);

            // Update PAC Group information
            p_pac_info->nb_records--;
            p_pac_info->val_len -= p_record_info->val_len;

            #if (GAF_API_MSG)
            if (bap_msg_task_id != KE_TASK_INVALID)
            {
                // Free the current Codec Capabilities structure
                ke_free(p_record_info->u.p_codec_capa);
            }
            #endif //(GAF_API_MSG)

            // Free the Record information structure
            ke_free(p_record_info);

            // Check that sending of notifications is supported for Sink/Source PAC characteristic
            if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_PAC_NTF))
            {
                // Inform clients about the updated capabilities
                bap_capa_srv_send_ntf(BAP_CAPA_CHAR_TYPE_PAC + pac_lid);
            }
        }
        else
        {
            status = GAF_ERR_INVALID_RECORD;
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_capa_srv_restore_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint16_t pac_cli_cfg_bf,
                                        uint8_t evt_bf, uint16_t pac_evt_bf, uint16_t context_bf_sink,
                                        uint16_t context_bf_src)
{
    // Status
    uint16_t status;

    if (p_capa_srv_env != NULL)
    {
        // Check provided connection local index
        status = gaf_check_con_lid(con_lid);

        if (status == GAF_ERR_NO_ERROR)
        {
            // Pointer to Direction information for Sink direction
            bap_capa_srv_dir_t* p_dir_sink = p_capa_srv_env->p_dir_info[GAF_DIRECTION_SINK];
            // Pointer to Direction information for Source direction
            bap_capa_srv_dir_t* p_dir_src = p_capa_srv_env->p_dir_info[GAF_DIRECTION_SRC];

            // Keep provided Available Audio Context values
            if (p_dir_sink != NULL)
            {
                p_dir_sink->context_bf_ava[con_lid] = context_bf_sink;
            }

            if (p_dir_src != NULL)
            {
                p_dir_src->context_bf_ava[con_lid] = context_bf_src;
            }

            // Check that sending of notification is well supported for the indicated characteristics
            if (cli_cfg_bf != 0)
            {
                if (!GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_LOC_NTF))
                {
                    cli_cfg_bf &= ~(CO_BIT(BAP_CAPA_CHAR_TYPE_LOC_SINK) | CO_BIT(BAP_CAPA_CHAR_TYPE_LOC_SRC));
                }

                if (!GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_SUPP_CONTEXT_NTF))
                {
                    cli_cfg_bf &= ~CO_BIT(BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP);
                }
            }

            if (!GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_PAC_NTF))
            {
                pac_cli_cfg_bf = 0;
            }

            // Keep provided configuration
            p_capa_srv_env->cli_cfg_bf[con_lid] = cli_cfg_bf;
            p_capa_srv_env->pac_cli_cfg_bf[con_lid] = pac_cli_cfg_bf;

            // Check if events must be sent
            evt_bf &= cli_cfg_bf;
            pac_evt_bf &= pac_cli_cfg_bf;

            if ((evt_bf != 0)
                    || (pac_evt_bf != 0))
            {
                bap_capa_srv_check_evt(con_lid, evt_bf, pac_evt_bf);
            }
        }
    }
    else
    {
        status = GAF_ERR_COMMAND_DISALLOWED;
    }

    return (status);
}

uint16_t bap_capa_srv_set_location(uint8_t direction, uint32_t location_bf)
{
    // Status
    uint16_t status;

    // Check that Capabilities Server module has been configured
    if (p_capa_srv_env != NULL)
    {
        // Check provided parameter
        if (direction < GAF_DIRECTION_MAX)
        {
            // Pointer to Direction information structure
            bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

            if (p_dir_info != NULL)
            {
                // Check if location bit field is updated
                if (p_dir_info->location_bf != location_bf)
                {
                    // Keep the provided value
                    p_dir_info->location_bf = location_bf;

                    // Check that sending of notifications is supported for the Sink/Source Audio Location characteristic
                    if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_LOC_NTF))
                    {
                        // Characteristic type
                        uint8_t char_type = (direction == GAF_DIRECTION_SINK) ? BAP_CAPA_CHAR_TYPE_LOC_SINK
                                                                              : BAP_CAPA_CHAR_TYPE_LOC_SRC;

                        // Inform clients about the new characteristic value
                        bap_capa_srv_send_ntf(char_type);
                    }
                }

                status = GAF_ERR_NO_ERROR;
            }
            else
            {
                status = GAF_ERR_DIRECTION_NOT_SUPPORTED;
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

uint16_t bap_capa_srv_set_context(uint8_t context_type, uint8_t con_lid, uint16_t context_bf_sink,
                                  uint16_t context_bf_src)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check that Capabilities Server module has been configured
    if (p_capa_srv_env != NULL)
    {
        // Check provided value
        if (context_type < BAP_CAPA_CONTEXT_TYPE_MAX)
        {
            // Provided context bit field for each direction
            uint16_t context_bf[GAF_DIRECTION_MAX] = {context_bf_sink, context_bf_src};
            // Connection local index bit field for notification of Available Audio Context characteristic
            uint32_t con_lid_bf = 0;
            // Connection local index for loop
            uint8_t con_lid_loop;
            // Direction
            uint8_t direction;

            if (context_type == BAP_CAPA_CONTEXT_TYPE_SUPP)
            {
                // Indicate if context information have been updated
                bool update = false;

                for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
                {
                    // Pointer to Direction information structure
                    bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

                    if (p_dir_info != NULL)
                    {
                        if (p_dir_info->context_bf_supp != context_bf[direction])
                        {
                            p_dir_info->context_bf_supp = context_bf[direction];
                            update = true;

                            // Check if Available Audio Context characteristic value must be updated for the
                            // connection
                            for (con_lid_loop = 0; con_lid_loop < BLE_CONNECTION_MAX; con_lid_loop++)
                            {
                                if (gaf_check_con_lid(con_lid_loop) == GAF_ERR_NO_ERROR)
                                {
                                    // Update characteristic value
                                    uint16_t new_context_bf
                                            = p_dir_info->context_bf_ava[con_lid_loop] & context_bf[direction];

                                    if (p_dir_info->context_bf_ava[con_lid_loop] != new_context_bf)
                                    {
                                        p_dir_info->context_bf_ava[con_lid_loop] = new_context_bf;
                                        con_lid_bf |= CO_BIT(con_lid_loop);
                                        con_lid = con_lid_loop;
                                    }
                                }
                                else
                                {
                                    p_dir_info->context_bf_ava[con_lid_loop] = context_bf[direction];
                                }
                            }
                        }
                    }
                }

                if (update == true)
                {
                    // Check that sending of notifications is supported for the Supported Audio Contexts characteristic
                    if (GETB(p_capa_srv_env->cfg_bf, BAP_CAPA_SRV_CFG_SUPP_CONTEXT_NTF))
                    {
                        // Inform clients about the new characteristic value
                        bap_capa_srv_send_ntf(BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP);
                    }
                }
            }
            else // if (context_type == BAP_CAPA_CONTEXT_TYPE_AVA)
            {
                if (con_lid != GAP_INVALID_CONIDX)
                {
                    // Check that connection exists
                    status = gaf_check_con_lid(con_lid);
                }

                if (status == GAF_ERR_NO_ERROR)
                {
                    uint8_t con_lid_loop_min = (con_lid == GAP_INVALID_CONIDX) ? 0 : con_lid;
                    uint8_t con_lid_loop_max = (con_lid == GAP_INVALID_CONIDX) ? BLE_CONNECTION_MAX : (con_lid + 1);

                    for (direction = GAF_DIRECTION_SINK; direction < GAF_DIRECTION_MAX; direction++)
                    {
                        // Pointer to Direction information structure
                        bap_capa_srv_dir_t* p_dir_info = p_capa_srv_env->p_dir_info[direction];

                        if (p_dir_info != NULL)
                        {
                            // Only keep supported contexts
                            context_bf[direction] &= p_dir_info->context_bf_supp;

                            for (con_lid_loop = con_lid_loop_min; con_lid_loop < con_lid_loop_max; con_lid_loop++)
                            {
                                if (gapc_get_conhdl(con_lid_loop) != GAP_INVALID_CONHDL)
                                {
                                    if (p_dir_info != NULL)
                                    {
                                        // Check if bit field is modified
                                        if (p_dir_info->context_bf_ava[con_lid_loop] != context_bf[direction])
                                        {
                                            p_dir_info->context_bf_ava[con_lid_loop] = context_bf[direction];
                                            con_lid_bf |= CO_BIT(con_lid_loop);
                                            con_lid = con_lid_loop;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (con_lid_bf != 0)
            {
                // Inform clients about the new characteristic value
                bap_capa_srv_send_ntf_context_bf_ava(BAP_CAPA_CHAR_TYPE_CONTEXT_AVA, con_lid, con_lid_bf);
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


#endif //(GAF_BAP_CAPA_SRV)

/// @} BAP_CAPA_SRV
