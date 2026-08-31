/**
 ****************************************************************************************
 *
 * @file iap_dp.c
 *
 * @brief Isochronous Access Profile - Data Path Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_DP Isochronous Access Profile - Data Path Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "hci.h"                // HCI Definitions
#include "iap_int.h"            // IAP Internal Definitions
#include "iap_intf.h"           // IAP Interface Manager Definitions
#include "iap_proc.h"           // IAP Procedure Manager Definitions
#include "iap_sm.h"             // IAP Stream Manager Definitions
#include "ke_mem.h"             // Kernel Memory Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Data path state values
enum iap_dp_state
{
    /// Not configured
    IAP_DP_STATE_IDLE = 0,
    /// Setup
    IAP_DP_STATE_SETUP,
};

/// Data path procedure type
enum iap_dp_proc
{
    /// No procedure in progress
    IAP_DP_PROC_NONE = 0,
    /// Setup procedure in progress
    IAP_DP_PROC_SETUP,
    /// Remove procedure in progress
    IAP_DP_PROC_REMOVE,
};

/// Bit field meaning for dir_status_bf value for management of data path for a stream
enum iap_dp_dir_status_bf
{
    /// State
    IAP_DP_DIR_STATUS_STATE_LSB = 0,
    IAP_DP_DIR_STATUS_STATE_MASK = 0x03,

    /// Indicate if data path is required to be setup for the direction
    IAP_DP_DIR_STATUS_REQ_POS = 2,
    IAP_DP_DIR_STATUS_REQ_BIT = CO_BIT(IAP_DP_DIR_STATUS_REQ_POS),
};

/// Bit field meaning for status_bf value for management of data path for a stream
enum iap_dp_status_bf
{
    /// Wait for end of set trigger
    IAP_DP_STATUS_WAIT_SET_TRIGGER_POS = 0,
    IAP_DP_STATUS_WAIT_SET_TRIGGER_BIT = CO_BIT(IAP_DP_STATUS_WAIT_SET_TRIGGER_POS),

    /// Current data path procedure
    IAP_DP_STATUS_PROC_LSB = 1,
    IAP_DP_STATUS_PROC_MASK = 0x06,

    /// Directions for which data path are being removed
    IAP_DP_STATUS_REMOVE_DIR_LSB = 3,
    IAP_DP_STATUS_REMOVE_DIR_MASK = 0x18,

    /// Direction for which data path is being setup
    IAP_DP_STATUS_SETUP_DIR_LSB = 5,
    IAP_DP_STATUS_SETUP_DIR_MASK = 0x60,
};

/*
 * HCI SEND FUNCTIONS
 ****************************************************************************************
 */

__STATIC void iap_dp_hci_setup_send(iap_stream_info_t* p_stream_info, uint8_t direction)
{
    // Pointer to data path configuration for the provided direction
    iap_dp_config_t* p_dp_config = p_stream_info->dp_info.p_config[direction];
    // Allocate HCI command message
    struct hci_le_setup_iso_data_path_cmd* p_cmd = KE_MSG_ALLOC_DYN(HCI_COMMAND,
                                                                0, HCI_LE_SETUP_ISO_DATA_PATH_CMD_OPCODE,
                                                                hci_le_setup_iso_data_path_cmd,
                                                                p_dp_config->cfg_len + p_dp_config->add_cfg_len);

    // Fill command parameters
    p_cmd->conhdl = p_stream_info->con_hdl;
    p_cmd->data_path_direction = direction;
    p_cmd->data_path_id = p_dp_config->dp_id;
    p_cmd->ctrl_delay = p_dp_config->ctl_delay_us;
    p_cmd->codec_cfg_len = p_dp_config->cfg_len + p_dp_config->add_cfg_len;
    memcpy(&p_cmd->codec_id[0], &p_dp_config->codec_id[0], CODEC_ID_LEN);
    if (p_dp_config->cfg_len != 0)
    {
        memcpy(&p_cmd->codec_cfg[0], &p_dp_config->p_cfg[0], p_dp_config->cfg_len);
    }
    if (p_dp_config->add_cfg_len != 0)
    {
        memcpy(&p_cmd->codec_cfg[p_dp_config->cfg_len], &p_dp_config->p_add_cfg[0], p_dp_config->add_cfg_len);
    }

    // Send the HCI command
    hci_send_2_controller(p_cmd);
}

__STATIC void iap_dp_hci_remove_send(iap_stream_info_t* p_stream_info, uint8_t direction_bf)
{
    // Allocate HCI command message
    struct hci_le_remove_iso_data_path_cmd* p_cmd = KE_MSG_ALLOC(HCI_COMMAND,
                                                                 0, HCI_LE_REMOVE_ISO_DATA_PATH_CMD_OPCODE,
                                                                 hci_le_remove_iso_data_path_cmd);

    // Fill command parameters
    p_cmd->conhdl = p_stream_info->con_hdl;
    p_cmd->direction = direction_bf;

    // Configure environment for reception of command complete event
    hci_send_2_controller(p_cmd);
}

#if (BLE_EMB_PRESENT)
__STATIC void iap_dp_hci_vs_set_trigger_send(iap_stream_info_t* p_stream_info,
                                             uint8_t direction, uint8_t enable, int32_t trigger_offset_us)
{
    // Allocate HCI command message
    struct hci_vs_set_iso_data_path_trigger_cmd* p_cmd
                                            = KE_MSG_ALLOC(HCI_COMMAND,
                                                           0, HCI_VS_SET_ISO_DATA_PATH_TRIGGER_CMD_OPCODE,
                                                           hci_vs_set_iso_data_path_trigger_cmd);

    // Fill command parameters
    p_cmd->conhdl = p_stream_info->con_hdl;
    p_cmd->direction = direction;
    p_cmd->enable = enable;
    p_cmd->trigger_offset = trigger_offset_us;

    // Keep in mind that trigger is being set
    SETB(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_WAIT_SET_TRIGGER, 1);

    // Configure environment for reception of command complete event
    hci_send_2_controller(p_cmd);
}
#endif //(BLE_EMB_PRESENT)

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Check if data path must be setup or removed for a stream
 *
 * @param[in] p_stream_info            Pointer to Stream information structure
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void iap_dp_check_stream(iap_stream_info_t* p_stream_info)
{
    // Check there is no procedure in progress
    if (GETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_PROC) == IAP_DP_PROC_NONE)
    {
        // Direction bit field
        uint8_t direction_bf = 0;
        // Direction
        uint8_t direction;

        // Check if data path must be removed
        for (direction = IAP_DP_DIRECTION_INPUT; direction < IAP_DP_DIRECTION_MAX; direction++)
        {
            // Check if data path is setup for the direction
            if (GETF(p_stream_info->dp_info.dir_status_bf[direction], IAP_DP_DIR_STATUS_STATE)
                                                                            == IAP_DP_STATE_SETUP)
            {
                if (!GETB(p_stream_info->dp_info.dir_status_bf[direction], IAP_DP_DIR_STATUS_REQ))
                {
                    direction_bf |= CO_BIT(direction);
                }
            }
        }

        if (direction_bf != 0)
        {
            // Remove data paths
            iap_dp_hci_remove_send(p_stream_info, direction_bf);

            // Start remove procedure
            SETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_PROC, IAP_DP_PROC_REMOVE);
            SETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_REMOVE_DIR, direction_bf);
        }
        else
        {
            // Check if data path must be setup
            for (direction = IAP_DP_DIRECTION_INPUT; direction < IAP_DP_DIRECTION_MAX; direction++)
            {
                // Check if data path is setup for the direction
                if (GETF(p_stream_info->dp_info.dir_status_bf[direction], IAP_DP_DIR_STATUS_STATE)
                                                                                == IAP_DP_STATE_IDLE)
                {
                    if (GETB(p_stream_info->dp_info.dir_status_bf[direction], IAP_DP_DIR_STATUS_REQ)
                            && (p_stream_info->dp_info.p_config[direction] != NULL))
                    {
                        // Setup data path
                        iap_dp_hci_setup_send(p_stream_info, direction);

                        // Start setup procedure
                        SETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_PROC, IAP_DP_PROC_SETUP);
                        SETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_SETUP_DIR, direction);
                        break;
                    }
                }
            }
        }
    }
}

/*
 * HCI HANDLERS
 ****************************************************************************************
 */

void iap_dp_hci_cmd_cmp_evt_handler(uint16_t opcode,
                                    struct hci_basic_conhdl_cmd_cmp_evt const* p_evt)
{
    // Status
    uint16_t status = (p_evt->status == CO_ERROR_NO_ERROR) ? IAP_ERR_NO_ERROR : IAP_ERR_LL_ERROR;

    if (opcode == HCI_VS_SET_ISO_DATA_PATH_TRIGGER_CMD_OPCODE)
    {
        // Group information structure
        iap_group_info_t* p_group_info;
        // Stream information structure
        iap_stream_info_t* p_stream_info;
        // Stream local index
        uint8_t stream_lid;

        for (stream_lid = 0; stream_lid < IAP_NB_STREAMS; stream_lid++)
        {
            // Get stream and group information
            if (iap_sm_stream_group_get(stream_lid, &p_stream_info, &p_group_info) == IAP_ERR_NO_ERROR)
            {
                if (GETB(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_WAIT_SET_TRIGGER))
                {
                    SETB(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_WAIT_SET_TRIGGER, 0);
                    break;
                }
            }
        }

        // Inform upper layer about end of command handling
        iap_intf_cb_cmp_evt(p_group_info->intf_lid, IAP_DP_VS_SET_TRIGGER, status,
                            p_group_info->group_lid, p_stream_info->stream_lid);
    }
    else
    {
        do
        {
            // Group information structure
            iap_group_info_t* p_group_info;
            // Stream information structure
            iap_stream_info_t* p_stream_info = iap_sm_stream_seek_conhdl(p_evt->conhdl, &p_group_info);

            if (p_stream_info == NULL)
            {
                break;
            }

            if (opcode == HCI_LE_SETUP_ISO_DATA_PATH_CMD_OPCODE)
            {
                // Direction
                uint8_t direction = GETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_SETUP_DIR);

                if (GETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_PROC) != IAP_DP_PROC_SETUP)
                {
                    break;
                }

                if (status == IAP_ERR_NO_ERROR)
                {
                    // Update state for the direction
                    SETF(p_stream_info->dp_info.dir_status_bf[direction],
                         IAP_DP_DIR_STATUS_STATE, IAP_DP_STATE_SETUP);
                }
                else
                {
                    // Consider setup is no more required
                    SETB(p_stream_info->dp_info.dir_status_bf[direction], IAP_DP_DIR_STATUS_REQ, 0);
                }

                // Inform upper layer about data path state update
                iap_intf_cb_dp_update(p_group_info->intf_lid, p_stream_info->group_lid, p_stream_info->stream_lid,
                                      IAP_DP_UPDATE_SETUP, direction, status);
            }
            else
            {
                // Direction bit field
                uint8_t direction_bf = GETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_REMOVE_DIR);
                // Direction
                uint8_t direction;

                if (GETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_PROC) != IAP_DP_PROC_REMOVE)
                {
                    break;
                }

                for (direction = IAP_DP_DIRECTION_INPUT; direction < IAP_DP_DIRECTION_MAX; direction++)
                {
                    if (direction_bf & CO_BIT(direction))
                    {
                        if (status == IAP_ERR_NO_ERROR)
                        {
                            // Update state for the direction
                            SETF(p_stream_info->dp_info.dir_status_bf[direction],
                                 IAP_DP_DIR_STATUS_STATE, IAP_DP_STATE_IDLE);
                        }
                        else
                        {
                            // TODO [LT] - What to do in this case ?
                            // Consider the DP as removed and do not report error
                            SETF(p_stream_info->dp_info.dir_status_bf[direction],
                                 IAP_DP_DIR_STATUS_STATE, IAP_DP_STATE_IDLE);
                            status = IAP_ERR_NO_ERROR;
                        }
                    }
                }

                // Inform upper layer about data path state update
                iap_intf_cb_dp_update(p_group_info->intf_lid, p_stream_info->group_lid, p_stream_info->stream_lid,
                                      IAP_DP_UPDATE_REMOVE, direction_bf, status);
            }

            // No more procedure in progress
            SETF(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_PROC, IAP_DP_PROC_NONE);

            // Update data path status for the stream
            iap_dp_check_stream(p_stream_info);
        } while (0);
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_dp_init(uint8_t init_type)
{
    // Nothing to do
}

/*
 * API FUNCTIONS
 ****************************************************************************************
 */

uint16_t iap_dp_config(uint8_t stream_lid, uint8_t direction, iap_dp_config_t* p_dp_config)
{
    // Returned status
    uint16_t status;

    // Check provided parameters, at least one data path must be enabled
    if ((p_dp_config != NULL)
            && !((p_dp_config->cfg_len != 0) && (p_dp_config->p_cfg == NULL))
            && !((p_dp_config->add_cfg_len != 0) && (p_dp_config->p_add_cfg == NULL))
            && (direction < IAP_DP_DIRECTION_MAX))
    {
        // Stream information
        iap_stream_info_t* p_stream_info;

        // Get stream and group information
        status = iap_sm_stream_get(stream_lid, &p_stream_info);

        if (status == IAP_ERR_NO_ERROR)
        {
            #if (GAF_API_MSG)
            // Pointer to current configuration
            iap_dp_config_t* p_dp_config_cur = p_stream_info->dp_info.p_config[direction];

            if (p_dp_config_cur != NULL)
            {
                // Pointer to Group information structure
                iap_group_info_t* p_group_info;

                iap_sm_group_get(p_stream_info->group_lid, &p_group_info);

                if (iap_intf_task_id_get(p_group_info->intf_lid) != KE_TASK_INVALID)
                {
                    if (p_dp_config_cur->p_cfg != NULL)
                    {
                        ke_free((void*) p_dp_config_cur->p_cfg);
                    }

                    if (p_dp_config_cur->p_add_cfg != NULL)
                    {
                        ke_free((void*) p_dp_config_cur->p_add_cfg);
                    }

                    ke_free(p_dp_config_cur);
                }
            }
            #endif //(GAF_API_MSG)

            // Keep address of configuration
            p_stream_info->dp_info.p_config[direction] = p_dp_config;

            // Update data path status for the stream
            iap_dp_check_stream(p_stream_info);
        }
    }
    else
    {
        status = IAP_ERR_INVALID_PARAM;
    }

    return (status);
}

uint16_t iap_dp_setup(uint8_t stream_lid, uint8_t direction)
{
    // Returned status
    uint16_t status;

    // Check provided parameters
    if (direction < IAP_DP_DIRECTION_MAX)
    {
        do
        {
            // Stream information
            iap_stream_info_t* p_stream_info;

            // Get stream and group information
            status = iap_sm_stream_get(stream_lid, &p_stream_info);

            if (status != IAP_ERR_NO_ERROR)
            {
                break;
            }

            if (!iap_sm_stream_is_enabled(p_stream_info))
            {
                status = IAP_ERR_STREAM_NOT_ENABLED;
                break;
            }

            if (p_stream_info->dp_info.p_config[direction] == NULL)
            {
                status = IAP_ERR_COMMAND_DISALLOWED;
                break;
            }

            // Update requirement bit
            SETB(p_stream_info->dp_info.dir_status_bf[direction], IAP_DP_DIR_STATUS_REQ, 1);

            // Update data path status for the stream
            iap_dp_check_stream(p_stream_info);
        } while (0);
    }
    else
    {
        status = IAP_ERR_INVALID_PARAM;
    }

    return (status);
}

uint16_t iap_dp_remove(uint8_t stream_lid, uint8_t direction_bf)
{
    // Returned status
    uint16_t status;

    // Mask the provided bit field
    direction_bf &= IAP_DP_DIRECTION_BOTH;

    // Check that a direction is provided
    if (direction_bf != 0)
    {
        // Stream information
        iap_stream_info_t* p_stream_info;

        // Get stream and group information
        status = iap_sm_stream_get(stream_lid, &p_stream_info);

        if (status == IAP_ERR_NO_ERROR)
        {
            // Direction
            uint8_t direction;

            for (direction = IAP_DP_DIRECTION_INPUT; direction < IAP_DP_DIRECTION_MAX; direction++)
            {
                if (direction_bf & CO_BIT(direction))
                {
                    // Update requirement bit
                    SETB(p_stream_info->dp_info.dir_status_bf[direction], IAP_DP_DIR_STATUS_REQ, 0);
                }
            }

            // Update data path status for the stream
            iap_dp_check_stream(p_stream_info);
        }
    }
    else
    {
        status = IAP_ERR_INVALID_PARAM;
    }

    return (status);
}

#if (BLE_EMB_PRESENT)
uint16_t iap_dp_vs_set_trigger(uint8_t stream_lid, uint8_t direction, uint8_t enable,
                               int32_t trigger_offset_us)
{
    // Stream information
    iap_stream_info_t* p_stream_info;
    // Get stream and group information
    uint32_t status = iap_sm_stream_get(stream_lid, &p_stream_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        // Check provided parameter
        if (direction < IAP_DP_DIRECTION_MAX)
        {
            if (iap_sm_stream_is_enabled(p_stream_info))
            {
                if (!GETB(p_stream_info->dp_info.status_bf, IAP_DP_STATUS_WAIT_SET_TRIGGER))
                {
                    // Send trigger command to controller
                    iap_dp_hci_vs_set_trigger_send(p_stream_info, direction, enable, trigger_offset_us);
                }
                else
                {
                    status = IAP_ERR_COMMAND_DISALLOWED;
                }
            }
            else
            {
                status = IAP_ERR_STREAM_NOT_ENABLED;
            }
        }
        else
        {
            status = IAP_ERR_INVALID_PARAM;
        }
    }

    return (status);
}
#endif //(BLE_EMB_PRESENT)

/// @} IAP_DP
