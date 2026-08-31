/**
 ****************************************************************************************
 *
 * @file bap_uc_cli_msg.c
 *
 * @brief Basic Audio Profile - Unicast Client - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_UC_CLI_MSG Basic Audio Profile - Unicast Client - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"                // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_BAP_UC_CLI)

#include "gaf_msg_int.h"            // Generic Audio Framework API Message Internal Definitions
#include "bap_uc_cli_msg.h"         // BAP Unicast Client Message Definitions
#include "../codec/bap_codec.h"     // BAP Codec Definitions

/*
 * EXTERNAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers (located in bap_msg.c)
extern ke_task_id_t bap_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC uint16_t bap_uc_cli_msg_prepare_codec_cfg(const gaf_codec_id_t* p_codec_id, uint16_t cfg_len_in,
                                                   const void* p_cfg_in, void* p_cfg_out)
{
    // Status
    uint16_t status = GAF_ERR_INSUFFICIENT_RESOURCES;

    do
    {
        if (bap_codec_is_lc3((gaf_codec_id_t*)p_codec_id))
        {
            // Pointer to provided LC3 Configuration structure
            bap_lc3_cfg_t* p_lc3_cfg_in = (bap_lc3_cfg_t*)p_cfg_in;
            bap_lc3_cfg_ptr_t* p_lc3_cfg_out = (bap_lc3_cfg_ptr_t*)p_cfg_out;

            p_lc3_cfg_out->p_params = (bap_lc3_param_t*)ke_malloc(sizeof(bap_lc3_param_t), KE_MEM_KE_MSG);

            if (p_lc3_cfg_out->p_params == NULL)
            {
                break;
            }

            memcpy(p_lc3_cfg_out->p_params, &p_lc3_cfg_in->params, sizeof(bap_lc3_param_t));

            if (p_lc3_cfg_in->cfg_len != 0)
            {
                p_lc3_cfg_out->p_cfg = (uint8_t*)ke_malloc(p_lc3_cfg_in->cfg_len, KE_MEM_KE_MSG);

                if (p_lc3_cfg_out->p_cfg == NULL)
                {
                    break;
                }

                memcpy(p_lc3_cfg_out->p_cfg, &(p_lc3_cfg_in->cfg[0]), p_lc3_cfg_in->cfg_len);
            }

            p_lc3_cfg_out->cfg_len = p_lc3_cfg_in->cfg_len;
        }
        else
        {
            // Pointer to provided Vendor Codec Configuration
            bap_vendor_codec_cfg_t* p_vendor_cfg_in = (bap_vendor_codec_cfg_t*)p_cfg_in;
            bap_vendor_codec_cfg_ptr_t* p_vendor_cfg_out = (bap_vendor_codec_cfg_ptr_t*)p_cfg_out;

            if (p_vendor_cfg_in->cfg_len != 0)
            {
                p_vendor_cfg_out->p_cfg = (uint8_t*)ke_malloc(p_vendor_cfg_in->cfg_len, KE_MEM_KE_MSG);

                if (p_vendor_cfg_out->p_cfg == NULL)
                {
                    break;
                }

                memcpy(p_vendor_cfg_out->p_cfg, &(p_vendor_cfg_in->cfg[0]), p_vendor_cfg_in->cfg_len);
            }

            p_vendor_cfg_out->cfg_len = p_vendor_cfg_in->cfg_len;
        }

        status = GAF_ERR_NO_ERROR;
    } while (0);

    return (status);
}

/**
 ****************************************************************************************
 * @brief TODO [LT]
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_free_codec_cfg(const gaf_codec_id_t* p_codec_id, void* p_cfg_out)
{
    if (bap_codec_is_lc3((gaf_codec_id_t*)p_codec_id))
    {
        // Pointer to provided LC3 Configuration structure
        bap_lc3_cfg_ptr_t* p_lc3_cfg_out = (bap_lc3_cfg_ptr_t*)p_cfg_out;

        if (p_lc3_cfg_out->p_params != NULL)
        {
            ke_free(p_lc3_cfg_out->p_params);
        }

        if (p_lc3_cfg_out->p_cfg != NULL)
        {
            ke_free(p_lc3_cfg_out->p_cfg);
        }
    }
    else
    {
        // Pointer to provided Vendor Codec Configuration
        bap_vendor_codec_cfg_ptr_t* p_vendor_cfg_out = (bap_vendor_codec_cfg_ptr_t*)p_cfg_out;

        if (p_vendor_cfg_out->p_cfg != NULL)
        {
            ke_free(p_vendor_cfg_out->p_cfg);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] lid               Local index (Connection local index or Group local index)
 * @param[in] ase_lid           ASE local index
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t lid, uint8_t ase_lid)
{
    // Allocate the response message
    bap_uc_cli_rsp_t* p_rsp = (bap_uc_cli_rsp_t*)ke_msg_alloc(GAF_RSP, bap_msg_task_id,
                                                              TASK_GAF, sizeof(bap_uc_cli_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->lid.lid = lid;
        p_rsp->ase_lid = ase_lid;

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
 * @param[in] ase_info          ASE information (ASE local index or ASE instance index)
 * @param[in] char_type         Characteristic type (@see enum bap_uc_char_type)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t ase_info,
                                        uint8_t char_type)
{
    // Allocate the command complete event message
    bap_uc_cli_cmp_evt_t* p_cmp_evt = (bap_uc_cli_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                          TASK_GAF, sizeof(bap_uc_cli_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;
        p_cmp_evt->u.ase_param = ase_info;
        p_cmp_evt->char_type = char_type;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}


/**
 ****************************************************************************************
 * @brief Send a GAF_CMP_EVT(BAP_UC_CLI_GET_QUALITY) message
 *
 * @param[in] status                    Status
 * @param[in] ase_lid                   ASE local index
 * @param[in] tx_unacked_packets        Number of packets transmitted and unacked
 * @param[in] tx_flushed_packets        Number of flushed transmitted packets
 * @param[in] tx_last_subevent_packets  Number of packets transmitted during last subevent
 * @param[in] retx_packets              Number of retransmitted packets
 * @param[in] crc_error_packets         Number of packets received with a CRC error
 * @param[in] rx_unrx_packets           Number of unreceived packets
 * @param[in] duplicate_packets         Number of duplicate packet received
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_quality_cmp_evt(uint16_t status, uint8_t ase_lid, uint32_t tx_unacked_packets,
                                                uint32_t tx_flushed_packets, uint32_t tx_last_subevent_packets,
                                                uint32_t retx_packets, uint32_t crc_error_packets,
                                                uint32_t rx_unrx_packets, uint32_t duplicate_packets)
{
    // Allocate the indication message
    bap_uc_cli_get_quality_cmp_evt_t* p_cmp_evt
            = (bap_uc_cli_get_quality_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                              TASK_GAF, sizeof(bap_uc_cli_get_quality_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = BAP_UC_CLI_GET_QUALITY;
        p_cmp_evt->status = status;
        p_cmp_evt->ase_lid = ase_lid;
        p_cmp_evt->tx_unacked_packets = tx_unacked_packets;
        p_cmp_evt->tx_flushed_packets = tx_flushed_packets;
        p_cmp_evt->tx_last_subevent_packets = tx_last_subevent_packets;
        p_cmp_evt->retx_packets = retx_packets;
        p_cmp_evt->crc_error_packets = crc_error_packets;
        p_cmp_evt->rx_unrx_packets = rx_unrx_packets;
        p_cmp_evt->duplicate_packets = duplicate_packets;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_ascs_info       Pointer to Audio Stream Control Service content description structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_bond_data(uint8_t con_lid, bap_uc_cli_ascs_t* p_ascs_info)
{
    // Size of characteristic information structures
    uint16_t size_char_info = (BAP_UC_CHAR_TYPE_ASE + p_ascs_info->nb_ases) * sizeof(bap_uc_cli_ascs_char_t);
    // Size of message
    uint16_t size = sizeof(bap_uc_cli_bond_data_ind_t) + size_char_info;
    // Allocate the indication message
    bap_uc_cli_bond_data_ind_t* p_ind = (bap_uc_cli_bond_data_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                                  TASK_GAF, size);

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_BOND_DATA;
        p_ind->con_lid = con_lid;
        memcpy(&p_ind->ascs_info, p_ascs_info, sizeof(bap_uc_cli_ascs_t) + size_char_info);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_ERROR) message
 *
 * @param[in] ase_lid       ASE local index
 * @param[in] opcode        Operation code (@see enum bap_uc_opcode)
 * @param[in] rsp_code      Response code (@see enum bap_uc_cp_rsp_code)
 * @param[in] reason        Reason (@see enum bap_uc_cp_reason)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_error(uint8_t ase_lid, uint8_t opcode, uint8_t rsp_code, uint8_t reason)
{
    // Allocate the indication message
    bap_uc_cli_error_ind_t* p_ind = (bap_uc_cli_error_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                          TASK_GAF, sizeof(bap_uc_cli_error_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_ERROR;
        p_ind->ase_lid = ase_lid;
        p_ind->opcode = opcode;
        p_ind->rsp_code = rsp_code;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] enabled           Indicate if sending of event is enabled (!= 0) or not
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_cfg(uint8_t con_lid, uint8_t char_type, uint8_t ase_instance_idx, uint8_t enabled)
{
    // Allocate the indication message
    bap_uc_cli_cfg_ind_t* p_ind = (bap_uc_cli_cfg_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                      TASK_GAF, sizeof(bap_uc_cli_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_CFG;
        p_ind->con_lid = con_lid;
        p_ind->char_type = char_type;
        p_ind->ase_instance_idx = ase_instance_idx;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_CIS_STATE) message
 *
 * @param[in] ase_lid_sink      ASE local index for Sink direction
 * @param[in] ase_lid_src       ASE local index for Source direction
 * @param[in] grp_lid           Group local index
 * @param[in] cis_id            CIS ID
 * @param[in] conhdl            Connection handle
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_cis_state(uint8_t ase_lid_sink, uint8_t ase_lid_src, uint8_t grp_lid, uint8_t cis_id,
                                          uint16_t conhdl)
{
    // Allocate the indication message
    bap_uc_cli_cis_state_ind_t* p_ind
                            = (bap_uc_cli_cis_state_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                        TASK_GAF, sizeof(bap_uc_cli_cis_state_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_CIS_STATE;
        p_ind->ase_lid_sink = ase_lid_sink;
        p_ind->ase_lid_src = ase_lid_src;
        p_ind->grp_lid = grp_lid;
        p_ind->cis_id = cis_id;
        p_ind->conhdl = conhdl;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_STATE_EMPTY) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] ase_lid           ASE local index
 * @param[in] state             State (@see enum bap_uc_ase_state)
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_state_empty(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid, uint8_t state)
{
    // Allocate the indication message
    bap_uc_cli_state_empty_ind_t* p_ind
                        = (bap_uc_cli_state_empty_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                      TASK_GAF, sizeof(bap_uc_cli_state_empty_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_STATE_EMPTY;
        p_ind->con_lid = con_lid;
        p_ind->ase_instance_idx = ase_instance_idx;
        p_ind->ase_lid = ase_lid;
        p_ind->state = state;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_STATE_CODEC) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] ase_lid           ASE local index
 * @param[in] direction         Direction (@see enum gaf_direction)
 * @param[in] p_codec_id        Pointer to Codec ID
 * @param[in] p_qos_req         Pointer to QoS requirements structure
 * @param[in] p_codec_cfg       Pointer to Codec Configuration structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_state_codec(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid,
                                            uint8_t direction, gaf_codec_id_t* p_codec_id, bap_qos_req_t* p_qos_req,
                                            void* p_codec_cfg)
{
    // Size of Codec Configuration structure to allocate
    uint16_t size_cfg;
    // Size of message to allocate
    uint16_t size;
    // Allocate the indication message
    bap_uc_cli_state_codec_ind_t* p_ind;

    if (bap_codec_is_lc3(p_codec_id))
    {
        // Pointer to Codec Configuration structure
        bap_lc3_cfg_ptr_t* p_codec_cfg_in = (bap_lc3_cfg_ptr_t*)p_codec_cfg;

        size_cfg = CO_ALIGN4_HI(sizeof(bap_lc3_cfg_t) + p_codec_cfg_in->cfg_len);
    }
    else
    {
        // Pointer to Codec Configuration structure
        bap_vendor_codec_cfg_ptr_t* p_codec_cfg_in = (bap_vendor_codec_cfg_ptr_t*)p_codec_cfg;

        size_cfg = CO_ALIGN4_HI(sizeof(bap_vendor_codec_cfg_t) + p_codec_cfg_in->cfg_len);
    }

    size = sizeof(bap_uc_cli_state_codec_ind_t) + size_cfg;
    p_ind = (bap_uc_cli_state_codec_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id, TASK_GAF, size);

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_STATE_CODEC;
        p_ind->con_lid = con_lid;
        p_ind->ase_instance_idx = ase_instance_idx;
        p_ind->ase_lid = ase_lid;
        p_ind->direction = direction;
        memcpy(&(p_ind->codec_id), p_codec_id, sizeof(gaf_codec_id_t));
        memcpy(&(p_ind->qos_req), p_qos_req, sizeof(bap_qos_req_t));
        p_ind->cfg_len = size_cfg;

        if (bap_codec_is_lc3(p_codec_id))
        {
            // Pointer to Codec Configuration structure
            bap_lc3_cfg_ptr_t* p_codec_cfg_in = (bap_lc3_cfg_ptr_t*)p_codec_cfg;
            bap_lc3_param_t* p_codec_params = p_codec_cfg_in->p_params;
            bap_lc3_cfg_t* p_codec_cfg_out = (bap_lc3_cfg_t*)&(p_ind->cfg[0]);

            p_codec_cfg_out->params.frame_dur = p_codec_params->frame_dur;
            p_codec_cfg_out->params.sampling_freq = p_codec_params->sampling_freq;
            p_codec_cfg_out->params.frame_octet = p_codec_params->frame_octet;
            p_codec_cfg_out->params.location_bf = p_codec_params->location_bf;
            p_codec_cfg_out->cfg_len = p_codec_cfg_in->cfg_len;
            memcpy(&(p_codec_cfg_out->cfg[0]), p_codec_cfg_in->p_cfg, p_codec_cfg_in->cfg_len);
        }
        else
        {
            // Pointer to Codec Configuration structure
            bap_vendor_codec_cfg_ptr_t* p_codec_cfg_in = (bap_vendor_codec_cfg_ptr_t*)p_codec_cfg;
            bap_vendor_codec_cfg_t* p_codec_cfg_out = (bap_vendor_codec_cfg_t*)&(p_ind->cfg[0]);

            p_codec_cfg_out->cfg_len = p_codec_cfg_in->cfg_len;
            memcpy(&(p_codec_cfg_out->cfg[0]), p_codec_cfg_in->p_cfg, p_codec_cfg_in->cfg_len);
        }

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_STATE_QOS) message
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] p_qos_cfg         Pointer to QoS configuration structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_state_qos(uint8_t ase_lid, bap_qos_cfg_t* p_qos_cfg)
{
    // Allocate the indication message
    bap_uc_cli_state_qos_ind_t* p_ind
                        = (bap_uc_cli_state_qos_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                    TASK_GAF, sizeof(bap_uc_cli_state_qos_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_STATE_QOS;
        p_ind->ase_lid = ase_lid;
        memcpy(&p_ind->qos_cfg, p_qos_cfg, sizeof(bap_qos_cfg_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_STATE_METADATA) message
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] state             ASE state
 * @param[in] p_metadata        Pointer to Metadata structure
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_state_metadata(uint8_t ase_lid, uint8_t state, bap_metadata_cfg_ptr_t* p_metadata)
{
    // Size of message to allocate
    uint16_t size = CO_ALIGN4_HI(sizeof(bap_uc_cli_state_metadata_ind_t) + p_metadata->metadata_len);
    // Allocate the indication message
    bap_uc_cli_state_metadata_ind_t* p_ind = (bap_uc_cli_state_metadata_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                                            TASK_GAF, size);

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_STATE_METADATA;
        p_ind->ase_lid = ase_lid;
        p_ind->state = state;
        p_ind->metadata.metadata_len = p_metadata->metadata_len;
        p_ind->metadata.context_bf = p_metadata->context_bf;
        memcpy(&(p_ind->metadata.metadata[0]), p_metadata->p_metadata, p_metadata->metadata_len);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_CLI_SVC_CHANGED) message
 *
 * @param[in] con_lid      Connection local index
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_cb_svc_changed(uint8_t con_lid)
{
    // Pointer to indication message
    bap_uc_cli_svc_changed_ind_t* p_ind
            = (bap_uc_cli_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                          TASK_GAF, sizeof(bap_uc_cli_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_CLI_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Basic Audio Profile - Unicast Client
__STATIC const bap_uc_cli_cb_t bap_uc_cli_msg_cb = {
    .cb_cmp_evt = bap_uc_cli_msg_cb_cmp_evt,
    .cb_quality_cmp_evt = bap_uc_cli_msg_cb_quality_cmp_evt,
    .cb_bond_data = bap_uc_cli_msg_cb_bond_data,
    .cb_error = bap_uc_cli_msg_cb_error,
    .cb_cfg = bap_uc_cli_msg_cb_cfg,
    .cb_cis_state = bap_uc_cli_msg_cb_cis_state,
    .cb_state_empty = bap_uc_cli_msg_cb_state_empty,
    .cb_state_codec = bap_uc_cli_msg_cb_state_codec,
    .cb_state_qos = bap_uc_cli_msg_cb_state_qos,
    .cb_state_metadata = bap_uc_cli_msg_cb_state_metadata,
    .cb_svc_changed = bap_uc_cli_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_DISCOVER) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_discover_cmd_handler(bap_uc_cli_discover_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_discover(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_DISCOVER, status, p_cmd->con_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_CONFIGURE_CODEC) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_configure_codec_cmd_handler(bap_uc_cli_configure_codec_cmd_t const* p_cmd)
{
    // Codec Configuration structure
    union
    {
        // LC3 Configuration structure
        bap_lc3_cfg_ptr_t lc3_cfg;
        // Vendor Codec Configuration structure
        bap_vendor_codec_cfg_ptr_t vendor_cfg;
    } u_cfg;
    // Status
    uint16_t status = bap_uc_cli_msg_prepare_codec_cfg(&(p_cmd->codec_id), p_cmd->cfg_len, &p_cmd->cfg[0],
                                                       &u_cfg.lc3_cfg);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Provided the Codec Configuration
        status = bap_uc_cli_configure_codec(p_cmd->con_lid, p_cmd->ase_instance_idx, p_cmd->ase_lid, p_cmd->direction,
                                            p_cmd->dp_id, (gaf_codec_id_t*)&(p_cmd->codec_id), p_cmd->tgt_latency,
                                            p_cmd->tgt_phy, p_cmd->ctl_delay_us, &u_cfg.lc3_cfg);

        if (status != GAF_ERR_NO_ERROR)
        {
            bap_uc_cli_msg_free_codec_cfg(&(p_cmd->codec_id), &u_cfg.lc3_cfg);
            bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_CONFIGURE_CODEC, status, 0, p_cmd->ase_lid, 0);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_CONFIGURE_QOS) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_configure_qos_cmd_handler(bap_uc_cli_configure_qos_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_configure_qos(p_cmd->ase_lid, p_cmd->grp_lid, p_cmd->cis_id,
                                               (bap_uc_cli_qos_cfg_t*)&(p_cmd->qos_cfg));

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_CONFIGURE_QOS, status, 0, p_cmd->ase_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_ENABLE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_enable_cmd_handler(bap_uc_cli_enable_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_enable(p_cmd->ase_lid, (bap_metadata_cfg_t*)&(p_cmd->metadata));

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_ENABLE, status, 0, p_cmd->ase_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_UPDATE_METADATA) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_update_metadata_cmd_handler(bap_uc_cli_update_metadata_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_update_metadata(p_cmd->ase_lid, (bap_metadata_cfg_t*)&(p_cmd->metadata));

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_UPDATE_METADATA, status, 0, p_cmd->ase_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_DISABLE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_disable_cmd_handler(bap_uc_cli_disable_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_disable(p_cmd->ase_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_DISABLE, status, 0, p_cmd->ase_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_RELEASE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_release_cmd_handler(bap_uc_cli_release_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_release(p_cmd->ase_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_RELEASE, status, 0, p_cmd->ase_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_GET_QUALITY) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_get_quality_cmd_handler(bap_uc_cli_get_quality_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_get_quality(p_cmd->ase_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_quality_cmp_evt(status, p_cmd->ase_lid, 0, 0, 0, 0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_VS_SET_TRIGGER) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_vs_set_trigger_cmd_handler(bap_uc_cli_vs_set_trigger_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_vs_set_trigger(p_cmd->ase_lid, p_cmd->enable, p_cmd->trigger_offset_us);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_VS_SET_TRIGGER, status, 0, p_cmd->ase_lid, 0);
    }
}

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_GET_CFG) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_get_cfg_cmd_handler(bap_uc_cli_get_cfg_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_get_cfg(p_cmd->con_lid, p_cmd->char_type, p_cmd->ase_instance_idx);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_GET_CFG, status, p_cmd->con_lid, p_cmd->ase_instance_idx,
                                  p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_SET_CFG) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_set_cfg_cmd_handler(bap_uc_cli_set_cfg_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_set_cfg(p_cmd->con_lid, p_cmd->char_type, p_cmd->ase_instance_idx, p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_SET_CFG, status, p_cmd->con_lid, p_cmd->ase_instance_idx,
                                  p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_CLI_GET_STATE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_get_state_cmd_handler(bap_uc_cli_get_state_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_cli_get_state(p_cmd->con_lid, p_cmd->ase_instance_idx);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_cli_msg_cb_cmp_evt(BAP_UC_CLI_GET_STATE, status, p_cmd->con_lid, p_cmd->ase_instance_idx, 0);
    }
}
#endif //(GAF_DBG)

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    bap_uc_cli_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_UC_CLI_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_restore_bond_data_req_handler(bap_uc_cli_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = bap_uc_cli_restore_bond_data(p_req->con_lid, (bap_uc_cli_ascs_t*)&(p_req->ascs_info));

    // Send the response
    bap_uc_cli_msg_rsp_send(BAP_UC_CLI_RESTORE_BOND_DATA, status, p_req->con_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_UC_CLI_RESTORE_BOND_DATA_CODEC) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_restore_bond_data_codec_req_handler(bap_uc_cli_restore_bond_data_codec_req_t const* p_req)
{
    // Codec Configuration structure
    union
    {
        // LC3 Configuration structure
        bap_lc3_cfg_ptr_t lc3_cfg;
        // Vendor Codec Configuration structure
        bap_vendor_codec_cfg_ptr_t vendor_cfg;
    } u_cfg;
    // Status
    uint16_t status = bap_uc_cli_msg_prepare_codec_cfg(&(p_req->codec_id), p_req->cfg_len, &p_req->cfg[0],
                                                       &u_cfg.lc3_cfg);

    if (status != GAF_ERR_NO_ERROR)
    {
        // Provide the Codec Configuration
        status = bap_uc_cli_restore_bond_data_codec(p_req->con_lid, p_req->ase_instance_idx, p_req->ase_lid,
                                                    p_req->direction, p_req->dp_id,
                                                    (gaf_codec_id_t*)&(p_req->codec_id), p_req->ctl_delay_us,
                                                    &u_cfg.lc3_cfg);

        if (status != GAF_ERR_NO_ERROR)
        {
            bap_uc_cli_msg_free_codec_cfg(&(p_req->codec_id), &u_cfg.lc3_cfg);
        }
    }

    bap_uc_cli_msg_rsp_send(BAP_UC_CLI_RESTORE_BOND_DATA, status, p_req->con_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_UC_CLI_CREATE_GROUP) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_create_group_req_handler(bap_uc_cli_create_group_req_t const* p_req)
{
    // Group local index
    uint8_t grp_lid = 0;
    // Status
    uint16_t status = bap_uc_cli_create_group(p_req->cig_id, (bap_uc_cli_grp_param_t*)&(p_req->params), &grp_lid);

    // Send the response
    bap_uc_cli_msg_rsp_send(BAP_UC_CLI_CREATE_GROUP, status, grp_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_UC_CLI_REMOVE_GROUP) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_remove_group_req_handler(bap_uc_cli_remove_group_req_t const* p_req)
{
    // Status
    uint16_t status = bap_uc_cli_remove_group(p_req->grp_lid);

    // Send the response
    bap_uc_cli_msg_rsp_send(BAP_UC_CLI_REMOVE_GROUP, status, p_req->grp_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_cli_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response
    bap_uc_cli_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0);
}

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

__STATIC void bap_uc_cli_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cmd->cmd_code)
        {
            case (BAP_UC_CLI_DISCOVER):
            {
                bap_uc_cli_msg_discover_cmd_handler((bap_uc_cli_discover_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_CONFIGURE_CODEC):
            {
                bap_uc_cli_msg_configure_codec_cmd_handler((bap_uc_cli_configure_codec_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_CONFIGURE_QOS):
            {
                bap_uc_cli_msg_configure_qos_cmd_handler((bap_uc_cli_configure_qos_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_ENABLE):
            {
                bap_uc_cli_msg_enable_cmd_handler((bap_uc_cli_enable_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_UPDATE_METADATA):
            {
                bap_uc_cli_msg_update_metadata_cmd_handler((bap_uc_cli_update_metadata_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_DISABLE):
            {
                bap_uc_cli_msg_disable_cmd_handler((bap_uc_cli_disable_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_RELEASE):
            {
                bap_uc_cli_msg_release_cmd_handler((bap_uc_cli_release_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_GET_QUALITY):
            {
                bap_uc_cli_msg_get_quality_cmd_handler((bap_uc_cli_get_quality_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_VS_SET_TRIGGER):
            {
                bap_uc_cli_msg_vs_set_trigger_cmd_handler((bap_uc_cli_vs_set_trigger_cmd_t const*)p_cmd);
            } break;

            #if (GAF_DBG)
            case (BAP_UC_CLI_GET_CFG):
            {
                bap_uc_cli_msg_get_cfg_cmd_handler((bap_uc_cli_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_SET_CFG):
            {
                bap_uc_cli_msg_set_cfg_cmd_handler((bap_uc_cli_set_cfg_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_CLI_GET_STATE):
            {
                bap_uc_cli_msg_get_state_cmd_handler((bap_uc_cli_get_state_cmd_t const*)p_cmd);
            } break;
            #endif //(GAF_DBG)

            default:
            {
                bap_uc_cli_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void bap_uc_cli_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_req->req_code)
        {
            case (BAP_UC_CLI_RESTORE_BOND_DATA):
            {
                bap_uc_cli_msg_restore_bond_data_req_handler((bap_uc_cli_restore_bond_data_req_t const*)p_req);
            } break;

            case (BAP_UC_CLI_RESTORE_BOND_DATA_CODEC):
            {
                bap_uc_cli_msg_restore_bond_data_codec_req_handler((bap_uc_cli_restore_bond_data_codec_req_t const*)p_req);
            } break;

            case (BAP_UC_CLI_CREATE_GROUP):
            {
                bap_uc_cli_msg_create_group_req_handler((bap_uc_cli_create_group_req_t const*)p_req);
            } break;

            case (BAP_UC_CLI_REMOVE_GROUP):
            {
                bap_uc_cli_msg_remove_group_req_handler((bap_uc_cli_remove_group_req_t const*)p_req);
            } break;

            default:
            {
                bap_uc_cli_msg_dflt_req_handler(p_req);
            } break;
        }
    }
    else
    {
        gaf_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, GAF_RSP, src_id);
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_uc_cli_msg_cbs =
{
    .cb_init = NULL,
    .cb_req_msg_handler = bap_uc_cli_msg_req_handler,
    .cb_cmd_msg_handler = bap_uc_cli_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * @brief Get message interface for BAP Unicast Client block
 *
 * @return Pointer to message interface structure
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_uc_cli_msg_get_itf(void)
{
    return (&bap_uc_cli_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Get set of callback functions for BAP Unicast Client block
 *
 * @return Pointer to set of callback functions
 ****************************************************************************************
 */
const bap_uc_cli_cb_t* bap_uc_cli_msg_get_cb(void)
{
    return (&bap_uc_cli_msg_cb);
}

#endif //(GAF_API_MSG && GAF_BAP_UC_CLI)

/// @} BAP_UC_CLI_MSG
