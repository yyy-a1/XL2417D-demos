/**
 ****************************************************************************************
 *
 * @file arc_msg.h
 *
 * @brief Audio Rendering Control - Definition of Kernel Messages
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_MSG_H_
#define ARC_MSG_H_

/**
 ****************************************************************************************
 * @addtogroup ARC Audio Rendering Control - Definition of Kernel Messages
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"            // GAF Defines
#include "arc.h"            // ARC Definitions

#if (GAF_ARC)

#include "gaf_msg.h"        // Generic Audio Framework API Message Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_REQ request codes
enum arc_msg_req_codes
{
    ARC_GET_FEATURES = GAF_CODE(ARC, COMMON, 0),
};

/// Features bit field meaning
enum arc_msg_feat_bf
{
    /// Volume Control Service Server supported
    ARC_FEAT_VCS_SUPP_POS = 0,
    ARC_FEAT_VCS_SUPP_BIT = CO_BIT(ARC_FEAT_VCS_SUPP_POS),

    /// Volume Control Service Client supported
    ARC_FEAT_VCC_SUPP_POS = 1,
    ARC_FEAT_VCC_SUPP_BIT = CO_BIT(ARC_FEAT_VCC_SUPP_POS),

    /// Audio Input Control Service Server supported
    ARC_FEAT_AICS_SUPP_POS = 2,
    ARC_FEAT_AICS_SUPP_BIT = CO_BIT(ARC_FEAT_AICS_SUPP_POS),

    /// Audio Input Control Service Client supported
    ARC_FEAT_AICC_SUPP_POS = 3,
    ARC_FEAT_AICC_SUPP_BIT = CO_BIT(ARC_FEAT_AICC_SUPP_POS),

    /// Volume Offset Control Service Server supported
    ARC_FEAT_VOCS_SUPP_POS = 4,
    ARC_FEAT_VOCS_SUPP_BIT = CO_BIT(ARC_FEAT_VOCS_SUPP_POS),

    /// Volume Offset Control Service Client supported
    ARC_FEAT_VOCC_SUPP_POS = 5,
    ARC_FEAT_VOCC_SUPP_BIT = CO_BIT(ARC_FEAT_VOCC_SUPP_POS),

    /// Microphone Control Service Server supported
    ARC_FEAT_MICS_SUPP_POS = 6,
    ARC_FEAT_MICS_SUPP_BIT = CO_BIT(ARC_FEAT_MICS_SUPP_POS),

    /// Microphone Control Service Client supported
    ARC_FEAT_MICC_SUPP_POS = 7,
    ARC_FEAT_MICC_SUPP_BIT = CO_BIT(ARC_FEAT_MICC_SUPP_POS),
};

/*
 * API MESSAGES
 ****************************************************************************************
 */

/// Structure for ARC_GET_FEATURES request message
typedef struct arc_get_features_req
{
    /// Request code (@see enum arc_msg_req_codes)
    ///  - ARC_GET_FEATURES
    uint16_t req_code;
} arc_get_features_req_t;

/// Structure for ARC_GET_FEATURES response message
typedef struct arc_get_features_rsp
{
    /// Request code (@see enum arc_msg_req_codes)
    ///  - ARC_GET_FEATURES
    uint16_t req_code;
    /// Status
    uint16_t status;
    /// Features bit field
    uint32_t feat_bf;
} arc_get_features_rsp_t;

#endif //(GAF_ARC)

/// @}

#endif // ARC_MSG_H_
