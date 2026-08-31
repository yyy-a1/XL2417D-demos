/**
 ****************************************************************************************
 * @file l2cap_chan.c
 *
 * @brief  L2CAP channel management
 *
 * Copyright (C) RivieraWaves 2017-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup L2CAP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"    // IP configuration

#if BLE_HOST_PRESENT

#if (BLE_L2CAP)
#include "l2cap.h"          // Native API
#include "l2cap_int.h"      // Internals
#include "co_math.h"        // Mathematical utilities
#include "co_endian.h"      // Endianess management

#if BLE_EMB_PRESENT
#include "ble_util_buf.h"   // ACL buffer usage
#include "reg_access.h"     // EM access API
#endif // BLE_EMB_PRESENT

#include "ke_mem.h"         // Memory allocation
#include "gapc.h"           // To convert connection handle to connection index

#include "hci.h"            // HCI communication
#include "ke_msg.h"         // For HCI communication
#include "ke_task.h"        // For task communication

#include "dbg.h"            // Debug API
#include <string.h>         // for memory copy

/*
 * MACROS
 ****************************************************************************************
 */

/*
 * DEFINES
 ****************************************************************************************
 */

/// L2CAP Connection state Bit Field
enum  l2cap_buf_release_bf
{
    /// Connection index
    L2CAP_BUF_RELEASE_CONIDX_MASK   = 0x000000FF,
    L2CAP_BUF_RELEASE_CONIDX_LSB    = 0,
    /// L2CAP Channel local identifier
    L2CAP_BUF_RELEASE_CHAN_LID_MASK = 0x0000FF00,
    L2CAP_BUF_RELEASE_CHAN_LID_LSB  = 8,
    /// Number of reception credit
    L2CAP_BUF_RELEASE_CREDIT_MASK   = 0xFFFF0000,
    L2CAP_BUF_RELEASE_CREDIT_LSB    = 16,
};


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Buffer transmission meta-data
typedef struct l2cap_buf_tx_meta
{
    /// Transmission data cursor
    uint16_t data_cursor;
    /// Size remain to be used into segment (0: new segment can be started)
    uint16_t seg_remain_size;
    /// Dummy parameter provided by upper layer for command execution
    uint16_t dummy;
    /// Token used for TX flow off
    uint16_t tx_flow_off_token;
    #if (RW_DEBUG)
    /// Debug bit field (@see enum l2cap_dbg_bf)
    uint8_t  dbg_bf;
    #endif // (RW_DEBUG)
} l2cap_buf_tx_meta_t;


/// Buffer Reception meta-data
typedef struct l2cap_buf_rx_meta
{
    /// Number of reception credit used
    uint16_t credit;
    /// Reception data cursor
    uint16_t data_cursor;
    /// Size remain to be used into segment (0: new segment can be started)
    uint16_t seg_remain_size;
    /// reception status (if an error is detected)
    uint16_t status;
} l2cap_buf_rx_meta_t;

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */


/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a L2CAP segment, function used to start segment transmission or continue
 *        a paused segment transmission.
 *
 *        This function does not check if there is enough credit to start transmission
 *
 * @param[in] conidx    Connection index
 * @param[in] chan_lid  Channel local identifier
 * @param[in] nb_buffer Number of buffer that can be sent
 ****************************************************************************************
 */
 bool l2cap_chan_segment_send(uint8_t conidx, uint8_t chan_lid, uint8_t* p_nb_buffer)
{
    DBG_FUNC_ENTER(l2cap_chan_segment_send);
    bool segment_done = false;
    l2cap_con_env_t* p_con  = l2cap_env.p_con[conidx];
    l2cap_chan_t*    p_chan = l2cap_chan_get(conidx, chan_lid);

    DBG_SWDIAG(HL, L2CAP_TX, 1);
    if((p_chan != NULL) && (!co_list_is_empty(&(p_chan->tx_queue))))
    {
        // retrieve SDU to transmit and corresponding environment
        co_buf_t* p_sdu = (co_buf_t*) co_list_pick(&(p_chan->tx_queue));
        l2cap_buf_tx_meta_t* p_buf_tx_meta = (l2cap_buf_tx_meta_t*) co_buf_metadata(p_sdu);
        bool new_sdu         = false;
        bool new_seg         = false;
        uint16_t header_size = 0;

        // check if a new segment must be transmitted
        if(p_buf_tx_meta->seg_remain_size == 0)
        {
            new_seg = true;

            // decrement number of credit if supported
            if(GETB(p_chan->config_bf, L2CAP_CHAN_CREDIT_FLOW_EN))
            {
                ASSERT_INFO(p_chan->tx_credit != 0, conidx, chan_lid);
                p_chan->tx_credit -= 1;
            }

            // check if a new SDU is transmitted
            if(p_buf_tx_meta->data_cursor == 0)
            {
                new_sdu = true;
            }

            #if (RW_DEBUG)
            // in debug mode, segment header can be present in data (filled by upper layer)
            if(GETB(p_buf_tx_meta->dbg_bf, L2CAP_DBG_SEG_HEADER_PRESENT))
            {
                p_buf_tx_meta->seg_remain_size = co_min(co_buf_data_len(p_sdu) - p_buf_tx_meta->data_cursor,
                                                       p_chan->tx_mps + L2CAP_HEADER_LEN);
            }
            else
            #endif // (RW_DEBUG)
            {
                // Insert SDU length in L2cap packet
                if(new_sdu && !GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
                {
                    header_size += L2CAP_SDU_LEN;
                }

                // update segment size with size transmit maximum packet size
                p_buf_tx_meta->seg_remain_size = co_min(co_buf_data_len(p_sdu) - p_buf_tx_meta->data_cursor,
                                                       p_chan->tx_mps - header_size);

                // Insert L2CAP header
                header_size += L2CAP_HEADER_LEN;
            }
        }

        // loop until we have enough buffers
        while(*p_nb_buffer > 0)
        {
            // Length of ACL data
            uint16_t data_length = co_min(p_buf_tx_meta->seg_remain_size, l2cap_env.ll_buf_size - header_size);
            uint16_t acl_length = header_size + data_length;
            // Packet Boundary flag
            uint8_t  pb_flag = new_seg ? PBF_1ST_HL_FRAG : PBF_CONT_HL_FRAG;

            // Allocate the message for Controller
            struct hci_acl_data *data_tx = KE_MSG_ALLOC(HCI_ACL_DATA, gapc_get_conhdl(conidx), TASK_L2CAP, hci_acl_data);

            if(data_tx == NULL) { break; } // TODO [FBE] this should disconnect the link

            #if (RW_DEBUG)
            if(new_sdu && GETB(p_buf_tx_meta->dbg_bf, L2CAP_DBG_SEG_CONTINUE))
            {
                pb_flag = PBF_CONT_HL_FRAG;
            }
            #endif // (RW_DEBUG)

            // Fill packet length
            data_tx->length      = acl_length;

            // Fill connection handle + packet boundary and broadcast flags
            data_tx->conhdl_pb_bc_flag = gapc_get_conhdl(conidx);
//            SETF(data_tx->conhdl_pb_bc_flag, HCI_ACL_HDR_HDL,     gapc_get_conhdl(conidx));
            SETF(data_tx->conhdl_pb_bc_flag, HCI_ACL_HDR_PB_FLAG, pb_flag);
            SETF(data_tx->conhdl_pb_bc_flag, HCI_ACL_HDR_BC_FLAG, BCF_P2P);

            //Trace the tx packet
            TRC_REQ_L2CAP_TX(GETF(data_tx->conhdl_pb_bc_flag, HCI_ACL_HDR_HDL), data_tx->length, data_tx->buf_ptr);

            // Decrement number of available buffers
            (*p_nb_buffer)            -= 1;
            l2cap_env.ll_buf_nb_avail -= 1;
            p_con->nb_tx_pending      += 1;

            // ************ Allocate and Fill a TX buffer
            #if BLE_EMB_PRESENT
            {
                uint16_t buf_ptr = ble_util_buf_acl_tx_alloc();

                data_tx->buf_ptr = buf_ptr;

                // This should not happen
                ASSERT_ERR(buf_ptr != 0);

                // in debug mode, segment header can be present in data (filled by upper layer)
                if(   new_seg
                   #if (RW_DEBUG)
                   && !GETB(p_buf_tx_meta->dbg_bf, L2CAP_DBG_SEG_HEADER_PRESENT)
                   #endif //(RW_DEBUG)
                   )
                {
                    uint16_t pdu_length = p_buf_tx_meta->seg_remain_size;
                    if(new_sdu && !GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
                    {
                        pdu_length += L2CAP_SDU_LEN;
                    }

                    // write segment length
                    em_wr16p(buf_ptr, co_htobs(pdu_length));
                    buf_ptr += L2CAP_LENGTH_LEN;
                    // write channel ID
                    em_wr16p(buf_ptr, co_htobs(p_chan->tx_cid));
                    buf_ptr += L2CAP_CID_LEN;

                    if(new_sdu && !GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
                    {
                        // write SDU length
                        em_wr16p(buf_ptr, co_htobs(co_buf_data_len(p_sdu)));
                        buf_ptr += L2CAP_SDU_LEN;
                    }
                }

                // copy data
                em_wr(co_buf_data(p_sdu) + p_buf_tx_meta->data_cursor, buf_ptr, data_length);
            }
            #else // !(BLE_EMB_PRESENT)
            // ACL TX Buffer
            {
                uint8_t* p_acl_buf;
                // allocate buffer in message heap
                p_acl_buf  = ke_malloc(l2cap_env.ll_buf_size + HCI_ACL_HDR_LEN + HCI_TRANSPORT_HDR_LEN, KE_MEM_KE_MSG);
                // move pointer to payload beginning
                p_acl_buf += HCI_ACL_HDR_LEN + HCI_TRANSPORT_HDR_LEN;
                data_tx->buf_ptr = (uint32_t) p_acl_buf;

                // in debug mode, segment header can be present in data (filled by upper layer)
                if(   new_seg
                   #if (RW_DEBUG)
                   && !GETB(p_buf_tx_meta->dbg_bf, L2CAP_DBG_SEG_HEADER_PRESENT)
                   #endif //(RW_DEBUG)
                   )
                {
                    uint16_t pdu_length = p_buf_tx_meta->seg_remain_size;
                    if(new_sdu && !GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
                    {
                        pdu_length += L2CAP_SDU_LEN;
                    }

                    // write segment length
                    co_write16p(p_acl_buf, co_htobs(pdu_length));
                    p_acl_buf += L2CAP_LENGTH_LEN;
                    // write channel ID
                    co_write16p(p_acl_buf, co_htobs(p_chan->tx_cid));
                    p_acl_buf += L2CAP_CID_LEN;
                    if(new_sdu && !GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
                    {
                        // write SDU length
                        co_write16p(p_acl_buf, co_htobs(co_buf_data_len(p_sdu)));
                        p_acl_buf += L2CAP_SDU_LEN;
                    }
                }

                // copy data
                memcpy(p_acl_buf, co_buf_data(p_sdu) + p_buf_tx_meta->data_cursor, data_length);
            }
            #endif // (BLE_EMB_PRESENT)

            DBG_SWDIAG(HL, L2CAP_TX_HCI, 1);
            // Send ACL Data to controller
            hci_send_2_controller(data_tx);
            DBG_SWDIAG(HL, L2CAP_TX_HCI, 0);

            // ************ Update information for next loop
            p_buf_tx_meta->seg_remain_size -= data_length;
            p_buf_tx_meta->data_cursor     += data_length;

            // prepare for next fragment
            new_sdu = false;
            new_seg = false;
            header_size = 0;

            // if segment has been fully transmitted, stop transmission
            if(p_buf_tx_meta->seg_remain_size == 0)
            {
                segment_done = true;
                break;
            }
        }
        #if (BLE_LECB)
        // Here the TX flow is paused
        if(segment_done && GETB(p_chan->config_bf, L2CAP_CHAN_PDU_TX_PAUSED))
        {
            l2cap_coc_tx_flow_off(conidx, chan_lid, p_buf_tx_meta->tx_flow_off_token);
        }
        #endif // (BLE_LECB)
        // Transmission done, inform upper layer and release buffer
        if(p_buf_tx_meta->data_cursor == co_buf_data_len(p_sdu))
        {
            uint16_t dummy = p_buf_tx_meta->dummy;
            // check if buffer is free during release
            bool buf_free = (p_sdu->acq_cnt == 1);
            co_list_pop_front(&(p_chan->tx_queue));

            if(!buf_free) { co_buf_release(p_sdu); } // Pre-buffer release can be performed
            p_chan->p_cb->cb_sdu_sent(conidx, dummy, chan_lid, GAP_ERR_NO_ERROR, p_sdu);
            if(buf_free)  { co_buf_release(p_sdu); } // Post Buffer release must be performed
        }

        // if segment is done
        if(   (segment_done)
              // check if another buffer must be sent
           && (   co_list_is_empty(&(p_chan->tx_queue))
               // or Tx FLow is off
               || GETB(p_chan->config_bf, L2CAP_CHAN_PDU_TX_PAUSED)
               // of there is no more credit available
               || (GETB(p_chan->config_bf, L2CAP_CHAN_CREDIT_FLOW_EN) && (p_chan->tx_credit == 0))))
        {
            // mark that no more transmission needed for this channel
            p_con->tx_channel_bf &= ~CO_BIT(chan_lid);
        }
    }
    else
    {
        // mark that no more transmission expected on the channel
        segment_done = true;
        p_con->tx_channel_bf &= ~CO_BIT(chan_lid);
    }

    DBG_SWDIAG(HL, L2CAP_TX, 0);
    DBG_FUNC_EXIT(l2cap_chan_segment_send);

    return (segment_done);
}


/**
 ****************************************************************************************
 * @brief Send data over a specific connection
 *
 * @param[in] conidx    Connection index
 * @param[in] nb_buffer Number of buffer that can be sent
 ****************************************************************************************
 */
 __STATIC void l2cap_chan_data_send(uint8_t conidx, uint8_t nb_buffer)
{
    DBG_FUNC_ENTER(l2cap_chan_data_send);
    l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];

    if(p_con != NULL)
    {
        uint8_t chan_lid = (p_con->tx_chan_lid == L2CAP_INVALID_CHAN_LID) ? 0 : p_con->tx_chan_lid;

        while((nb_buffer > 0) && (p_con->tx_channel_bf != 0))
        {
            // A Channel for transmission must be chosen if no segment under transmission
            if(!GETB(p_con->state_bf, L2CAP_TX_SEGMENT_ONGOING))
            {
                // apply a mask according to last channel transmission
                uint32_t tx_chan_bf = p_con->tx_channel_bf & ~(CO_BIT(chan_lid)- 1);

                // check if there is something to transmit in following channel
                if(tx_chan_bf == 0)
                {
                    // check previous channels
                    tx_chan_bf = p_con->tx_channel_bf;
                }

                // find channel where there is something to transmit
                chan_lid = co_ctz(tx_chan_bf);
            }

            // Perform Segment transmission
            if(!l2cap_chan_segment_send(conidx, chan_lid, &nb_buffer))
            {
                SETB(p_con->state_bf, L2CAP_TX_SEGMENT_ONGOING, true);
                break;
            }

            // check next channel
            CO_VAL_INC(chan_lid, p_con->nb_channel);
        }

        // Store latest channel index
        p_con->tx_chan_lid = chan_lid;

        if(p_con->tx_channel_bf == 0)
        {
            // Nothing more to send for current connection
            l2cap_env.tx_con_bf &= ~CO_BIT(conidx);
        }
    }
    else
    {
        // ensure we don't try again to transmit data for a closed connection
        l2cap_env.tx_con_bf &= ~CO_BIT(conidx);
    }
    DBG_FUNC_EXIT(l2cap_chan_data_send);
}

/**
 ****************************************************************************************
 * @brief Callback executed when a reception buffer is released for a flow control
 *        enabled channel
 *
 * @param[in] p_buf      Pointer to buffer released
 * @param[in] release_bf Bit field that contains information about number of credit used
 *                       during a reception
 ****************************************************************************************
 */
 __STATIC void l2cap_chan_rx_buf_released(co_buf_t* p_buf, uint32_t release_bf)
{
    uint8_t chan_lid = GETF(release_bf, L2CAP_BUF_RELEASE_CHAN_LID);
    if(chan_lid != L2CAP_INVALID_CHAN_LID)
    {
		#if (BLE_LECB)
        l2cap_chan_rx_credit_add(GETF(release_bf, L2CAP_BUF_RELEASE_CONIDX), chan_lid,
                                 GETF(release_bf, L2CAP_BUF_RELEASE_CREDIT));
		#endif // (BLE_LECB)
    }

    // flow control mechanism
    l2cap_env.hl_buf_nb_avail++;
    if(l2cap_env.rx_flow_paused_bf != 0)
    {
        co_djob_reg(&(l2cap_env.rx_bg_job));
    }
}

/*
 * INTERNAL FUNCTIONS
 ****************************************************************************************
 */

 l2cap_chan_t* l2cap_chan_get(uint8_t conidx, uint8_t chan_lid)
{
    l2cap_chan_t* p_chan = NULL;
    if(    (conidx < BLE_CONNECTION_MAX) && (l2cap_env.p_con[conidx] != NULL)
        && (chan_lid < l2cap_env.p_con[conidx]->nb_channel))
    {
        p_chan = l2cap_env.p_con[conidx]->p_chan[chan_lid];
    }

    return (p_chan);
}

 uint8_t l2cap_chan_find(uint8_t conidx, uint8_t cid_type, uint16_t cid, l2cap_chan_t** pp_chan)
{
    uint8_t chan_lid = L2CAP_INVALID_CHAN_LID;

    if((conidx < BLE_CONNECTION_MAX) && (l2cap_env.p_con[conidx] != NULL))
    {
        l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];
        uint8_t i;

        for(i = 0 ; i < p_con->nb_channel ; i++)
        {
            l2cap_chan_t* p_chan = p_con->p_chan[i];

            // check if CID found
            if(    (p_chan != NULL)
                    // Local CID searched
                && (   ((cid_type == L2CAP_CHAN_CID_LOCAL) && (p_chan->rx_cid == cid))
                    // Peer CID searched
                    || ((cid_type == L2CAP_CHAN_CID_PEER)  && (p_chan->tx_cid == cid))))
            {
                chan_lid = i;
                if(pp_chan != NULL)
                {
                    *pp_chan = p_chan;
                }
                break;
            }
        }
    }

    return (chan_lid);
}

#if (BLE_LECB)
 void l2cap_chan_rx_credit_add(uint8_t conidx, uint8_t chan_lid, uint16_t credit)
{
    // increment number of reception credits
    l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

    // sanity check
    if(    (p_chan != NULL) && GETB(p_chan->config_bf, L2CAP_CHAN_EN)
            && GETB(p_chan->config_bf, L2CAP_CHAN_CREDIT_FLOW_EN))
    {
        uint16_t new_credit = co_min(credit, p_chan->rx_credit_max - p_chan->rx_credit);

        // increment number of reception credits
        l2cap_coc_rx_credit_add(conidx, chan_lid, new_credit);
        p_chan->rx_credit += new_credit;
    }
}
#endif// (BLE_LECB)

 void l2cap_chan_ll_buf_info_set(uint16_t buf_size, uint16_t nb_buf)
{
    l2cap_env.ll_buf_size     = buf_size;
    l2cap_env.ll_buf_nb_total = nb_buf;
    l2cap_env.ll_buf_nb_avail = l2cap_env.ll_buf_nb_total;
}

 uint16_t l2cap_chan_ll_buf_nb_get(void)
{
    return l2cap_env.ll_buf_nb_total;
}


 void l2cap_chan_ll_buf_release(uint8_t conidx, uint16_t nb_buf)
{
    l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];

    if(p_con != NULL)
    {
        l2cap_env.ll_buf_nb_avail += nb_buf;
        p_con->nb_tx_pending      -= nb_buf;

        // check if transmission are pending
        if(l2cap_env.tx_con_bf != 0)
        {
            // mark that transmission can be started
            co_djob_reg(&(l2cap_env.tx_bg_job));
        }
    }
}

 void l2cap_chan_tx_handler(void* p_env)
{
    DBG_FUNC_ENTER(l2cap_chan_tx_handler);
    DBG_SWDIAG(HL, L2CAP_TX_CHK, 1);
    // browse all connection to search transmission to perform
    while((l2cap_env.ll_buf_nb_avail > 0) && (l2cap_env.tx_con_bf != 0))
    {
        // apply a mask according to last transmission
        uint32_t tx_con_bf = l2cap_env.tx_con_bf & ~(CO_BIT(l2cap_env.last_tx_con_idx)- 1);

        // check if there is something to transmit in following connection index
        if(tx_con_bf == 0)
        {
            // check previous channels
            tx_con_bf = l2cap_env.tx_con_bf;
        }

        // find connection where there is something to transmit
        l2cap_env.last_tx_con_idx = co_ctz(tx_con_bf);

        // send data buffers
        l2cap_chan_data_send(l2cap_env.last_tx_con_idx, co_min(l2cap_env.ll_buf_nb_avail, L2CAP_ACL_BUF_PER_LOOP));

        // check for next connection
        CO_VAL_INC(l2cap_env.last_tx_con_idx, BLE_CONNECTION_MAX);
    }
    DBG_SWDIAG(HL, L2CAP_TX_CHK, 0);
    DBG_FUNC_EXIT(l2cap_chan_tx_handler);
}

 void l2cap_chan_rx_handler(void* p_env)
{
    // browse all connection to search reception to perform
    while((l2cap_env.hl_buf_nb_avail > 0) && (l2cap_env.rx_flow_paused_bf != 0))
    {
        // Retrieve connection index
        uint8_t conidx = co_ctz(l2cap_env.rx_flow_paused_bf);
        l2cap_env.rx_flow_paused_bf &= ~CO_BIT(conidx);

        l2cap_chan_ll_rx_acl(conidx);
    }
}

 void l2cap_chan_ll_rx_acl(uint8_t conidx)
{
    l2cap_con_env_t*      p_con  = l2cap_env.p_con[conidx];
    ASSERT_ERR(p_con != NULL);

    // Handle packet if flow is enabled
    while(   ((l2cap_env.rx_flow_paused_bf & CO_BIT(conidx)) == 0)
          && !co_list_is_empty(&(p_con->rx_queue)) && GETB(p_con->state_bf, L2CAP_RX_FLOW_ENABLE))
    {
        // release controller packet received
        bool                  release    = true;
        l2cap_chan_t*         p_chan     = NULL;
        l2cap_buf_rx_meta_t*  p_sdu_meta = NULL;
        uint8_t               chan_lid;
        // controller packet received
        l2cap_acl_rx_t* p_acl_rx = (l2cap_acl_rx_t*) co_list_pick(&(p_con->rx_queue));
        uint16_t length  = p_acl_rx->length  - p_acl_rx->cursor;
        uint32_t buf_ptr = p_acl_rx->buf_ptr + p_acl_rx->cursor;

        // extract packet information
        switch (p_acl_rx->pb_flag)
        {
            case PBF_1ST_HL_FRAG:  // Start Fragment
            {
                // check if some SDUs reception should be considered as canceled
                if(p_con->rx_chan_lid != L2CAP_INVALID_CHAN_LID)
                {
                    chan_lid            = p_con->rx_chan_lid;
                    p_chan              = p_con->p_chan[chan_lid];
                    ASSERT_ERR(p_chan != NULL);
                    #if (BLE_LECB)
                    // Dynamic channel, immediately trigg an error
                    if(!GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
                    {
                        // inform l2cap_coc that channel must be closed due to Invalid PDU received
                        l2cap_coc_error_detected(conidx, chan_lid, L2CAP_ERR_INVALID_PDU);
                    }
                    else
                    #endif // （BLE_LECB）
                    {
                        co_buf_t* p_sdu = p_chan->p_rx_sdu;
                        ASSERT_ERR(p_sdu != NULL);
                        p_sdu_meta = (l2cap_buf_rx_meta_t*) co_buf_metadata(p_sdu);

                        p_chan->p_rx_sdu = NULL;
                        // Inform reception of SDU
                        p_chan->p_cb->cb_sdu_rx(conidx, chan_lid,
                                                (p_sdu_meta->status != GAP_ERR_NO_ERROR) ? p_sdu_meta->status
                                                                                         : L2CAP_ERR_INVALID_PDU, p_sdu);
                        // release SDU
                        co_buf_release(p_sdu);
                    }
                }

                // initialize new segment reception
                p_con->rx_temp_cursor  = 0;
                p_con->rx_temp_exp_len = L2CAP_HEADER_LEN;
                p_con->rx_chan_lid     = L2CAP_INVALID_CHAN_LID;
                p_acl_rx->pb_flag      = PBF_CONT_HL_FRAG;
            }
            // no break

            case PBF_CONT_HL_FRAG: // Continue Fragment
            {
                // Check that buffer pointer is not NULL
                if(p_acl_rx->buf_ptr == 0)
                {
                    break;
                }

                // handle reception of header (4 or 6 bytes)
                // data can be received byte per bytes.
                while((p_con->rx_temp_cursor < p_con->rx_temp_exp_len) && (length > 0))
                {
                    uint16_t copy_len = co_min(length , p_con->rx_temp_exp_len - p_con->rx_temp_cursor);

                    // Copy data
                    #if (BLE_EMB_PRESENT)
                    em_rd(&(p_con->rx_temp_buf[p_con->rx_temp_cursor]), buf_ptr, copy_len);
                    #else // !(BLE_EMB_PRESENT)
                    memcpy(&(p_con->rx_temp_buf[p_con->rx_temp_cursor]), (uint8_t*)buf_ptr, copy_len);
                    #endif // (BLE_EMB_PRESENT)

                    p_con->rx_temp_cursor += copy_len;
                    buf_ptr               += copy_len;
                    length                -= copy_len;

                    if(p_con->rx_temp_cursor == L2CAP_HEADER_LEN)
                    {
                        uint16_t seg_length = co_btohs(co_read16p(&(p_con->rx_temp_buf[0])));
                        uint16_t rx_cid     = co_btohs(co_read16p(&(p_con->rx_temp_buf[L2CAP_LENGTH_LEN])));
                        chan_lid            = l2cap_chan_find(conidx, L2CAP_CHAN_CID_LOCAL, rx_cid, &p_chan);

                        // check that Channel found
                        if(   (chan_lid != L2CAP_INVALID_CHAN_LID)
                           // and channel reception enabled
                           && GETB(p_chan->config_bf, L2CAP_CHAN_EN))
                        {
                            #if (BLE_LECB)
                            if(!GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
                            {
                                // check if MPS exceeded
                                if(seg_length > p_chan->rx_mps)
                                {
                                    // inform l2cap_coc that channel must be closed due to packet size exceed
                                    l2cap_coc_error_detected(conidx, chan_lid, L2CAP_ERR_INVALID_MPS);
                                    break;
                                }

                                if(GETB(p_chan->config_bf, L2CAP_CHAN_CREDIT_FLOW_EN) && (p_chan->rx_credit == 0))
                                {
                                    // inform l2cap_coc that channel must be closed due to credit error
                                    l2cap_coc_error_detected(conidx, chan_lid, L2CAP_ERR_INSUFF_CREDIT);
                                    break;
                                }

                                // new SDU received, wait for SDU length header
                                if(p_chan->p_rx_sdu == NULL)
                                {
                                    if(seg_length < L2CAP_SDU_LEN)
                                    {
                                        // Stop COC due to invalid PDU received
                                        l2cap_coc_error_detected(conidx, chan_lid, L2CAP_ERR_INVALID_PDU);
                                        break;
                                    }

                                    p_con->rx_temp_exp_len += L2CAP_SDU_LEN;
                                }
                                else
                                {
                                    p_sdu_meta = (l2cap_buf_rx_meta_t*) co_buf_metadata(p_chan->p_rx_sdu);

                                    // check if new segment length does not overflow SDU in reception
                                    if(seg_length > (co_buf_data_len(p_chan->p_rx_sdu) - p_sdu_meta->data_cursor))
                                    {
                                        l2cap_coc_error_detected(conidx, chan_lid, L2CAP_ERR_INVALID_PDU);
                                    }

                                    // update Buffer meta-data
                                    p_sdu_meta->seg_remain_size  = seg_length;
                                    // update number of reception credits
                                    p_sdu_meta->credit          += 1;
                                    p_chan->rx_credit          -= 1;

                                    // if number of reception credit is more that expected number
                                    if(p_sdu_meta->credit > CO_DIVIDE_CEIL(p_sdu_meta->data_cursor, p_chan->rx_mps))
                                    {
                                        // add one new credit for reception
                                        l2cap_coc_rx_credit_add(conidx, chan_lid, 1);
                                        p_chan->rx_credit += 1;
                                        p_sdu_meta->credit -= 1;
                                    }
                                }
                            }
                            #endif //(BLE_LECB)
                            p_con->rx_chan_lid = chan_lid;
                        }
                        else
                        {
                            break;
                        }
                    }
                    #if (BLE_LECB)
                    // SDU header reception - COC channel
                    else if(p_con->rx_temp_cursor == L2CAP_HEADER_LEN + L2CAP_SDU_LEN)
                    {
                        uint16_t sdu_length = co_btohs(co_read16p(&(p_con->rx_temp_buf[L2CAP_HEADER_LEN])));
                        chan_lid            = p_con->rx_chan_lid;
                        p_chan              = p_con->p_chan[chan_lid];
                        ASSERT_ERR(p_chan != NULL);

                        // check if MTU exceeded
                        if(sdu_length > p_chan->rx_mtu)
                        {
                            // inform l2cap_coc that channel must be closed due to SDU size exceed
                            l2cap_coc_error_detected(conidx, chan_lid, L2CAP_ERR_INVALID_MTU);
                            break;
                        }
                    }
                    #endif // (BLE_LECB)
                }

                if(p_con->rx_temp_cursor < p_con->rx_temp_exp_len)
                {
                    break;
                }

                // Handle SDU reception
                if(p_con->rx_chan_lid != L2CAP_INVALID_CHAN_LID)
                {
                    uint16_t copy_len;
                    uint8_t* p_out;

                    chan_lid = p_con->rx_chan_lid;
                    p_chan   = p_con->p_chan[chan_lid];

                    // check if RX SDU must be allocated
                    if(p_chan->p_rx_sdu == NULL)
                    {
                        uint16_t status = GAP_ERR_NO_ERROR;
                        uint16_t seg_length = co_btohs(co_read16p(&(p_con->rx_temp_buf[0])));
                        uint16_t sdu_length = 0;
                        // Fixed channel SDU reception
                        if(p_con->rx_temp_cursor == L2CAP_HEADER_LEN)
                        {
                            // check if MTU exceed
                            if(seg_length > p_chan->rx_mps)
                            {
                                // mark that MTU error detected
                                status     = L2CAP_ERR_INVALID_MTU;
                                // segment length updated to a value less that LE minimum MTU
                                seg_length = co_min(seg_length, L2CAP_LE_MTU_MIN);
                            }

                            sdu_length = seg_length;
                        }
						#if (BLE_LECB)
                        // SDU header reception - COC channel
                        else if(p_con->rx_temp_cursor == L2CAP_HEADER_LEN + L2CAP_SDU_LEN)
                        {
                            sdu_length = co_btohs(co_read16p(&(p_con->rx_temp_buf[L2CAP_HEADER_LEN])));
                            seg_length -= L2CAP_SDU_LEN;

                            // update number of reception credits
                            ASSERT_ERR(p_chan != NULL);
                            p_chan->rx_credit         -= 1;
                        }
						#endif //(BLE_LECB)
                        else
                        {
                            // unexpected
                            ASSERT_ERR(0);
                            break;
                        }

                        // Flow control mechanism here - no more host buffer available
                        if(l2cap_env.hl_buf_nb_avail == 0)
                        {
                            // Pause traffic since no buffer can be allocated
                            p_acl_rx->cursor = p_acl_rx->length - length;
                            l2cap_env.rx_flow_paused_bf |= CO_BIT(conidx);
                            // Do not release packet - will be handled later
                            release = false;
                            break;
                        }

                        // allocate a segment
                        if(co_buf_alloc(&(p_chan->p_rx_sdu), 0 , sdu_length, 0) != CO_BUF_ERR_NO_ERROR)
                        {
                            // if no buffer available, ignore received data
                            p_con->rx_chan_lid = L2CAP_INVALID_CHAN_LID;
                            #if (BLE_LECB)
                            // close dynamic channel
                            if(!GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
                            {
                                // Inform host that no more reception is possible
                                l2cap_coc_error_detected(conidx, chan_lid, GAP_ERR_INSUFF_RESOURCES);
                            }
                            #endif // (BLE_LECB)
                            // else Note: for the moment buffer is ignored

                            break;
                        }

                        l2cap_env.hl_buf_nb_avail--;

                        // Add a callback to be executed when buffer is released by upper layer
                        {
                            uint32_t release_bf = 0;
                            SETF(release_bf, L2CAP_BUF_RELEASE_CONIDX,   conidx);
                            SETF(release_bf, L2CAP_BUF_RELEASE_CHAN_LID, L2CAP_INVALID_CHAN_LID);

                            co_buf_cb_free_set(p_chan->p_rx_sdu, (co_buf_free_cb)l2cap_chan_rx_buf_released,
                                               (uint32_t*) release_bf);
                        }

                        // update Buffer meta-data
                        p_sdu_meta = (l2cap_buf_rx_meta_t*) co_buf_metadata(p_chan->p_rx_sdu);
                        p_sdu_meta->data_cursor     = 0;
                        p_sdu_meta->seg_remain_size = seg_length;
                        p_sdu_meta->status          = status;
                        p_sdu_meta->credit          = 1;
                    }
                    else
                    {
                        p_sdu_meta = (l2cap_buf_rx_meta_t*) co_buf_metadata(p_chan->p_rx_sdu);
                    }

                    ASSERT_ERR(p_chan != NULL);
                    ASSERT_ERR(p_chan->p_rx_sdu != NULL);

                    p_out    = (co_buf_data(p_chan->p_rx_sdu) + p_sdu_meta->data_cursor);
                    copy_len = co_min(length , p_sdu_meta->seg_remain_size); // ignore padding data

                    // Copy data
                    #if (BLE_EMB_PRESENT)
                    em_rd(p_out, buf_ptr, copy_len);
                    #else // (!BLE_EMB_PRESENT)
                    memcpy(p_out , (uint8_t*)buf_ptr, copy_len);
                    #endif // (BLE_EMB_PRESENT)

                    // Update data cursor
                    p_sdu_meta->data_cursor     += copy_len;
                    p_sdu_meta->seg_remain_size -= copy_len;

                    // check if segment reception is over
                    if(p_sdu_meta->seg_remain_size == 0)
                    {
                        // nothing more expected for this Segment
                        p_con->rx_chan_lid = L2CAP_INVALID_CHAN_LID;

                        // check if complete SDU has been received
                        if(p_sdu_meta->data_cursor == co_buf_data_len(p_chan->p_rx_sdu))
                        {
                            co_buf_t* p_sdu = p_chan->p_rx_sdu;
                            p_chan->p_rx_sdu = NULL;
                            #if (BLE_LECB)
                            if(GETB(p_chan->config_bf, L2CAP_CHAN_CREDIT_FLOW_EN))
                            {
                                uint32_t release_bf = 0;
                                SETF(release_bf, L2CAP_BUF_RELEASE_CONIDX,   conidx);
                                SETF(release_bf, L2CAP_BUF_RELEASE_CHAN_LID, chan_lid);
                                SETF(release_bf, L2CAP_BUF_RELEASE_CREDIT,   p_sdu_meta->credit);

                                co_buf_cb_free_set(p_sdu, (co_buf_free_cb)l2cap_chan_rx_buf_released, (uint32_t*) release_bf);
                            }
                            #endif // (BLE_LECB)
                            // Inform reception of SDU
                            p_chan->p_cb->cb_sdu_rx(conidx, chan_lid, p_sdu_meta->status, p_sdu);
                            // release SDU
                            co_buf_release(p_sdu);
                        }
                    }
                }
            } break;

            case PBF_1ST_NF_HL_FRAG: // Non flushable packet not supported
            default: { /* Do nothing */ } break;
        }

        if(release)
        {
            // Free RX buffer.
            #if (BLE_EMB_PRESENT)
            ble_util_buf_rx_free(p_acl_rx->buf_ptr);
            #else// (!BLE_EMB_PRESENT)
            if(p_acl_rx->buf_ptr != 0)
            {
                ke_free((uint8_t*)p_acl_rx->buf_ptr);
            }
            #endif // (BLE_EMB_PRESENT)

            co_list_pop_front(&(p_con->rx_queue));
            ke_free(p_acl_rx);
        }
        else
        {
            break;
        }
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */
 uint16_t l2cap_chan_sdu_send(uint8_t conidx, uint16_t dummy, uint8_t chan_lid, uint8_t dbg_bf, co_buf_t* p_sdu)
{
    DBG_FUNC_ENTER(l2cap_chan_sdu_send);
    uint16_t status = GAP_ERR_NO_ERROR;
    l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];
    l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

    do
    {
        l2cap_buf_tx_meta_t* p_sdu_meta;

        // check SDU
        if(p_sdu == NULL)
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }
        // verify channel presence and if transmission can be performed
        if((p_chan == NULL) || !GETB(p_chan->config_bf, L2CAP_CHAN_EN))
        {
            status = GAP_ERR_COMMAND_DISALLOWED;
            break;
        }

        // Check SDU size
        if(co_buf_data_len(p_sdu) > p_chan->tx_mtu)
        {
            status = L2CAP_ERR_INVALID_MTU;
            break;
        }

        p_sdu_meta = (l2cap_buf_tx_meta_t*) co_buf_metadata(p_sdu);

        // check if environment is enough big for transmission environment
        if(   (p_sdu_meta == NULL) || (co_buf_metadata_len(p_sdu) < sizeof(l2cap_buf_tx_meta_t))
                // acquire buffer
           || (co_buf_acquire(p_sdu) != CO_BUF_ERR_NO_ERROR))
        {
            status = GAP_ERR_UNEXPECTED;
            break;
        }

        // Initialize transmission environment
        p_sdu_meta->dummy           = dummy;
        p_sdu_meta->data_cursor     = 0;
        p_sdu_meta->seg_remain_size = 0;
        #if (RW_DEBUG)
        p_sdu_meta->dbg_bf          = dbg_bf;
        #endif // (RW_DEBUG)

        // Push new buffer in transmission queue
        co_list_push_back(&(p_chan->tx_queue), &(p_sdu->hdr));

        // check if TX flow is on
        if(   !GETB(p_chan->config_bf, L2CAP_CHAN_PDU_TX_PAUSED)
           // and there is TX credit available
           && (!GETB(p_chan->config_bf, L2CAP_CHAN_CREDIT_FLOW_EN) || (p_chan->tx_credit != 0)))
        {
            // mark that there is something to transmit onto channel
            p_con->tx_channel_bf |= CO_BIT(chan_lid);
            l2cap_env.tx_con_bf  |= CO_BIT(conidx);

            // mark that transmission can be started
            co_djob_reg(&(l2cap_env.tx_bg_job));
        }
    } while(0);

    DBG_FUNC_EXIT(l2cap_chan_sdu_send);
    return (status);
}

 uint16_t l2cap_chan_fix_register(uint8_t conidx, uint16_t cid, uint16_t mtu, const l2cap_chan_cb_t* p_cb, uint8_t* p_chan_lid)
{
    uint16_t status = GAP_ERR_COMMAND_DISALLOWED;
    *p_chan_lid = L2CAP_INVALID_CHAN_LID;

    // check provided parameters
    if((p_cb == NULL) || (p_cb->cb_sdu_rx == NULL) || (p_cb->cb_sdu_sent == NULL))
    {
        status = GAP_ERR_INVALID_PARAM;
    }
    else if (mtu > GAP_LE_MTU_MAX)
    {
        status = L2CAP_ERR_INVALID_MTU;
    }
    // ensure that connection is available
    else if((conidx < BLE_CONNECTION_MAX) && (l2cap_env.p_con[conidx] != NULL))
    {
        uint8_t chan_lid = L2CAP_INVALID_CHAN_LID;
        l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];
        l2cap_chan_t* p_chan;

        status = GAP_ERR_INSUFF_RESOURCES;

        uint8_t i;
        for(i = 0 ; i < p_con->nb_channel ; i++)
        {
            p_chan = p_con->p_chan[i];

            // check if RX CID found
            if((p_chan != NULL) && ((p_chan->rx_cid == cid) || (p_chan->tx_cid == cid)))
            {
                chan_lid = L2CAP_INVALID_CHAN_LID;
                status   = GAP_ERR_COMMAND_DISALLOWED;
                break;
            }
            // mark position of available channel id found
            else if((p_chan == NULL) && (chan_lid == L2CAP_INVALID_CHAN_LID))
            {
                chan_lid = i;
            }
        }

        // Available channel identifier found
        if(chan_lid != L2CAP_INVALID_CHAN_LID)
        {
            p_chan = (l2cap_chan_t*) ke_malloc(sizeof(l2cap_chan_t), KE_MEM_ENV);

            if(p_chan != NULL)
            {
                p_con->p_chan[chan_lid] = p_chan;

                co_list_init(&(p_chan->tx_queue));
                p_chan->p_rx_sdu      = NULL;
                p_chan->config_bf     = L2CAP_CHAN_EN_BIT | L2CAP_CHAN_FIX_BIT;
                p_chan->p_cb          = (const l2cap_chan_coc_cb_t*) p_cb;
                p_chan->rx_cid        = cid;
                p_chan->tx_cid        = cid;
                p_chan->rx_mtu        = mtu;
                p_chan->tx_mtu        = mtu;
                p_chan->rx_mps        = mtu;
                p_chan->tx_mps        = mtu;
                p_chan->rx_credit     = 0;
                p_chan->rx_credit_max = 0;
                p_chan->tx_credit     = 0;
                #if (BLE_HL_L2CAP_MSG_API)
                p_chan->dest_task_nbr = KE_TASK_INVALID;
                #endif // (BLE_HL_L2CAP_MSG_API)

                // return parameters
                *p_chan_lid       = chan_lid;
                status = GAP_ERR_NO_ERROR;
            }
        }
    }

    return (status);
}

#if (MIN_STACK) || (CONFIG_XMBOX_RC)
 uint16_t l2cap_chan_dyn_register(uint8_t conidx, uint8_t* p_chan_lid, l2cap_chan_t** pp_chan)
{
    uint16_t status = GAP_ERR_COMMAND_DISALLOWED;
    *p_chan_lid = L2CAP_INVALID_CHAN_LID;

    // ensure that connection is available
    if((conidx < BLE_CONNECTION_MAX) && (l2cap_env.p_con[conidx] != NULL))
    {
        uint8_t chan_lid = L2CAP_INVALID_CHAN_LID;
        l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];

        uint8_t i;
        for(i = 0 ; i < p_con->nb_channel ; i++)
        {
            if((p_con->p_chan[i] == NULL) && (chan_lid == L2CAP_INVALID_CHAN_LID))
            {
                chan_lid = i;
                break;
            }
        }

        status = GAP_ERR_INSUFF_RESOURCES;

        // Available channel identifier found
        if(chan_lid != L2CAP_INVALID_CHAN_LID)
        {
            l2cap_chan_t* p_chan;

            p_chan = (l2cap_chan_t*) ke_malloc(sizeof(l2cap_chan_t), KE_MEM_ENV);

            if(p_chan != NULL)
            {
                p_con->p_chan[chan_lid] = p_chan;
                memset(p_chan, 0, sizeof(l2cap_chan_t));
                p_chan->config_bf     = L2CAP_CHAN_CREDIT_FLOW_EN_BIT; // channel disabled by default
                #if (BLE_HL_L2CAP_MSG_API)
                p_chan->dest_task_nbr = KE_TASK_INVALID;
                #endif // (BLE_HL_L2CAP_MSG_API)

                // return parameters
                *pp_chan          = p_chan;
                *p_chan_lid       = chan_lid;

                status = GAP_ERR_NO_ERROR;
            }
        }
    }

    return (status);
}
#endif // (MIN_STACK)

 uint16_t l2cap_chan_unregister(uint8_t conidx, uint8_t chan_lid)
{
    uint16_t status = GAP_ERR_COMMAND_DISALLOWED;
    l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

    if(p_chan != NULL)
    {
        l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];

        // clean-up channel
        l2cap_chan_enable_set(conidx, chan_lid, false);

        // release channel memory
        ke_free(p_chan);
        p_con->p_chan[chan_lid] = NULL;

        status = GAP_ERR_NO_ERROR;
    }

    return (status);
}

 uint16_t l2cap_chan_fix_mtu_update(uint8_t conidx, uint8_t chan_lid, uint16_t mtu)
{
    uint16_t status = GAP_ERR_COMMAND_DISALLOWED;
    l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

    if((p_chan != NULL) && (GETB(p_chan->config_bf, L2CAP_CHAN_FIX)))
    {
        p_chan->rx_mtu        = mtu;
        p_chan->tx_mtu        = mtu;
        p_chan->rx_mps        = mtu;
        p_chan->tx_mps        = mtu;
        status = GAP_ERR_NO_ERROR;
    }

    return (status);
}

#if (BLE_LECB)
 uint16_t l2cap_chan_tx_credit_add(uint8_t conidx, uint8_t chan_lid, uint16_t credit)
{
    uint16_t status = GAP_ERR_COMMAND_DISALLOWED;
    l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];
    l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

    if(p_chan != NULL)
    {
        // check if credit flow can be increased
        if(GETB(p_chan->config_bf, L2CAP_CHAN_CREDIT_FLOW_EN))
        {
            // check if too much credit received
            if((p_chan->tx_credit + credit) < p_chan->tx_credit)
            {
                status = L2CAP_ERR_CREDIT_ERROR;
            }
            else
            {
                p_chan->tx_credit += credit;

                // check that buffer are available
                if(!co_list_is_empty(&(p_chan->tx_queue))
                   // check if TX flow is on
                   && !GETB(p_chan->config_bf, L2CAP_CHAN_PDU_TX_PAUSED)
                   // and there is TX credit available
                   && (p_chan->tx_credit != 0))
                {
                    // mark that there is something to transmit onto channel
                    p_con->tx_channel_bf |= CO_BIT(chan_lid);
                    l2cap_env.tx_con_bf  |= CO_BIT(conidx);

                    // mark that transmission can be started
                    co_djob_reg(&(l2cap_env.tx_bg_job));
                }

                status = GAP_ERR_NO_ERROR;
            }
        }
        // just ignore for a fix channel
        else
        {
            status = GAP_ERR_NO_ERROR;
        }
    }

    return (status);
}
#endif // (BLE_LECB)

 uint16_t l2cap_chan_enable_set(uint8_t conidx, uint8_t chan_lid, uint8_t enable)
{
    uint16_t status = GAP_ERR_COMMAND_DISALLOWED;
    l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

    if(p_chan != NULL)
    {
        l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];

        if(!enable && GETB(p_chan->config_bf, L2CAP_CHAN_EN))
        {
            // release transmission queue
            while(!co_list_is_empty(&(p_chan->tx_queue)))
            {
                co_buf_t* p_sdu = (co_buf_t*) co_list_pop_front(&(p_chan->tx_queue));
                l2cap_buf_tx_meta_t* p_sdu_meta = (l2cap_buf_tx_meta_t*) co_buf_metadata(p_sdu);
                uint16_t dummy = p_sdu_meta->dummy;
                bool buf_free = (p_sdu->acq_cnt == 1);

                if(!buf_free) { co_buf_release(p_sdu); } // Pre-buffer release can be performed
                p_chan->p_cb->cb_sdu_sent(conidx, dummy, chan_lid, L2CAP_ERR_CONNECTION_LOST, p_sdu);
                if(buf_free)  { co_buf_release(p_sdu); } // Post Buffer release must be performed
            }

            // mark that there is no more data to transmit for this channel
            p_con->tx_channel_bf &= ~CO_BIT(chan_lid);
            if(p_con->tx_channel_bf == 0)
            {
                // nothing more to transmit for the connection
                l2cap_env.tx_con_bf &= ~CO_BIT(conidx);
            }

            // release reception buffer
            co_buf_release(p_chan->p_rx_sdu);

            // stop reception for current channel
            if(p_con->rx_chan_lid == chan_lid)
            {
                p_con->rx_chan_lid = L2CAP_INVALID_CHAN_LID;
            }

            // mark channel disabled
            SETB(p_chan->config_bf, L2CAP_CHAN_EN, false);
        }
        else if (enable)
        {
            // just mark channel available
            SETB(p_chan->config_bf, L2CAP_CHAN_EN, true);
        }

        status = GAP_ERR_NO_ERROR;
    }
    // Timeout disconnections will result in incorrect values that need to be restored when disconnected.
    //l2cap_env.ll_buf_nb_avail = l2cap_env.ll_buf_nb_total;
    return (status);
}

#if (BLE_LECB)
 uint16_t l2cap_chan_tx_flow_set(uint8_t conidx, uint8_t chan_lid, uint16_t token, uint8_t on)
{
    uint16_t status = GAP_ERR_COMMAND_DISALLOWED;
    l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

    if(p_chan != NULL)
    {
        l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];

        status = GAP_ERR_NO_ERROR;
        SETB(p_chan->config_bf, L2CAP_CHAN_PDU_TX_PAUSED, !on);

        // Enable flow
        if(on)
        {
             // check that buffer are available  and there is TX credit available
            if(!co_list_is_empty(&(p_chan->tx_queue)) && (p_chan->tx_credit != 0))
            {
                // mark that there is something to transmit onto channel
                p_con->tx_channel_bf |= CO_BIT(chan_lid);
                l2cap_env.tx_con_bf  |= CO_BIT(conidx);

                // mark that transmission can be started
                co_djob_reg(&(l2cap_env.tx_bg_job));
            }
        }
        else
        {
            // No transmission onto current channel - TX flow is already OFF
            if((p_con->tx_chan_lid != chan_lid) || !GETB(p_con->state_bf, L2CAP_TX_SEGMENT_ONGOING))
            {
                // mark that there is nothing more to transmit onto the channel
                p_con->tx_channel_bf &= ~CO_BIT(chan_lid);
                if(p_con->tx_channel_bf == 0)
                {
                    l2cap_env.tx_con_bf &= ~CO_BIT(conidx);
                }

                // inform that flow is off
                l2cap_coc_tx_flow_off(conidx, chan_lid, token);
            }
            else
            {
                // put token into transmission buffer to know when tx flow can be stopped
                co_buf_t* p_sdu = (co_buf_t*) co_list_pick(&(p_chan->tx_queue));
                ASSERT_ERR(p_sdu != NULL);
                l2cap_buf_tx_meta_t* p_sdu_meta = (l2cap_buf_tx_meta_t*) co_buf_metadata(p_sdu);
                p_sdu_meta->tx_flow_off_token = token;
            }
        }
    }

    return (status);
}
#endif // (BLE_LECB)

 uint16_t l2cap_chan_max_sdu_tx_size_get(uint8_t conidx, uint8_t chan_lid)
{
    uint16_t max_sdu_tx_size = 0;
    l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

    if(p_chan != NULL)
    {
        max_sdu_tx_size = p_chan->tx_mtu;
        #if (BLE_LECB)
        if(!GETB(p_chan->config_bf, L2CAP_CHAN_FIX))
        {
            uint32_t max_size = p_chan->tx_credit * p_chan->tx_mps;
            if(max_size > L2CAP_SDU_LEN)
            {
                max_size -= L2CAP_SDU_LEN;
            }
            // update max transmission size according to number of available credits
            max_sdu_tx_size = co_min(max_sdu_tx_size, max_size);
        }
        #endif // (BLE_LECB)
    }

    return max_sdu_tx_size;
}

 void l2cap_chan_cleanup(uint8_t conidx)
{
    uint8_t chan_lid;
    l2cap_con_env_t* p_con = l2cap_env.p_con[conidx];

    // clean-up L2CAP channels
    for(chan_lid = 0 ; chan_lid < p_con->nb_channel; chan_lid++)
    {
        l2cap_chan_t* p_chan = l2cap_chan_get(conidx, chan_lid);

        if(p_chan != NULL)
        {
            const l2cap_chan_coc_cb_t* p_cb = p_chan->p_cb;
            bool  fix_chan = GETB(p_chan->config_bf, L2CAP_CHAN_FIX);
            // clean-up channel
            l2cap_chan_enable_set(conidx, chan_lid, false);

            // release channel memory
            ke_free(p_chan);
            #if (BLE_LECB)
            if(!fix_chan && (p_cb != NULL))
            {
                // inform upper layer about COC termination
                p_cb->cb_coc_terminated(conidx, 0, chan_lid, GAP_ERR_DISCONNECTED);
            }
            #endif // (BLE_LECB)
        }
    }
}

#endif // (BLE_L2CAP)

#endif //BLE_HOST_PRESENT
/// @} L2CAP

