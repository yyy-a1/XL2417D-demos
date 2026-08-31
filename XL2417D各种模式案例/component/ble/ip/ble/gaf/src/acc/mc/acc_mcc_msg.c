/**
 ****************************************************************************************
 *
 * @file acc_mcc_msg.c
 *
 * @brief Audio Content Control - Media Control Client - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_MCC_MSG Audio Content Control - Media Control Client - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ACC_MCC)

#include "gaf_msg_int.h"       // Generic Audio Framework API Message Definitions
#include "acc_mcc_msg.h"       // Audio Content Control Message Definitions (Media Control Client)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t acc_mcc_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Media Control Service Client role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t con_lid,
                                   ke_task_id_t src_id)
{
    // Allocate the response message
    acc_mcc_rsp_t* p_rsp = (acc_mcc_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                        TASK_GAF, sizeof(acc_mcc_rsp_t));

    if (p_rsp != NULL)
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
 * @param[in] cmd_code         Command code
 * @param[in] status           Status
 * @param[in] con_lid          Connection local index
 * @param[in] media_lid        Media local index
 * @param[in] param            Additional parameter
 * @param[in] result           Result
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status,
                                     uint8_t con_lid, uint8_t media_lid, uint8_t param,
                                     uint8_t result)
{
    // Allocate the indication message
    acc_mcc_cmp_evt_t* p_cmp_evt
                    = (acc_mcc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, acc_mcc_msg_task_id,
                                                       TASK_GAF, sizeof(acc_mcc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->media_lid = media_lid;
        p_cmp_evt->u.param = param;
        p_cmp_evt->result = result;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_MCC_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type     Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled or not
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_cfg(uint8_t con_lid, uint8_t media_lid,
                                 uint8_t char_type, uint8_t enabled)
{
    // Allocate the indication message
    acc_mcc_cfg_ind_t* p_ind
                    = (acc_mcc_cfg_ind_t*)ke_msg_alloc(GAF_IND, acc_mcc_msg_task_id,
                                                       TASK_GAF, sizeof(acc_mcc_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_MCC_CFG;
        p_ind->con_lid = con_lid;
        p_ind->media_lid = media_lid;
        p_ind->char_type = char_type;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

#if (GAF_ACC_OTC)
/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_MCC_OBJECT_ID) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type         Characteristic type
 * @param[in] p_obj_id          Pointer to Object Id
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_object_id(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                                       acc_mc_object_id_t* p_obj_id)
{
    // Allocate the indication message
    acc_mcc_object_id_ind_t* p_ind
            = (acc_mcc_object_id_ind_t*)ke_msg_alloc(GAF_IND, acc_mcc_msg_task_id,
                                                     TASK_GAF, sizeof(acc_mcc_object_id_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_MCC_OBJECT_ID;
        p_ind->con_lid = con_lid;
        p_ind->media_lid = media_lid;
        p_ind->char_type = char_type;
        if (p_obj_id != NULL)
        {
            memcpy(&p_ind->obj_id, p_obj_id, sizeof(acc_mc_object_id_t));
        }
        else
        {
            memset(&p_ind->obj_id, 0, sizeof(acc_mc_object_id_t));
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}
#endif //(GAF_ACC_OTC)

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_MCC_TRACK_CHANGED) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_track_changed(uint8_t con_lid, uint8_t media_lid)
{
    // Allocate the indication message
    acc_mcc_track_changed_ind_t* p_ind
            = (acc_mcc_track_changed_ind_t*)ke_msg_alloc(GAF_IND, acc_mcc_msg_task_id,
                                                         TASK_GAF, sizeof(acc_mcc_track_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_MCC_TRACK_CHANGED;
        p_ind->con_lid = con_lid;
        p_ind->media_lid = media_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_MCC_VALUE_LONG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type         Characteristic type
 * @param[in] val_len           Length of value
 * @param[in] p_val             Pointer to value
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_value_long(uint8_t con_lid, uint8_t media_lid,
                                        uint8_t char_type, uint16_t val_len, uint8_t* p_val)
{
    // Size of allocated message
    uint16_t size = sizeof(acc_mcc_value_long_ind_t) + val_len;
    // Allocate the indication message
    acc_mcc_value_long_ind_t* p_ind
            = (acc_mcc_value_long_ind_t*)ke_msg_alloc(GAF_IND, acc_mcc_msg_task_id,
                                                      TASK_GAF, size);

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_MCC_VALUE_LONG;
        p_ind->con_lid = con_lid;
        p_ind->media_lid = media_lid;
        p_ind->char_type = char_type;
        p_ind->val_len = val_len;
        memcpy(&p_ind->val[0], p_val, val_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_MCC_VALUE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] char_type         Characteristic type
 * @param[in] val               Value
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_value(uint8_t con_lid, uint8_t media_lid, uint8_t char_type, uint32_t val)
{
    // Allocate the indication message
    acc_mcc_value_ind_t* p_ind
                = (acc_mcc_value_ind_t*)ke_msg_alloc(GAF_IND, acc_mcc_msg_task_id,
                                                     TASK_GAF, sizeof(acc_mcc_value_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_MCC_VALUE;
        p_ind->con_lid = con_lid;
        p_ind->media_lid = media_lid;
        p_ind->char_type = char_type;
        p_ind->val.val = val;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_MCC_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] media_lid         Media local index
 * @param[in] p_mcs_info        Pointer to Content description structure
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_bond_data(uint8_t con_lid, uint8_t media_lid, acc_mcc_mcs_info_t* p_mcs_info)
{
    // Allocate the indication message
    acc_mcc_bond_data_ind_t* p_ind
                = (acc_mcc_bond_data_ind_t*)ke_msg_alloc(GAF_IND, acc_mcc_msg_task_id,
                                                         TASK_GAF, sizeof(acc_mcc_bond_data_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_MCC_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->media_lid = media_lid;
        memcpy(&p_ind->mcs_info, p_mcs_info, sizeof(acc_mcc_mcs_info_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

#if (GAF_ACC_OTC)
/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_MCC_INCLUDED_SVC) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] shdl              Start handle
 * @param[in] ehdl              End handle
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_included_svc(uint8_t con_lid, uint16_t shdl, uint16_t ehdl)
{
    // Allocate the indication message
    acc_mcc_included_svc_ind_t* p_ind
                = (acc_mcc_included_svc_ind_t*)ke_msg_alloc(GAF_IND, acc_mcc_msg_task_id,
                                                            TASK_GAF, sizeof(acc_mcc_included_svc_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_MCC_INCLUDED_SVC;
        p_ind->con_lid = con_lid;
        p_ind->shdl = shdl;
        p_ind->ehdl = ehdl;

        // Send the message
        ke_msg_send(p_ind);
    }
}
#endif //(GAF_ACC_OTC)

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_MCC_SVC_CHANGED) message
 *
 * @param[in] con_lid           Connection local index
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    acc_mcc_svc_changed_ind_t* p_ind
                = (acc_mcc_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, acc_mcc_msg_task_id,
                                                           TASK_GAF, sizeof(acc_mcc_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ACC_MCC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Media Control Client
__STATIC const acc_mcc_cb_t acc_mcc_msg_cb = {
    .cb_cmp_evt = acc_mcc_msg_cb_cmp_evt,
    .cb_cfg = acc_mcc_msg_cb_cfg,
    .cb_track_changed = acc_mcc_msg_cb_track_changed,
    #if (GAF_ACC_OTC)
    .cb_object_id = acc_mcc_msg_cb_object_id,
    #else
    .cb_object_id = NULL,
    #endif //(GAF_ACC_OTC)
    .cb_value_long = acc_mcc_msg_cb_value_long,
    .cb_value = acc_mcc_msg_cb_value,
    .cb_bond_data = acc_mcc_msg_cb_bond_data,
    #if (GAF_ACC_OTC)
    .cb_included_svc = acc_mcc_msg_cb_included_svc,
    #else
    .cb_included_svc = NULL,
    #endif //(GAF_ACC_OTC)
    .cb_svc_changed = acc_mcc_msg_cb_svc_changed,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCC_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_configure_req_handler(acc_mcc_configure_req_t const* p_req,
                                                ke_task_id_t const src_id)
{
    // Status
    uint16_t status = acc_mcc_configure(&acc_mcc_msg_cb, p_req->pref_mtu);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        acc_mcc_msg_task_id = src_id;
    }

    // Send the response message
    acc_mcc_msg_rsp_send(ACC_MCC_CONFIGURE, status, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_restore_bond_data_req_handler(acc_mcc_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = acc_mcc_restore_bond_data(p_req->con_lid, p_req->nb_media,
                                       (acc_mcc_mcs_info_t*)&p_req->mcs_info);

    // Send the response message
    acc_mcc_msg_rsp_send(ACC_MCC_RESTORE_BOND_DATA, status, p_req->con_lid, acc_mcc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Media Control Client)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    acc_mcc_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, acc_mcc_msg_task_id);
}

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_MCC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_discover_cmd_handler(acc_mcc_discover_cmd_t const* p_cmd)
{
    uint16_t status = acc_mcc_discover(p_cmd->con_lid, p_cmd->nb_mcs_max);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_MCC_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_get_cmd_handler(acc_mcc_get_cmd_t const* p_cmd)
{
    uint16_t status = acc_mcc_get(p_cmd->con_lid, p_cmd->media_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->media_lid, p_cmd->char_type, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_MCC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_get_cfg_cmd_handler(acc_mcc_get_cfg_cmd_t const* p_cmd)
{
    uint16_t status = acc_mcc_get_cfg(p_cmd->con_lid, p_cmd->media_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->media_lid, p_cmd->char_type, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_MCC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_set_cfg_cmd_handler(acc_mcc_set_cfg_cmd_t const* p_cmd)
{
    uint16_t status = acc_mcc_set_cfg(p_cmd->con_lid, p_cmd->media_lid,
                                      p_cmd->char_type, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->media_lid, p_cmd->char_type, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_MCC_SET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_set_cmd_handler(acc_mcc_set_cmd_t const* p_cmd)
{
    uint16_t status = acc_mcc_set(p_cmd->con_lid, p_cmd->media_lid, p_cmd->char_type,
                                  p_cmd->reliable, p_cmd->u.val);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->media_lid, p_cmd->char_type, 0);
    }
}

#if (GAF_ACC_OTC)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_MCC_SET_OBJECT_ID) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_set_object_id_cmd_handler(acc_mcc_set_object_id_cmd_t const* p_cmd)
{
    uint16_t status = acc_mcc_set_object_id(p_cmd->con_lid, p_cmd->media_lid, p_cmd->char_type,
                                            p_cmd->reliable, (acc_mc_object_id_t*)&p_cmd->obj_id);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->media_lid, p_cmd->char_type, 0);
    }
}
#endif //(GAF_ACC_OTC)

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_MCC_CONTROL) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_control_cmd_handler(acc_mcc_control_cmd_t const* p_cmd)
{
    uint16_t status = acc_mcc_control(p_cmd->con_lid, p_cmd->media_lid, p_cmd->opcode,
                                      p_cmd->reliable, p_cmd->u.val);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid,
                               p_cmd->media_lid, p_cmd->opcode, 0);
    }
}

#if (GAF_ACC_OTC)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_MCC_SEARCH) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_search_cmd_handler(acc_mcc_search_cmd_t const* p_cmd)
{
    uint16_t status = acc_mcc_search(p_cmd->con_lid, p_cmd->media_lid, p_cmd->reliable,
                                     p_cmd->param_len, (uint8_t*)&p_cmd->param[0]);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->media_lid, 0, 0);
    }
}
#endif //(GAF_ACC_OTC)

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Media Control Client)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcc_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    acc_mcc_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0, 0, 0);
}


__STATIC void acc_mcc_msg_init(uint8_t init_type)
{
    acc_mcc_msg_task_id = KE_TASK_INVALID;
}

__STATIC void acc_mcc_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (acc_mcc_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ACC_MCC_DISCOVER):
            {
                acc_mcc_msg_discover_cmd_handler((acc_mcc_discover_cmd_t const*)p_cmd);
            } break;

            case (ACC_MCC_GET):
            {
                acc_mcc_msg_get_cmd_handler((acc_mcc_get_cmd_t const*)p_cmd);
            } break;

            case (ACC_MCC_SET_CFG):
            {
                acc_mcc_msg_set_cfg_cmd_handler((acc_mcc_set_cfg_cmd_t const*)p_cmd);
            } break;

            case (ACC_MCC_GET_CFG):
            {
                acc_mcc_msg_get_cfg_cmd_handler((acc_mcc_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (ACC_MCC_SET):
            {
                acc_mcc_msg_set_cmd_handler((acc_mcc_set_cmd_t const*)p_cmd);
            } break;

            #if (GAF_ACC_OTC)
            case (ACC_MCC_SET_OBJECT_ID):
            {
                acc_mcc_msg_set_object_id_cmd_handler((acc_mcc_set_object_id_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_ACC_OTC)

            case (ACC_MCC_CONTROL):
            {
                acc_mcc_msg_control_cmd_handler((acc_mcc_control_cmd_t const*)p_cmd);
            } break;

            #if (GAF_ACC_OTC)
            case (ACC_MCC_SEARCH):
            {
                acc_mcc_msg_search_cmd_handler((acc_mcc_search_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_ACC_OTC)

            default:
            {
                acc_mcc_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void acc_mcc_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ACC_MCC_CONFIGURE)
    {
        acc_mcc_msg_configure_req_handler((acc_mcc_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (acc_mcc_msg_task_id != KE_TASK_INVALID)
        {
            if (p_req->req_code == ACC_MCC_RESTORE_BOND_DATA)
            {
                acc_mcc_msg_restore_bond_data_req_handler((acc_mcc_restore_bond_data_req_t const*)p_req);
            }
            else
            {
                acc_mcc_msg_dflt_req_handler(p_req);
            }
        }
        else
        {
            acc_mcc_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t acc_mcc_msg_cbs =
{
    .cb_init           = acc_mcc_msg_init,
    .cb_req_msg_handler = acc_mcc_msg_req_handler,
    .cb_cmd_msg_handler = acc_mcc_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};


/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* acc_mcc_msg_itf_get(void)
{
    return &(acc_mcc_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ACC_MCC)

/// @} ACC_MCC_MSG
