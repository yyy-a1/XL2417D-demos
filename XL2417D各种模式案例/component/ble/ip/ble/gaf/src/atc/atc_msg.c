/**
 ****************************************************************************************
 *
 * @file atc_msg.c
 *
 * @brief Audio Topology Control - API Messages Handling
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ATC_MSG Audio Topology Control - API Messages Handling
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG)

#include "atc_msg.h"            // Audio Topology Control Messages Definitions
#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_ATC_RAAS)
/// Handlers in atc_msg_raas.c
extern const gaf_msg_cbs_t* atc_msg_raas_itf_get(void);
#endif //(GAF_ATC_RAAS)
#if (GAF_ATC_RAAC)
/// Handlers in atc_msg_raac.c
extern const gaf_msg_cbs_t* atc_msg_raac_itf_get(void);
#endif //(GAF_ATC_RAAC)
#if (GAF_ATC_CSISM)
/// Handlers in atc_csism_msg.c
extern const gaf_msg_cbs_t* atc_csism_msg_itf_get(void);
#endif //(GAF_ATC_CSISM)
#if (GAF_ATC_CSISC)
/// Handlers in atc_csisc_msg.c
extern const gaf_msg_cbs_t* atc_csisc_msg_itf_get(void);
#endif //(GAF_ATC_CSISC)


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
__STATIC uint16_t atc_msg_common_dflt_req_handler(gaf_req_t const* p_req)
{
    return (GAF_ERR_UNKNOWN_REQUEST);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ATC_GET_FEATURES) message
 *
 * @param[in] src_id            Message source task identifier
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void atc_msg_get_features_req_handler(ke_task_id_t const src_id)
{
    // Allocate the response message
    atc_get_features_rsp_t* p_rsp
        = (atc_get_features_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                TASK_GAF, sizeof(atc_get_features_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = ATC_GET_FEATURES;
        p_rsp->status = GAF_ERR_NO_ERROR;
        p_rsp->feat_bf = 0;

        #if (GAF_ATC_RAAS)
        SETB(p_rsp->feat_bf, ATC_FEAT_RAAS_SUPP, 1);
        #endif //(GAF_ATC_RAAS)
        #if (GAF_ATC_RAAC)
        SETB(p_rsp->feat_bf, ATC_FEAT_RAAC_SUPP, 1);
        #endif //(GAF_ATC_RAAC)
        #if (GAF_ATC_CSISM)
        SETB(p_rsp->feat_bf, ATC_FEAT_CSISM_SUPP, 1);
        #endif //(GAF_ATC_CSISM)
        #if (GAF_ATC_CSISC)
        SETB(p_rsp->feat_bf, ATC_FEAT_CSISC_SUPP, 1);
        #endif //(GAF_ATC_CSISC)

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
__STATIC void atc_msg_common_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Status
    uint16_t status;
    // Send response
    bool send_rsp = true;

    switch (p_req->req_code)
    {
        case (ATC_GET_FEATURES):
        {
            atc_msg_get_features_req_handler(src_id);
            send_rsp = false;
        } break;

        default:
        {
            status = atc_msg_common_dflt_req_handler(p_req);
        } break;
    }

    if (send_rsp)
    {
        // Send the response message
        gaf_msg_rsp_send(p_req->req_code, status, GAF_RSP, src_id);
    }
}



/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */


/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t atc_msg_cbs =
{
    .cb_init           = NULL,
    .cb_req_msg_handler = atc_msg_common_req_handler,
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
__STATIC const gaf_msg_cbs_t* atc_msg_itf_get(void)
{
    return &(atc_msg_cbs);
}

/// Isochronous Access Profile Message handlers callbacks
__STATIC const gaf_msg_itf_t atc_msg_itf[ATC_MODULE_MAX] =
{
    [ATC_MODULE_COMMON]  = atc_msg_itf_get,
    #if (GAF_ATC_RAAS)
    [ATC_MODULE_RAAS]    = atc_msg_raas_itf_get,
    #else // !(GAF_ATC_RAAS)
    [ATC_MODULE_RAAS]    = NULL,
    #endif // (GAF_ATC_RAAS)
    #if (GAF_ATC_RAAC)
    [ATC_MODULE_RAAC]    = atc_msg_raac_itf_get,
    #else // !(GAF_ATC_RAAC)
    [ATC_MODULE_RAAC]    = NULL,
    #endif // (GAF_ATC_RAAC)
    #if (GAF_ATC_CSISM)
    [ATC_MODULE_CSISM]   = atc_csism_msg_itf_get,
    #else // !(GAF_ATC_CSISM)
    [ATC_MODULE_CSISM]   = NULL,
    #endif // (GAF_ATC_CSISM)
    #if (GAF_ATC_CSISC)
    [ATC_MODULE_CSISC]   = atc_csisc_msg_itf_get,
    #else // !(GAF_ATC_CSISC)
    [ATC_MODULE_CSISC]   = NULL,
    #endif // (GAF_ATC_CSISC)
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
const gaf_msg_cbs_t* atc_msg_module_itf_get(uint8_t module)
{
    const gaf_msg_cbs_t* p_ret = NULL;
    if ((module < ATC_MODULE_MAX) && (atc_msg_itf[module] != NULL))
    {
        p_ret = atc_msg_itf[module]();
    }
    return (p_ret);
}

#endif //(GAF_API_MSG)

/// @} ATC_MSG
