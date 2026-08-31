/**
 ****************************************************************************************
 *
 * @file capc_msg.c
 *
 * @brief Common Audio Profile - Client - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CAPC_MSG Common Audio Profile - Client - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "capc_msg.h"        // Common Audio Profile Client Message Definitions

#if (GAF_API_MSG && GAF_CAPC)

#include "gaf_msg_int.h"     // Message API Internal Definitions
#include "capc.h"            // Common Audio Profile - Client Definitions

/*
 * EXTERNAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t capc_msg_task_id;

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
 * @param[in] con_lid           Connection local index
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void capc_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t con_lid, ke_task_id_t src_id)
{
    // Allocate the response message
    capc_rsp_t* p_rsp = (capc_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(capc_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_CMP_EVT message
 *
 * @param[in] cmd_code          Command code
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void capc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid)
{
    // Allocate the command complete event message
    capc_cmp_evt_t* p_cmp_evt = (capc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, capc_msg_task_id,
                                                              TASK_GAF, sizeof(capc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CAPC_IND(CAPC_BOND_DATA) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] p_svc_info    Pointer to Service information structure
 * @param[in] csis_shdl     Start handle of included Coordinated Set Identification Service
 * @param[in] csis_ehdl     End handle of included Coordinated Set Identification Service
 ****************************************************************************************
 */
__STATIC void capc_msg_cb_bond_data(uint8_t con_lid, prf_svc_t* p_svc_info, uint16_t csis_shdl, uint16_t csis_ehdl)
{
    // Pointer to indication message
    capc_bond_data_ind_t* p_ind
                = (capc_bond_data_ind_t*)ke_msg_alloc(GAF_IND, capc_msg_task_id,
                                                      TASK_GAF, sizeof(capc_bond_data_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = CAPC_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->svc_info.shdl = p_svc_info->shdl;
        p_ind->svc_info.ehdl = p_svc_info->ehdl;
        p_ind->csis_shdl = csis_shdl;
        p_ind->csis_ehdl = csis_ehdl;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a CAPC_IND(CAPC_SVC_CHANGED) message
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
__STATIC void capc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Pointer to indication message
    capc_svc_changed_ind_t* p_ind
                = (capc_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, capc_msg_task_id,
                                                        TASK_GAF, sizeof(capc_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = CAPC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Common Audio Profile - Unicast Client
__STATIC const capc_cb_t capc_msg_cb = {
    .cb_cmp_evt = capc_msg_cb_cmp_evt,
    .cb_bond_data = capc_msg_cb_bond_data,
    .cb_svc_changed = capc_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(CAPC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command message parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void capc_msg_discover_cmd_handler(capc_discover_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = capc_discover(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        capc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void capc_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    capc_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(CAPC_CONFIGURE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 * @param[in] src_id            Source ID
 ****************************************************************************************
 */
__STATIC void capc_msg_configure_req_handler(capc_configure_req_t const* p_req, ke_task_id_t const src_id)
{
    // Status
    uint16_t status = capc_configure(&capc_msg_cb);

    if (status == GAF_ERR_NO_ERROR)
    {
        capc_msg_task_id = src_id;
    }

    // Send the response
    capc_msg_rsp_send(p_req->req_code, status, 0, capc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(CAPC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void capc_msg_restore_bond_data_req_handler(capc_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = capc_restore_bond_data(p_req->con_lid, (prf_svc_t*)&p_req->svc_info);

    // Send the response
    capc_msg_rsp_send(p_req->req_code, status, p_req->con_lid, capc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void capc_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    capc_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, capc_msg_task_id);
}

__STATIC void capc_msg_init(uint8_t init_type)
{
    capc_msg_task_id = KE_TASK_INVALID;
}

__STATIC void capc_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (capc_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (CAPC_DISCOVER):
            {
                capc_msg_discover_cmd_handler((capc_discover_cmd_t const*)p_cmd);
            } break;

            default:
            {
                capc_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void capc_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == CAPC_CONFIGURE)
    {
        capc_msg_configure_req_handler((capc_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (capc_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (CAPC_RESTORE_BOND_DATA):
                {
                    capc_msg_restore_bond_data_req_handler((capc_restore_bond_data_req_t const*)p_req);
                } break;

                default:
                {
                    capc_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            capc_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t capc_msg_cbs =
{
    .cb_init = capc_msg_init,
    .cb_req_msg_handler = capc_msg_req_handler,
    .cb_cmd_msg_handler = capc_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* capc_msg_itf_get(void)
{
    return &(capc_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_CAPC)

/// @} CAPC_MSG
