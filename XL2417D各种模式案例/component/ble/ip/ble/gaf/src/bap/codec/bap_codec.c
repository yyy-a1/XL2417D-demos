/**
 ****************************************************************************************
 *
 * @file bap_codec.c
 *
 * @brief Basic Audio Profile - Codec API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_CODEC
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_cfg.h"        // GAF configuration

#if (GAF_BAP)

#include "bap_codec.h"      // BAP Codec API
#include "ke_mem.h"         // Kernel Memory Definitions
#include "co_utils.h"       // Data Handling Definitions
#include "co_endian.h"      // Endianess Utilitaries Definitions
#include <string.h>         // memset/memcpy

/*
 * DEFINES
 ****************************************************************************************
 */

/// Maximum length of Metadata field
#define BAP_CODEC_METADATA_LEN_MAX           (255)
/// Maximum length of Codec Specific Capabilities field
#define BAP_CODEC_SPEC_CAPA_LEN_MAX          (255)
/// Maximum length of Codec Specific Configuration field
#define BAP_CODEC_SPEC_CFG_LEN_MAX           (255)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Type values for LC3 Specific Configuration LTV structure
enum bap_ltv_type_lc3_cfg
{
    /// Sampling Frequencies
    BAP_LTV_TYPE_LC3_CFG_SAMP_FREQ = 0xA0,
    /// Frame Duration
    BAP_LTV_TYPE_LC3_CFG_FRAME_DUR = 0xA1,
    /// Audio Channel Allocation
    BAP_LTV_TYPE_LC3_CFG_CHNL_LOCATION = 0xA2,
    /// Octets per Codec Frame
    BAP_LTV_TYPE_LC3_CFG_OCTETS_FRAME = 0xA3,
    /// LC3 Block per SDU
    BAP_LTV_TYPE_LC3_CFG_FRAMES_SDU = 0xA4,
};

/// (Minimal) value of length field for LC3 Specific Configuration LTV structure
enum bap_ltv_length_lc3_cfg
{
    /// Sampling Frequencies
    BAP_LTV_LENGTH_LC3_CFG_SAMP_FREQ = 2,
    /// Frame Duration
    BAP_LTV_LENGTH_LC3_CFG_FRAME_DUR = 2,
    /// Audio Channel Allocation
    BAP_LTV_LENGTH_LC3_CFG_CHNL_LOCATION = 5,
    /// Octets per Codec Frame
    BAP_LTV_LENGTH_LC3_CFG_OCTETS_FRAME = 3,
    /// LC3 Block per SDU
    BAP_LTV_LENGTH_LC3_CFG_FRAMES_SDU = 2,
};

/// LC3 Configuration Packed length
#define BAF_CODEC_LC3_CFG_LTV_LEN ((BAP_LTV_LENGTH_LC3_CFG_SAMP_FREQ + 1)               \
                                        + (BAP_LTV_LENGTH_LC3_CFG_FRAME_DUR + 1)        \
                                        + (BAP_LTV_LENGTH_LC3_CFG_CHNL_LOCATION + 1)    \
                                        + (BAP_LTV_LENGTH_LC3_CFG_OCTETS_FRAME + 1)     \
                                        + (BAP_LTV_LENGTH_LC3_CFG_FRAMES_SDU + 1))

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_BAP_CAPA_SRV)
/**
 ****************************************************************************************
 * @brief Pack capabilities in LTV format for LC3
 *
 * @param[out] p_data       Pointer at which packed data must be written
 * @param[in] p_lc3_capa    Pointer to LC3 Capabilities structure
 *
 * @return Length of packed capabilities
 ****************************************************************************************
 */
__STATIC uint8_t bap_codec_pack_capa_lc3(uint8_t* p_data, const bap_lc3_capa_t* p_lc3_capa)
{
    // Length
    uint8_t length = 0;

    // Add Supported Sampling Frequencies LTV structure
    *(p_data + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CAPA_SUPP_SAMP_FREQ;
    *(p_data + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CAPA_SUPP_SAMP_FREQ;
    co_write16p(p_data + BAP_LTV_VALUE_POS, co_htobs(p_lc3_capa->sampling_freq_bf));
    length += (BAP_LTV_LENGTH_LC3_CAPA_SUPP_SAMP_FREQ + 1);
    p_data += (BAP_LTV_LENGTH_LC3_CAPA_SUPP_SAMP_FREQ + 1);

    // Add Supported Frame Durations LTV structure
    *(p_data + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAME_DUR;
    *(p_data + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CAPA_SUPP_FRAME_DUR;
    *(p_data + BAP_LTV_VALUE_POS) = p_lc3_capa->frame_dur_bf;
    length += (BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAME_DUR + 1);
    p_data += (BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAME_DUR + 1);

    // Add Audio Channel Counts LTV structure
    *(p_data + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CAPA_CHNL_CNT;
    *(p_data + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CAPA_CHNL_CNT;
    *(p_data + BAP_LTV_VALUE_POS) = p_lc3_capa->chan_cnt;
    length += (BAP_LTV_LENGTH_LC3_CAPA_CHNL_CNT + 1);
    p_data += (BAP_LTV_LENGTH_LC3_CAPA_CHNL_CNT + 1);

    // Add Supported Octets per Codec Frame LTV structure
    *(p_data + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CAPA_SUPP_OCTETS_FRAME;
    *(p_data + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CAPA_SUPP_OCTETS_FRAME;
    co_write16p(p_data + BAP_LTV_VALUE_POS, co_htobs(p_lc3_capa->frame_octet_min));
    co_write16p(p_data + BAP_LTV_VALUE_POS + sizeof(p_lc3_capa->frame_octet_min),
                co_htobs(p_lc3_capa->frame_octet_max));
    length += (BAP_LTV_LENGTH_LC3_CAPA_SUPP_OCTETS_FRAME + 1);
    p_data += (BAP_LTV_LENGTH_LC3_CAPA_SUPP_OCTETS_FRAME + 1);

    if (p_lc3_capa->max_lc3_frame_sdu != 0)
    {
        // Maximum Supported LC3 Frames per SDU
        *(p_data + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAMES_SDU;
        *(p_data + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CAPA_SUPP_FRAMES_SDU;
        *(p_data + BAP_LTV_VALUE_POS) = p_lc3_capa->max_lc3_frame_sdu;
        length += (BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAMES_SDU + 1);
        p_data += (BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAMES_SDU + 1);
    }

    // Add additional Codec Specific Capabilities
    if (p_lc3_capa->add_capa_len != 0)
    {
        memcpy(p_data, &p_lc3_capa->val[0], p_lc3_capa->add_capa_len);
        length += p_lc3_capa->add_capa_len;
        p_data += p_lc3_capa->add_capa_len;
    }

    return (length);
}

/**
 ****************************************************************************************
 * @brief Pack capabilities in LTV format for a Vendor Codec
 *
 * @param[out] p_data          Pointer at which packed data must be written
 * @param[in] p_vendor_capa    Pointer to Vendor Codec Capabilities structure
 *
 * @return Length of packed capabilities
 ****************************************************************************************
 */
__STATIC uint8_t bap_codec_pack_capa_vendor(uint8_t* p_data, const bap_vendor_codec_capa_t* p_vendor_capa)
{
    // Length
    uint8_t length = 0;

    // Add additional Codec Specific Capabilities
    if (p_vendor_capa->add_capa_len != 0)
    {
        memcpy(p_data, &p_vendor_capa->val[0], p_vendor_capa->add_capa_len);
        length += p_vendor_capa->add_capa_len;
        p_data += p_vendor_capa->add_capa_len;
    }

    return (length);
}

/**
 ****************************************************************************************
 * @brief Pack capabilities metadata in LTV format for LC3
 *
 * @param[out] p_data       Pointer at which packed data must be written
 * @param[in] p_lc3_capa    Pointer to LC3 Capabilities structure
 *
 * @return Length of packed capabilities
 ****************************************************************************************
 */
__STATIC uint8_t bap_codec_pack_capa_metadata_lc3(uint8_t* p_data, const bap_lc3_capa_t* p_lc3_capa)
{
    // Length
    uint8_t length = 0;

    if (p_lc3_capa->context_bf != 0)
    {
        // Add Preferred Audio Contexts LTV structure
        *(p_data + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS;
        *(p_data + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_METADATA_PREF_CONTEXTS;
        co_write16p(p_data + BAP_LTV_VALUE_POS, co_htobs(p_lc3_capa->context_bf));
        length += (BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS + 1);
        p_data += (BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS + 1);
    }

    // Add additional Metadata
    if (p_lc3_capa->add_metadata_len != 0)
    {
        memcpy(p_data, &p_lc3_capa->val[p_lc3_capa->add_capa_len], p_lc3_capa->add_metadata_len);
        length += p_lc3_capa->add_metadata_len;
        p_data += p_lc3_capa->add_metadata_len;
    }

    return (length);
}

/**
 ****************************************************************************************
 * @brief Pack capabilities metadata in LTV format for a Vendor Codec
 *
 * @param[out] p_data          Pointer at which packed data must be written
 * @param[in] p_vendor_capa    Pointer to Vendor Codec Capabilities structure
 *
 * @return Length of packed capabilities
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_pack_capa_metadata_vendor(uint8_t* p_data, const bap_vendor_codec_capa_t* p_vendor_capa)
{
    // Length
    uint8_t length = 0;

    if (p_vendor_capa->context_bf != 0)
    {
        // Add Preferred Audio Contexts LTV structure
        *(p_data + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS;
        *(p_data + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_METADATA_PREF_CONTEXTS;
        co_write16p(p_data + BAP_LTV_VALUE_POS, co_htobs(p_vendor_capa->context_bf));
        length += (BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS + 1);
        p_data += (BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS + 1);
    }

    // Add additional Metadata
    if (p_vendor_capa->add_metadata_len != 0)
    {
        memcpy(p_data, &p_vendor_capa->val[p_vendor_capa->add_capa_len], p_vendor_capa->add_metadata_len);
        length += p_vendor_capa->add_metadata_len;
        p_data += p_vendor_capa->add_metadata_len;
    }

    return (length);
}
#endif //(GAF_BAP_CAPA_SRV)

#if (GAF_BAP_CAPA_CLI)
/**
 ****************************************************************************************
 * @brief Parse received Codec Specific Capabilities value for LC3
 *
 * @param[in] p_lc3_capa        Pointer to LC3 Capabilities structure
 * @param[in] codec_capa_len    Length of received Codec Specific Capabilities value
 * @param[in] p_codec_capa      Pointer to received Codec Specific Capabilities value
 ****************************************************************************************
 */
__STATIC void bap_codec_unpack_capa_lc3(bap_lc3_capa_ptr_t* p_lc3_capa, uint16_t codec_capa_len,
                                        const uint8_t* p_codec_capa)
{
    // Pointer to end of provided data
    uint8_t* p_codec_capa_end = (uint8_t*)p_codec_capa + codec_capa_len;

    p_lc3_capa->capa_len = codec_capa_len;
    p_lc3_capa->p_capa = p_codec_capa;
    p_lc3_capa->sampling_freq_bf = 0;
    p_lc3_capa->frame_octet_min = 0;
    p_lc3_capa->frame_octet_max = 0;
    p_lc3_capa->chan_cnt = 0;
    p_lc3_capa->frame_dur_bf = 0;
    p_lc3_capa->max_lc3_frame_sdu = 0;

    while (p_codec_capa < p_codec_capa_end)
    {
        // Length
        uint8_t length = *(p_codec_capa + BAP_LTV_LENGTH_POS);
        // Type
        uint8_t type = *(p_codec_capa + BAP_LTV_TYPE_POS);

        switch (type)
        {
            case (BAP_LTV_TYPE_LC3_CAPA_SUPP_SAMP_FREQ):
            {
                if (length == BAP_LTV_LENGTH_LC3_CAPA_SUPP_SAMP_FREQ)
                {
                    p_lc3_capa->sampling_freq_bf = co_btohs(co_read16p(p_codec_capa + BAP_LTV_VALUE_POS));
                }
            } break;

            case (BAP_LTV_TYPE_LC3_CAPA_SUPP_FRAME_DUR):
            {
                if (length == BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAME_DUR)
                {
                    p_lc3_capa->frame_dur_bf = *(p_codec_capa + BAP_LTV_VALUE_POS);
                }
            } break;

            case (BAP_LTV_TYPE_LC3_CAPA_CHNL_CNT):
            {
                if (length == BAP_LTV_LENGTH_LC3_CAPA_CHNL_CNT)
                {
                    p_lc3_capa->chan_cnt = *(p_codec_capa + BAP_LTV_VALUE_POS);
                }
            } break;

            case (BAP_LTV_TYPE_LC3_CAPA_SUPP_OCTETS_FRAME):
            {
                if (length == BAP_LTV_LENGTH_LC3_CAPA_SUPP_OCTETS_FRAME)
                {
                    p_lc3_capa->frame_octet_min = co_btohs(co_read16p(p_codec_capa + BAP_LTV_VALUE_POS));
                    p_lc3_capa->frame_octet_max = co_btohs(co_read16p(p_codec_capa + BAP_LTV_VALUE_POS + 2));
                }
            } break;

            case (BAP_LTV_TYPE_LC3_CAPA_SUPP_FRAMES_SDU):
            {
                if (length == BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAMES_SDU)
                {
                    p_lc3_capa->max_lc3_frame_sdu = *(p_codec_capa + BAP_LTV_VALUE_POS);
                }
            } break;

            default:
            {

            } break;
        }

        p_codec_capa += (BAP_LTV_TYPE_POS + length);
    }
}

/**
 ****************************************************************************************
 * @brief Parse received Metadata value for LC3
 *
 * @param[in] p_lc3_capa        Pointer to LC3 Capabilities structure
 * @param[in] metadata_len      Length of received Metadata value
 * @param[in] p_metadata        Pointer to received Metadata value
 ****************************************************************************************
 */
__STATIC void bap_codec_unpack_capa_metadata_lc3(bap_lc3_capa_ptr_t* p_lc3_capa, uint8_t metadata_len,
                                                 const uint8_t* p_metadata)
{
    // Pointer to end of provided data
    uint8_t* p_metadata_end = (uint8_t*)p_metadata + metadata_len;

    p_lc3_capa->metadata_len = metadata_len;
    p_lc3_capa->p_metadata = p_metadata;
    p_lc3_capa->context_bf = 0;

    while (p_metadata < p_metadata_end)
    {
        // Length
        uint8_t length = *(p_metadata + BAP_LTV_LENGTH_POS);
        // Type
        uint8_t type = *(p_metadata + BAP_LTV_TYPE_POS);

        switch (type)
        {
            case (BAP_LTV_TYPE_METADATA_PREF_CONTEXTS):
            {
                if (length == BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS)
                {
                    p_lc3_capa->context_bf = co_btohs(co_read16p(p_metadata + BAP_LTV_VALUE_POS));
                }
            } break;

            default:
            {

            } break;
        }

        p_metadata += (BAP_LTV_TYPE_POS + length);
    }
}

/**
 ****************************************************************************************
 * @brief Parse received Codec Specific Capabilities value for a Vendor Codec
 *
 * @param[in] p_vendor_capa     Pointer to Vendor Codec Capabilities structure
 * @param[in] codec_capa_len    Length of received Codec Specific Capabilities value
 * @param[in] p_codec_capa      Pointer to received Codec Specific Capabilities value
 ****************************************************************************************
 */
__STATIC void bap_codec_unpack_capa_vendor(bap_vendor_codec_capa_ptr_t* p_vendor_capa, uint16_t codec_capa_len,
                                           const uint8_t* p_codec_capa)
{
    p_vendor_capa->capa_len = codec_capa_len;
    p_vendor_capa->p_capa = p_codec_capa;
}

/**
 ****************************************************************************************
 * @brief Parse received Metadata value for Vendor Codec
 *
 * @param[in] p_vendor_capa     Pointer to Vendor Codec Capabilities structure
 * @param[in] metadata_len      Length of received Metadata value
 * @param[in] p_metadata        Pointer to received Metadata value
 ****************************************************************************************
 */
__STATIC void bap_codec_unpack_capa_metadata_vendor(bap_vendor_codec_capa_ptr_t* p_vendor_capa, uint8_t metadata_len,
                                                    const uint8_t* p_metadata)
{
    // Pointer to end of provided data
    uint8_t* p_metadata_end = (uint8_t*)p_metadata + metadata_len;

    p_vendor_capa->metadata_len = metadata_len;
    p_vendor_capa->p_metadata = p_metadata;
    p_vendor_capa->context_bf = 0;

    while (p_metadata < p_metadata_end)
    {
        // Type
        uint8_t type = *(p_metadata + BAP_LTV_TYPE_POS);
        // Length
        uint8_t length = *(p_metadata + BAP_LTV_LENGTH_POS);

        switch (type)
        {
            case (BAP_LTV_TYPE_METADATA_PREF_CONTEXTS):
            {
                if (length == BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS)
                {
                    p_vendor_capa->context_bf = co_btohs(co_read16p(p_metadata + BAP_LTV_VALUE_POS));
                }
            } break;

            default:
            {

            } break;
        }

        p_metadata += (BAP_LTV_TYPE_POS + length);
    }
}
#endif //(GAF_BAP_CAPA_CLI)

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_pack_cfg_lc3(bap_lc3_cfg_ptr_t* p_cfg, uint8_t** pp_cfg_packed, uint8_t* p_len_cfg_packed)
{
    // Status
    uint16_t status;
    // Pointer to packed configuration
    uint8_t* p_cfg_packed = (uint8_t*)ke_malloc(BAF_CODEC_LC3_CFG_LTV_LEN, KE_MEM_KE_MSG);

    if (p_cfg_packed != NULL)
    {
        // Pointer to LC3 Parameters structure
        bap_lc3_param_t* p_params = p_cfg->p_params;

        // Return pointer to allocated memory and packed length
        *pp_cfg_packed = p_cfg_packed;
        *p_len_cfg_packed = BAF_CODEC_LC3_CFG_LTV_LEN;

        *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_SAMP_FREQ;
        *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_SAMP_FREQ;
        *(p_cfg_packed + BAP_LTV_VALUE_POS) = p_params->sampling_freq;
        p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_SAMP_FREQ);

        *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_FRAME_DUR;
        *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_FRAME_DUR;
        *(p_cfg_packed + BAP_LTV_VALUE_POS) = p_params->frame_dur;
        p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_FRAME_DUR);

        *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_CHNL_LOCATION;
        *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_CHNL_LOCATION;
        co_write32p(p_cfg_packed + BAP_LTV_VALUE_POS, co_htobl(p_params->location_bf));
        p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_CHNL_LOCATION);

        *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_OCTETS_FRAME;
        *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_OCTETS_FRAME;
        co_write16p(p_cfg_packed + BAP_LTV_VALUE_POS, co_htobs(p_params->frame_octet));
        p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_OCTETS_FRAME);

        *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_FRAMES_SDU;
        *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_FRAMES_SDU;
        *(p_cfg_packed + BAP_LTV_VALUE_POS) = p_params->nb_lc3_frames;
        p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_FRAMES_SDU);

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
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_unpack_cfg_lc3(uint8_t data_len, uint8_t* p_data, bap_lc3_param_t* p_params,
                                           bap_lc3_cfg_ptr_t* p_cfg)
{
    // Initialize parameters
    p_params->location_bf = 0;
    p_params->frame_dur = 0;
    p_params->frame_octet = 0;
    p_params->sampling_freq = 0;
    p_params->nb_lc3_frames = 0;

    if (data_len != 0)
    {
        // Pointer to end of data
        uint8_t* p_data_end = p_data + data_len;

        while (p_data < p_data_end)
        {
            // Length
            uint8_t length = *(p_data + BAP_LTV_LENGTH_POS);
            // Type
            uint8_t type = *(p_data + BAP_LTV_TYPE_POS);

            switch (type)
            {
                case (BAP_LTV_TYPE_LC3_CFG_SAMP_FREQ):
                {
                    p_params->sampling_freq = *(p_data + BAP_LTV_VALUE_POS);
                } break;

                case (BAP_LTV_TYPE_LC3_CFG_FRAME_DUR):
                {
                    p_params->frame_dur = *(p_data + BAP_LTV_VALUE_POS);
                } break;

                case (BAP_LTV_TYPE_LC3_CFG_CHNL_LOCATION):
                {
                    p_params->location_bf = co_btohl(co_read32p(p_data + BAP_LTV_VALUE_POS));
                } break;

                case (BAP_LTV_TYPE_LC3_CFG_OCTETS_FRAME):
                {
                    p_params->frame_octet = co_btohs(co_read16p(p_data + BAP_LTV_VALUE_POS));
                } break;

                case (BAP_LTV_TYPE_LC3_CFG_FRAMES_SDU):
                {
                    p_params->nb_lc3_frames = *(p_data + BAP_LTV_VALUE_POS);
                } break;

                default:
                {

                } break;
            }

            p_data += BAP_LTV_TYPE_POS + length;
        }
    }

    p_cfg->p_params = p_params;
    p_cfg->cfg_len = data_len;
    p_cfg->p_cfg = (p_cfg->cfg_len != 0) ? p_data : NULL;

    return (GAF_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_unpack_cfg_vendor(uint8_t data_len, uint8_t* p_data, bap_vendor_codec_cfg_ptr_t* p_cfg)
{
    // Keep length of Codec Configuration
    p_cfg->cfg_len = data_len;
    p_cfg->p_cfg = (data_len != 0) ? p_data : NULL;

    return (GAF_ERR_NO_ERROR);
}

#if (GAF_BAP_CAPA_SRV || GAF_BAP_CAPA_CLI)
/**
 ****************************************************************************************
 * @brief Check provided capabilities for LC3 and provide length of packed capabilities
 *
 * @param[in] p_lc3_capa        Pointer to LC3 Capabilities structure
 * @param[out] p_ltv_len        Pointer at which length of packed capabilities is returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_check_capa_lc3(const bap_lc3_capa_t* p_lc3_capa, uint16_t* p_ltv_len)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    do
    {
        // Length of Codec Specific Capabilities
        uint16_t capa_len = p_lc3_capa->add_capa_len;
        // Length of Metadata
        uint16_t metadata_len = p_lc3_capa->add_metadata_len;

        // Check already packed information
        if (capa_len != 0)
        {
            status = bap_codec_check_ltv(capa_len, &p_lc3_capa->val[0]);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }
        }

        if (metadata_len != 0)
        {
            status = bap_codec_check_ltv(metadata_len, &p_lc3_capa->val[capa_len]);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }
        }

        capa_len += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CAPA_SUPP_SAMP_FREQ);
        capa_len += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAME_DUR);
        capa_len += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CAPA_CHNL_CNT);
        capa_len += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CAPA_SUPP_OCTETS_FRAME);

        if (p_lc3_capa->max_lc3_frame_sdu != 0)
        {
            if (p_lc3_capa->max_lc3_frame_sdu < p_lc3_capa->chan_cnt)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            capa_len += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CAPA_SUPP_FRAMES_SDU);
        }

        if (p_lc3_capa->context_bf != 0)
        {
            metadata_len += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS);
        }

        if ((capa_len > BAP_CODEC_SPEC_CAPA_LEN_MAX)
                || (metadata_len > BAP_CODEC_METADATA_LEN_MAX))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        *p_ltv_len = metadata_len;
        *p_ltv_len += capa_len;
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief Check provided capabilities for a Vendor Codec and provide length of packed capabilities
 *
 * @param[in] p_vendor_capa     Pointer to Vendor Codec Capabilities structure
 * @param[out] p_ltv_len        Pointer at which length of packed capabilities is returned
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_check_capa_vendor(const bap_vendor_codec_capa_t* p_vendor_capa, uint16_t* p_ltv_len)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    do
    {
        // Length of Codec Specific Capabilities
        uint16_t capa_len = p_vendor_capa->add_capa_len;
        // Length of Metadata
        uint16_t metadata_len = p_vendor_capa->add_metadata_len;

        // Check already packed information
        if (capa_len != 0)
        {
            status = bap_codec_check_ltv(capa_len, &p_vendor_capa->val[0]);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }
        }

        if (metadata_len != 0)
        {
            status = bap_codec_check_ltv(metadata_len, &p_vendor_capa->val[capa_len]);

            if (status != GAF_ERR_NO_ERROR)
            {
                break;
            }
        }

        if (p_vendor_capa->context_bf != 0)
        {
            metadata_len += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_METADATA_PREF_CONTEXTS);
        }

        if (metadata_len > BAP_CODEC_METADATA_LEN_MAX)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        *p_ltv_len = metadata_len;
        *p_ltv_len += p_vendor_capa->add_capa_len;
    } while (0);

    return (status);
}
#endif //(GAF_BAP_CAPA_SRV || GAF_BAP_CAPA_CLI)

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_check_cfg_lc3(bap_lc3_cfg_ptr_t* p_cfg)
{
    // Status
    uint16_t status;

    do
    {
        // Pointer to LC3 Parameters
        bap_lc3_param_t* p_params = p_cfg->p_params;

        // Check provided LC3 Parameters
        if (p_params == NULL)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        if (p_cfg->cfg_len != 0)
        {
            if (p_cfg->p_cfg == NULL)
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }

            // Check that Codec Configuration in LTV format is well formated
            status = bap_codec_check_ltv(p_cfg->cfg_len, p_cfg->p_cfg);
        }
        else
        {
            status = GAF_ERR_NO_ERROR;
        }
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_check_cfg_vendor(bap_vendor_codec_cfg_ptr_t* p_cfg)
{
    // Status
    uint16_t status;

    if (p_cfg->cfg_len != 0)
    {
        // Check that Codec Configuration in LTV format is well formated
        status = bap_codec_check_ltv(p_cfg->cfg_len, p_cfg->p_cfg);
    }
    else
    {
        status = GAF_ERR_NO_ERROR;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint16_t bap_codec_check_params_lc3(bap_lc3_param_t* p_params)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // TODO [LT]

    return (status);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint8_t bap_codec_get_ltv_len_cfg_lc3(const bap_lc3_cfg_ptr_t* p_params)
{
    return (BAF_CODEC_LC3_CFG_LTV_LEN);
}

/*
 * FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

uint16_t bap_codec_check_ltv(uint8_t data_len, const uint8_t* p_data)
{
    // Pointer to end of provided data
    uint8_t* p_data_end = (uint8_t*)p_data + data_len;
    // Status
    uint16_t status;

    while (p_data < p_data_end)
    {
        // Length
        uint8_t length = *(p_data + BAP_LTV_LENGTH_POS);

        if (length < BAP_LTV_LENGTH_MIN)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Move data pointer
        p_data += (BAP_LTV_TYPE_POS + length);
    }

    if (p_data == p_data_end)
    {
        status = GAF_ERR_NO_ERROR;
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }

    return (status);
}

uint8_t bap_codec_get_ltv_len_cfg(const gaf_codec_id_t* p_codec_id, const void* p_cfg)
{
    uint8_t ltv_len = 0;

    if (bap_codec_is_lc3(p_codec_id))
    {
        // Check LC3 Configuration
        ltv_len = bap_codec_get_ltv_len_cfg_lc3((bap_lc3_cfg_ptr_t*)p_cfg);
    }

    return (ltv_len);
}

uint8_t bap_codec_get_ltv_len_metadata_cfg(const bap_metadata_cfg_t* p_metadata)
{
    uint8_t ltv_len = 0;

    if (p_metadata != NULL)
    {
        if (p_metadata->context_bf != 0)
        {
            ltv_len += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_METADATA_STREAM_CONTEXTS);
        }

        ltv_len += p_metadata->metadata_len;
    }

    return (ltv_len);
}

uint16_t bap_codec_pack_cfg(const gaf_codec_id_t* p_codec_id, const void* p_cfg, uint8_t** pp_cfg_packed,
                            uint8_t* p_len_cfg_packed)
{
    // Status
    uint16_t status;

    if (bap_codec_is_lc3(p_codec_id))
    {
        status = bap_codec_pack_cfg_lc3((bap_lc3_cfg_ptr_t*)p_cfg, pp_cfg_packed, p_len_cfg_packed);
    }
    else
    {
        *pp_cfg_packed = NULL;
        *p_len_cfg_packed = 0;
        status = GAF_ERR_NO_ERROR;
    }

    return (status);
}

// TODO this function is supposed to be temporary, it will be merged with bap_codec_pack_cfg.
uint16_t bap_codec_pack_cfg_ltv(const gaf_codec_id_t* p_codec_id, const void* p_cfg, gaf_ltv_t** pp_ltv_cfg)
{
    // Status
    uint16_t status;
    gaf_ltv_t* p_ltv_cfg = NULL;

    if (bap_codec_is_lc3(p_codec_id)) // should be a specific function
    {
        bap_lc3_cfg_t* p_lc3_cfg = ((bap_lc3_cfg_t*)p_cfg);
        // Pointer to packed configuration
        p_ltv_cfg = (gaf_ltv_t*)ke_malloc(sizeof(gaf_ltv_t) + BAF_CODEC_LC3_CFG_LTV_LEN + p_lc3_cfg->cfg_len, KE_MEM_KE_MSG);

        if (p_ltv_cfg != NULL)
        {
            // Pointer to LC3 Parameters structure
            bap_lc3_param_t* p_params = &(p_lc3_cfg->params);
            uint8_t* p_cfg_packed = &(p_ltv_cfg->data[0]);
            // Return pointer to allocated memory and packed length
            p_ltv_cfg->len = BAF_CODEC_LC3_CFG_LTV_LEN + p_lc3_cfg->cfg_len;

            *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_SAMP_FREQ;
            *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_SAMP_FREQ;
            *(p_cfg_packed + BAP_LTV_VALUE_POS) = p_params->sampling_freq;
            p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_SAMP_FREQ);

            *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_FRAME_DUR;
            *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_FRAME_DUR;
            *(p_cfg_packed + BAP_LTV_VALUE_POS) = p_params->frame_dur;
            p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_FRAME_DUR);

            *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_CHNL_LOCATION;
            *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_CHNL_LOCATION;
            co_write32p(p_cfg_packed + BAP_LTV_VALUE_POS, co_htobl(p_params->location_bf));
            p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_CHNL_LOCATION);

            *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_OCTETS_FRAME;
            *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_OCTETS_FRAME;
            co_write16p(p_cfg_packed + BAP_LTV_VALUE_POS, co_htobs(p_params->frame_octet));
            p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_OCTETS_FRAME);

            *(p_cfg_packed + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_LC3_CFG_FRAMES_SDU;
            *(p_cfg_packed + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_LC3_CFG_FRAMES_SDU;
            *(p_cfg_packed + BAP_LTV_VALUE_POS) = p_params->nb_lc3_frames;
            p_cfg_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_LC3_CFG_FRAMES_SDU);

            // copy additional codec configuration
            memcpy(p_cfg_packed, p_lc3_cfg->cfg, p_lc3_cfg->cfg_len);

            *pp_ltv_cfg = p_ltv_cfg;
            status = GAF_ERR_NO_ERROR;
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }
    }
    else
    {
        gaf_ltv_t* p_vs_cfg = ((gaf_ltv_t*)p_cfg);
        // Pointer to packed configuration
        p_ltv_cfg = (gaf_ltv_t*)ke_malloc(sizeof(gaf_ltv_t) + p_vs_cfg->len, KE_MEM_KE_MSG);

        if (p_ltv_cfg != NULL)
        {
            // Pointer to Packed structure
            uint8_t* p_cfg_packed = &(p_ltv_cfg->data[0]);
            // Return pointer to allocated memory and packed length
            p_ltv_cfg->len = p_vs_cfg->len;

            // copy additional codec configuration
            memcpy(p_cfg_packed, p_vs_cfg->data, p_vs_cfg->len);
            *pp_ltv_cfg = p_ltv_cfg;
            status = GAF_ERR_NO_ERROR;
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }
    }

    return (status);
}

uint16_t bap_codec_pack_cfg_metadata(bap_metadata_cfg_t* p_metadata, uint8_t* p_data, uint8_t* p_len_packed)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check provided parameters
    if ((p_metadata != NULL)
            && (p_data != NULL))
    {
        // Initialize length of packed Metadata
        *p_len_packed = p_metadata->metadata_len;

        if (p_metadata->context_bf != 0)
        {
            *(p_data + BAP_LTV_LENGTH_POS) = BAP_LTV_LENGTH_METADATA_STREAM_CONTEXTS;
            *(p_data + BAP_LTV_TYPE_POS) = BAP_LTV_TYPE_METADATA_STREAM_CONTEXTS;
            co_write16p(p_data + BAP_LTV_VALUE_POS, co_htobs(p_metadata->context_bf));
            p_data += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_METADATA_STREAM_CONTEXTS);


            // Update length of packed Metadata
            *p_len_packed += (BAP_LTV_TYPE_POS + BAP_LTV_LENGTH_METADATA_STREAM_CONTEXTS);
        }

        // Copy the additional Metadata
        memcpy(p_data, &p_metadata->metadata[0], p_metadata->metadata_len);
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }

    return (status);
}

uint16_t bap_codec_unpack_cfg(gaf_codec_id_t* p_codec_id, uint8_t data_len, uint8_t* p_data, void* p_params,
                              void* p_cfg)
{
    // Check that Codec Configuration is properly formatted
    uint16_t status = bap_codec_check_ltv(data_len, p_data);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (bap_codec_is_lc3(p_codec_id))
        {
            status = bap_codec_unpack_cfg_lc3(data_len, p_data, (bap_lc3_param_t*)p_params,
                                              (bap_lc3_cfg_ptr_t*)p_cfg);
        }
        else
        {
            status = bap_codec_unpack_cfg_vendor(data_len, p_data, (bap_vendor_codec_cfg_ptr_t*)p_cfg);
        }
    }

    return (status);
}

uint16_t bap_codec_unpack_cfg_metadata(bap_metadata_cfg_ptr_t* p_metadata, uint8_t metadata_len, uint8_t* p_data)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;

    // Check provided parameters
    if ((p_metadata != NULL)
            && (metadata_len != 0)
            && (p_data != NULL))
    {
        // Pointer to end of data
        uint8_t* p_data_end = p_data + metadata_len;

        p_metadata->metadata_len = metadata_len;
        p_metadata->p_metadata = p_data;
        p_metadata->context_bf = 0;

        while (p_data < p_data_end)
        {
            // Length
            uint8_t length = *(p_data + BAP_LTV_LENGTH_POS);
            // Type
            uint8_t type = *(p_data + BAP_LTV_TYPE_POS);

            if (type == BAP_LTV_TYPE_METADATA_STREAM_CONTEXTS)
            {
                p_metadata->context_bf = co_btohs(co_read16p(p_data + BAP_LTV_VALUE_POS));
            }

            p_data += (BAP_LTV_TYPE_POS + length);
        }
    }
    else
    {
        status = GAF_ERR_INVALID_PARAM;
    }

    return (status);
}

uint16_t bap_codec_check_qos_req(bap_qos_req_t* p_qos_req)
{
    // Status
    uint16_t status;

    do
    {
        if ((p_qos_req->sdu_intv_min_us < BLE_ISO_MIN_SDU_INTERVAL)
                || (p_qos_req->sdu_intv_min_us > BLE_ISO_MAX_SDU_INTERVAL)
                || (p_qos_req->sdu_intv_max_us < BLE_ISO_MIN_SDU_INTERVAL)
                || (p_qos_req->sdu_intv_max_us > BLE_ISO_MAX_SDU_INTERVAL)
                || (p_qos_req->sdu_intv_min_us > p_qos_req->sdu_intv_max_us)
                || (p_qos_req->pres_delay_min_us > p_qos_req->pres_delay_max_us)
                || (p_qos_req->trans_latency_max_ms < BLE_ISO_MIN_TRANS_LATENCY)
                || (p_qos_req->trans_latency_max_ms > BLE_ISO_MAX_TRANS_LATENCY)
                || (p_qos_req->max_sdu_size > BLE_ISO_MAX_SDU_SIZE)
                || (p_qos_req->framing >= ISO_FRAME_MODE_MAX)
                || (p_qos_req->retx_nb > BLE_CIS_MAX_RTN))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Mask PHY bit field
        p_qos_req->phy_bf &= PHY_ALL;

        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

uint16_t bap_codec_check_qos_cfg(bap_qos_cfg_t* p_qos_cfg)
{
    // Status
    uint16_t status;

    do
    {
        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

uint16_t bap_codec_check_cfg(gaf_codec_id_t* p_codec_id, void* p_cfg)
{
    // Status
    uint16_t status;

    if (bap_codec_is_lc3(p_codec_id))
    {
        // Check LC3 Configuration
        status = bap_codec_check_cfg_lc3((bap_lc3_cfg_ptr_t*)p_cfg);
    }
    else
    {
        // Check Vendor Codec Configuration
        status = bap_codec_check_cfg_vendor((bap_vendor_codec_cfg_ptr_t*)p_cfg);
    }

    return (status);
}

uint16_t bap_codec_check_params(gaf_codec_id_t* p_codec_id, void* p_params)
{
    // Status
    uint16_t status;

    if (bap_codec_is_lc3(p_codec_id))
    {
        // Check LC3 Parameters
        status = bap_codec_check_params_lc3((bap_lc3_param_t*)p_params);
    }
    else
    {
        status = GAF_ERR_NO_ERROR;
    }

    return (status);
}

uint16_t bap_codec_check_cfg_metadata(bap_metadata_cfg_t* p_metadata)
{
    return (bap_codec_check_ltv(p_metadata->metadata_len, &(p_metadata->metadata[0])));
}

uint16_t bap_codec_check_cfg_metadata_ptr(bap_metadata_cfg_ptr_t* p_metadata)
{
    // Status
    uint16_t status;

    if (p_metadata->metadata_len != 0)
    {
        status = bap_codec_check_ltv(p_metadata->metadata_len, p_metadata->p_metadata);
    }
    else
    {
        status = GAF_ERR_NO_ERROR;
    }

    return (status);
}

#if (GAF_BAP_CAPA_SRV || GAF_BAP_CAPA_CLI)
uint16_t bap_codec_check_capa(const gaf_codec_id_t* p_codec_id, const void* p_capa, uint16_t* p_ltv_len)
{
    // Status
    uint16_t status;

    if (bap_codec_is_lc3(p_codec_id))
    {
        // Check provided parameters
        status = bap_codec_check_capa_lc3(p_capa, p_ltv_len);
    }
    else
    {
        // Check provided parameters
        status = bap_codec_check_capa_vendor(p_capa, p_ltv_len);
    }

    return (status);
}
#endif //(GAF_BAP_CAPA_SRV || GAF_BAP_CAPA_CLI)

#if (GAF_BAP_CAPA_SRV)
uint8_t bap_codec_pack_capa(const gaf_codec_id_t* p_codec_id, uint8_t* p_data, const void* p_capa)
{
    // Length
    uint8_t length;

    if (bap_codec_is_lc3(p_codec_id))
    {
        // Check provided parameters
        length = bap_codec_pack_capa_lc3(p_data, p_capa);
    }
    else
    {
        // Check provided parameters
        length = bap_codec_pack_capa_vendor(p_data, p_capa);
    }

    return (length);
}

uint8_t bap_codec_pack_capa_metadata(const gaf_codec_id_t* p_codec_id, uint8_t* p_data, const void* p_capa)
{
    // Length
    uint8_t length;

    if (bap_codec_is_lc3(p_codec_id))
    {
        // Check provided parameters
        length = bap_codec_pack_capa_metadata_lc3(p_data, p_capa);
    }
    else
    {
        // Check provided parameters
        length = bap_codec_pack_capa_metadata_vendor(p_data, p_capa);
    }

    return (length);
}
#endif //(GAF_BAP_CAPA_SRV)

#if (GAF_BAP_CAPA_CLI)
uint16_t bap_codec_unpack_capa(const gaf_codec_id_t* p_codec_id, void* p_capa, uint8_t codec_capa_len,
                               const uint8_t *p_codec_capa)
{
    // Status
    uint16_t status = bap_codec_check_ltv(codec_capa_len, p_codec_capa);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (bap_codec_is_lc3(p_codec_id))
        {
            // Unpack LC3 capabilities
            bap_codec_unpack_capa_lc3(p_capa, codec_capa_len, p_codec_capa);
        }
        else
        {
            // Unpack Vendor Codec capabilities
            bap_codec_unpack_capa_vendor(p_capa, codec_capa_len, p_codec_capa);
        }
    }

    return (status);
}

uint16_t bap_codec_unpack_capa_metadata(const gaf_codec_id_t* p_codec_id, void* p_capa, uint8_t metadata_len,
                                        const uint8_t *p_metadata)
{
    // Status
    uint16_t status = bap_codec_check_ltv(metadata_len, p_metadata);

    if (status == GAF_ERR_NO_ERROR)
    {
        if (bap_codec_is_lc3(p_codec_id))
        {
            // Unpack LC3 capabilities
            bap_codec_unpack_capa_metadata_lc3(p_capa, metadata_len, p_metadata);
        }
        else
        {
            // Unpack Vendor Codec capabilities
            bap_codec_unpack_capa_metadata_vendor(p_capa, metadata_len, p_metadata);
        }
    }

    return (status);
}
#endif //(GAF_BAP_CAPA_CLI)

bool bap_codec_is_lc3(const gaf_codec_id_t* p_codec_id)
{
    // Is LC3 ?
    bool is_lc3 = false;

    if (p_codec_id->codec_id[0] == GAF_CODEC_TYPE_LC3)
    {
        is_lc3 = true;
    }

    return (is_lc3);
}

#endif //(GAF_BAP)

/// @} BAP_CODEC
