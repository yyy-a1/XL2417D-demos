/**
 ****************************************************************************************
 *
 * @file bap_capa.h
 *
 * @brief Basic Audio Profile - Capabilities - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_CAPA_H_
#define BAP_CAPA_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_CAPA Basic Audio Profile - Capabilities
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap.h"            // Basic Audio Profile Definitions
#include "gaf_inc.h"        // Generic Audio Framework Included Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Characteristic type values for Published Audio Capabilities Service
enum bap_capa_char_type
{
    /// Available Audio Contexts characteristic
    BAP_CAPA_CHAR_TYPE_CONTEXT_AVA = 0,
    /// Supported Audio Contexts characteristic
    BAP_CAPA_CHAR_TYPE_CONTEXT_SUPP,
    /// Sink Audio Locations characteristic
    BAP_CAPA_CHAR_TYPE_LOC_SINK,
    /// Source Audio Locations characteristic
    BAP_CAPA_CHAR_TYPE_LOC_SRC,
    /// PAC characteristic
    BAP_CAPA_CHAR_TYPE_PAC,

    BAP_CAPA_CHAR_TYPE_MAX,
};

/// Audio Locations bit field positions
enum bap_capa_audio_loc_bf_pos
{
    /// Front Left
    BAP_CAPA_LOC_FRONT_LEFT_POS = 0,
    /// Front Right
    BAP_CAPA_LOC_FRONT_RIGHT_POS,
    /// Front Center
    BAP_CAPA_LOC_FRONT_CENTER_POS,
    /// Low Frequency Effect 1
    BAP_CAPA_LOC_LFE1_POS,
    /// Back Left
    BAP_CAPA_LOC_BACK_LEFT_POS,
    /// Back Right
    BAP_CAPA_LOC_BACK_RIGHT_POS,
    /// Front Left Center
    BAP_CAPA_LOC_FRONT_LEFT_CENTER_POS,
    /// Front Right Center
    BAP_CAPA_LOC_FRONT_RIGHT_CENTER_POS,
    /// Back Center
    BAP_CAPA_LOC_BACK_CENTER_POS,
    /// Low Frequency Effect 2
    BAP_CAPA_LOC_LFE2_POS,
    /// Side Left
    BAP_CAPA_LOC_SIDE_LEFT_POS,
    /// Side Right
    BAP_CAPA_LOC_SIDE_RIGHT_POS,
    /// Top Front Left
    BAP_CAPA_LOC_TOP_FRONT_LEFT_POS,
    /// Top Front Right
    BAP_CAPA_LOC_TOP_FRONT_RIGHT_POS,
    /// Top Front Center
    BAP_CAPA_LOC_TOP_FRONT_CENTER_POS,
    /// Top Center
    BAP_CAPA_LOC_TOP_CENTER_POS,
    /// Top Back Left
    BAP_CAPA_LOC_TOP_BACK_LEFT_POS,
    /// Top Back Right
    BAP_CAPA_LOC_TOP_BACK_RIGHT_POS,
    /// Top Side Left
    BAP_CAPA_LOC_TOP_SIDE_LEFT_POS,
    /// Top Side Right
    BAP_CAPA_LOC_TOP_SIDE_RIGHT_POS,
    /// Top Back Center
    BAP_CAPA_LOC_TOP_BACK_CENTER_POS,
    /// Bottom Front Center
    BAP_CAPA_LOC_BOTTOM_FRONT_CENTER_POS,
    /// Bottom Front Left
    BAP_CAPA_LOC_BOTTOM_FRONT_LEFT_POS,
    /// Bottom Front Right
    BAP_CAPA_LOC_BOTTOM_FRONT_RIGHT_POS,
    /// Front Left Wide
    BAP_CAPA_LOC_FRONT_LEFT_WIDE_POS,
    /// Front Right Wide
    BAP_CAPA_LOC_FRONT_RIGHT_WIDE_POS,
    /// Front Left Surround
    BAP_CAPA_LOC_FRONT_LEFT_SURROUND_POS,
    /// Front Right Surround
    BAP_CAPA_LOC_FRONT_RIGHT_SURROUND_POS,
};

/// Sampling Frequency bit field positions
enum bap_capa_samp_freq_pos
{
    /// 8 kHz
    BAP_CAPA_SAMP_FREQ_8_POS = 0,
    /// 16 kHz
    BAP_CAPA_SAMP_FREQ_16_POS,
    /// 24 kHz
    BAP_CAPA_SAMP_FREQ_24_POS,
    /// 32 kHz
    BAP_CAPA_SAMP_FREQ_32_POS,
    /// 44.1 kHz
    BAP_CAPA_SAMP_FREQ_44_1_POS,
    /// 48 kHz
    BAP_CAPA_SAMP_FREQ_48_POS,
};

/// Context type values
enum bap_capa_context_type
{
    /// Supported Audio Contexts
    BAP_CAPA_CONTEXT_TYPE_SUPP = 0,
    /// Available Audio Contexts
    BAP_CAPA_CONTEXT_TYPE_AVA,

    BAP_CAPA_CONTEXT_TYPE_MAX
};

/// @}

#endif // BAP_CAPA_H_
