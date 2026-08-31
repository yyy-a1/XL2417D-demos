/**
 ****************************************************************************************
 *
 * @file isogen.h
 *
 * @brief Declaration of the functions used for Isochronous Payload Generator transport layer
 *
 * Copyright (C) RivieraWaves 2009-2017
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ISOGEN
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

#if (BLE_ISOGEN)

#include "rwip.h"
#include "isogen_int.h"
#include "ke_mem.h"
#include "ke_event.h"
#include "co_list.h"
#include "arch.h"
#include "hci.h"
#include "ke_msg.h"
#include "lli.h"

#include <string.h>
#include "co_math.h"

/*
 * DEFINES
 ****************************************************************************************
 */


/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */


/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */



/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// Isochronous Payload Generator TL environment
struct isogen_env_tag isogen_env;

/*
 * LOCAL FUNCTION DECLARATIONS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Send a vendor specific event with statistics about the Isochronous Generator data path
 *
 * @param channel Channel handle of the isochronous link
 ****************************************************************************************
 */
__STATIC void isogen_send_statistics(uint8_t channel)
{
    struct isogen_stat            *p_stat = isogen_env.p_stat[channel];

    if(p_stat->started)
    {
        // Allocate HCI message
        struct hci_vs_isogen_stat_evt *p_evt  = KE_MSG_ALLOC(HCI_DBG_EVT, 0, 0, hci_vs_isogen_stat_evt);

        // fill HCI event info
        p_evt->subcode           = HCI_VS_ISOGEN_STAT_EVT_SUBCODE;
        p_evt->iso_hdl           = BLE_CHANHDL_TO_ISOHDL(channel);

        // Fill RX statistics
        p_evt->nb_rx             = p_stat->nb_rx;
        p_evt->nb_rx_ok          = p_stat->nb_rx_ok;
        p_evt->nb_rx_crc_err     = p_stat->nb_rx_crc_err;
        p_evt->nb_rx_sync_err    = p_stat->nb_rx_sync_err;
        p_evt->nb_rx_data_err    = p_stat->nb_rx_data_err;
        p_evt->nb_rx_not_granted = p_stat->nb_rx_not_granted;
        p_evt->nb_rx_empty       = p_stat->nb_rx_empty;

        // Fill TX statistics
        p_evt->nb_tx             = p_stat->nb_tx;
        p_evt->nb_tx_ok          = p_stat->nb_tx_ok;
        p_evt->nb_tx_not_granted = p_stat->nb_tx_not_granted;

        // Send the message
        hci_send_2_host(p_evt);
    }
}

/*
 * FUNCTION DEFINITION
 ****************************************************************************************
 */

void isogen_init(uint8_t init_type)
{
    switch (init_type)
    {
        case RWIP_INIT:
        {
            // Do nothing
        }
        break;

        case RWIP_RST:
        {
            // Clean-up open channel
            for (uint8_t channel = 0 ; channel < BLE_ACTIVITY_MAX ; channel++)
            {
                if (isogen_env.p_tx[channel] != NULL)
                {
                    ke_free(isogen_env.p_tx[channel]);
                    isogen_env.p_tx[channel] = NULL;
                }

                if (isogen_env.p_rx[channel] != NULL)
                {
                    ke_free(isogen_env.p_rx[channel]);
                    isogen_env.p_rx[channel] = NULL;
                }

                if (isogen_env.p_stat[channel] != NULL)
                {
                    ke_free(isogen_env.p_stat[channel]);
                    isogen_env.p_stat[channel] = NULL;
                }
            }
        }
        break;

        case RWIP_1ST_RST:
        {
            // Initialize environment variable
            memset(&isogen_env.p_tx, 0, sizeof(isogen_env.p_tx));
            memset(&isogen_env.p_rx, 0, sizeof(isogen_env.p_rx));
            memset(&isogen_env.p_stat, 0, sizeof(isogen_env.p_stat));
        }
        break;

        default:
        {
            // Do nothing
        }
        break;
    }
}

const struct data_path_itf *isogen_itf_get(uint8_t direction)
{
    const struct data_path_itf *p_res = NULL;

    // Get the required interface
    switch (direction)
    {
        case ISO_SEL_TX: { p_res = &isogen_tx_itf;   } break;
        case ISO_SEL_RX: { p_res = &isogen_rx_itf;   } break;
        default:         { /* Nothing to do */       } break;
    }

    return (p_res);
}

void isogen_stat_create(uint8_t channel, uint8_t direction)
{
    // check if statistics not already available for channel
    if(isogen_env.p_stat[channel] == NULL)
    {
        // allocate an initiate statistics for the channel
        isogen_env.p_stat[channel] = ke_malloc(sizeof(struct isogen_stat), KE_MEM_ENV);

        memset(isogen_env.p_stat[channel], 0, sizeof(struct isogen_stat));

        // Initialize test payload type to default maximum length
        isogen_env.p_stat[channel]->payload_type = ISO_TEST_MAX_LEN;
    }

    isogen_env.p_stat[channel]->direction |= CO_BIT(direction);
}

void isogen_stat_cleanup(uint8_t channel, uint8_t direction)
{
    if(isogen_env.p_stat[channel] != NULL)
    {
        isogen_env.p_stat[channel]->direction &= ~CO_BIT(direction);

        // check if no more environment is set for the channel
        if(isogen_env.p_stat[channel]->direction == 0)
        {
            // send statistics
            isogen_send_statistics(channel);

            // Clean-up statistics environment
            ke_free(isogen_env.p_stat[channel]);
            isogen_env.p_stat[channel] = NULL;
        }
    }
}

uint8_t isogen_get_rx_stat(uint8_t channel, uint32_t* received_pkt_cnt, uint32_t* missed_pkt_cnt, uint32_t* failed_pkt_cnt)
{
    uint8_t status = CO_ERROR_UNKNOWN_CONNECTION_ID;
    struct isogen_stat* p_stat = isogen_env.p_stat[channel];

    if((p_stat != NULL) && p_stat->started)
    {
        // Fill RX statistics
        *received_pkt_cnt = (p_stat->payload_type == ISO_TEST_ZERO_LEN) ? p_stat->nb_rx_empty : p_stat->nb_rx_ok;
        *missed_pkt_cnt = p_stat->nb_rx_not_granted;
        *failed_pkt_cnt = p_stat->nb_rx_crc_err + p_stat->nb_rx_sync_err + p_stat->nb_rx_data_err;

        status = CO_ERROR_NO_ERROR;
    }

    return (status);
}

uint8_t isogen_payload_type_set(uint8_t channel, uint8_t direction, uint8_t payload_type)
{
    uint8_t status = CO_ERROR_UNKNOWN_CONNECTION_ID;
    struct isogen_stat* p_stat = isogen_env.p_stat[channel];

    if((p_stat != NULL) && p_stat->started)
    {
        // Check direction
        switch (direction)
        {
            case ISO_SEL_TX:
            {
                // If a TX data path has been setup
                if(isogen_env.p_tx[channel] != NULL)
                {
                    p_stat->payload_type = payload_type;
                    status = CO_ERROR_NO_ERROR;
                }
            }
            break;
            case ISO_SEL_RX:
            {
                // If a RX data path has been setup
                if(isogen_env.p_rx[channel] != NULL)
                {
                    p_stat->payload_type = payload_type;
                    status = CO_ERROR_NO_ERROR;
                }
            }
            break;
            default:         { /* Nothing to do */       } break;
        }
    }

    return (status);
}

#endif //(BLE_ISOGEN)

/// @} ISOGEN
