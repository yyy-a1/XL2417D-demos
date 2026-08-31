/**
 ****************************************************************************************
 *
 * @file arc_msg.c
 *
 * @brief Audio Rendering Control - API Messages Handling
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_MSG Audio Rendering Control - API Messages Handling
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Internal Definitions

#if (GAF_ARC && GAF_API_MSG)

#include "arc_msg.h"            // Audio Rendering Control Messages Definitions
#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_ARC_VCS)
extern const gaf_msg_cbs_t* arc_vcs_msg_itf_get(void);
#endif // (GAF_ARC_VCS)
#if (GAF_ARC_VCC)
extern const gaf_msg_cbs_t* arc_vcc_msg_itf_get(void);
#endif // (GAF_ARC_VCC)
#if (GAF_ARC_AICS)
extern const gaf_msg_cbs_t* arc_aics_msg_itf_get(void);
#endif // (GAF_ARC_AICS)
#if (GAF_ARC_AICC)
extern const gaf_msg_cbs_t* arc_aicc_msg_itf_get(void);
#endif // (GAF_ARC_AICC)
#if (GAF_ARC_VOCS)
extern const gaf_msg_cbs_t* arc_vocs_msg_itf_get(void);
#endif // (GAF_ARC_VOCS)
#if (GAF_ARC_VOCC)
extern const gaf_msg_cbs_t* arc_vocc_msg_itf_get(void);
#endif // (GAF_ARC_VOCC)
#if (GAF_ARC_MICS)
extern const gaf_msg_cbs_t* arc_mics_msg_itf_get(void);
#endif // (GAF_ARC_MICS)
#if (GAF_ARC_MICC)
extern const gaf_msg_cbs_t* arc_micc_msg_itf_get(void);
#endif // (GAF_ARC_MICC)

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */


/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 *
 * @param[in] p_req         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t arc_msg_common_dflt_req_handler(gaf_req_t const* p_req)
{
    return (GAF_ERR_UNKNOWN_REQUEST);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_GET_FEATURES) message
 *
 * @param[in] src_id            Message source task identifier
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void arc_msg_get_features_req_handler(ke_task_id_t const src_id)
{
    // Allocate the response message
    arc_get_features_rsp_t* p_rsp
        = (arc_get_features_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                TASK_GAF, sizeof(arc_get_features_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = ARC_GET_FEATURES;
        p_rsp->status = GAF_ERR_NO_ERROR;
        p_rsp->feat_bf = 0;

        #if (GAF_ARC_VCS)
        SETB(p_rsp->feat_bf, ARC_FEAT_VCS_SUPP, 1);
        #endif //(GAF_ARC_VCS)
        #if (GAF_ARC_VCC)
        SETB(p_rsp->feat_bf, ARC_FEAT_VCC_SUPP, 1);
        #endif //(GAF_ARC_VCC)
        #if (GAF_ARC_AICS)
        SETB(p_rsp->feat_bf, ARC_FEAT_AICS_SUPP, 1);
        #endif //(GAF_ARC_AICS)
        #if (GAF_ARC_AICC)
        SETB(p_rsp->feat_bf, ARC_FEAT_AICC_SUPP, 1);
        #endif //(GAF_ARC_AICC)
        #if (GAF_ARC_VOCS)
        SETB(p_rsp->feat_bf, ARC_FEAT_VOCS_SUPP, 1);
        #endif //(GAF_ARC_VOCS)
        #if (GAF_ARC_VOCC)
        SETB(p_rsp->feat_bf, ARC_FEAT_VOCC_SUPP, 1);
        #endif //(GAF_ARC_VOCC)
        #if (GAF_ARC_MICS)
        SETB(p_rsp->feat_bf, ARC_FEAT_MICS_SUPP, 1);
        #endif //(GAF_ARC_MICS)
        #if (GAF_ARC_MICC)
        SETB(p_rsp->feat_bf, ARC_FEAT_MICC_SUPP, 1);
        #endif //(GAF_ARC_MICC)

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for common GAF_REQ message
 *
 * @param[in] p_req             Pointer to request parameters
 * @param[in] src_id            Message source task identifier
 ****************************************************************************************
 */
__STATIC void arc_msg_common_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Status
    uint16_t status;
    // Send response
    bool send_rsp = true;

    switch (p_req->req_code)
    {
        case (ARC_GET_FEATURES):
        {
            arc_msg_get_features_req_handler(src_id);
            send_rsp = false;
        } break;

        default:
        {
            status = arc_msg_common_dflt_req_handler(p_req);
        } break;
    }

    if (send_rsp)
    {
        // Send the response message
        gaf_msg_rsp_send(p_req->req_code, status, GAF_RSP, src_id);
    }
}


/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */


/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */


/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */

// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t arc_msg_cbs =
{
    .cb_init           = NULL,
    .cb_req_msg_handler = arc_msg_common_req_handler,
    .cb_cmd_msg_handler = NULL,
    .cb_cfm_msg_handler = NULL,
};


/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
__STATIC const gaf_msg_cbs_t* arc_msg_itf_get(void)
{
    return &(arc_msg_cbs);
}


/// Isochronous Access Profile Message handlers callbacks
__STATIC const gaf_msg_itf_t arc_msg_itf[ARC_MODULE_MAX] =
{
    [ARC_MODULE_COMMON]  = arc_msg_itf_get,
    #if (GAF_ARC_VCS)
    [ARC_MODULE_VCS]     = arc_vcs_msg_itf_get,
    #else // !(GAF_ARC_VCS)
    [ARC_MODULE_VCS]     = NULL,
    #endif // (GAF_ARC_VCS)
    #if (GAF_ARC_VCC)
    [ARC_MODULE_VCC]     = arc_vcc_msg_itf_get,
    #else // !(GAF_ARC_VCC)
    [ARC_MODULE_VCC]     = NULL,
    #endif // (GAF_ARC_VCC)
    #if (GAF_ARC_AICS)
    [ARC_MODULE_AICS]    = arc_aics_msg_itf_get,
    #else // !(GAF_ARC_AICS)
    [ARC_MODULE_AICS]    = NULL,
    #endif // (GAF_ARC_AICS)
    #if (GAF_ARC_AICC)
    [ARC_MODULE_AICC]    = arc_aicc_msg_itf_get,
    #else // !(GAF_ARC_AICC)
    [ARC_MODULE_AICC]    = NULL,
    #endif // (GAF_ARC_AICC)
    #if (GAF_ARC_VOCS)
    [ARC_MODULE_VOCS]    = arc_vocs_msg_itf_get,
    #else // !(GAF_ARC_VOCS)
    [ARC_MODULE_VOCS]    = NULL,
    #endif // (GAF_ARC_VOCS)
    #if (GAF_ARC_VOCC)
    [ARC_MODULE_VOCC]    = arc_vocc_msg_itf_get,
    #else // !(GAF_ARC_VOCC)
    [ARC_MODULE_VOCC]    = NULL,
    #endif // (GAF_ARC_VOCC)
    #if (GAF_ARC_MICS)
    [ARC_MODULE_MICS]    = arc_mics_msg_itf_get,
    #else // !(GAF_ARC_MICS)
    [ARC_MODULE_MICS]    = NULL,
    #endif // (GAF_ARC_MICS)
    #if (GAF_ARC_MICC)
    [ARC_MODULE_MICC]    = arc_micc_msg_itf_get,
    #else // !(GAF_ARC_MICC)
    [ARC_MODULE_MICC]    = NULL,
    #endif // (GAF_ARC_MICC)
};

/*
 * EXTERNAL FUNCTION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * Get message interface for specific module in a layer
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* arc_msg_module_itf_get(uint8_t module)
{
    const gaf_msg_cbs_t* p_ret = NULL;
    if ((module < ARC_MODULE_MAX) && (arc_msg_itf[module] != NULL))
    {
        p_ret = arc_msg_itf[module]();
    }
    return (p_ret);
}
#endif //(GAF_ARC && GAF_API_MSG)

/// @} ARC_MSG
