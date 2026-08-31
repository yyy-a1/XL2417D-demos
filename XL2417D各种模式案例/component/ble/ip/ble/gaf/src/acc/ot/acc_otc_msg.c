/**
 ****************************************************************************************
 *
 * @file acc_otc_msg.c
 *
 * @brief Audio Content Control - API Messages Handling (Object Transfer Client)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_OTC_MSG Audio Content Control - API Messages Handling (Object
 * Transfer Client)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ACC_OTC)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
// Audio Content Control Definitions (Object Transfer Client)
#include "acc_otc.h"
// Audio Content Control Message Definitions (Object Transfer Client)
#include "acc_otc_msg.h"

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t acc_otc_msg_task_id;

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
 * @param[in] dst_id            Response destination Task ID
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_send_rsp(uint16_t req_code, uint16_t status, uint8_t con_lid, ke_task_id_t dst_id)
{
    // Allocate the response message
    acc_otc_rsp_t *p_rsp = ke_msg_alloc(GAF_RSP, dst_id, TASK_GAF, sizeof(acc_otc_rsp_t));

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
 * @brief Send a GAF_CMP_EVT message to upper layer
 *
 * @param[in] cmd_code       Command code (@see enum otc_cmd_codes)
 * @param[in] status         Command complete status
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] value_1        Indication-capable characteristic type/Filter local index/
 *                           Operation code
 * @param[in] value_2        Get type/Result code
 * @param[in] value_3        Characteristic type/Number of objects/Calculated checksum
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t transfer_lid,
                                     uint8_t value_1, uint8_t value_2, uint32_t value_3)
{
    // Allocate the command complete event message
    acc_otc_cmp_evt_t* p_cmp_evt
                = (acc_otc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, acc_otc_msg_task_id,
                                                   TASK_GAF, sizeof(acc_otc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        switch (cmd_code)
        {
            case (OTC_DISCOVER):
            {
                cmd_code = ACC_OTC_DISCOVER;
            } break;

            case (OTC_GET):
            {
                cmd_code = ACC_OTC_GET;
            } break;

            case (OTC_GET_CFG):
            {
                cmd_code = ACC_OTC_GET_CFG;
            } break;

            case (OTC_SET_CFG):
            {
                cmd_code = ACC_OTC_SET_CFG;
            } break;

            case (OTC_SET_NAME):
            {
                cmd_code = ACC_OTC_SET_NAME;
            } break;

            case (OTC_SET_TIME):
            {
                cmd_code = ACC_OTC_SET_TIME;
            } break;

            case (OTC_SET_PROPERTIES):
            {
                cmd_code = ACC_OTC_SET_PROPERTIES;
            } break;

            case (OTC_OBJECT_CREATE):
            {
                cmd_code = ACC_OTC_OBJECT_CREATE;
            } break;

            case (OTC_OBJECT_CONTROL):
            {
                cmd_code = ACC_OTC_OBJECT_CONTROL;
            } break;

            case (OTC_OBJECT_MANIPULATE):
            {
                cmd_code = ACC_OTC_OBJECT_MANIPULATE;
            } break;

            case (OTC_OBJECT_EXECUTE):
            {
                cmd_code = ACC_OTC_OBJECT_EXECUTE;
            } break;

            case (OTC_LIST_CONTROL):
            {
                cmd_code = ACC_OTC_LIST_CONTROL;
            } break;

            case (OTC_LIST_GOTO):
            {
                cmd_code = ACC_OTC_LIST_GOTO;
            } break;

            case (OTC_FILTER_SET):
            {
                cmd_code = ACC_OTC_FILTER_SET;
            } break;

            case (OTC_FILTER_SET_TIME):
            {
                cmd_code = ACC_OTC_FILTER_SET_TIME;
            } break;

            case (OTC_FILTER_SET_SIZE):
            {
                cmd_code = ACC_OTC_FILTER_SET_SIZE;
            } break;

            case (OTC_FILTER_SET_NAME):
            {
                cmd_code = ACC_OTC_FILTER_SET_NAME;
            } break;

            case (OTC_FILTER_SET_TYPE):
            {
                cmd_code = ACC_OTC_FILTER_SET_TYPE;
            } break;

            case (OTC_COC_CONNECT):
            {
                cmd_code = ACC_OTC_COC_CONNECT;
            } break;

            case (OTC_COC_DISCONNECT):
            {
                cmd_code = ACC_OTC_COC_DISCONNECT;
            } break;

            case (OTC_COC_SEND):
            {
                cmd_code = ACC_OTC_COC_SEND;
            } break;

            case (OTC_COC_RELEASE):
            {
                cmd_code = ACC_OTC_COC_RELEASE;
            } break;

            default:
            {
                // Keep the command code as is
            } break;
        }

        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->transfer_lid = transfer_lid;
        p_cmp_evt->value_1.ind_char_type = value_1;
        p_cmp_evt->value_2.get_type = value_2;
        p_cmp_evt->value_3.checksum = value_3;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_CMP_EVT message to upper layer (for not configured case)
 *
 * @param[in] cmd_code       Command code (@see enum otc_cmd_codes)
 * @param[in] status         Command complete status
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] value_1        Indication-capable characteristic type/Filter local index/
 *                           Operation code
 * @param[in] value_2        Get type/Result code
 * @param[in] value_3        Characteristic type/Number of objects/Calculated checksum
 * @param[in] dst_id         Response destination Task ID
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_not_config_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid,
                                                uint8_t transfer_lid, uint8_t value_1, uint8_t value_2,
                                                uint32_t value_3, ke_task_id_t dst_id)
{
    // Allocate the command complete event message
    acc_otc_cmp_evt_t* p_cmp_evt
                = (acc_otc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, dst_id,
                                                   TASK_GAF, sizeof(acc_otc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->transfer_lid = transfer_lid;
        p_cmp_evt->value_1.ind_char_type = value_1;
        p_cmp_evt->value_2.get_type = value_2;
        p_cmp_evt->value_3.checksum = value_3;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_BOND_DATA) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] transfer_lid  Transfer local index
 * @param[in] p_ots_info    Pointer to Content description structure for the service
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_bond_data(uint8_t con_lid, uint8_t transfer_lid, const otc_ots_info_t* p_ots_info)
{
    // Allocate the indication message
    acc_otc_bond_data_ind_t* p_ind
                    = (acc_otc_bond_data_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                             TASK_GAF, sizeof(acc_otc_bond_data_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        memcpy(&p_ind->ots_info, p_ots_info, sizeof(otc_ots_info_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_EXECUTE_RSP) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] rsp_len        Response parameter length
 * @param[in] p_rsp          Pointer to response parameter
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_execute_rsp(uint8_t con_lid, uint8_t transfer_lid, uint16_t rsp_len, const uint8_t* p_rsp)
{
    // Allocate the indication message
    acc_otc_execute_rsp_ind_t* p_ind
                    = (acc_otc_execute_rsp_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                               TASK_GAF, sizeof(acc_otc_execute_rsp_ind_t) + rsp_len);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_EXECUTE_RSP;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->rsp_len = rsp_len;
        memcpy(p_ind->rsp, p_rsp, rsp_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_VALUE) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] char_type      Characteristic type (@see enum otp_char_type)
 * @param[in] value1         Object Action Control Point features/Current Size/Object Properties
 * @param[in] value2         Object List Control Point features/Allocated Size
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_value(uint8_t con_lid, uint8_t transfer_lid, uint8_t char_type,
                                   uint32_t value1, uint32_t value2)
{
    // Allocate the indication message
    acc_otc_value_ind_t* p_ind
                    = (acc_otc_value_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                         TASK_GAF, sizeof(acc_otc_value_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_VALUE;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->char_type = char_type;
        p_ind->value_1.oacp_features = value1;
        p_ind->value_2.olcp_features = value2;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_TIME) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] char_type      Characteristic type (@see enum otp_char_type)
 * @param[in] p_time         Pointer to First-Created time or Last-Modified time
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_time(uint8_t con_lid, uint8_t transfer_lid, uint8_t char_type,
                                  const prf_date_time_t* p_time)
{
    // Allocate the indication message
    acc_otc_time_ind_t* p_ind
                    = (acc_otc_time_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                        TASK_GAF, sizeof(acc_otc_time_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_TIME;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->char_type = char_type;
        memcpy(&p_ind->time, p_time, OTP_TIME_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_OBJECT_ID) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] p_object_id    Pointer to Object ID
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_object_id(uint8_t con_lid, uint8_t transfer_lid, const ot_object_id_t* p_object_id)
{
    // Allocate the indication message
    acc_otc_object_id_ind_t* p_ind
                    = (acc_otc_object_id_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                             TASK_GAF, sizeof(acc_otc_object_id_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_OBJECT_ID;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        memcpy(&p_ind->object_id, p_object_id, OTP_ID_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_TYPE) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] uuid_type      Indicate if UUID of the newly created object is 128-bit (!=0) or 16-bit
 * @param[in] p_uuid         Pointer to UUID
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_type(uint8_t con_lid, uint8_t transfer_lid, uint8_t uuid_type, const void* p_uuid)
{
    // Allocate the indication message
    acc_otc_type_ind_t* p_ind
                    = (acc_otc_type_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                        TASK_GAF, sizeof(acc_otc_type_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_TYPE;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->uuid_type = uuid_type;
        if (uuid_type == OTP_UUID_TYPE_128_BIT)
        {
            memcpy(p_ind->uuid.long_uuid, (uint8_t*)p_uuid, GATT_UUID_128_LEN);
        }
        else
        {
            p_ind->uuid.uuid = *((uint16_t*)p_uuid);
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_NAME) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] name_len       Name length
 * @param[in] p_name         Pointer to name
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_name(uint8_t con_lid, uint8_t transfer_lid, uint8_t name_len, const uint8_t* p_name)
{
    // Allocate the indication message
    acc_otc_name_ind_t* p_ind
                    = (acc_otc_name_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                        TASK_GAF, sizeof(acc_otc_name_ind_t) + name_len);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_NAME;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->name_len = name_len;
        memcpy(p_ind->name, p_name, name_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_FILTER)/ACC_OTC_IND(ACC_OTC_FILTER_TIME)/
 * ACC_OTC_IND(ACC_OTC_FILTER_SIZE)/ACC_OTC_IND(ACC_OTC_FILTER_NAME)/
 * ACC_OTC_IND(ACC_OTC_FILTER_TYPE) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] filter_lid     Filter local index
 * @param[in] filter_val     Filter value (@see enum otp_filter_type)
 * @param[in] p_value1       Pointer to start time/minimum size/name length/UUID type
 * @param[in] p_value2       Pointer to end time/maximum size/name/UUID
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_filter(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid,
                                    uint8_t filter_val, const void* p_value1, const void* p_value2)
{
    if ((filter_val == OTP_FILTER_TYPE_NO_FILTER) || (filter_val == OTP_FILTER_TYPE_MARKED_OBJECTS))
    {
        // Allocate the indication message
        acc_otc_filter_ind_t *p_ind
                    = (acc_otc_filter_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                          TASK_GAF, sizeof(acc_otc_filter_ind_t));

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = ACC_OTC_FILTER;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->filter_val = filter_val;

            // Send the message
            ke_msg_send(p_ind);
        }
    }
    else if ((filter_val == OTP_FILTER_TYPE_CREATED_BETW) || (filter_val == OTP_FILTER_TYPE_MODIFIED_BETW))
    {
        // Allocate the indication message
        acc_otc_filter_time_ind_t *p_ind
                    = (acc_otc_filter_time_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                               TASK_GAF, sizeof(acc_otc_filter_time_ind_t));

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = ACC_OTC_FILTER_TIME;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->filter_val = filter_val;
            memcpy(&p_ind->time_start, (prf_date_time_t*)p_value1, OTP_TIME_LEN);
            memcpy(&p_ind->time_end, (prf_date_time_t*)p_value2, OTP_TIME_LEN);

            // Send the message
            ke_msg_send(p_ind);
        }
    }
    else if ((filter_val == OTP_FILTER_TYPE_CURRENT_SIZE_BETW) || (filter_val == OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW))
    {
        // Allocate the indication message
        acc_otc_filter_size_ind_t *p_ind
                    = (acc_otc_filter_size_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                               TASK_GAF, sizeof(acc_otc_filter_size_ind_t));

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = ACC_OTC_FILTER_SIZE;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->filter_val = filter_val;
            p_ind->size_min = *((uint32_t*)p_value1);
            p_ind->size_max = *((uint32_t*)p_value2);

            // Send the message
            ke_msg_send(p_ind);
        }
    }
    else if ((filter_val == OTP_FILTER_TYPE_NAME_STARTS_WITH) || (filter_val == OTP_FILTER_TYPE_NAME_ENDS_WITH)
             || (filter_val == OTP_FILTER_TYPE_NAME_CONTAINS) || (filter_val == OTP_FILTER_TYPE_NAME_IS_EXACTLY))
    {
        // Name length
        uint8_t name_len = *((uint8_t*)p_value1);
        // Allocate the indication message
        acc_otc_filter_name_ind_t *p_ind
                    = (acc_otc_filter_name_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                               TASK_GAF, sizeof(acc_otc_filter_name_ind_t) + name_len);

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = ACC_OTC_FILTER_NAME;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->filter_val = filter_val;
            p_ind->name_len = name_len;
            memcpy(p_ind->name, (uint8_t*)p_value2, p_ind->name_len);

            // Send the message
            ke_msg_send(p_ind);
        }
    }
    else if (filter_val == OTP_FILTER_TYPE_OBJECT_TYPE)
    {
        // Allocate the indication message
        acc_otc_filter_type_ind_t *p_ind
                    = (acc_otc_filter_type_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                               TASK_GAF, sizeof(acc_otc_filter_type_ind_t));

        if (p_ind != NULL)
        {
            // Fill the message
            p_ind->ind_code = ACC_OTC_FILTER_TYPE;
            p_ind->con_lid = con_lid;
            p_ind->transfer_lid = transfer_lid;
            p_ind->filter_lid = filter_lid;
            p_ind->uuid_type = *((uint8_t*)p_value1);
            if (p_ind->uuid_type == OTP_UUID_TYPE_128_BIT)
            {
                memcpy(p_ind->uuid.long_uuid, (uint8_t*)p_value2, GATT_UUID_128_LEN);
            }
            else
            {
                p_ind->uuid.uuid = *((uint16_t*)p_value2);
            }

            // Send the message
            ke_msg_send(p_ind);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_CFG) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] ind_char_type  Indication-capable characteristic type (@see enum otp_ind_char_type)
 * @param[in] enabled        Indicate if sending of indications is enabled (!= 0) for
 *                           the indicated characteristic
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_cfg(uint8_t con_lid, uint8_t transfer_lid, uint8_t ind_char_type, uint8_t enabled)
{
    // Allocate the indication message
    acc_otc_cfg_ind_t* p_ind
                    = (acc_otc_cfg_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                       TASK_GAF, sizeof(acc_otc_cfg_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_CFG;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->ind_char_type = ind_char_type;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_CHANGED) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] transfer_lid   Transfer local index
 * @param[in] flags          Flags field (@see enum otp_changed_flags_bf)
 * @param[in] p_object_id    Pointer to Object ID
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_changed(uint8_t con_lid, uint8_t transfer_lid, uint8_t flags,
                                     const ot_object_id_t* p_object_id)
{
    // Allocate the indication message
    acc_otc_changed_ind_t* p_ind
                    = (acc_otc_changed_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                           TASK_GAF, sizeof(acc_otc_changed_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_CHANGED;
        p_ind->con_lid = con_lid;
        p_ind->transfer_lid = transfer_lid;
        p_ind->flags = flags;
        memcpy(&p_ind->object_id, p_object_id, OTP_ID_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_COC_CONNECTED) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] peer_max_sdu   Maximum SDU size that the peer on the link can receive
 * @param[in] local_max_sdu  Maximum SDU size that the local device can receive
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_coc_connected(uint8_t con_lid, uint16_t peer_max_sdu, uint16_t local_max_sdu)
{
    // Allocate the indication message
    acc_otc_coc_connected_ind_t* p_ind
                    = (acc_otc_coc_connected_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                                 TASK_GAF, sizeof(acc_otc_coc_connected_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_COC_CONNECTED;
        p_ind->con_lid = con_lid;
        p_ind->peer_max_sdu = peer_max_sdu;
        p_ind->local_max_sdu = local_max_sdu;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_COC_DISCONNECTED) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] reason         Disconnection reason
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_coc_disconnected(uint8_t con_lid, uint16_t reason)
{
    // Allocate the indication message
    acc_otc_coc_disconnected_ind_t* p_ind
                    = (acc_otc_coc_disconnected_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                                    TASK_GAF, sizeof(acc_otc_coc_disconnected_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_COC_DISCONNECTED;
        p_ind->con_lid = con_lid;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_COC_DATA) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] length         SDU data length
 * @param[in] p_sdu          Pointer to SDU data
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_coc_data(uint8_t con_lid, uint16_t length, const uint8_t* p_sdu)
{
    // Allocate the indication message
    acc_otc_coc_data_ind_t* p_ind
                    = (acc_otc_coc_data_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                            TASK_GAF, sizeof(acc_otc_coc_data_ind_t) + length);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_COC_DATA;
        p_ind->con_lid = con_lid;
        p_ind->length = length;
        memcpy(p_ind->sdu, p_sdu, length);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTC_SVC_CHANGED) message
 *
 * @param[in] con_lid        Connection local index
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    acc_otc_svc_changed_ind_t* p_ind
                    = (acc_otc_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, acc_otc_msg_task_id,
                                                               TASK_GAF, sizeof(acc_otc_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Object Transfer Client
__STATIC const acc_otc_cb_t acc_otc_msg_cb = {
    .cb_bond_data = acc_otc_msg_cb_bond_data,
    .cb_execute_rsp = acc_otc_msg_cb_execute_rsp,
    .cb_value = acc_otc_msg_cb_value,
    .cb_time = acc_otc_msg_cb_time,
    .cb_object_id = acc_otc_msg_cb_object_id,
    .cb_type = acc_otc_msg_cb_type,
    .cb_name = acc_otc_msg_cb_name,
    .cb_filter = acc_otc_msg_cb_filter,
    .cb_cfg = acc_otc_msg_cb_cfg,
    .cb_changed = acc_otc_msg_cb_changed,
    .cb_coc_connected = acc_otc_msg_cb_coc_connected,
    .cb_coc_disconnected = acc_otc_msg_cb_coc_disconnected,
    .cb_coc_data = acc_otc_msg_cb_coc_data,
    .cb_cmp_evt = acc_otc_msg_cb_cmp_evt,
    .cb_svc_changed = acc_otc_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_discover_cmd_handler(acc_otc_discover_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_discover(p_cmd->con_lid, p_cmd->nb_ots_max, p_cmd->svc_type,
                                       p_cmd->shdl, p_cmd->ehdl);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_get_cmd_handler(acc_otc_get_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_get(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->get_type,
                                  p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               0, p_cmd->get_type, (uint32_t)p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_get_cfg_cmd_handler(acc_otc_get_cfg_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_get_cfg(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->ind_char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->ind_char_type, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_set_cfg_cmd_handler(acc_otc_set_cfg_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_set_cfg(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->ind_char_type, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->ind_char_type, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_SET_NAME) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_set_name_cmd_handler(acc_otc_set_name_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_set_name(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->name_len,
                                       (const uint8_t*)p_cmd->name);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_SET_TIME) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_set_time_cmd_handler(acc_otc_set_time_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_set_time(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->char_type,
                                       (const prf_date_time_t*)&p_cmd->time);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_SET_PROPERTIES) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_set_properties_cmd_handler(acc_otc_set_properties_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_set_properties(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->properties);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_OBJECT_CREATE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_object_create_cmd_handler(acc_otc_object_create_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_object_create(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->size,
                                            p_cmd->uuid_type, (const void*)&p_cmd->uuid);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               OTP_OACP_OPCODE_CREATE, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_OBJECT_CONTROL) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_object_control_cmd_handler(acc_otc_object_control_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_object_control(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->opcode);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->opcode, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_OBJECT_MANIPULATE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_object_manipulate_cmd_handler(acc_otc_object_manipulate_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_object_manipulate(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->opcode,
                                                p_cmd->offset, p_cmd->length, p_cmd->mode);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->opcode, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_OBJECT_EXECUTE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_object_execute_cmd_handler(acc_otc_object_execute_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_object_execute(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->param_len,
                                             (const uint8_t*)&p_cmd->param);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               OTP_OACP_OPCODE_EXECUTE, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_LIST_CONTROL) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_list_control_cmd_handler(acc_otc_list_control_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_list_control(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->opcode,
                                           p_cmd->order);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->opcode, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_LIST_GOTO) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_list_goto_cmd_handler(acc_otc_list_goto_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_list_goto(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->opcode,
                                        (const ot_object_id_t*)&p_cmd->object_id);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->opcode, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_FILTER_SET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_filter_set_cmd_handler(acc_otc_filter_set_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_filter_set(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                         p_cmd->filter_val);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_FILTER_SET_TIME) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_filter_set_time_cmd_handler(acc_otc_filter_set_time_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_filter_set_time(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                              p_cmd->filter_val, (const prf_date_time_t*)&p_cmd->time_start,
                                              (const prf_date_time_t*)&p_cmd->time_end);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_FILTER_SET_SIZE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_filter_set_size_cmd_handler(acc_otc_filter_set_size_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_filter_set_size(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                              p_cmd->filter_val, p_cmd->size_min, p_cmd->size_max);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_FILTER_SET_NAME) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_filter_set_name_cmd_handler(acc_otc_filter_set_name_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_filter_set_name(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                              p_cmd->filter_val, p_cmd->name_len, (const uint8_t*)p_cmd->name);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_FILTER_SET_TYPE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_filter_set_type_cmd_handler(acc_otc_filter_set_type_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_filter_set_type(p_cmd->con_lid, p_cmd->transfer_lid, p_cmd->filter_lid,
                                              p_cmd->uuid_type, (const void*)&p_cmd->uuid);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->transfer_lid,
                               p_cmd->filter_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_COC_CONNECT) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_coc_connect_cmd_handler(acc_otc_coc_connect_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_coc_connect(p_cmd->con_lid, p_cmd->local_max_sdu);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0,
                               0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_COC_DISCONNECT) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_coc_disconnect_cmd_handler(acc_otc_coc_disconnect_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_coc_disconnect(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0,
                               0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_COC_SEND) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_coc_send_cmd_handler(acc_otc_coc_send_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_coc_send(p_cmd->con_lid, p_cmd->length, (const uint8_t*)p_cmd->sdu);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0,
                               0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTC_COC_RELEASE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_coc_release_cmd_handler(acc_otc_coc_release_cmd_t const* p_cmd)
{
    uint16_t status = acc_otc_coc_release(p_cmd->con_lid);

    acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0,
                           0, 0, 0);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Object Transfer Client)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    acc_otc_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0, 0, 0, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTC_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_configure_req_handler(acc_otc_configure_req_t const* p_req,
                                                ke_task_id_t const src_id)
{
    // Status
    uint16_t status = acc_otc_configure(&acc_otc_msg_cb);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        acc_otc_msg_task_id = src_id;
    }

    // Send the response message
    acc_otc_msg_send_rsp(p_req->req_code, status, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_restore_bond_data_req_handler(acc_otc_restore_bond_data_req_t const* p_req)
{
    uint16_t status = acc_otc_restore_bond_data(p_req->con_lid, p_req->nb_ots,
                                                (const otc_ots_info_t*)&p_req->ots_info[0]);

    // Send the response message
    acc_otc_msg_send_rsp(p_req->req_code, status, p_req->con_lid, acc_otc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Object Transfer Client)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_otc_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    acc_otc_msg_send_rsp(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, acc_otc_msg_task_id);
}

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

__STATIC void acc_otc_msg_init(uint8_t init_type)
{
    acc_otc_msg_task_id = KE_TASK_INVALID;
}

__STATIC void acc_otc_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (acc_otc_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ACC_OTC_DISCOVER):
            {
                acc_otc_msg_discover_cmd_handler((acc_otc_discover_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_GET):
            {
                acc_otc_msg_get_cmd_handler((acc_otc_get_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_GET_CFG):
            {
                acc_otc_msg_get_cfg_cmd_handler((acc_otc_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_SET_CFG):
            {
                acc_otc_msg_set_cfg_cmd_handler((acc_otc_set_cfg_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_SET_NAME):
            {
                acc_otc_msg_set_name_cmd_handler((acc_otc_set_name_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_SET_TIME):
            {
                acc_otc_msg_set_time_cmd_handler((acc_otc_set_time_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_SET_PROPERTIES):
            {
                acc_otc_msg_set_properties_cmd_handler((acc_otc_set_properties_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_OBJECT_CREATE):
            {
                acc_otc_msg_object_create_cmd_handler((acc_otc_object_create_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_OBJECT_CONTROL):
            {
                acc_otc_msg_object_control_cmd_handler((acc_otc_object_control_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_OBJECT_MANIPULATE):
            {
                acc_otc_msg_object_manipulate_cmd_handler((acc_otc_object_manipulate_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_OBJECT_EXECUTE):
            {
                acc_otc_msg_object_execute_cmd_handler((acc_otc_object_execute_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_LIST_CONTROL):
            {
                acc_otc_msg_list_control_cmd_handler((acc_otc_list_control_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_LIST_GOTO):
            {
                acc_otc_msg_list_goto_cmd_handler((acc_otc_list_goto_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_FILTER_SET):
            {
                acc_otc_msg_filter_set_cmd_handler((acc_otc_filter_set_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_FILTER_SET_TIME):
            {
                acc_otc_msg_filter_set_time_cmd_handler((acc_otc_filter_set_time_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_FILTER_SET_SIZE):
            {
                acc_otc_msg_filter_set_size_cmd_handler((acc_otc_filter_set_size_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_FILTER_SET_NAME):
            {
                acc_otc_msg_filter_set_name_cmd_handler((acc_otc_filter_set_name_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_FILTER_SET_TYPE):
            {
                acc_otc_msg_filter_set_type_cmd_handler((acc_otc_filter_set_type_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_COC_CONNECT):
            {
                acc_otc_msg_coc_connect_cmd_handler((acc_otc_coc_connect_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_COC_DISCONNECT):
            {
                acc_otc_msg_coc_disconnect_cmd_handler((acc_otc_coc_disconnect_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_COC_SEND):
            {
                acc_otc_msg_coc_send_cmd_handler((acc_otc_coc_send_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTC_COC_RELEASE):
            {
                acc_otc_msg_coc_release_cmd_handler((acc_otc_coc_release_cmd_t const*)p_cmd);
            } break;

            default:
            {
                acc_otc_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        acc_otc_msg_not_config_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, 0, 0,
                                          0, 0, 0, src_id);
    }
}

__STATIC void acc_otc_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ACC_OTC_CONFIGURE)
    {
        acc_otc_msg_configure_req_handler((acc_otc_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (acc_otc_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ACC_OTC_RESTORE_BOND_DATA):
                {
                    acc_otc_msg_restore_bond_data_req_handler((acc_otc_restore_bond_data_req_t const*)p_req);
                } break;

                default:
                {
                    acc_otc_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            acc_otc_msg_send_rsp(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}


/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t acc_otc_msg_cbs =
{
    .cb_init           = acc_otc_msg_init,
    .cb_req_msg_handler = acc_otc_msg_req_handler,
    .cb_cmd_msg_handler = acc_otc_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* acc_otc_msg_itf_get(void)
{
    return &(acc_otc_msg_cbs);
}

#endif // (GAF_API_MSG && GAF_ACC_OTC)

/// @} ACC_OTC_MSG
