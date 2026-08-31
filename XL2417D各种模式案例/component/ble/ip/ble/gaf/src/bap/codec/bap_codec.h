/**
 ****************************************************************************************
 *
 * @file bap_codec.h
 *
 * @brief Basic Audio Profile - Codec API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef _BAP_CODEC_H_
#define _BAP_CODEC_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_CODEC
 * @ingroup BAP
 * @brief Basic Audio Profile - Codec API
 *
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "gaf_cfg.h" // GAF configuration

#if (GAF_BAP)

#include "gaf.h"     // GAF types
#include "bap.h"     // BAP types

/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Check if a list of values in LTV format is properly formatted
 *
 * @param[in] data_len      Length of data
 * @param[in] p_data        Pointer to data
 *
 * @return An error status
 *  - GAF_ERR_NO_ERROR if data is properly formatted
 *  - GAF_ERR_INVALID_PARAM if data is not properly formatted
 ****************************************************************************************
 */
uint16_t bap_codec_check_ltv(uint8_t data_len, const uint8_t* p_data);

/**
 ****************************************************************************************
 * @brief Retrieve length of codec configuration in LTV format
 *
 * @param[in] p_codec_id    Pointer to Codec ID
 * @param[in] p_cfg         Pointer to Codec configuration data
 *
 * @return Length of codec configuration in LTV format
 ****************************************************************************************
 */
uint8_t bap_codec_get_ltv_len_cfg(const gaf_codec_id_t* p_codec_id, const void* p_cfg);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint8_t bap_codec_get_ltv_len_metadata_cfg(const bap_metadata_cfg_t* p_metadata);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_pack_cfg(const gaf_codec_id_t* p_codec_id, const void* p_cfg, uint8_t** pp_cfg_packed,
                            uint8_t* p_len_cfg_packed);

/**
 ****************************************************************************************
 * Pack the codec configuration to LTV format.
 *   -> A memory block is allocated by this function
 *
 * @param[in]  p_codec_id   Pointer to the Codec ID
 * @param[in]  p_cfg        Pointer to the Code configuration structure
 * @param[out] pp_ltv_cfg   Pointer to the output result
 *
 * @return Status of the function execution (@see gaf_err)
 ****************************************************************************************
 */
uint16_t bap_codec_pack_cfg_ltv(const gaf_codec_id_t* p_codec_id, const void* p_cfg, gaf_ltv_t** pp_ltv_cfg);


/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_pack_cfg_metadata(bap_metadata_cfg_t* p_metadata, uint8_t* p_data, uint8_t* p_len_packed);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_unpack_cfg(gaf_codec_id_t* p_codec_id, uint8_t data_len, uint8_t* p_data, void* p_params,
                              void* p_cfg);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_unpack_cfg_metadata(bap_metadata_cfg_ptr_t* p_metadata, uint8_t metadata_len, uint8_t* p_data);

/**
 ****************************************************************************************
 * @brief Check QoS Requirements values
 *
 * @param[in] p_qos_req     Pointer to QoS Requirements structure
 *
 * @return An error status
 *  - GAF_ERR_NO_ERROR if all provided values are valid
 *  - GAF_ERR_INVALID_PARAM if an invalid value has been detected
 ****************************************************************************************
 */
uint16_t bap_codec_check_qos_req(bap_qos_req_t* p_qos_req);

/**
 ****************************************************************************************
 * @brief Check QoS Configuration values
 *
 * @param[in] p_qos_cfg     Pointer to QoS Configuration structure
 *
 * @return An error status
 *  - GAF_ERR_NO_ERROR if all provided values are valid
 *  - GAF_ERR_INVALID_PARAM if an invalid value has been detected
 ****************************************************************************************
 */
uint16_t bap_codec_check_qos_cfg(bap_qos_cfg_t* p_qos_cfg);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_check_cfg(gaf_codec_id_t* p_codec_id, void* p_cfg);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_check_params(gaf_codec_id_t* p_codec_id, void* p_params);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_check_cfg_metadata(bap_metadata_cfg_t* p_metadata);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_check_cfg_metadata_ptr(bap_metadata_cfg_ptr_t* p_metadata);


/**
 ****************************************************************************************
 * @brief Check if a Codec ID is Codec ID for LC3
 *
 * @param[in] p_codec_id        Pointer to Codec ID
 *
 * @return True if Codec ID is for LC3, else false
 ****************************************************************************************
 */
bool bap_codec_is_lc3(const gaf_codec_id_t* p_codec_id);

#if (GAF_BAP_CAPA_SRV || GAF_BAP_CAPA_CLI)
/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_check_capa(const gaf_codec_id_t* p_codec_id, const void* p_capa, uint16_t* p_ltv_len);
#endif //(GAF_BAP_CAPA_SRV || GAF_BAP_CAPA_CLI)

#if (GAF_BAP_CAPA_SRV)
/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint8_t bap_codec_pack_capa(const gaf_codec_id_t* p_codec_id, uint8_t* p_data, const void* p_capa);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint8_t bap_codec_pack_capa_metadata(const gaf_codec_id_t* p_codec_id, uint8_t* p_data, const void* p_capa);
#endif //(GAF_BAP_CAPA_SRV)

#if (GAF_BAP_CAPA_CLI)
/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_unpack_capa(const gaf_codec_id_t* p_codec_id, void* p_capa, uint8_t codec_capa_len,
                               const uint8_t *p_codec_capa);

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
uint16_t bap_codec_unpack_capa_metadata(const gaf_codec_id_t* p_codec_id, void* p_capa, uint8_t metadata_len,
                                        const uint8_t *p_metadata);
#endif //(GAF_BAP_CAPA_CLI)

#endif // (GAF_BAP)

/// @} BAP_CODEC

#endif // BAP_CODEC_H_
