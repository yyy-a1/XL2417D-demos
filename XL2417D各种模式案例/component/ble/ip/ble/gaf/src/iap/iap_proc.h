/**
 ****************************************************************************************
 *
 * @file iap_proc.h
 *
 * @brief Isochronous Access Profile - Header file for Procedure Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef IAP_PROC_H_
#define IAP_PROC_H_

/**
 ****************************************************************************************
 * @addtogroup IAP_PROC Isochronous Access Profile - Header file for Procedure Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "iap_int.h"        // IAP Internal Definitions

/*
 * FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Start a new procedure for a group
 *
 * @param[in] p_group_info      Pointer to group information structure
 * @param[in] cmd_code          Command code for which procedure is started
 * @param[in] stream_lid        Stream local index if procedure is started for a specific
 * stream
 ****************************************************************************************
 */
void iap_proc_start(iap_group_info_t* p_group_info, uint16_t cmd_code, uint8_t stream_lid);

/**
 ****************************************************************************************
 * @brief End a group procedure
 *
 * @param[in] p_group_info      Pointer to group information structure
 * @param[in] status            Procedure status
 ****************************************************************************************
 */
void iap_proc_end(iap_group_info_t* p_group_info, uint16_t status);

/**
 ****************************************************************************************
 * @brief Return if a procedure is currently pending for a group
 *
 * @param[in] p_group_info      Pointer to group information structure
 ****************************************************************************************
 */
bool iap_proc_is_busy(iap_group_info_t* p_group_info);

/**
 ****************************************************************************************
 * @brief End a group procedure with a delay
 *
 * @param[in] p_group_info      Pointer to group information structure
 ****************************************************************************************
 */
void iap_proc_end_delay(iap_group_info_t* p_group_info, iap_proc_cb cb);

/**
 ****************************************************************************************
 * @brief Send an HCI command as part of a procedure
 *
 * @param[in] p_group_info      Pointer to group information structure
 * @param[in] opcode            HCI command opcode
 * @param[in] lid               Group local index or stream local index for which command
 * is sent
 * @param[in] p_msg             Pointer to structure containing command parameters
 ****************************************************************************************
 */
void iap_proc_hci_cmd_send(iap_group_info_t* p_group_info, uint16_t opcode, uint8_t lid, void* p_msg);

/**
 ****************************************************************************************
 * @brief Inform about reception of a command event (status event or complete event)
 *
 * @param[in] opcode            Opcode for which command event has been received
 * @param[out p_lid             If command event was expected, local index for which HCI command
 * had been sent is returned using this pointer
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t iap_proc_hci_cmd_evt_rx(uint16_t opcode, uint8_t* p_lid);

/// @}

#endif // IAP_PROC_H_
