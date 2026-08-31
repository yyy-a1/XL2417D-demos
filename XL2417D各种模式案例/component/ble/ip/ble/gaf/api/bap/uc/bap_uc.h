/**
 ****************************************************************************************
 *
 * @file bap_uc.h
 *
 * @brief Basic Audio Profile - Unicast - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_UC_H_
#define BAP_UC_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_UC Basic Audio Profile - Unicast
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

/// List of Audio Stream Control Service characteristics
enum bap_uc_char_type
{
    /// ASE Control Point characteristic
    BAP_UC_CHAR_TYPE_CP = 0,
    /// ASE characteristic
    BAP_UC_CHAR_TYPE_ASE,

    BAP_UC_CHAR_TYPE_MAX,
};

/// Operation code values for ASE Control Point characteristic
enum bap_uc_opcode
{
    /// Configure Codec
    BAP_UC_OPCODE_CFG_CODEC = 1,
    BAP_UC_OPCODE_MIN = BAP_UC_OPCODE_CFG_CODEC,
    /// Configure QoS
    BAP_UC_OPCODE_CFG_QOS,
    /// Enable
    BAP_UC_OPCODE_ENABLE,
    /// Receiver Start Ready
    BAP_UC_OPCODE_RX_START_READY,
    /// Disable
    BAP_UC_OPCODE_DISABLE,
    /// Receiver Stop Ready
    BAP_UC_OPCODE_RX_STOP_READY,
    /// Update Metadata
    BAP_UC_OPCODE_UPDATE_METADATA,
    /// Release
    BAP_UC_OPCODE_RELEASE,

    BAP_UC_OPCODE_MAX,
};

/// ASE State values
enum bap_uc_ase_state
{
    /// Idle
    BAP_UC_ASE_STATE_IDLE = 0,
    /// Codec configured
    BAP_UC_ASE_STATE_CODEC_CONFIGURED,
    /// QoS configured
    BAP_UC_ASE_STATE_QOS_CONFIGURED,
    /// Enabling
    BAP_UC_ASE_STATE_ENABLING,
    /// Streaming
    BAP_UC_ASE_STATE_STREAMING,
    /// Disabling
    BAP_UC_ASE_STATE_DISABLING,
    /// Releasing
    BAP_UC_ASE_STATE_RELEASING,

    BAP_UC_ASE_STATE_MAX,
};

/// Response Code values for ASE Control Point characteristic
enum bap_uc_cp_rsp_code
{
    /// Success
    BAP_UC_CP_RSP_CODE_SUCCESS = 0,
    /// Unsupported Opcode
    BAP_UC_CP_RSP_CODE_UNSUPPORTED_OPCODE,
    /// Truncated Operation
    BAP_UC_CP_RSP_CODE_TRUNACTED_OPERATION,
    /// Invalid ASE ID
    BAP_UC_CP_RSP_CODE_INVALID_ASE_ID,
    /// Invalid ASE State Machine Transition
    BAP_UC_CP_RSP_CODE_INVALID_TRANSITION,
    /// Unsupported Audio Capabilities
    BAP_UC_CP_RSP_CODE_UNSUPPORTED_AUDIO_CAPA,
    /// Unsupported Configuration Parameter value
    BAP_UC_CP_RSP_CODE_UNSUPPORTED_CFG_PARAM,
    /// Rejected Configuration Parameter value
    BAP_UC_CP_RSP_CODE_REJECTED_CFG_PARAM,
    /// Invalid Configuration Parameter value
    BAP_UC_CP_RSP_CODE_INVALID_CFG_PARAM,
    /// Unsupported Metadata
    BAP_UC_CP_RSP_CODE_UNSUPPORTED_METADATA,
    /// Rejected Metadata
    BAP_UC_CP_RSP_CODE_REJECTED_METADATA,
    /// Invalid Metadata
    BAP_UC_CP_RSP_CODE_INVALID_METADATA,
    /// Insufficient Resources
    BAP_UC_CP_RSP_CODE_INSUFFICIENT_RESOURCES,
    /// Unspecified Error
    BAP_UC_CP_RSP_CODE_UNSPECIFIED_ERROR,

    BAP_UC_CP_RSP_CODE_MAX,
};

/// Reason values for ASE Control Point characteristic
enum bap_uc_cp_reason
{
    BAP_UC_CP_REASON_MIN = 1,
    /// Direction
    BAP_UC_CP_REASON_DIRECTION = BAP_UC_CP_REASON_MIN,
    /// Codec ID
    BAP_UC_CP_REASON_CODEC_ID,
    /// Codec Specific Configuration Length
    BAP_UC_CP_REASON_CODEC_CFG_LEN,
    /// Codec Specific Configuration
    BAP_UC_CP_REASON_CODEC_CFG,
    /// SDU Interval
    BAP_UC_CP_REASON_SDU_INTERVAL,
    /// Framing
    BAP_UC_CP_REASON_FRAMING,
    /// PHY
    BAP_UC_CP_REASON_PHY,
    /// Maximum SDU Size
    BAP_UC_CP_REASON_MAX_SDU_SIZE,
    /// Retransmission Number
    BAP_UC_CP_REASON_RETX_NB,
    /// Transport Latency
    BAP_UC_CP_REASON_TRANS_LATENCY,
    /// Presentation Delay
    BAP_UC_CP_REASON_PRES_DELAY,
    /// Metadata length
    BAP_UC_CP_REASON_METADATA_LEN,

    BAP_UC_CP_REASON_MAX,
};

/// Target Latency values
enum bap_uc_tgt_latency
{
    BAP_UC_TGT_LATENCY_MIN = 1,

    /// Target lower latency
    BAP_UC_TGT_LATENCY_LOWER = BAP_UC_TGT_LATENCY_MIN,
    /// Target balanced latency and reliability
    BAP_UC_TGT_LATENCY_BALENCED,
    /// Target higher reliability
    BAP_UC_TGT_LATENCY_RELIABLE,

    BAP_UC_TGT_LATENCY_MAX,
};

/// Target PHY values
enum bap_uc_tgt_phy
{
    BAP_UC_TGT_PHY_MIN = 1,

    /// 1M PHY
    BAP_UC_TGT_PHY_1M = BAP_UC_TGT_PHY_MIN,
    /// 2M PHY
    BAP_UC_TGT_PHY_2M,
    /// Coded PHY
    BAP_UC_TGT_PHY_CODED,

    BAP_UC_TGT_PHY_MAX,
};

/// @}

#endif // BAP_UC_H_
