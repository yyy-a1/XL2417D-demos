/**
 ****************************************************************************************
 *
 * @file bap_uc_cli.h
 *
 * @brief Basic Audio Profile - Unicast Client - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_UC_CLI_H_
#define BAP_UC_CLI_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_UC_CLI Basic Audio Profile - Unicast Client
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Defines
#include "bap_uc.h"             // Basic Audio Profile - Unicast Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of command types for BAP Unicast Client
enum bap_uc_cli_cmd_type
{
    BAP_UC_CLI_CMD_TYPE_DISCOVER = 0,
    BAP_UC_CLI_CMD_TYPE_CONFIGURE_CODEC,
    BAP_UC_CLI_CMD_TYPE_CONFIGURE_QOS,
    BAP_UC_CLI_CMD_TYPE_ENABLE,
    BAP_UC_CLI_CMD_TYPE_UPDATE_METADATA,
    BAP_UC_CLI_CMD_TYPE_DISABLE,
    BAP_UC_CLI_CMD_TYPE_RELEASE,
    BAP_UC_CLI_CMD_TYPE_GET_QUALITY,
    BAP_UC_CLI_CMD_TYPE_VS_SET_TRIGGER,
    BAP_UC_CLI_CMD_TYPE_GET_CFG,
    BAP_UC_CLI_CMD_TYPE_SET_CFG,
    BAP_UC_CLI_CMD_TYPE_GET_STATE,
};

/// List of GAF_CMD command codes for BAP Unicast Client
enum bap_uc_cli_cmd_code
{
    BAP_UC_CLI_DISCOVER = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_DISCOVER),
    BAP_UC_CLI_CONFIGURE_CODEC = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_CONFIGURE_CODEC),
    BAP_UC_CLI_CONFIGURE_QOS = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_CONFIGURE_QOS),
    BAP_UC_CLI_ENABLE = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_ENABLE),
    BAP_UC_CLI_UPDATE_METADATA = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_UPDATE_METADATA),
    BAP_UC_CLI_DISABLE = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_DISABLE),
    BAP_UC_CLI_RELEASE = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_RELEASE),
    BAP_UC_CLI_GET_QUALITY = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_GET_QUALITY),
    BAP_UC_CLI_VS_SET_TRIGGER = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_VS_SET_TRIGGER),
    BAP_UC_CLI_GET_CFG = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_GET_CFG),
    BAP_UC_CLI_SET_CFG = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_SET_CFG),
    BAP_UC_CLI_GET_STATE = GAF_CODE(BAP, UC_CLI, BAP_UC_CLI_CMD_TYPE_GET_STATE),
};

/// List of GAF_REQ request codes for BAP Unicast Client
enum bap_uc_cli_req_code
{
    BAP_UC_CLI_RESTORE_BOND_DATA = GAF_CODE(BAP, UC_CLI, 0),
    BAP_UC_CLI_RESTORE_BOND_DATA_CODEC = GAF_CODE(BAP, UC_CLI, 1),
    BAP_UC_CLI_CREATE_GROUP = GAF_CODE(BAP, UC_CLI, 2),
    BAP_UC_CLI_REMOVE_GROUP = GAF_CODE(BAP, UC_CLI, 3),
};

/// List of GAF_IND indication codes for BAP Unicast Client
enum bap_uc_cli_ind_code
{
    BAP_UC_CLI_BOND_DATA = GAF_CODE(BAP, UC_CLI, 0),
    BAP_UC_CLI_CFG = GAF_CODE(BAP, UC_CLI, 1),
    BAP_UC_CLI_CIS_STATE = GAF_CODE(BAP, UC_CLI, 2),
    BAP_UC_CLI_STATE_EMPTY = GAF_CODE(BAP, UC_CLI, 3),
    BAP_UC_CLI_STATE_CODEC = GAF_CODE(BAP, UC_CLI, 4),
    BAP_UC_CLI_STATE_QOS = GAF_CODE(BAP, UC_CLI, 5),
    BAP_UC_CLI_STATE_METADATA = GAF_CODE(BAP, UC_CLI, 6),
    BAP_UC_CLI_ERROR = GAF_CODE(BAP, UC_CLI, 7),
    BAP_UC_CLI_SVC_CHANGED = GAF_CODE(BAP, UC_CLI, 8),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Audio Stream Control Service characteristic description structure
typedef struct bap_uc_cli_ascs_char
{
    /// Characteristic value handle
    uint16_t val_hdl;
    /// Client Characteristic Configuration descriptor handle
    uint16_t desc_hdl;
    /// ASE ID
    uint8_t ase_id;
} bap_uc_cli_ascs_char_t;

/// Audio Stream Control Service content description structure
typedef struct bap_uc_cli_ascs
{
    /// Service description
    prf_svc_t svc_info;
    /// Number of discovered ASE characteristics
    uint8_t nb_ases;
    /// Characteristic information structures
    bap_uc_cli_ascs_char_t char_info[__ARRAY_EMPTY];
} bap_uc_cli_ascs_t;

typedef struct bap_uc_cli_grp_param
{
    /// SDU interval from Master to Slave in microseconds
    /// From 0xFF (255us) to 0xFFFF (1.048575s)
    uint32_t sdu_intv_m2s_us;
    /// SDU interval from Slave to Master in microseconds
    /// From 0xFF (255us) to 0xFFFF (1.048575s)
    uint32_t sdu_intv_s2m_us;
    /// Maximum time (in milliseconds) for an SDU to be transported from master controller to slave
    /// controller. From 0x5 (5ms) to 0xFA0 (4s)
    uint16_t tlatency_m2s_ms;
    /// Maximum time (in milliseconds) for an SDU to be transported from slave controller to master
    /// controller. From 0x5 (5ms) to 0xFA0 (4s)
    uint16_t tlatency_s2m_ms;
    /// Sequential or interleaved scheduling
    uint8_t packing;
    /// Unframed or framed mode
    uint8_t framing;
    /// Worst slow clock accuracy of slaves
    uint8_t sca;
} bap_uc_cli_grp_param_t;

/// QoS Configuration structure (short)
typedef struct bap_uc_cli_qos_cfg
{
    /// PHY
    uint8_t phy;
    /// Maximum number of retransmissions for each CIS Data PDU
    /// From 0 to 15
    uint8_t retx_nb;
    /// Maximum SDU size
    /// From 0 to 4095 bytes (0xFFF)
    uint16_t max_sdu_size;
    /// Presentation delay in microseconds
    uint32_t pres_delay_us;
} bap_uc_cli_qos_cfg_t;

/*
 * CALLBACK FUNCTIONS DEFINITION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Callback function called each time a command has been completed
 *
 * @param[in] cmd_code      Command code (@see enum bap_uc_cli_cmd_code)
 * @param[in] status        Status
 * @param[in] con_lid       Connection local index
 * @param[in] ase_info      ASE information (ASE local index or ASE instance index)
 * @param[in] char_type     Characteristic type (@see enum bap_uc_char_type)
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_cmp_evt)(uint16_t cmd_code, uint16_t status, uint8_t con_lid, uint8_t ase_info,
                                      uint8_t char_type);

/**
 ****************************************************************************************
 * @brief Callback function called each time BAP_UC_CLI_GET_QUALITY command has been completed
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
typedef void (*bap_uc_cli_cb_quality_cmp_evt)(uint16_t status, uint8_t ase_lid, uint32_t tx_unacked_packets,
                                              uint32_t tx_flushed_packets, uint32_t tx_last_subevent_packets,
                                              uint32_t retransmitted_packets, uint32_t crc_error_packets,
                                              uint32_t rx_unreceived_packets, uint32_t duplicate_packets);

/**
 ****************************************************************************************
 * @brief Callback function called when Audio Stream Control Service has been discovered in a peer server device
 * database
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_ascs_info       Pointer to Audio Stream Control Service content description
 * structure
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_bond_data)(uint8_t con_lid, bap_uc_cli_ascs_t* p_ascs_info);

/**
 ****************************************************************************************
 * @brief Callback function called when an error has been received for an ASE
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] opcode            Operation code (@see enum bap_uc_opcode)
 * @param[in] rsp_code          Response code (@see enum bap_uc_cp_rsp_code)
 * @param[in] reason            Reason (@see enum bap_uc_cp_reason)
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_error)(uint8_t ase_lid, uint8_t opcode, uint8_t rsp_code, uint8_t reason);

/**
 ****************************************************************************************
 * @brief Callback function called when a client characteristic configuration value has been received
 * from a peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] enabled           Indicate if sending of event is enabled (!= 0) or not
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_cfg)(uint8_t con_lid, uint8_t char_type, uint8_t ase_instance_idx, uint8_t enabled);

/**
 ****************************************************************************************
 * @brief Callback function called when state of a CIS has been updated
 *
 * @param[in] ase_lid_sink      ASE local index for Sink direction
 * @param[in] ase_lid_src       ASE local index for Source direction
 * @param[in] grp_lid           Group local index
 * @param[in] cis_id            CIS ID
 * @param[in] conhdl            Connection handle
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_cis_state)(uint8_t ase_lid_sink, uint8_t ase_lid_src, uint8_t grp_lid, uint8_t cis_id,
                                        uint16_t conhdl);

/**
 ****************************************************************************************
 * @brief Callback function called when state of an ASE has been update and state is Idle or Releasing
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] ase_lid           ASE local index
 * @param[in] state             State (@see enum bap_uc_ase_state)
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_state_empty)(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid, uint8_t state);

/**
 ****************************************************************************************
 * @brief Callback function called when state of an ASE has been update and state is Codec Configured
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
typedef void (*bap_uc_cli_cb_state_codec)(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid,
                                          uint8_t direction, gaf_codec_id_t* p_codec_id, bap_qos_req_t* p_qos_req,
                                          void* p_codec_cfg);

/**
 ****************************************************************************************
 * @brief Callback function called when state of an ASE has been update and state is QoS Configured
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] p_qos_cfg         Pointer to QoS configuration structure
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_state_qos)(uint8_t ase_lid, bap_qos_cfg_t* p_qos_cfg);

/**
 ****************************************************************************************
 * @brief Callback function called when state of an ASE has been update and state is Enable or Streaming or Disabling
 *
 * @param[in] ase_lid           ASE local index
 * @param[in] state             ASE state
 * @param[in] p_metadata        Pointer to Metadata structure
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_state_metadata)(uint8_t ase_lid, uint8_t state, bap_metadata_cfg_ptr_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Callback function called when service changed indication has been received for Audio Stream Control Service
 * from a peer server device
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
typedef void (*bap_uc_cli_cb_svc_changed)(uint8_t con_lid);

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Audio Stream Control Service Client
typedef struct bap_uc_cli_cb
{
    /// Callback function called when a command has been completed
    bap_uc_cli_cb_cmp_evt cb_cmp_evt;
    /// Callback function called when BAP_UC_CLI_GET_QUALITY command has been completed
    bap_uc_cli_cb_quality_cmp_evt cb_quality_cmp_evt;
    /// Callback function called when Audio Stream Control Service has been discovered in a peer server device
    /// database
    bap_uc_cli_cb_bond_data cb_bond_data;
    /// Callback function called when an error has been received for an ASE
    bap_uc_cli_cb_error cb_error;
    /// Callback function called when a client characteristic configuration value has been received from a peer
    /// server device
    bap_uc_cli_cb_cfg cb_cfg;
    /// Callback function called when state of a CIS has been updated
    bap_uc_cli_cb_cis_state cb_cis_state;
    /// Callback function called when state of an ASE has been update and state is Idle or Releasing
    bap_uc_cli_cb_state_empty cb_state_empty;
    /// Callback function called when state of an ASE has been update and state is Codec Configured
    bap_uc_cli_cb_state_codec cb_state_codec;
    /// Callback function called when state of an ASE has been update and state is QoS Configured
    bap_uc_cli_cb_state_qos cb_state_qos;
    /// Callback function called when state of an ASE has been update and state is Enable or Streaming or Disabling
    bap_uc_cli_cb_state_metadata cb_state_metadata;
    /// Callback function called when service changed indication has been received for Audio Stream Control Service
    /// from a peer server device
    bap_uc_cli_cb_svc_changed cb_svc_changed;
} bap_uc_cli_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_BAP_UC_CLI)
/**
 ****************************************************************************************
 * @brief Enable use of Audio Stream Control Service as Client and start discovery of the service in peer server device
 * database
 *
 * @param[in] con_lid       Connection local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_discover(uint8_t con_lid);

/**
 ****************************************************************************************
 * @brief Enable use of BAP Unicast Client module and set bonding information after reconnection with peer server
 * device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] p_ascs_info       Pointer to Audio Stream Control Service content description
 * structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_restore_bond_data(uint8_t con_lid, bap_uc_cli_ascs_t* p_ascs_info);

/**
 ****************************************************************************************
 * @brief Restore bond data about an ASE in Codec Configured state
 *
 * @param[in] con_lid               Connection local index
 * @param[in] ase_instance_idx      ASE instance index
 * @param[in] ase_lid               ASE local index
 * @param[in] direction             Direction (@see enum gaf_direction)
 * @param[in] dp_id                 Data Path ID
 * @param[in] p_codec_id            Pointer to Codec ID
 * @param[in] ctl_delay_us          Controller Delay in microseconds
 * @param[in] p_cfg                 Pointer to Codec Configuration structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_restore_bond_data_codec(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid,
                                            uint8_t direction, uint8_t dp_id, gaf_codec_id_t* p_codec_id,
                                            uint32_t ctl_delay_us, void* p_cfg);

/**
 ****************************************************************************************
 * @brief Create a group
 *
 * @param[in] cig_id            CIG ID
 * @param[in] p_param           Pointer to Group parameters structure
 * @param[out] p_grp_lid        Pointer at which allocated Group local index is returned
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_create_group(uint8_t cig_id, bap_uc_cli_grp_param_t* p_param, uint8_t* p_grp_lid);

/**
 ****************************************************************************************
 * @brief Remove a group
 *
 * @param[in] grp_lid       Group local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_remove_group(uint8_t grp_lid);

/**
 ****************************************************************************************
 * @brief Configure Codec for an ASE
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_instance_idx  ASE instance index
 * @param[in] ase_lid           ASE local index
 * @param[in] direction         Direction (@see enum gaf_direction)
 * @param[in] dp_id             Data Path ID
 * @param[in] p_codec_id        Pointer to Codec ID
 * @param[in] tgt_latency       Target Latency (@see enum bap_uc_tgt_latency)
 * @param[in] tgt_phy           Target PHY (@see enum bap_uc_tgt_phy)
 * @param[in] ctl_delay_us      Controller Delay in microseconds
 * @param[in] p_cfg             Pointer to Codec Configuration structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_configure_codec(uint8_t con_lid, uint8_t ase_instance_idx, uint8_t ase_lid, uint8_t direction,
                                    uint8_t dp_id, gaf_codec_id_t* p_codec_id, uint8_t tgt_latency,
                                    uint8_t tgt_phy, uint32_t ctl_delay_us, void* p_cfg);

/**
 ****************************************************************************************
 * @brief Configure QoS for an ASE
 *
 * @param[in] ase_lid       ASE local index
 * @param[in] grp_lid       Group local index
 * @param[in] cis_id        CIS ID
 * @param[in] p_qos_cfg     Pointer to QoS configuration structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_configure_qos(uint8_t ase_lid, uint8_t grp_lid, uint8_t cis_id, bap_uc_cli_qos_cfg_t* p_qos_cfg);

/**
 ****************************************************************************************
 * @brief Enable an ASE
 *
 * @param[in] ase_lid       ASE local index
 * @param[in] p_metadata    Pointer to Metadata structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_enable(uint8_t ase_lid, bap_metadata_cfg_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Update metadata for an ASE
 *
 * @param[in] ase_lid       ASE local index
 * @param[in] p_metadata    Pointer to Metadata structure
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_update_metadata(uint8_t ase_lid, bap_metadata_cfg_t* p_metadata);

/**
 ****************************************************************************************
 * @brief Disable an ASE (stop streaming)
 *
 * @param[in] ase_lid       ASE local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_disable(uint8_t ase_lid);

/**
 ****************************************************************************************
 * @brief Release an ASE
 *
 * @param[in] ase_lid       ASE local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_release(uint8_t ase_lid);

/**
 ****************************************************************************************
 * @brief Get quality information about an established CIS
 *
 * @param[in] ase_lid       ASE local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_get_quality(uint8_t ase_lid);

#if (GAF_VS)
/**
 ****************************************************************************************
 * @brief Get quality information about an established CIS
 *
 * @param[in] ase_lid       ASE local index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_vs_set_trigger(uint8_t ase_lid, uint8_t enable, uint32_t trigger_offset_us);
#endif //(GAF_VS)

#if (GAF_DBG)
/**
 ****************************************************************************************
 * @brief Get value of an ASE characteristic instance
 *
 * @param[in] con_lid           Connection local index
 * @param[in] ase_instance_idx  ASE instance index
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_get_state(uint8_t con_lid, uint8_t ase_instance_idx);

/**
 ****************************************************************************************
 * @brief Get Client Characteristic Configuration Descriptor value for either an ASE or ASE Control Point
 * characteristic of a peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 * @param[in] ase_instance_idx  ASE instance index for ASE characteristic
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_get_cfg(uint8_t con_lid, uint8_t char_type, uint8_t ase_instance_idx);

/**
 ****************************************************************************************
 * @brief Set Client Characteristic Configuration Descriptor value for either an ASE or ASE Control Point
 * characteristic of a peer server device
 *
 * @param[in] con_lid           Connection local index
 * @param[in] char_type         Characteristic type
 * @param[in] ase_instance_idx  ASE instance index for ASE characteristic
 * @param[in] enable            Indicate if sending of events must be enabled (!= 0) or disabled
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t bap_uc_cli_set_cfg(uint8_t con_lid, uint8_t char_type, uint8_t ase_instance_idx, uint8_t enable);
#endif //(GAF_DBG)
#endif //(GAF_BAP_UC_CLI)

/// @}

#endif // BAP_UC_CLI_H_
