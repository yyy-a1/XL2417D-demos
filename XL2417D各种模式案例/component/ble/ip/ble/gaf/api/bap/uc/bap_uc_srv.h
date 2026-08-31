/**
 ****************************************************************************************
 *
 * @file bap_uc_srv.h
 *
 * @brief Basic Audio Profile - Unicast Server - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_UC_SRV_H_
#define BAP_UC_SRV_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_UC_SRV Basic Audio Profile - Unicast Server
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Definitions
#include "bap_uc.h"             // Basic Audio Profile - Unicast Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Maximum number of ASE characteristics that can be supported
#define BAP_UC_SRV_NB_ASES_MAX      (15)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for BAP Unicast Server
enum bap_uc_srv_cmd_code
{
    BAP_UC_SRV_DISABLE = GAF_CODE(BAP, UC_SRV, 0),
    BAP_UC_SRV_RELEASE = GAF_CODE(BAP, UC_SRV, 1),
    BAP_UC_SRV_GET_QUALITY = GAF_CODE(BAP, UC_SRV, 2),
    BAP_UC_SRV_VS_SET_TRIGGER = GAF_CODE(BAP, UC_SRV, 3),
};

/// List of GAF_REQ command codes for BAP Unicast Server
enum bap_uc_srv_req_code
{
    BAP_UC_SRV_RESTORE_BOND_DATA = GAF_CODE(BAP, UC_SRV, 0),
    BAP_UC_SRV_RESTORE_BOND_DATA_CODEC = GAF_CODE(BAP, UC_SRV, 1),
    BAP_UC_SRV_CONFIGURE_CODEC = GAF_CODE(BAP, UC_SRV, 2),
    BAP_UC_SRV_UPDATE_METADATA = GAF_CODE(BAP, UC_SRV, 3),
};

/// List of GAF_IND indication codes for BAP Unicast Server
enum bap_uc_srv_ind_code
{
    BAP_UC_SRV_BOND_DATA = GAF_CODE(BAP, UC_SRV, 0),
    BAP_UC_SRV_ASE_STATE = GAF_CODE(BAP, UC_SRV, 1),
    BAP_UC_SRV_CIS_STATE = GAF_CODE(BAP, UC_SRV, 2),
};

/// List of GAF_REQ_IND request indication codes for BAP Unicast Server
enum bap_uc_srv_req_ind_code
{
    BAP_UC_SRV_CONFIGURE_CODEC_RI = GAF_CODE(BAP, UC_SRV, 0),
    BAP_UC_SRV_ENABLE = GAF_CODE(BAP, UC_SRV, 1),
    BAP_UC_SRV_UPDATE_METADATA_RI = GAF_CODE(BAP, UC_SRV, 2),
    BAP_UC_SRV_RELEASE_RI = GAF_CODE(BAP, UC_SRV, 3),
};

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum bap_uc_srv_cmd_code)
 * @param[in] status        Status
 * @param[in] ase_lid       ASE local index
 ****************************************************************************************
 */
typedef void (*bap_uc_srv_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t ase_lid);

/**
 ****************************************************************************************
 * @brief Callback function called each time BAP_UC_SRV_GET_QUALITY command has been completed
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
typedef void (*bap_uc_srv_cb_quality_cmp_evt)(uint16_t status, uint8_t ase_lid, uint32_t tx_unacked_packets,
                                              uint32_t tx_flushed_packets, uint32_t tx_last_subevent_packets,
                                              uint32_t retransmitted_packets, uint32_t crc_error_packets,
                                              uint32_t rx_unreceived_packets, uint32_t duplicate_packets);

/**
 ****************************************************************************************
 * @brief Callback function called when client configuration for Audio Stream Control Service has been updated
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client configuration bit field
 * @param[in] ase_cli_cfg_bf    ASE Client configuration bit field
 ****************************************************************************************
 */
typedef void (*bap_uc_srv_cb_bond_data)(uint8_t con_lid, uint8_t cli_cfg_bf, uint16_t ase_cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Callback function called when state of an ASE has been updated
 *
 * @param[in] ase_lid       ASE local index
 * @param[in] con_lid       Connection local index
 * @param[in] state         State (@see enum bap_uc_ase_state)
 * @param[in] direction     Direction (@see enum gaf_direction)
 ****************************************************************************************
 */
typedef void (*bap_uc_srv_cb_ase_state)(uint8_t ase_lid, uint8_t con_lid, uint8_t state, uint8_t direction);

/**
 ****************************************************************************************
 * @brief Callback function called when state of a CIS has been updated
 *
 * @param[in] ase_lid_sink  ASE local index for Sink direction
 * @param[in] ase_lid_src   ASE local index for Source direction
 * @param[in] CIG ID        CIG ID
 * @param[in] CIS ID        CIS ID
 * @param[in] conhdl        Connection handle
 ****************************************************************************************
 */
typedef void (*bap_uc_srv_cb_cis_state)(uint8_t ase_lid_sink, uint8_t ase_lid_src, uint8_t cig_id, uint8_t cis_id,
                                        uint16_t conhdl);

/**
 ****************************************************************************************
 * @brief Callback function called when a client device successfully write ASE Control Point characteristic with
 * Configure Codec operation
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] ase_lid           ASE local index
 * @param[in] direction         Direction (@see enum gaf_direction)
 * @param[in] tgt_latency       Target Latency (@see enum bap_uc_tgt_latency)
 * @param[in] tgt_phy           Target PHY (@see enum bap_uc_tgt_phy)
 * @param[in] p_codec_id        Pointer to Codec ID
 * @param[in] p_codec_cfg       Pointer to Codec Configuration
 *                              To be casted as @see bap_lc3_cfg_ptr_t for LC3
 *                              To be casted as @see bap_vendor_codec_cfg_ptr_t for Vendor Codec
 ****************************************************************************************
 */
typedef void (*bap_uc_srv_cb_configure_codec_req)(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid,
                                                  uint8_t direction, uint8_t tgt_latency, uint8_t tgt_phy,
                                                  gaf_codec_id_t* p_codec_id, void* p_codec_cfg);

/**
 ****************************************************************************************
 * @brief Callback function called when a client device successfully write ASE Control Point characteristic with
 * Enable operation
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] p_metadata        Pointer to Metadata structure
 ****************************************************************************************
 */
typedef void (*bap_uc_srv_cb_enable_req)(uint8_t ase_lid, bap_metadata_cfg_ptr_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Callback function called when a client device successfully write ASE Control Point characteristic with
 * Update Metadata operation
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] p_metadata        Pointer to Metadata structure
 ****************************************************************************************
 */
typedef void (*bap_uc_srv_cb_update_metadata_req)(uint8_t ase_lid, bap_metadata_cfg_ptr_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Callback function called when a client device successfully write ASE Control Point characteristic with
 * Release operation
 *
 * @param[in] ase_lid           ASE local index
 ****************************************************************************************
 */
typedef void (*bap_uc_srv_cb_release_req)(uint8_t ase_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Audio Stream Control Service Server
typedef struct bap_uc_srv_cb
{
    /// Callback function called each time a command has been completed
    bap_uc_srv_cb_cmp_evt cb_cmp_evt;
    /// Callback function called each time BAP_UC_SRV_GET_QUALITY command has been completed
    bap_uc_srv_cb_quality_cmp_evt cb_quality_cmp_evt;
    /// Callback function called when client configuration for Audio Stream Control Service has been updated
    bap_uc_srv_cb_bond_data cb_bond_data;
    /// Callback function called when state of an ASE has been updated
    bap_uc_srv_cb_ase_state cb_ase_state;
    /// Callback function called when state of a CIS has been updated
    bap_uc_srv_cb_cis_state cb_cis_state;
    /// Callback function called when a client device successfully write ASE Control Point characteristic with
    /// Configure Codec operation
    bap_uc_srv_cb_configure_codec_req cb_configure_codec_req;
    /// Callback function called when a client device successfully write ASE Control Point characteristic with
    /// Enable operation
    bap_uc_srv_cb_enable_req cb_enable_req;
    /// Callback function called when a client device successfully write ASE Control Point characteristic with
    /// Update Metadata operation
    bap_uc_srv_cb_update_metadata_req cb_update_metadata_req;
    /// Callback function called when a client device successfully write ASE Control Point characteristic with
    /// Release operation
    bap_uc_srv_cb_release_req cb_release_req;
} bap_uc_srv_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_BAP_UC_SRV)

/**
 ****************************************************************************************
 * @brief Set bonding information related to Audio Stream Control Service after connection with a peer device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client configuration bit field for Audio Stream Control Service
 *                              Each bit correspond to a characteristic in the range [0, BAP_UC_CHAR_TYPE_ASE[
 * @param[in] ase_cli_cfg_bf    Client configuration bit field for instances of the ASE characteristics
 *                              Each bit correspond to an instance of the ASE characteristic
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_srv_restore_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf, uint16_t ase_cli_cfg_bf);

/**
 ****************************************************************************************
 * @brief Set stored Codec Configuration for an ASE after connection with a peer device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_lid           ASE local index
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] direction         Direction (@see enum gaf_direction)
 * @param[in] p_codec_id        Pointer to Codec ID
 * @param[in] p_qos_req         Pointer to QoS Requirements structure
 * @param[in] ctl_delay_us      Controller delay in microseconds
 * @param[in] dp_id             Data Path ID
 * @param[in] p_cfg             Pointer to Codec Configuration
 *                              To be casted as @see bap_lc3_cfg_t for LC3
 *                              To be casted as @see bap_vendor_codec_cfg_t for Vendor Codec
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_srv_restore_bond_data_codec(uint8_t con_lid, uint8_t ase_lid, uint8_t ase_instance_lid,
                                            uint8_t direction, gaf_codec_id_t* p_codec_id, bap_qos_req_t* p_qos_req,
                                            uint32_t ctl_delay_us, uint8_t dp_id, void* p_cfg);

/**
 ****************************************************************************************
 * @brief Configure Codec for an ASE
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_lid           ASE local index
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] direction         Direction (@see enum gaf_direction)
 * @param[in] p_codec_id        Pointer to Codec ID
 * @param[in] p_qos_req         Pointer to QoS Requirements structure
 * @param[in] ctl_delay_us      Controller delay in microseconds
 * @param[in] dp_id             Data Path ID
 * @param[in] p_cfg             Pointer to Codec Configuration
 *                              To be casted as @see bap_lc3_cfg_ptr_t for LC3
 *                              To be casted as @see bap_vendor_codec_cfg_ptr_t for Vendor Codec
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_srv_configure_codec(uint8_t con_lid, uint8_t ase_lid, uint8_t ase_instance_idx, uint8_t direction,
                                    gaf_codec_id_t* p_codec_id, bap_qos_req_t* p_qos_req, uint32_t ctl_delay_us,
                                    uint8_t dp_id, void* p_cfg);

/**
 ****************************************************************************************
 * @brief Update Metadata for an ASE
 *
 * @param[in] ase_lid       ASE local index
 * @param[in] p_metadata    Pointer to Metadata structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_srv_update_metadata(uint8_t ase_lid, bap_metadata_cfg_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Disable an ASE
 *
 * @param[in] ase_lid       ASE local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_srv_disable(uint8_t ase_lid);

/**
 ****************************************************************************************
 * @brief Release an ASE
 *
 * @param[in] ase_lid       ASE local index
 * @param[in] idle          Indicate if ASE next state will be Idle or Codec Configured
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_srv_release(uint8_t ase_lid, bool idle);

/**
 ****************************************************************************************
 * @brief Get link quality information for stream an ASE is part of
 *
 * @param[in] ase_lid       ASE local index
 ****************************************************************************************
 */
uint16_t bap_uc_srv_get_quality(uint8_t ase_lid);

#if (GAF_VS)
/**
 ****************************************************************************************
 * @brief Vendor specific command allowing to set a periodic trigger
 *
 * @param[in] ase_lid               ASE local index
 * @param[in] enable                Indicate if periodic trigger must be enabled or disabled
 * @param[in] trigger_offset_us     Trigger offset in microseconds
 *                                   - For source direction, trigger offset is applied using SDU at source reference
 *                                   - For sink direction, trigger offset is applied using SDU at direction reference
 *                                   (SDU at source + transport latency)
 ****************************************************************************************
 */
uint16_t bap_uc_srv_vs_set_trigger(uint8_t ase_lid, uint8_t enable, uint32_t trigger_offset_us);
#endif //(GAF_VS)

/**
 ****************************************************************************************
 * @brief Confirmation for BAP_UC_SRV_CONFIGURE_CODEC request indication
 *
 * @param[in] rsp_code          Response code (@see enum bap_uc_cp_rsp_code)
 * @param[in] reason            Reason (@see enum bap_uc_cp_reason)
 * @param[in] ase_lid           ASE local index
 * @param[in] p_qos_req         Pointer to QoS Requirements structure
 * @param[in] p_codec_cfg       Pointer to Codec Configuration
 *                              To be casted as @see bap_lc3_cfg_ptr_t for LC3
 *                              To be casted as @see bap_vendor_codec_cfg_ptr_t for Vendor Codec
 * @param[in] ctl_delay_us      Controller delay in microseconds
 * @param[in] dp_id             Data Path ID
 ****************************************************************************************
 */
void bap_uc_srv_configure_codec_cfm(uint8_t rsp_code, uint8_t reason, uint8_t ase_lid, bap_qos_req_t* p_qos_req,
                                    void* p_codec_cfg, uint32_t ctl_delay_us, uint8_t dp_id);

/**
 ****************************************************************************************
 * @brief Confirmation for BAP_UC_SRV_ENABLE request indication
 *
 * @param[in] rsp_code      Response code (@see enum bap_uc_cp_rsp_code)
 * @param[in] reason        Reason (@see enum bap_uc_cp_reason)
 * @param[in] p_metadata    Pointer to Metadata structure
 ****************************************************************************************
 */
void bap_uc_srv_enable_cfm(uint8_t rsp_code, uint8_t reason, bap_metadata_cfg_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Confirmation for BAP_UC_SRV_UPDATE_METADATA request indication
 *
 * @param[in] rsp_code      Response code (@see enum bap_uc_cp_rsp_code)
 * @param[in] reason        Reason (@see enum bap_uc_cp_reason)
 * @param[in] p_metadata    Pointer to Metadata structure
 ****************************************************************************************
 */
void bap_uc_srv_update_metadata_cfm(uint8_t rsp_code, uint8_t reason, bap_metadata_cfg_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Confirmation for BAP_UC_SRV_RELEASE request indication
 *
 * @param[in] rsp_code      Response code (@see enum bap_uc_cp_rsp_code)
 * @param[in] reason        Reason (@see enum bap_uc_cp_reason)
 * @param[in] idle          Indicate if next state of ASE being released will be Idle or Codec Configured
 ****************************************************************************************
 */
void bap_uc_srv_release_cfm(uint8_t rsp_code, uint8_t reason, bool idle);

#endif //(GAF_BAP_UC_SRV)

/// @}

#endif // BAP_UC_SRV_H_
