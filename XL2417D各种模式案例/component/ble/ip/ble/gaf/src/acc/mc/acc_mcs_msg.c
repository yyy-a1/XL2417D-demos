/**
 ****************************************************************************************
 *
 * @file acc_mcs_msg.c
 *
 * @brief Audio Content Control - Media Control Server - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_MCS_MSG Audio Content Control - Media Control Server - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ACC_MCS)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#include "acc_mcs_msg.h"        // Audio Content Control Message Definitions (Media Control Server)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t acc_mcs_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Media Control Service - Server role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] media_lid         Media local index
 * @param[in] param             Additional parameter
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t media_lid,
                                   uint8_t param, ke_task_id_t src_id)
{
    // Allocate the response message
    acc_mcs_rsp_t* p_rsp = (acc_mcs_rsp_t*)ke_msg_alloc(GAF_RSP, src_id,
                                                        TASK_GAF, sizeof(acc_mcs_rsp_t));

    if (p_rsp)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->media_lid = media_lid;
        p_rsp->param.param = param;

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
 * @brief Send a GAF_IND(ACC_MCS_BOND_DATA) message
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_cb_bond_data(uint8_t media_lid, uint8_t con_lid, uint32_t cli_cfg_bf)
{
    // Allocate the indication message
    acc_mcs_cfg_ind_t* p_ind
                    = (acc_mcs_cfg_ind_t*)ke_msg_alloc(GAF_IND, acc_mcs_msg_task_id,
                                                       TASK_GAF, sizeof(acc_mcs_cfg_ind_t));

    if (p_ind)
    {
        p_ind->ind_code = ACC_MCS_BOND_DATA;
        p_ind->media_lid = media_lid;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_MCS_SET_OBJECT_ID) message
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] p_obj_id      Pointer to Object ID
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_cb_set_object_id_req(uint8_t media_lid, uint8_t con_lid,
                                               uint8_t char_type, acc_mc_object_id_t* p_obj_id)
{
    // Allocate the indication message
    acc_mcs_set_object_id_req_ind_t* p_req_ind
        = (acc_mcs_set_object_id_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_mcs_msg_task_id,
                                                         TASK_GAF, sizeof(acc_mcs_set_object_id_req_ind_t));

    if (p_req_ind)
    {
        p_req_ind->req_ind_code = ACC_MCS_SET_OBJECT_ID_RI;
        p_req_ind->media_lid = media_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->char_type = char_type;
        memcpy(&p_req_ind->obj_id, p_obj_id, sizeof(acc_mc_object_id_t));

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_MCS_SEARCH) message
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] param_len     Length of Search Parameters value
 * @param[in] p_param       Pointer to Search Parameters value
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_cb_search_req(uint8_t media_lid, uint8_t con_lid,
                                        uint8_t param_len, uint8_t* p_param)
{
    // Allocate the indication message
    acc_mcs_search_req_ind_t* p_req_ind
        = (acc_mcs_search_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_mcs_msg_task_id,
                                                  TASK_GAF, sizeof(acc_mcs_search_req_ind_t) + param_len);

    if (p_req_ind)
    {
        p_req_ind->req_ind_code = ACC_MCS_SEARCH;
        p_req_ind->media_lid = media_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->param_len = param_len;
        memcpy(&p_req_ind->param[0], p_param, param_len);

        // Send the message
        ke_msg_send(p_req_ind);
    }
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_MCS_CONTROL) message
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] opcode        Operation code
 * @param[in] val           Value
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_cb_control_req(uint8_t media_lid, uint8_t con_lid,
                                         uint8_t opcode, uint32_t val)
{
    // Allocate the indication message
    acc_mcs_control_req_ind_t* p_req_ind
        = (acc_mcs_control_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_mcs_msg_task_id,
                                                   TASK_GAF, sizeof(acc_mcs_control_req_ind_t));

    if (p_req_ind)
    {
        p_req_ind->req_ind_code = ACC_MCS_CONTROL;
        p_req_ind->media_lid = media_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->opcode = opcode;
        p_req_ind->val.val = val;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_MCS_GET) message
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] token         Token
 * @param[in] offset        Offset
 * @param[in] length        Maximum length
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_cb_get_req(uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                                     uint16_t token, uint16_t offset, uint16_t length)
{
    // Allocate the indication message
    acc_mcs_get_req_ind_t* p_req_ind
            = (acc_mcs_get_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_mcs_msg_task_id,
                                                   TASK_GAF, sizeof(acc_mcs_get_req_ind_t));

    if (p_req_ind)
    {
        p_req_ind->req_ind_code = ACC_MCS_GET;
        p_req_ind->media_lid = media_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->char_type = char_type;
        p_req_ind->token = token;
        p_req_ind->offset = offset;
        p_req_ind->length = length;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_MCS_GET_POSITION) message
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] token         Token
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_cb_get_position_req(uint8_t media_lid, uint8_t con_lid, uint16_t token)
{
    // Allocate the indication message
    acc_mcs_get_position_req_ind_t* p_req_ind
            = (acc_mcs_get_position_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_mcs_msg_task_id,
                                                            TASK_GAF, sizeof(acc_mcs_get_position_req_ind_t));

    if (p_req_ind)
    {
        p_req_ind->req_ind_code = ACC_MCS_GET_POSITION;
        p_req_ind->media_lid = media_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->token = token;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_MCS_SET) message
 *
 * @param[in] media_lid     Media local index
 * @param[in] con_lid       Connection local index
 * @param[in] char_type     Characteristic type
 * @param[in] val           Value
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_cb_set_req(uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                                     uint32_t val)
{
    // Allocate the indication message
    acc_mcs_set_req_ind_t* p_req_ind
            = (acc_mcs_set_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_mcs_msg_task_id,
                                                   TASK_GAF, sizeof(acc_mcs_set_req_ind_t));

    if (p_req_ind)
    {
        p_req_ind->req_ind_code = ACC_MCS_SET_RI;
        p_req_ind->media_lid = media_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->char_type = char_type;
        p_req_ind->param.param = val;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Media Control Server
__STATIC const acc_mcs_cb_t acc_mcs_msg_cb = {
    .cb_bond_data = acc_mcs_msg_cb_bond_data,
    #if (GAF_ACC_OTS)
    .cb_set_object_id_req = acc_mcs_msg_cb_set_object_id_req,
    .cb_search_req = acc_mcs_msg_cb_search_req,
    #else
    .cb_set_object_id_req = NULL,
    .cb_search_req = NULL,
    #endif //(GAF_ACC_OTS)
    .cb_control_req = acc_mcs_msg_cb_control_req,
    .cb_get_req = acc_mcs_msg_cb_get_req,
    .cb_get_position_req = acc_mcs_msg_cb_get_position_req,
    .cb_set_req = acc_mcs_msg_cb_set_req,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_configure_req_handler(acc_mcs_configure_req_t const* p_req,
                                                ke_task_id_t const src_id)
{
    // Status
    uint16_t status = acc_mcs_configure(p_req->nb_mcs, &acc_mcs_msg_cb, p_req->pref_mtu);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        acc_mcs_msg_task_id = src_id;
    }

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, 0, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_ADD) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_add_req_handler(acc_mcs_add_req_t const* p_req)
{
    // Media local index
    uint8_t media_lid;
    // Status
    uint16_t status = acc_mcs_add(p_req->cfg_bf, p_req->playing_order_supp_bf, p_req->ots_shdl,
                                  p_req->ots_ehdl, p_req->ccid,
                                  (acc_mc_object_id_t*)&p_req->icon_obj_id,
                                  p_req->nb_att_rsvd, &media_lid);

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, media_lid, 0, acc_mcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_ENABLE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_enable_req_handler(acc_mcs_enable_req_t const* p_req)
{
    uint16_t status = acc_mcs_enable();

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, 0, 0, acc_mcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_restore_bond_data_req_handler(acc_mcs_restore_bond_data_req_t const* p_req)
{
    uint16_t status = acc_mcs_restore_bond_data(p_req->media_lid, p_req->con_lid, p_req->cli_cfg_bf);

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, p_req->media_lid, p_req->con_lid,
                         acc_mcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_SET) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_set_req_handler(acc_mcs_set_req_t const* p_req)
{
    uint16_t status = acc_mcs_set(p_req->media_lid, p_req->char_type, p_req->val.val);

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, p_req->media_lid, p_req->char_type,
                         acc_mcs_msg_task_id);
}

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_SET_OBJECT_ID) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_set_object_id_req_handler(acc_mcs_set_object_id_req_t const* p_req)
{
    uint16_t status = acc_mcs_set_object_id(p_req->media_lid,
                                            (acc_mc_object_id_t*)&p_req->obj_id);

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, p_req->media_lid, 0,
                         acc_mcs_msg_task_id);
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_SET_PLAYER_NAME) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_set_player_name_req_handler(acc_mcs_set_player_name_req_t const* p_req)
{
    uint16_t status = acc_mcs_set_player_name(p_req->media_lid, p_req->name_len,
                                              (uint8_t*)&p_req->name[0]);

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, p_req->media_lid, 0, acc_mcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_ACTION) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_action_req_handler(acc_mcs_action_req_t const* p_req)
{
    // Status
    uint16_t status = acc_mcs_action(p_req->media_lid, p_req->action, p_req->track_pos,
                                     p_req->seeking_speed);

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, p_req->media_lid, 0,
                         acc_mcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_MCS_TRACK_CHANGE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_track_change_req_handler(acc_mcs_track_change_req_t const* p_req)
{
    uint16_t status = acc_mcs_track_change(p_req->media_lid, p_req->track_dur,
                                           (acc_mc_object_id_t*)&p_req->segments_obj_id,
                                           (acc_mc_object_id_t*)&p_req->current_obj_id,
                                           (acc_mc_object_id_t*)&p_req->next_obj_id,
                                           (acc_mc_object_id_t*)&p_req->group_obj_id,
                                           (acc_mc_object_id_t*)&p_req->parent_obj_id,
                                           p_req->title_len, (uint8_t*)&p_req->title[0]);

    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, status, p_req->media_lid, 0,
                         acc_mcs_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Media Control Server)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    acc_mcs_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0, acc_mcs_msg_task_id);
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_MCS_SET_OBJECT_ID) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_set_object_id_cfm_handler(acc_mcs_set_object_id_cfm_t const* p_cfm)
{
    acc_mcs_cfm_set(p_cfm->status, p_cfm->media_lid, 0);
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_MCS_CONTROL) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_control_cfm_handler(acc_mcs_control_cfm_t const* p_cfm)
{
    acc_mcs_cfm_control(p_cfm->media_lid, p_cfm->result,
                        p_cfm->action, p_cfm->track_pos, p_cfm->seeking_speed);
}

#if (GAF_ACC_OTS)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_MCS_SEARCH) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_search_cfm_handler(acc_mcs_search_cfm_t const* p_cfm)
{
    acc_mcs_cfm_search(p_cfm->status, p_cfm->media_lid, (acc_mc_object_id_t*)&p_cfm->obj_id);
}
#endif //(GAF_ACC_OTS)

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_MCS_GET) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_get_cfm_handler(acc_mcs_get_cfm_t const* p_cfm)
{
    acc_mcs_cfm_get(p_cfm->status, p_cfm->media_lid, p_cfm->con_lid, p_cfm->char_type,
                    p_cfm->token, p_cfm->length, (uint8_t*)&p_cfm->val[0]);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_MCS_GET_POSITION) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_get_position_cfm_handler(acc_mcs_get_position_cfm_t const* p_cfm)
{
    acc_mcs_cfm_get_position(p_cfm->status, p_cfm->media_lid, p_cfm->con_lid, p_cfm->token,
                             p_cfm->track_pos);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_MCS_SET) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_set_cfm_handler(acc_mcs_set_cfm_t const* p_cfm)
{
    acc_mcs_cfm_set(p_cfm->status, p_cfm->media_lid, p_cfm->val.val);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message (Media Control Server)
 *
 * @param[in] p_cfm         Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void acc_mcs_msg_dflt_cfm_handler(gaf_cfm_t const* p_cfm)
{
}

__STATIC void acc_mcs_msg_init(uint8_t init_type)
{
    acc_mcs_msg_task_id = KE_TASK_INVALID;
}

__STATIC void acc_mcs_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ACC_MCS_CONFIGURE)
    {
        acc_mcs_msg_configure_req_handler((acc_mcs_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (acc_mcs_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ACC_MCS_ADD):
                {
                    acc_mcs_msg_add_req_handler((acc_mcs_add_req_t const*)p_req);
                } break;

                case (ACC_MCS_ENABLE):
                {
                    acc_mcs_msg_enable_req_handler((acc_mcs_enable_req_t const*)p_req);
                } break;

                case (ACC_MCS_RESTORE_BOND_DATA):
                {
                    acc_mcs_msg_restore_bond_data_req_handler((acc_mcs_restore_bond_data_req_t const*)p_req);
                } break;

                case (ACC_MCS_SET):
                {
                    acc_mcs_msg_set_req_handler((acc_mcs_set_req_t const*)p_req);
                } break;

                #if (GAF_ACC_OTS)
                case (ACC_MCS_SET_OBJECT_ID):
                {
                    acc_mcs_msg_set_object_id_req_handler((acc_mcs_set_object_id_req_t const*)p_req);
                } break;
                #endif //(GAF_ACC_OTS)

                case (ACC_MCS_SET_PLAYER_NAME):
                {
                    acc_mcs_msg_set_player_name_req_handler((acc_mcs_set_player_name_req_t const*)p_req);
                } break;

                case (ACC_MCS_ACTION):
                {
                    acc_mcs_msg_action_req_handler((acc_mcs_action_req_t const*)p_req);
                } break;

                case (ACC_MCS_TRACK_CHANGE):
                {
                    acc_mcs_msg_track_change_req_handler((acc_mcs_track_change_req_t const*)p_req);
                } break;

                default:
                {
                    acc_mcs_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            acc_mcs_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, 0, src_id);
        }
    }
}

__STATIC void acc_mcs_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (acc_mcs_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            #if (GAF_ACC_OTS)
            case (ACC_MCS_SET_OBJECT_ID_RI):
            {
                acc_mcs_msg_set_object_id_cfm_handler((acc_mcs_set_object_id_cfm_t const*)p_cfm);
            } break;
            #endif //(GAF_ACC_OTS)

            case (ACC_MCS_CONTROL):
            {
                acc_mcs_msg_control_cfm_handler((acc_mcs_control_cfm_t const*)p_cfm);
            } break;

            #if (GAF_ACC_OTS)
            case (ACC_MCS_SEARCH):
            {
                acc_mcs_msg_search_cfm_handler((acc_mcs_search_cfm_t const*)p_cfm);
            } break;
            #endif //(GAF_ACC_OTS)

            case (ACC_MCS_GET):
            {
                acc_mcs_msg_get_cfm_handler((acc_mcs_get_cfm_t const*)p_cfm);
            } break;

            case (ACC_MCS_GET_POSITION):
            {
                acc_mcs_msg_get_position_cfm_handler((acc_mcs_get_position_cfm_t const*)p_cfm);
            } break;

            case (ACC_MCS_SET_RI):
            {
                acc_mcs_msg_set_cfm_handler((acc_mcs_set_cfm_t const*)p_cfm);
            } break;

            default:
            {
                acc_mcs_msg_dflt_cfm_handler(p_cfm);
            } break;
        }
    }
}



/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t acc_mcs_msg_cbs =
{
    .cb_init           = acc_mcs_msg_init,
    .cb_req_msg_handler = acc_mcs_msg_req_handler,
    .cb_cmd_msg_handler = NULL,
    .cb_cfm_msg_handler = acc_mcs_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* acc_mcs_msg_itf_get(void)
{
    return &(acc_mcs_msg_cbs);
}
#endif //(GAF_API_MSG && GAF_ACC_MCS)

/// @} ACC_MCS_MSG
