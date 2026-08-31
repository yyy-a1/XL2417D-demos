/**
 ****************************************************************************************
 *
 * @file bap_uc_srv_msg.c
 *
 * @brief Basic Audio Profile - Unicast Server - Message API
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_UC_SRV_MSG Basic Audio Profile - Unicast Server - Message API
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"                // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_BAP_UC_SRV)

#include "gaf_msg_int.h"            // Generic Audio Framework API Message Internal Definitions
#include "bap_uc_srv_msg.h"         // BAP Unicast Server Message Definitions
#include "../codec/bap_codec.h"     // BAP Codec Definitions

/*
 * EXTERNAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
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
__STATIC uint16_t bap_uc_srv_msg_prepare_codec_cfg(const gaf_codec_id_t* p_codec_id, uint16_t cfg_len_in,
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
__STATIC void bap_uc_srv_msg_free_codec_cfg(const gaf_codec_id_t* p_codec_id, void* p_cfg_out)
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
 * @param[in] con_lid           Connection local index
 * @param[in] ase_lid           ASE local index
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t con_lid, uint8_t ase_lid)
{
    // Allocate the response message
    bap_uc_srv_rsp_t* p_rsp = (bap_uc_srv_rsp_t*)ke_msg_alloc(GAF_RSP, bap_msg_task_id,
                                                              TASK_GAF, sizeof(bap_uc_srv_rsp_t));

    if (p_rsp != NULL)
    {
        // Fill the message
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->con_lid = con_lid;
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
 * @brief Send a basic GAF_CMP_EVT message
 *
 * @param[in] cmd_code          Command code
 * @param[in] status            Status
 * @param[in] ase_lid           ASE local index
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t ase_lid)
{
    // Allocate the command complete event message
    bap_uc_srv_cmp_evt_t* p_cmp_evt = (bap_uc_srv_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                          TASK_GAF, sizeof(bap_uc_srv_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->ase_lid = ase_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }}

/**
 ****************************************************************************************
 * @brief Send a GAF_CMP_EVT(BAP_UC_SRV_GET_QUALITY) message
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
__STATIC void bap_uc_srv_msg_cb_quality_cmp_evt(uint16_t status, uint8_t ase_lid,
                                                uint32_t tx_unacked_packets, uint32_t tx_flushed_packets,
                                                uint32_t tx_last_subevent_packets, uint32_t retx_packets,
                                                uint32_t crc_error_packets, uint32_t rx_unrx_packets,
                                                uint32_t duplicate_packets)
{
    // Allocate the indication message
    bap_uc_srv_get_quality_cmp_evt_t* p_cmp_evt
                = (bap_uc_srv_get_quality_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, bap_msg_task_id,
                                                                  TASK_GAF, sizeof(bap_uc_srv_get_quality_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = BAP_UC_SRV_GET_QUALITY;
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
 * @brief Send a GAF_IND(BAP_UC_SRV_BOND_DATA) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client configuration bit field
 * @param[in] ase_cli_cfg_bf    ASE Client configuration bit field
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_cb_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint16_t ase_cli_cfg_bf)
{
    // Allocate the indication message
    bap_uc_srv_bond_data_ind_t* p_ind
                        = (bap_uc_srv_bond_data_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                    TASK_GAF, sizeof(bap_uc_srv_bond_data_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_SRV_BOND_DATA;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;
        p_ind->ase_cli_cfg_bf = ase_cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_SRV_ASE_STATE) message
 *
 * @param[in] ase_lid       ASE local index
 * @param[in] con_lid       Connection local index
 * @param[in] state         State (@see enum bap_uc_ase_state)
 * @param[in] direction     Direction (@see enum gaf_direction)
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_cb_ase_state(uint8_t ase_lid, uint8_t con_lid, uint8_t state, uint8_t direction)
{
    // Allocate the indication message
    bap_uc_srv_ase_state_ind_t* p_ind
                        = (bap_uc_srv_ase_state_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                    TASK_GAF, sizeof(bap_uc_srv_ase_state_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_SRV_ASE_STATE;
        p_ind->ase_lid = ase_lid;
        p_ind->con_lid = con_lid;
        p_ind->state = state;
        p_ind->direction = direction;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(BAP_UC_SRV_CIS_STATE) message
 *
 * @param[in] ase_lid_sink  ASE local index for Sink direction
 * @param[in] ase_lid_src   ASE local index for Source direction
 * @param[in] CIG ID        CIG ID
 * @param[in] CIS ID        CIS ID
 * @param[in] conhdl        Connection handle
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_cb_cis_state(uint8_t ase_lid_sink, uint8_t ase_lid_src, uint8_t cig_id, uint8_t cis_id,
                                          uint16_t conhdl)
{
    // Allocate the indication message
    bap_uc_srv_cis_state_ind_t* p_ind
                        = (bap_uc_srv_cis_state_ind_t*)ke_msg_alloc(GAF_IND, bap_msg_task_id,
                                                                    TASK_GAF, sizeof(bap_uc_srv_cis_state_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = BAP_UC_SRV_CIS_STATE;
        p_ind->ase_lid_sink = ase_lid_sink;
        p_ind->ase_lid_src = ase_lid_src;
        p_ind->cig_id = cig_id;
        p_ind->cis_id = cis_id;
        p_ind->conhdl = conhdl;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(BAP_UC_SRV_CONFIGURE_CODEC) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] ase_lid           ASE local index
 * @param[in] direction         Direction (@see enum gaf_direction)
 * @param[in] p_codec_id        Pointer to Codec ID
 * @param[in] p_codec_cfg       Pointer to Codec Configuration
 *                              To be casted as @see bap_lc3_cfg_ptr_t for LC3
 *                              To be casted as @see bap_vendor_codec_cfg_ptr_t for Vendor Codec
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_cb_configure_codec_req(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid,
                                                    uint8_t direction, uint8_t tgt_latency, uint8_t tgt_phy,
                                                    gaf_codec_id_t* p_codec_id, void* p_codec_cfg)
{
    // Size of Codec Configuration structure
    uint16_t size_cfg;
    // Size of message to allocate
    uint16_t size_msg;
    // Pointer to indication message
    bap_uc_srv_configure_codec_req_ind_t* p_req_ind;

    if (bap_codec_is_lc3(p_codec_id))
    {
        // LC3 Configuration structure
        bap_lc3_cfg_ptr_t* p_lc3_cfg = (bap_lc3_cfg_ptr_t*)p_codec_cfg;

        size_cfg = CO_ALIGN2_HI(sizeof(bap_lc3_cfg_t) + p_lc3_cfg->cfg_len);
    }
    else
    {
        // Vendor Codec Configuration structure
        bap_vendor_codec_cfg_ptr_t* p_vendor_cfg = (bap_vendor_codec_cfg_ptr_t*)p_codec_cfg;

        size_cfg = CO_ALIGN2_HI(sizeof(bap_vendor_codec_cfg_t) + p_vendor_cfg->cfg_len);
    }

    // Allocate the message
    size_msg = sizeof(bap_uc_srv_configure_codec_req_ind_t) + size_cfg;
    p_req_ind = (bap_uc_srv_configure_codec_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id, TASK_GAF, size_msg);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = BAP_UC_SRV_CONFIGURE_CODEC_RI;
        p_req_ind->ase_lid = ase_lid;
        p_req_ind->ase_instance_idx = ase_instance_idx;
        p_req_ind->con_lid = con_lid;
        p_req_ind->direction = direction;
        p_req_ind->tgt_latency = tgt_latency;
        p_req_ind->tgt_phy = tgt_phy;
        p_req_ind->cfg_len = size_cfg;
        memcpy(&(p_req_ind->codec_id), p_codec_id, sizeof(gaf_codec_id_t));

        if (bap_codec_is_lc3(p_codec_id))
        {
            // LC3 Configuration structure
            bap_lc3_cfg_ptr_t* p_lc3_cfg_in = (bap_lc3_cfg_ptr_t*)p_codec_cfg;
            bap_lc3_cfg_t* p_lc3_cfg_out = (bap_lc3_cfg_t*)&(p_req_ind->cfg[0]);

            memcpy(&(p_lc3_cfg_out->params), p_lc3_cfg_in->p_params, sizeof(bap_lc3_param_t));
            p_lc3_cfg_out->cfg_len = p_lc3_cfg_in->cfg_len;

            if (p_lc3_cfg_in->cfg_len != 0)
            {
                memcpy(&(p_lc3_cfg_out->cfg[0]), p_lc3_cfg_in->p_cfg, p_lc3_cfg_in->cfg_len);
            }
        }
        else
        {
            // Vendor Codec Configuration structure
            bap_vendor_codec_cfg_ptr_t* p_vendor_cfg_in = (bap_vendor_codec_cfg_ptr_t*)p_codec_cfg;
            bap_vendor_codec_cfg_t* p_vendor_cfg_out = (bap_vendor_codec_cfg_t*)&(p_req_ind->cfg[0]);

            p_vendor_cfg_out->cfg_len = p_vendor_cfg_in->cfg_len;

            if (p_vendor_cfg_in->cfg_len)
            {
                memcpy(&(p_vendor_cfg_out->cfg[0]), p_vendor_cfg_in->p_cfg, p_vendor_cfg_in->cfg_len);
            }
        }

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(BAP_UC_SRV_UPDATE_METADATA) message
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] p_metadata        Pointer to Metadata structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_cb_enable_req(uint8_t ase_lid, bap_metadata_cfg_ptr_t* p_metadata)
{
    // Size of message to allocate
    uint16_t size = CO_ALIGN4_HI(sizeof(bap_uc_srv_enable_req_ind_t) + p_metadata->metadata_len);
    // Allocate the request indication message
    bap_uc_srv_enable_req_ind_t* p_req_ind
                    = (bap_uc_srv_enable_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id, TASK_GAF, size);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = BAP_UC_SRV_ENABLE;
        p_req_ind->ase_lid = ase_lid;
        p_req_ind->metadata.context_bf = p_metadata->context_bf;
        p_req_ind->metadata.metadata_len = p_metadata->metadata_len;
        memcpy(&(p_req_ind->metadata.metadata[0]), p_metadata->p_metadata, p_metadata->metadata_len);

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(BAP_UC_SRV_UPDATE_METADATA) message
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] p_metadata        Pointer to Metadata structure
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_cb_update_metadata_req(uint8_t ase_lid, bap_metadata_cfg_ptr_t* p_metadata)
{
    // Size of message to allocate
    uint16_t size = CO_ALIGN4_HI(sizeof(bap_uc_srv_enable_req_ind_t) + p_metadata->metadata_len);
    // Allocate the request indication message
    bap_uc_srv_enable_req_ind_t* p_req_ind
                    = (bap_uc_srv_enable_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id, TASK_GAF, size);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = BAP_UC_SRV_UPDATE_METADATA_RI;
        p_req_ind->ase_lid = ase_lid;
        p_req_ind->metadata.context_bf = p_metadata->context_bf;
        p_req_ind->metadata.metadata_len = p_metadata->metadata_len;
        memcpy(&(p_req_ind->metadata.metadata[0]), p_metadata->p_metadata, p_metadata->metadata_len);

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(BAP_UC_SRV_RELEASE) message
 *
 * @param[in] ase_lid           ASE local index
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_cb_release_req(uint8_t ase_lid)
{
    // Allocate the request indication message
    bap_uc_srv_release_req_ind_t* p_req_ind
                    = (bap_uc_srv_release_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, bap_msg_task_id,
                                                                  TASK_GAF, sizeof(bap_uc_srv_release_req_ind_t));

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = BAP_UC_SRV_RELEASE_RI;
        p_req_ind->ase_lid = ase_lid;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Basic Audio Profile - Unicast Server
__STATIC const bap_uc_srv_cb_t bap_uc_srv_msg_cb = {
    .cb_cmp_evt = bap_uc_srv_msg_cb_cmp_evt,
    .cb_quality_cmp_evt = bap_uc_srv_msg_cb_quality_cmp_evt,
    .cb_bond_data = bap_uc_srv_msg_cb_bond_data,
    .cb_ase_state = bap_uc_srv_msg_cb_ase_state,
    .cb_cis_state = bap_uc_srv_msg_cb_cis_state,
    .cb_configure_codec_req = bap_uc_srv_msg_cb_configure_codec_req,
    .cb_enable_req = bap_uc_srv_msg_cb_enable_req,
    .cb_update_metadata_req = bap_uc_srv_msg_cb_update_metadata_req,
    .cb_release_req = bap_uc_srv_msg_cb_release_req,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_SRV_DISABLE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_disable_cmd_handler(bap_uc_srv_disable_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_srv_disable(p_cmd->ase_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_srv_msg_cb_cmp_evt(BAP_UC_SRV_DISABLE, status, p_cmd->ase_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_SRV_RELEASE) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_release_cmd_handler(bap_uc_srv_release_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_srv_release(p_cmd->ase_lid, p_cmd->idle);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_srv_msg_cb_cmp_evt(BAP_UC_SRV_RELEASE, status, p_cmd->ase_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_SRV_VS_SET_TRIGGER) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_vs_set_trigger_cmd_handler(bap_uc_srv_vs_set_trigger_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_srv_vs_set_trigger(p_cmd->ase_lid, p_cmd->enable, p_cmd->trigger_offset_us);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_srv_msg_cb_cmp_evt(BAP_UC_SRV_VS_SET_TRIGGER, status, p_cmd->ase_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(BAP_UC_SRV_GET_QUALITY) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_get_quality_cmd_handler(bap_uc_srv_get_quality_cmd_t const* p_cmd)
{
    // Status
    uint16_t status = bap_uc_srv_get_quality(p_cmd->ase_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        bap_uc_srv_msg_cb_quality_cmp_evt(status, p_cmd->ase_lid, 0, 0, 0, 0, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    bap_uc_srv_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0);
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_UC_SRV_CONFIGURE_CODEC) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_configure_codec_cfm_handler(bap_uc_srv_configure_codec_cfm_t const* p_cfm)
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
    uint16_t status = bap_uc_srv_msg_prepare_codec_cfg(&(p_cfm->codec_id), p_cfm->cfg_len, &p_cfm->cfg[0],
                                                       &u_cfg.lc3_cfg);

    if (status == GAF_ERR_NO_ERROR)
    {
        bap_uc_srv_configure_codec_cfm(p_cfm->rsp_code, p_cfm->reason, p_cfm->ase_lid,
                                       (bap_qos_req_t*)&(p_cfm->qos_req), &u_cfg.lc3_cfg, p_cfm->ctl_delay_us,
                                       p_cfm->dp_id);
    }
    else
    {
        ASSERT_WARN(0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_UC_SRV_ENABLE) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_enable_cfm_handler(bap_uc_srv_enable_cfm_t const* p_cfm)
{
    // Size of Metadata structure
    uint16_t size = CO_ALIGN4_HI(sizeof(bap_metadata_cfg_t) + p_cfm->metadata.metadata_len);
    // Pointer to Metadata structure
    bap_metadata_cfg_t* p_metadata = (bap_metadata_cfg_t*)ke_malloc(size, KE_MEM_KE_MSG);

    if (p_metadata != NULL)
    {
        // Copy the provided configuration
        p_metadata->context_bf = p_cfm->metadata.context_bf;
        p_metadata->metadata_len = p_cfm->metadata.metadata_len;

        if (p_cfm->metadata.metadata_len != 0)
        {
            memcpy(&p_metadata->metadata[0], &p_cfm->metadata.metadata[0], p_cfm->metadata.metadata_len);
        }

        // Call the confirmation function
        bap_uc_srv_enable_cfm(p_cfm->rsp_code, p_cfm->reason, p_metadata);
    }
    else
    {
        ASSERT_WARN(0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_UC_SRV_UPDATE_METADATA) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_update_metadata_cfm_handler(bap_uc_srv_update_metadata_cfm_t const* p_cfm)
{
    // Size of Metadata structure
    uint16_t size = CO_ALIGN4_HI(sizeof(bap_metadata_cfg_t) + p_cfm->metadata.metadata_len);
    // Pointer to Metadata structure
    bap_metadata_cfg_t* p_metadata = (bap_metadata_cfg_t*)ke_malloc(size, KE_MEM_KE_MSG);

    if (p_metadata != NULL)
    {
        // Copy the provided configuration
        p_metadata->context_bf = p_cfm->metadata.context_bf;
        p_metadata->metadata_len = p_cfm->metadata.metadata_len;

        if (p_cfm->metadata.metadata_len != 0)
        {
            memcpy(&p_metadata->metadata[0], &p_cfm->metadata.metadata[0], p_cfm->metadata.metadata_len);
        }

        // Call the confirmation function
        bap_uc_srv_update_metadata_cfm(p_cfm->rsp_code, p_cfm->reason, p_metadata);
    }
    else
    {
        ASSERT_WARN(0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(BAP_UC_SRV_RELEASE) message
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_release_cfm_handler(bap_uc_srv_release_cfm_t const* p_cfm)
{
    bap_uc_srv_release_cfm(p_cfm->rsp_code, p_cfm->reason, p_cfm->idle);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message (Unicast Server)
 *
 * @param[in] p_cfm             Pointer to confirmation message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_dflt_cfm_handler(gaf_cfm_t const* p_cfm)
{
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_UC_SRV_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_restore_bond_data_req_handler(bap_uc_srv_restore_bond_data_req_t const* p_req)
{
    // Status
    uint16_t status = bap_uc_srv_restore_bond_data(p_req->con_lid, p_req->cli_cfg_bf, p_req->ase_cli_cfg_bf);

    // Send the response
    bap_uc_srv_msg_rsp_send(BAP_UC_SRV_RESTORE_BOND_DATA, status, p_req->con_lid, 0);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_UC_SRV_RESTORE_BOND_DATA_CODEC) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_restore_bond_data_codec_req_handler(bap_uc_srv_restore_bond_data_codec_req_t const* p_req)
{
    // Status
    uint16_t status;
    // Pointer to Codec Configuration
    void* p_cfg = ke_malloc(CO_ALIGN4_HI(p_req->cfg_len), KE_MEM_KE_MSG);

    if (p_cfg != NULL)
    {
        // Copy the provided configuration
        memcpy(p_cfg, &p_req->cfg[0], p_req->cfg_len);

        status = bap_uc_srv_restore_bond_data_codec(p_req->con_lid, p_req->ase_lid, p_req->ase_instance_idx,
                                                    p_req->direction, (gaf_codec_id_t*)&(p_req->codec_id),
                                                    (bap_qos_req_t*)&(p_req->qos_req), p_req->ctl_delay_us,
                                                    p_req->dp_id, p_cfg);

        if (status != GAF_ERR_NO_ERROR)
        {
            // Free the allocated structure
            ke_free(p_cfg);
        }
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    // Send the response
    bap_uc_srv_msg_rsp_send(BAP_UC_SRV_RESTORE_BOND_DATA_CODEC, status, p_req->con_lid, p_req->ase_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_UC_SRV_CONFIGURE_CODEC) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_configure_codec_req_handler(bap_uc_srv_configure_codec_req_t const* p_req)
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
    uint16_t status = bap_uc_srv_msg_prepare_codec_cfg(&(p_req->codec_id), p_req->cfg_len, &p_req->cfg[0],
                                                       &u_cfg.lc3_cfg);

    if (status == GAF_ERR_NO_ERROR)
    {
        status = bap_uc_srv_configure_codec(p_req->con_lid, p_req->ase_lid, p_req->ase_instance_idx,
                                            p_req->direction, (gaf_codec_id_t*)&(p_req->codec_id),
                                            (bap_qos_req_t*)&(p_req->qos_req), p_req->ctl_delay_us,
                                            p_req->dp_id, &u_cfg.lc3_cfg);

        if (status != GAF_ERR_NO_ERROR)
        {
            bap_uc_srv_msg_free_codec_cfg(&(p_req->codec_id), &u_cfg.lc3_cfg);
        }
    }

    // Send the response
    bap_uc_srv_msg_rsp_send(BAP_UC_SRV_CONFIGURE_CODEC, status, p_req->con_lid, p_req->ase_lid);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_UC_SRV_UPDATE_METADATA) message
 *
 * @param[in] p_req             Pointer to request message parameters
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_update_metadata_req_handler(bap_uc_srv_update_metadata_req_t const* p_req)
{
    // Status
    uint16_t status;
    // Size of Metadata structure
    uint16_t size = CO_ALIGN4_HI(sizeof(bap_metadata_cfg_t) + p_req->metadata.metadata_len);
    // Pointer to Metadata structure
    bap_metadata_cfg_t* p_metadata = (bap_metadata_cfg_t*)ke_malloc(size, KE_MEM_KE_MSG);

    if (p_metadata != NULL)
    {
        // Copy the provided configuration
        p_metadata->context_bf = p_req->metadata.context_bf;
        p_metadata->metadata_len = p_req->metadata.metadata_len;
        memcpy(&p_metadata->metadata[0], &p_req->metadata.metadata[0], p_req->metadata.metadata_len);

        status = bap_uc_srv_update_metadata(p_req->ase_lid, p_metadata);

        if (status != GAF_ERR_NO_ERROR)
        {
            // Free the allocated structure
            ke_free(p_metadata);
        }
    }
    else
    {
        status = GAF_ERR_INSUFFICIENT_RESOURCES;
    }

    // Send the response
    bap_uc_srv_msg_rsp_send(BAP_UC_SRV_UPDATE_METADATA, status, 0, p_req->ase_lid);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Unicast Server role)
 *
 * @param[in] p_req             Pointer to request message parameters
 * @param[in] src_id            Request message source identifier
 ****************************************************************************************
 */
__STATIC void bap_uc_srv_msg_dflt_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    // Send the response
    bap_uc_srv_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0);
}

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

__STATIC void bap_uc_srv_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cmd->cmd_code)
        {
            case (BAP_UC_SRV_DISABLE):
            {
                bap_uc_srv_msg_disable_cmd_handler((bap_uc_srv_disable_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_SRV_RELEASE):
            {
                bap_uc_srv_msg_release_cmd_handler((bap_uc_srv_release_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_SRV_GET_QUALITY):
            {
                bap_uc_srv_msg_get_quality_cmd_handler((bap_uc_srv_get_quality_cmd_t const*)p_cmd);
            } break;

            case (BAP_UC_SRV_VS_SET_TRIGGER):
            {
                bap_uc_srv_msg_vs_set_trigger_cmd_handler((bap_uc_srv_vs_set_trigger_cmd_t const*)p_cmd);
            } break;

            default:
            {
                bap_uc_srv_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void bap_uc_srv_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_req->req_code)
        {
            case (BAP_UC_SRV_RESTORE_BOND_DATA):
            {
                bap_uc_srv_msg_restore_bond_data_req_handler((bap_uc_srv_restore_bond_data_req_t const*)p_req);
            } break;

            case (BAP_UC_SRV_RESTORE_BOND_DATA_CODEC):
            {
                bap_uc_srv_msg_restore_bond_data_codec_req_handler((bap_uc_srv_restore_bond_data_codec_req_t const*)p_req);
            } break;

            case (BAP_UC_SRV_CONFIGURE_CODEC):
            {
                bap_uc_srv_msg_configure_codec_req_handler((bap_uc_srv_configure_codec_req_t const*)p_req);
            } break;

            case (BAP_UC_SRV_UPDATE_METADATA):
            {
                bap_uc_srv_msg_update_metadata_req_handler((bap_uc_srv_update_metadata_req_t const*)p_req);
            } break;

            default:
            {
                bap_uc_srv_msg_dflt_req_handler(p_req, src_id);
            } break;
        }
    }
    else
    {
        gaf_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, GAF_RSP, src_id);
    }
}

__STATIC void bap_uc_srv_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (bap_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            case (BAP_UC_SRV_CONFIGURE_CODEC_RI):
            {
                bap_uc_srv_msg_configure_codec_cfm_handler((bap_uc_srv_configure_codec_cfm_t const*)p_cfm);
            } break;

            case (BAP_UC_SRV_ENABLE):
            {
                bap_uc_srv_msg_enable_cfm_handler((bap_uc_srv_enable_cfm_t const*)p_cfm);
            } break;

            case (BAP_UC_SRV_UPDATE_METADATA_RI):
            {
                bap_uc_srv_msg_update_metadata_cfm_handler((bap_uc_srv_update_metadata_cfm_t const*)p_cfm);
            } break;

            case (BAP_UC_SRV_RELEASE_RI):
            {
                bap_uc_srv_msg_release_cfm_handler((bap_uc_srv_release_cfm_t const*)p_cfm);
            } break;

            default:
            {
                bap_uc_srv_msg_dflt_cfm_handler(p_cfm);
            } break;
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_uc_srv_msg_cbs =
{
    .cb_init = NULL,
    .cb_req_msg_handler = bap_uc_srv_msg_req_handler,
    .cb_cmd_msg_handler = bap_uc_srv_msg_cmd_handler,
    .cb_cfm_msg_handler = bap_uc_srv_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * @brief Get message interface for BAP Unicast Server block
 *
 * @return Pointer to message interface structure
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_uc_srv_msg_get_itf(void)
{
    return (&bap_uc_srv_msg_cbs);
}

/**
 ****************************************************************************************
 * @brief Get set of callback functions for BAP Unicast Server block
 *
 * @return Pointer to set of callback functions
 ****************************************************************************************
 */
const bap_uc_srv_cb_t* bap_uc_srv_msg_get_cb(void)
{
    return (&bap_uc_srv_msg_cb);
}

#endif //(GAF_API_MSG && GAF_BAP_UC_SRV)

/// @} BAP_UC_SRV_MSG
