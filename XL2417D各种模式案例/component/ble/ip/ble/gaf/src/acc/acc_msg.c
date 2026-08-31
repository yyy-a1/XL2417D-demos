/**
 ****************************************************************************************
 *
 * @file acc_msg.c
 *
 * @brief Audio Content Control - API Messages Handling
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_MSG Audio Content Control - API Messages Handling
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"         // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG)

#include "acc_msg.h"            // Audio Content Control Messages Definitions
#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */
#if (GAF_ACC_TBS)
extern const gaf_msg_cbs_t* acc_tbs_msg_itf_get(void);
#endif // (GAF_ACC_TBS)
#if (GAF_ACC_TBC)
extern const gaf_msg_cbs_t* acc_tbc_msg_itf_get(void);
#endif // (GAF_ACC_TBC)
#if (GAF_ACC_MCS)
extern const gaf_msg_cbs_t* acc_mcs_msg_itf_get(void);
#endif // (GAF_ACC_MCS)
#if (GAF_ACC_MCC)
extern const gaf_msg_cbs_t* acc_mcc_msg_itf_get(void);
#endif // (GAF_ACC_MCC)
#if (GAF_ACC_OTS)
extern const gaf_msg_cbs_t* acc_ots_msg_itf_get(void);
#endif // (GAF_ACC_OTS)
#if (GAF_ACC_OTC)
extern const gaf_msg_cbs_t* acc_otc_msg_itf_get(void);
#endif // (GAF_ACC_OTC)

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
__STATIC uint16_t acc_msg_common_dflt_req_handler(gaf_req_t const* p_req)
{
    return (GAF_ERR_UNKNOWN_REQUEST);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_GET_FEATURES) message
 *
 * @param[in] src_id            Message source task identifier
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_msg_get_features_req_handler(ke_task_id_t const src_id)
{
    // Allocate the response message
    acc_get_features_rsp_t* p_rsp
        = (acc_get_features_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                TASK_GAF, sizeof(acc_get_features_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = ACC_GET_FEATURES;
        p_rsp->status = GAF_ERR_NO_ERROR;
        p_rsp->feat_bf = 0;

        #if (GAF_ACC_TBS)
        SETB(p_rsp->feat_bf, ACC_FEAT_TBS_SUPP, 1);
        #endif //(GAF_ACC_TBS)
        #if (GAF_ACC_TBC)
        SETB(p_rsp->feat_bf, ACC_FEAT_TBC_SUPP, 1);
        #endif //(GAF_ACC_TBC)
        #if (GAF_ACC_MCS)
        SETB(p_rsp->feat_bf, ACC_FEAT_MCS_SUPP, 1);
        #if (GAF_ACC_OTS)
        SETB(p_rsp->feat_bf, ACC_FEAT_OTS_SUPP, 1);
        #endif // (GAF_ACC_OTS)
        #endif //(GAF_ACC_MCS)
        #if (GAF_ACC_MCC)
        #if (GAF_ACC_OTC)
        SETB(p_rsp->feat_bf, ACC_FEAT_OTC_SUPP, 1);
        #endif // (GAF_ACC_OTC)
        SETB(p_rsp->feat_bf, ACC_FEAT_MCC_SUPP, 1);
        #endif //(GAF_ACC_MCC)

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
__STATIC void acc_msg_common_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Status
    uint16_t status;
    // Send response
    bool send_rsp = true;

    switch (p_req->req_code)
    {
        case (ACC_GET_FEATURES):
        {
            acc_msg_get_features_req_handler(src_id);
            send_rsp = false;
        } break;

        default:
        {
            status = acc_msg_common_dflt_req_handler(p_req);
        } break;
    }

    if (send_rsp)
    {
        // Send the response message
        gaf_msg_rsp_send(p_req->req_code, status, GAF_RSP, src_id);
    }
}

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */

// Structure that contains callback handlers
const gaf_msg_cbs_t acc_msg_cbs =
{
    .cb_init           = NULL,
    .cb_req_msg_handler = acc_msg_common_req_handler,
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
__STATIC const gaf_msg_cbs_t* acc_msg_itf_get(void)
{
    return &(acc_msg_cbs);
}

/// Isochronous Access Profile Message handlers callbacks
__STATIC const gaf_msg_itf_t acc_msg_itf[ACC_MODULE_MAX] =
{
    [ACC_MODULE_COMMON] = acc_msg_itf_get,
    #if (GAF_ACC_TBS)
    [ACC_MODULE_TBS]    = acc_tbs_msg_itf_get,
    #else // !(GAF_ACC_TBS)
    [ACC_MODULE_TBS]    = NULL,
    #endif // (GAF_ACC_TBS)
    #if (GAF_ACC_TBC)
    [ACC_MODULE_TBC]    = acc_tbc_msg_itf_get,
    #else // !(GAF_ACC_TBC)
    [ACC_MODULE_TBC]    = NULL,
    #endif // (GAF_ACC_TBC)
    #if (GAF_ACC_MCS)
    [ACC_MODULE_MCS]    = acc_mcs_msg_itf_get,
    #else // !(GAF_ACC_MCS)
    [ACC_MODULE_MCS]    = NULL,
    #endif // (GAF_ACC_MCS)
    #if (GAF_ACC_MCC)
    [ACC_MODULE_MCC]    = acc_mcc_msg_itf_get,
    #else // !(GAF_ACC_MCC)
    [ACC_MODULE_MCC]    = NULL,
    #endif // (GAF_ACC_MCC)
    #if (GAF_ACC_OTS)
    [ACC_MODULE_OTS]    = acc_ots_msg_itf_get,
    #else // !(GAF_ACC_OTS)
    [ACC_MODULE_OTS]    = NULL,
    #endif // (GAF_ACC_OTS)
    #if (GAF_ACC_OTC)
    [ACC_MODULE_OTC]    = acc_otc_msg_itf_get,
    #else // !(GAF_ACC_OTC)
    [ACC_MODULE_OTC]    = NULL,
    #endif // (GAF_ACC_OTC)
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
const gaf_msg_cbs_t* acc_msg_module_itf_get(uint8_t module)
{
    const gaf_msg_cbs_t* p_ret = NULL;
    if ((module < ACC_MODULE_MAX) && (acc_msg_itf[module] != NULL))
    {
        p_ret = acc_msg_itf[module]();
    }
    return (p_ret);
}

#endif //(GAF_API_MSG)

/// @} ACC_MSG
