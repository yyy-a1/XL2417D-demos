/**
 ****************************************************************************************
 *
 * @file caps_msg.c
 *
 * @brief Common Audio Profile - Server - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CAPS_MSG Common Audio Profile - Server - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "caps_msg.h"        // Common Audio Profile Server Message Definitions

#if (GAF_API_MSG && GAF_CAPS)

#include "gaf_msg_int.h"     // Generic Audio Framework API Message Definitions
#include "caps.h"            // Common Audio Profile - Server Definitions

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t caps_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void caps_msg_rsp_send(uint16_t req_code, uint16_t status, ke_task_id_t src_id)
{
    // Allocate the response message
    caps_rsp_t* p_rsp = (caps_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(caps_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(CAPS_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void caps_msg_configure_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Status
    uint16_t status = caps_configure();

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        caps_msg_task_id = src_id;
    }

    // Send the response message
    caps_msg_rsp_send(p_req->req_code, status, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(CAPS_ENABLE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void caps_msg_enable_req_handler(caps_enable_req_t const*p_req)
{
    uint16_t status = caps_enable(p_req->set_lid);

    // Send the response message
    caps_msg_rsp_send(p_req->req_code, status, caps_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void caps_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    caps_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, caps_msg_task_id);
}

__STATIC void caps_msg_init(uint8_t init_type)
{
    caps_msg_task_id = KE_TASK_INVALID;
}

__STATIC void caps_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == CAPS_CONFIGURE)
    {
        caps_msg_configure_req_handler(p_req, src_id);
    }
    else
    {
        if (caps_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (CAPS_ENABLE):
                {
                    caps_msg_enable_req_handler((caps_enable_req_t const*)p_req);
                } break;

                default:
                {
                    caps_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            caps_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, src_id);
        }
    }
}



/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t caps_msg_cbs =
{
    .cb_init = caps_msg_init,
    .cb_req_msg_handler = caps_msg_req_handler,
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
const gaf_msg_cbs_t* caps_msg_itf_get(void)
{
    return &(caps_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_CAPS)

/// @} CAPS_MSG
