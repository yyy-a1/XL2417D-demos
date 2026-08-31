/**
 ****************************************************************************************
 *
 * @file bap_bc_src.h
 *
 * @brief Basic Audio Profile - Broadcast Source - Native API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_SRC_H_
#define BAP_BC_SRC_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SRC Basic Audio Profile - Broadcast Source - Native API
 * @ingroup BAP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Defines
#include "bap.h"                // Basic Audio Profile Definitions
#include "gap.h"                // GAP Definitions
#include "iap.h"                // IAP Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Basic Audio Profile - Broadcast Source
enum bap_bc_src_cmd_codes
{
    /// Enable Periodic Advertising for a Broadcast Group.
    BAP_BC_SRC_ENABLE_PA       = GAF_CODE(BAP, BC_SRC, 0),
    /// Enable a Broadcast Group.
    BAP_BC_SRC_ENABLE          = GAF_CODE(BAP, BC_SRC, 1),
    /// Start transmission of audio data on either all streams or on a subset of streams within a Broadcast Group.
    BAP_BC_SRC_START_STREAMING = GAF_CODE(BAP, BC_SRC, 2),
    /// Stop transmission of audio data for either all streams or for a subset of streams within a Broadcast Group.
    BAP_BC_SRC_STOP_STREAMING  = GAF_CODE(BAP, BC_SRC, 3),
    /// Disable Periodic Advertising for a Broadcast Group.
    BAP_BC_SRC_DISABLE_PA      = GAF_CODE(BAP, BC_SRC, 4),
    /// Disable a Broadcast Group.
    BAP_BC_SRC_DISABLE         = GAF_CODE(BAP, BC_SRC, 5),
};

/// List of GAF_REQ request codes for Basic Audio Profile - Broadcast Source
enum bap_bc_src_req_codes
{
    /// Add a Broadcast Group.
    BAP_BC_SRC_ADD_GROUP       = GAF_CODE(BAP, BC_SRC, 0),
    /// Configure or reconfigure a Broadcast Group.
    BAP_BC_SRC_SET_GROUP       = GAF_CODE(BAP, BC_SRC, 1),
    /// Configure or reconfigure a Broadcast Subgroup.
    BAP_BC_SRC_SET_SUBGROUP    = GAF_CODE(BAP, BC_SRC, 2),
    /// Configure or reconfigure a Broadcast Stream and set the Broadcast Subgroup it belongs to.
    BAP_BC_SRC_SET_STREAM      = GAF_CODE(BAP, BC_SRC, 3),
    /// Remove a Broadcast Group.
    BAP_BC_SRC_REMOVE_GROUP    = GAF_CODE(BAP, BC_SRC, 4),
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a Broadcast source command has been completed
 *
 * @param[in] cmd_code          Command code (@see enum bap_bc_src_cmd_codes)
 * @param[in] status            Status of command execution (@see enum gaf_err)
 * @param[in] grp_lid           Broadcast group local index
 * @param[in] stream_lid_bf     Stream local index bit field. Meaningful only for
 *                              BAP_BC_SRC_START_STREAMING and BAP_BC_SRC_STOP_STREAMING commands
 ****************************************************************************************
 */
typedef void (*bap_bc_src_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t grp_lid, uint32_t stream_lid_bf);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Basic Audio Profile - Broadcast source role
typedef struct bap_bc_src_cb
{
    /// Callback function called when a command has been completed
    bap_bc_src_cb_cmp_evt cb_cmp_evt;
} bap_bc_src_cb_t;

#if (GAF_BAP_BC_SRC)
/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Add a Broadcast Group.
 *
 * A Broadcast Group may contain one or several Broadcast Subgroup(s). A Broadcast Subgroup
 * may contain one or several Broadcast Stream(s).
 *
 * A local index is allocated for the added Broadcast Group and is returned.
 * Local index for a Broadcast Subgroup belonging to the group (named sgrp_lid in other
 * messages) is in the range [0, nb_streams[.
 *
 * Local index for a Broadcast Stream belonging to the group (named stream_lid in other
 * messages) is in the range [0, nb_streams[.
 *
 * By default, all Broadcast Streams are part of the first Subgroup (sgrp_lid = 0).
 *
 * Broadcast Group shall be configured at least once using @see bap_bc_src_set_group function.
 *
 * A Broadcast Subgroup can be configured using @see bap_bc_src_set_subgroup function.
 *
 * A Broadcast Streams can be configured using @see bap_bc_src_set_stream function.
 *
 *
 * @param[in]  nb_streams        Number of streams in the group.
 *                               At least one stream must be present in the group.
 * @param[in]  nb_subgroups      Number of Subgroups in the Broadcast Group. Cannot be 0.
 * @param[in]  p_grp_param       Pointer to Broadcast Group parameters.
 * @param[in]  p_adv_param       Pointer to Advertising parameters
 * @param[in]  p_per_adv_param   Pointer to Periodic advertising parameters
 * @param[out] p_grp_lid         Pointer at which allocated Group local index is returned
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_src_add_group(uint8_t nb_streams, uint8_t nb_subgroups, const bap_bc_grp_param_t* p_grp_param,
                              const bap_bc_adv_param_t* p_adv_param, const bap_bc_per_adv_param_t* p_per_adv_param,
                              uint8_t* p_grp_lid);

/**
 ****************************************************************************************
 * @brief Remove a Broadcast Group.
 *
 * The Broadcast Group must have been stopped.
 *
 * @param[in]  grp_lid           Group local index
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_src_remove_group(uint8_t grp_lid);

/**
 ****************************************************************************************
 * @brief Configure or reconfigure a Broadcast Group.
 *
 * The Broadcast Group (including the Periodic Advertising) must not be enabled
 * in case of a reconfiguration.
 *
 * @param[in]  grp_lid            Group local index
 * @param[in]  pres_delay_us      Audio output presentation delay in microseconds
 * @param[in]  p_codec_id         Pointer to Codec ID value
 * @param[in]  p_cfg              Pointer to additional Codec Configuration value
 *                                To be casted as @see bap_lc3_cfg_t for LC3.
 * @param[in]  p_metadata         Pointer to additional Metadata value (in LTV format)
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_src_set_group(uint8_t grp_lid, uint32_t pres_delay_us,  const gaf_codec_id_t* p_codec_id,
                              const void* p_cfg, const gaf_ltv_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Configure or reconfigure a Broadcast Subgroup.
 *
 * The Broadcast Group (including the Periodic Advertising) must not be enabled in case of a reconfiguration.
 *  *
 * @param[in]  grp_lid           Group local index
 * @param[in]  sgrp_lid          Subgroup local index
 * @param[in]  p_metadata        Pointer to metadata value for the subgroup (in LTV format)
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_src_set_subgroup(uint8_t grp_lid, uint8_t sgrp_lid, const gaf_ltv_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Configure or reconfigure a Broadcast Stream and set the Broadcast Subgroup
 *        it belongs to.
 *
 * The Broadcast Group (including the Periodic Advertising) must not be enabled in case of
 * a reconfiguration.
 *
 * @param[in]  grp_lid           Group local index
 * @param[in]  stream_lid        Stream local index
 * @param[in]  sgrp_lid          Subgroup local index
 * @param[in]  dp_id             Datapath ID
 * @param[in]  ctl_delay_us      Controller delay in microseconds
 * @param[in]  p_cfg             Pointer to additional Codec Configuration value (in LTV format)
 *
 * @return Function execution status code. (@see enum gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_src_set_stream(uint8_t grp_lid, uint8_t stream_lid, uint8_t sgrp_lid, uint8_t dp_id,
                               uint32_t ctl_delay_us, const gaf_ltv_t* p_cfg);

/**
 ****************************************************************************************
 * @brief Enable Periodic Advertising for a Broadcast Group.
 *
 * @param[in]  grp_lid           Group local index.
 * @param[in]  adv_data_len      Length of additional advertising data.
 * @param[in]  per_adv_data_len  Length of additional periodic advertising data.
 * @param[in]  p_adv_data        Pointer to additional advertising data.
 * @param[in]  p_per_adv_data    Pointer to additional periodic advertising data.
 *
 * @return Function execution status code. (@see enum gaf_err).
 *         If no error, no new function should be executed until @see bap_bc_src_cb_cmp_evt
 *         with BAP_BC_SRC_ENABLE_PA command code  is called.
 ****************************************************************************************
 */
uint16_t bap_bc_src_enable_pa(uint8_t grp_lid, uint8_t adv_data_len, uint8_t per_adv_data_len,
                              const uint8_t* p_adv_data, const uint8_t* p_per_adv_data);

/**
 ****************************************************************************************
 * @brief Disable Periodic Advertising for a Broadcast Group.
 *
 * @param[in]  grp_lid           Group local index
 *
 * @return Function execution status code. (@see enum gaf_err).
 *         If no error, no new function should be executed until @see bap_bc_src_cb_cmp_evt
 *         with BAP_BC_SRC_DISABLE_PA command code  is called.
 ****************************************************************************************
 */
uint16_t bap_bc_src_disable_pa(uint8_t grp_lid);

/**
 ****************************************************************************************
 * @brief Enable a Broadcast Group.
 *
 * @param[in]  grp_lid           Group local index
 * @param[in]  p_bcast_code      Pointer to Broadcast Code, NULL if streams are not encrypted
 *
 * @return Function execution status code. (@see enum gaf_err).
 *         If no error, no new function should be executed until @see bap_bc_src_cb_cmp_evt
 *         with BAP_BC_SRC_ENABLE command code is called.
 ****************************************************************************************
 */
uint16_t bap_bc_src_enable(uint8_t grp_lid, const gaf_bcast_code_t* p_bcast_code);

/**
 ****************************************************************************************
 * @brief Disable a Broadcast Group.
 *
 * Periodic Advertising is also disabled if still enabled when this command is received.
 *
 * @param[in]  grp_lid           Group local index
 *
 * @return Function execution status code. (@see enum gaf_err).
 *         If no error, no new function should be executed until @see bap_bc_src_cb_cmp_evt
 *         with BAP_BC_SRC_DISABLE command code is called.
 ****************************************************************************************
 */
uint16_t bap_bc_src_disable(uint8_t grp_lid);

/**
 ****************************************************************************************
 * @brief Start transmission of audio data on either all streams or on a subset of streams
 *        within a Broadcast Group.
 *
 * @param[in]  grp_lid           Group local index
 * @param[in]  stream_lid_bf     Stream local index bit field indicating for which stream
 *                               streaming must be started. 0xFFFFFFFF means that
 *                               streaming must be started for all BISes
 *
 * @return Function execution status code. (@see enum gaf_err).
 *         If no error, no new function should be executed until @see bap_bc_src_cb_cmp_evt
 *         with BAP_BC_SRC_START_STREAMING command code is called.
 ****************************************************************************************
 */
uint16_t bap_bc_src_start_streaming(uint8_t grp_lid, uint32_t stream_lid_bf);

/**
 ****************************************************************************************
 * @brief Stop transmission of audio data for either all streams or for a subset of
 *        streams within a Broadcast Group.
 *
 * @param[in]  grp_lid           Group local index
 * @param[in]  stream_lid_bf     Stream local index bit field indicating for which stream
 *                               streaming must be stopped. 0xFFFFFFFF means that
 *                               streaming must be stopped for all BISes
 *
 * @return Function execution status code. (@see enum gaf_err).
 *         If no error, no new function should be executed until @see bap_bc_src_cb_cmp_evt
 *         with BAP_BC_SRC_STOP_STREAMING command code is called.
 ****************************************************************************************
 */
uint16_t bap_bc_src_stop_streaming(uint8_t grp_lid, uint32_t stream_lid_bf);

#endif //(GAF_BAP_BC_SRC)

/// @}

#endif // BAP_BC_SRC_H_
