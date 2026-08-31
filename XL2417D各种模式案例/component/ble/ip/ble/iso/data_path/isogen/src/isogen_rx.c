/**
 ****************************************************************************************
 *
 * @file isogen_rx.c
 *
 * @brief Isochronous data generator reception path
 *
 * Copyright (C) RivieraWaves 2009-2017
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

#include <string.h>              // standard definition
#include "co_math.h"
#include "co_bt.h"
#include "co_endian.h"
#include "isogen_int.h"
#include "ke_mem.h"
#include "dbg_swdiag.h"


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

__STATIC uint8_t isogen_rx_start(uint8_t channel, uint32_t sdu_interval, uint32_t trans_latency, uint16_t max_sdu);
__STATIC void isogen_rx_stop(uint8_t channel, uint8_t reason);
__STATIC uint8_t* isogen_rx_sdu_get(uint8_t channel, uint32_t* p_ref_time, uint16_t* p_sdu_len);
__STATIC void isogen_rx_sdu_done(uint8_t channel, uint16_t sdu_len, uint32_t bts, uint8_t* p_buf, uint8_t status);

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// ISOGEN RX interface
const struct data_path_itf isogen_rx_itf =
{
    isogen_rx_start,
    isogen_rx_stop,
    isogen_rx_sdu_get,
    isogen_rx_sdu_done,
};

/*
 * LOCAL FUNCTION DECLARATIONS
 ****************************************************************************************
 */

__STATIC uint8_t isogen_rx_start(uint8_t channel, uint32_t sdu_interval, uint32_t trans_latency, uint16_t max_sdu)
{
    uint8_t status = CO_ERROR_COMMAND_DISALLOWED;

    if (channel < BLE_ACTIVITY_MAX)
    {
        struct isogen_rx_info *p_rx_env = isogen_env.p_rx[channel];

        if (p_rx_env == NULL)
        {
            struct isogen_stat    *p_stat;
            // Compute number of TX buffer
            uint8_t nb_buf = CO_DIVIDE_CEIL(trans_latency, sdu_interval);
            // Compute environment size
            uint16_t env_size = sizeof(struct isogen_rx_info) + (sizeof(struct isogen_buf_info) * nb_buf) + (nb_buf * max_sdu);
            uint8_t* p_buf_cursor;
            uint8_t i;

            // Initialize statistics
            isogen_stat_create(channel, ISO_SEL_RX);
            p_stat = isogen_env.p_stat[channel];

            // Allocate environment memory for Controller to Host path
            p_rx_env = (struct isogen_rx_info*) ke_malloc(env_size, KE_MEM_ENV);
            memset(p_rx_env, 0, env_size);

            p_rx_env->nb_buf             = nb_buf;
            p_rx_env->max_sdu            = max_sdu;
            p_rx_env->buf_idx            = 0;
            p_rx_env->sdu_cnt_offset     = 0;
            p_rx_env->first_sdu_received = false;

            p_buf_cursor = ((uint8_t*) p_rx_env) + sizeof(struct isogen_rx_info) + (sizeof(struct isogen_buf_info) * nb_buf);

            // Allocate number of buffer required
            for (i = 0; i < nb_buf; i++)
            {
                struct isogen_buf_info *p_buf_info = &(p_rx_env->buf[i]);

                p_buf_info->p_buf = p_buf_cursor;
                p_buf_cursor     += max_sdu;
            }

            isogen_env.p_rx[channel] = p_rx_env;

            // Prepare everything to start channel
            p_stat->started          = true;

            status = CO_ERROR_NO_ERROR;
        }
    }

    return (status);
}

__STATIC void isogen_rx_stop(uint8_t channel, uint8_t reason)
{
    // Check channel available and active
    if (channel < BLE_ACTIVITY_MAX)
    {
        struct isogen_rx_info *p_rx_env = isogen_env.p_rx[channel];

        // Check that channel is available
        if (p_rx_env != NULL)
        {
            // Clear environment
            ke_free(p_rx_env);
            isogen_env.p_rx[channel] = NULL;

            // stop tx statistics
            isogen_stat_cleanup(channel, ISO_SEL_RX);
        }
    }
}

__STATIC uint8_t* isogen_rx_sdu_get(uint8_t channel, uint32_t* p_ref_time, uint16_t* p_sdu_len)
{
    uint8_t* p_buf = NULL;

    if (channel < BLE_ACTIVITY_MAX)
    {
        struct isogen_rx_info *p_rx_env = isogen_env.p_rx[channel];

        if (p_rx_env != NULL)
        {
            DBG_SWDIAG(TST , RX_GET, 1);
            // Take information about next buffer that can be provided to the HW
            struct isogen_buf_info *p_buf_info = &(p_rx_env->buf[p_rx_env->buf_idx]);

            *p_sdu_len = p_rx_env->max_sdu;
            p_buf      = p_buf_info->p_buf;

            DBG_SWDIAG(TST , RX_GET, 0);
        }
    }

    return (p_buf);
}

__STATIC void isogen_rx_sdu_done(uint8_t channel, uint16_t sdu_len, uint32_t ref_time, uint8_t* p_buf, uint8_t status)
{
    if (channel < BLE_ACTIVITY_MAX)
    {
        struct isogen_rx_info *p_rx_env = isogen_env.p_rx[channel];
        struct isogen_stat    *p_stat   = isogen_env.p_stat[channel];

        // Handles the isochronous interrupt to process isochronous data.
        if ((p_rx_env != NULL) && (p_rx_env->nb_buf > 0))
        {
            struct isogen_buf_info *p_buf_info = &(p_rx_env->buf[p_rx_env->buf_idx]);

            DBG_SWDIAG(TST , RX_ISR, 1);
            p_stat->nb_rx++;
            CO_VAL_INC(p_rx_env->buf_idx, p_rx_env->nb_buf);

            switch(status)
            {
                case SDU_NOT_GRANTED:
                {
                    p_stat->nb_rx_not_granted++;

                    DBG_SWDIAG(ISOGEN , RX_NOT_GRANT, 1);
                    DBG_SWDIAG(ISOGEN , RX_NOT_GRANT, 0);
                } break;
                case SDU_OK:
                {
                    if(sdu_len == 0)
                    {
                        // Empty packet received
                        p_stat->nb_rx_empty++;

                        DBG_SWDIAG(ISOGEN , RX_EMPTY, 1);
                        DBG_SWDIAG(ISOGEN , RX_EMPTY, 0);
                    }
                    else if (sdu_len < 4)
                    {
                        // Invalid packet length received
                        p_stat->nb_rx_data_err++;

                        DBG_SWDIAG(ISOGEN , RX_DATA_ERR, 1);
                        DBG_SWDIAG(ISOGEN , RX_DATA_ERR, 0);
                    }
                    else
                    {
                        bool data_err = true;
                        uint8_t* p_buf = p_buf_info->p_buf;

                        // In Framed mode, the SDU counter offset must be computed according to first valid SDU received
                        if(!p_rx_env->first_sdu_received)
                        {
                            p_rx_env->sdu_cnt_offset = co_btohl(co_read32p(p_buf)) - p_buf_info->exp_sdu_cnt;
                            p_rx_env->first_sdu_received = true;
                        }

                        // Check SDU counter TODO errata 14897
//                        if(co_btohl(co_read32p(p_buf)) == (p_buf_info->exp_sdu_cnt + p_rx_env->sdu_cnt_offset))
                        {
                            data_err = false;
                        }

                        if(data_err)
                        {
                            p_stat->nb_rx_data_err++;

                            DBG_SWDIAG(ISOGEN , RX_DATA_ERR, 1);
                            DBG_SWDIAG(ISOGEN , RX_DATA_ERR, 0);
                        }
                        else
                        {
                            p_stat->nb_rx_ok++;
                            DBG_SWDIAG(ISOGEN , RX_OK, 1);
                            DBG_SWDIAG(ISOGEN , RX_OK, 0);
                        }
                    }
                } break;
                case SDU_SYNC_ERR:
                {
                    p_stat->nb_rx_sync_err++;
                    DBG_SWDIAG(ISOGEN , RX_SYNC_ERR, 1);
                    DBG_SWDIAG(ISOGEN , RX_SYNC_ERR, 0);
                } break;
                case SDU_SIZE_EXCEED:
                case SDU_UNEXPECTED_FORMAT:
                case SDU_PARTIALLY_RECEIVED:
                case SDU_PKT_LOST:
                case SDU_CRC_ERR:
                {
                    p_stat->nb_rx_crc_err++;
                    DBG_SWDIAG(ISOGEN , RX_CRC_ERR, 1);
                    DBG_SWDIAG(ISOGEN , RX_CRC_ERR, 0);
                } break;
                default: // Not expected
                {
                    ASSERT_INFO(0, channel, status);
                } break;
            }
            DBG_SWDIAG(TST , RX_ISR, 0);
        }
    }
}


/*
 * EXPORTED FUNCTION DEFINITION
 ****************************************************************************************
 */


#endif //(BLE_ISOGEN)

/// @} ISOGEN
