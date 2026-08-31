/**
 ****************************************************************************************
 *
 * @file ble_util_buf.c
 *
 * @brief BLE EM buffers
 *
 * Copyright (C) RivieraWaves 2009-2016
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BLE_UTIL_BUF
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include <string.h>
#include "arch.h"
#include "co_bt.h"
#include "co_utils.h"        // common utility definition
#include "co_math.h"
#include "ble_util_buf.h"
#include "em_map.h"
#include "ke_mem.h"
#include "lld.h"             // to inform that a buffer is ready to be used by a descriptor

uint16_t em_ble_base_address_table_0;
uint16_t em_ble_base_address_table_1;
uint16_t em_ble_base_address_table_2;
uint16_t em_ble_base_address_table_3;
uint16_t em_ble_base_address_table_4;
uint16_t em_ble_base_address_table_5;
uint16_t em_ble_base_address_table_6;
uint16_t em_ble_base_address_table_7;
uint16_t em_ble_base_address_table_8;
uint16_t em_ble_base_address_table_9;
uint16_t em_ble_base_address_table_10;

/*
 * DEFINES
 ****************************************************************************************
 */


/*
 * STRUCTURE DEFINITION
 ****************************************************************************************
 */
#if (BLE_ISO_PRESENT)
/// EM ISO Descriptor
struct ble_em_isodesc_elt
{
    /// List header
    struct co_list_hdr hdr;
    /// Descriptor index
    uint8_t desc_idx;
};
#endif // (BLE_ISO_PRESENT)

/// BLE EM buffer management environment structure
struct ble_util_buf_env_tag
{
    /// List of free LLCP RX buffers
    struct co_list                llcp_tx_free;
    /// List of free RX buffers
    struct co_list                rx_free;
    /// List of free ACL TX buffers
    struct co_list                acl_tx_free;
    /// List of free advertising data TX buffers
    struct co_list                adv_tx_free;

    #if (BLE_ISO_PRESENT)
    /// List of free isochronous data TX/RX buffers
    struct co_list                iso_free;
    /// List of free ISO descriptors
    struct co_list                isodesc_free;

    #if (BLE_CIS || BLE_BIS)
    /// List of free hoping sequence
    struct co_list                hop_seq_free;
    #endif // (BLE_CIS || BLE_BIS)
    #endif // (BLE_ISO_PRESENT)

    // /// Pool of LLCP TX buffers (common for all links)
    // struct ble_em_llcp_buf_elt    llcp_tx_pool[EM_BLE_LLCPTXBUF_NB];

    // /// Pool of RX buffers (common for all activities) (use the format of ACL packets)
    // struct ble_em_acl_buf_elt     rx_pool[EM_BLE_DATARXBUF_NB];

    // /// Pool of ACL TX buffers (common for all links)
    // struct ble_em_acl_buf_elt     acl_tx_pool[EM_BLE_ACLTXBUF_NB];

    // /// Pool of advertising data TX buffers (common for all advertising sets)
    // struct ble_em_adv_buf_elt     adv_tx_pool[EM_BLE_ADVDATATXBUF_NB];

    /// Pool of LLCP TX buffers (common for all links)
    struct ble_em_llcp_buf_elt    *llcp_tx_pool;

    /// Pool of RX buffers (common for all activities) (use the format of ACL packets)
    struct ble_em_acl_buf_elt     *rx_pool;

    /// Pool of ACL TX buffers (common for all links)
    struct ble_em_acl_buf_elt     *acl_tx_pool;

    /// Pool of advertising data TX buffers (common for all advertising sets)
    struct ble_em_adv_buf_elt     *adv_tx_pool;

    #if (BLE_ISO_PRESENT)
    /// Pool of isochronous data TX/RX buffers (common for all isochronous channels)
    struct ble_em_iso_buf_elt     iso_pool[EM_BLE_ISO_BUF_NB];
    /// Pool of ISO descriptors (common for all isochronous channels)
    struct ble_em_isodesc_elt     isodesc_pool[EM_BLE_ISO_DESC_NB];

    #if (BLE_CIS | BLE_BIS)
    /// Pool of hop sequence exchange memory area (common for all isochronous channels)
    struct ble_em_hop_seq_elt     hop_seq_pool[EM_BLE_ISO_HOP_SEQ_NB];
    #endif // (BLE_CIS | BLE_BIS)
    #endif // (BLE_ISO_PRESENT)
};


/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// BLE EM buffer management environment
__STATIC struct ble_util_buf_env_tag ble_util_buf_env;

/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

void ble_util_buf_init_env(struct ble_em_llcp_buf_elt *llcp_tx_pool,
                                        struct ble_em_acl_buf_elt *rx_pool,
                                        struct ble_em_acl_buf_elt *acl_tx_pool,
                                        struct ble_em_adv_buf_elt *adv_tx_pool)
{
    ble_util_buf_env.llcp_tx_pool = llcp_tx_pool;
    ble_util_buf_env.rx_pool = rx_pool;
    ble_util_buf_env.acl_tx_pool = acl_tx_pool;
    ble_util_buf_env.adv_tx_pool = adv_tx_pool;
}

/*
 * EXPORTED FUNCTION DEFINITIONS
 ****************************************************************************************
 */
 void ble_util_buf_init(uint8_t init_type)
{

    if(PATCH_FUN[BLE_UTIL_BUF_INIT_ID]){
        ((void (*)(uint8_t init_type))PATCH_FUN[BLE_UTIL_BUF_INIT_ID])( init_type);
        return;
    }
    #if defined EM_SIZE_LIMIT
    ASSERT_INFO(EM_BLE_END <= EM_SIZE_LIMIT, EM_BLE_END/1024, EM_SIZE_LIMIT/1024);
    #endif // defined EM_SIZE_LIMIT

    switch (init_type)
    {
        case RWIP_INIT:
        {
            int16_t i;
            void *ptr1, *ptr3, *ptr4, *ptr5;
            // Clear environment memory
            ptr1 = ble_util_buf_env.llcp_tx_pool;
            ptr3 = ble_util_buf_env.rx_pool;
            ptr4 = ble_util_buf_env.acl_tx_pool;
            ptr5 = ble_util_buf_env.adv_tx_pool;
            // Clear environment memory
            memset(&ble_util_buf_env, 0, sizeof(ble_util_buf_env));
            ble_util_buf_env.llcp_tx_pool = ptr1;
            ble_util_buf_env.rx_pool = ptr3;
            ble_util_buf_env.acl_tx_pool = ptr4;
            ble_util_buf_env.adv_tx_pool = ptr5;

            // Point each pool element to its associated buffer in EM
            for(i = (EM_BLE_LLCPTXBUF_NB-1) ; i >= 0 ; i--)
            {
                ble_util_buf_env.llcp_tx_pool[i].buf_ptr = EM_BLE_LLCPTXBUF_OFFSET + i * EM_BLE_LLCPTXBUF_SIZE;
            }

            // Point each pool element to its associated buffer in EM
            for(i = (EM_BLE_DATARXBUF_NB-1) ; i >= 0 ; i--)
            {
                ble_util_buf_env.rx_pool[i].buf_ptr = EM_BLE_DATARXBUF_OFFSET + i * EM_BLE_DATARXBUF_SIZE + BLE_ACL_RX_BUF_HEADER_SPACE;
            }

            // Point each pool element to its associated buffer in EM
            for(i = (EM_BLE_ACLTXBUF_NB-1) ; i >= 0 ; i--)
            {
                ble_util_buf_env.acl_tx_pool[i].buf_ptr = EM_BLE_ACLTXBUF_OFFSET + i * EM_BLE_ACLTXBUF_SIZE;
            }

            // Point each pool element to its associated buffer in EM
            for(i = (EM_BLE_ADVDATATXBUF_NB-1) ; i >= 0 ; i--)
            {
                ble_util_buf_env.adv_tx_pool[i].buf_ptr = EM_BLE_ADVDATATXBUF_OFFSET + i * EM_BLE_ADVDATATXBUF_SIZE;
            }

            #if (BLE_ISO_PRESENT)
            // Point each pool element to its associated buffer in EM
            for(i = (EM_BLE_ISO_BUF_NB-1) ; i >= 0 ; i--)
            {
                ble_util_buf_env.iso_pool[i].em_ptr = EM_BLE_ISO_BUF_OFFSET + i * EM_BLE_ISO_BUF_SIZE;
                ble_util_buf_env.iso_pool[i].buf_idx = i;
            }

            #if (BLE_CIS | BLE_BIS)
            // Point each pool element to its associated buffer in EM
            for(i = (EM_BLE_ISO_HOP_SEQ_NB-1) ; i >= 0 ; i--)
            {
                ble_util_buf_env.hop_seq_pool[i].em_ptr = EM_BLE_ISO_HOP_SEQ_OFFSET + (i * EM_BLE_ISO_HOP_SEQ_SIZE);
            }
            #endif // (BLE_CIS | BLE_BIS)

            // Point each pool element to its associated ISO descriptor in EM
            for (i = (EM_BLE_ISO_DESC_NB - 1) ; i >= 0 ; i--)
            {
                ble_util_buf_env.isodesc_pool[i].desc_idx = i;
            }
            #endif // (BLE_ISO_PRESENT)
        }
        break;

        case RWIP_RST:
        {
            // Do nothing
        }
        // No break

        case RWIP_1ST_RST:
        {
            // Initialize the list of free LLCP TX buffers
            co_list_pool_init(&ble_util_buf_env.llcp_tx_free,
                              &ble_util_buf_env.llcp_tx_pool[0],
                              sizeof(struct ble_em_llcp_buf_elt),
                              EM_BLE_LLCPTXBUF_NB);

            // Initialize the list of free ACL RX buffers
            co_list_pool_init(&ble_util_buf_env.rx_free,
                              &ble_util_buf_env.rx_pool[0],
                              sizeof(struct ble_em_acl_buf_elt),
                              EM_BLE_DATARXBUF_NB);

            // Initialize the list of free ACL TX buffers
            co_list_pool_init(&ble_util_buf_env.acl_tx_free,
                              &ble_util_buf_env.acl_tx_pool[0],
                              sizeof(struct ble_em_acl_buf_elt),
                              EM_BLE_ACLTXBUF_NB);

            // Initialize the list of free advertising data TX buffers
            co_list_pool_init(&ble_util_buf_env.adv_tx_free,
                              &ble_util_buf_env.adv_tx_pool[0],
                              sizeof(struct ble_em_adv_buf_elt),
                              EM_BLE_ADVDATATXBUF_NB);

            #if (BLE_ISO_PRESENT)
            // Initialize the list of free isochronous data TX buffers
            co_list_pool_init(&ble_util_buf_env.iso_free,
                              &ble_util_buf_env.iso_pool[0],
                              sizeof(struct ble_em_iso_buf_elt),
                              EM_BLE_ISO_BUF_NB);

            #if (BLE_CIS | BLE_BIS)
            // Initialize the list of free Hopping sequence
            co_list_pool_init(&ble_util_buf_env.hop_seq_free,
                              &ble_util_buf_env.hop_seq_pool[0],
                              sizeof(struct ble_em_hop_seq_elt),
                              EM_BLE_ISO_HOP_SEQ_NB);
            #endif // (BLE_CIS | BLE_BIS)

            // Initialize the list of free ISO descriptors
            co_list_pool_init(&ble_util_buf_env.isodesc_free,
                              &ble_util_buf_env.isodesc_pool[0],
                              sizeof(struct ble_em_isodesc_elt),
                              EM_BLE_ISO_DESC_NB);
            #endif // (BLE_ISO_PRESENT)
        }
        break;

        default:
        {
            // Do nothing
        }
        break;
    }
}

 struct ble_em_llcp_buf_elt* ble_util_buf_llcp_tx_alloc(void)
{

    if(PATCH_FUN[BLE_UTIL_BUF_LLCP_TX_ALLOC_ID]){
        return ((struct ble_em_llcp_buf_elt* (*)(void))PATCH_FUN[BLE_UTIL_BUF_LLCP_TX_ALLOC_ID])();
    }
    struct ble_em_llcp_buf_elt* elt;

    // Get free element from free list
    GLOBAL_INT_DISABLE();
    elt = (struct ble_em_llcp_buf_elt*) co_list_pop_front(&ble_util_buf_env.llcp_tx_free);
    GLOBAL_INT_RESTORE();

    return elt;
}

 void ble_util_buf_llcp_tx_free(uint16_t buf)
{

    if(PATCH_FUN[BLE_UTIL_BUF_LLCP_TX_FREE_ID]){
        ((void (*)(uint16_t buf))PATCH_FUN[BLE_UTIL_BUF_LLCP_TX_FREE_ID])( buf);
        return;
    }
    // Find associated pool element index
    uint8_t index = (buf - EM_BLE_LLCPTXBUF_OFFSET) / EM_BLE_LLCPTXBUF_SIZE;

    // Check that the buffer address is in the buffer section
    ASSERT_INFO(index < EM_BLE_LLCPTXBUF_NB, index, buf);

    // Push to free list
    GLOBAL_INT_DISABLE();
    co_list_push_back(&ble_util_buf_env.llcp_tx_free, &ble_util_buf_env.llcp_tx_pool[index].hdr);
    GLOBAL_INT_RESTORE();
}

 uint16_t ble_util_buf_rx_alloc(void)
{

    if(PATCH_FUN[BLE_UTIL_BUF_RX_ALLOC_ID]){
        return ((uint16_t (*)(void))PATCH_FUN[BLE_UTIL_BUF_RX_ALLOC_ID])();
    }
    uint16_t buf_ptr = 0;
    struct ble_em_acl_buf_elt* elt;

    // Get free element from free list
    elt = (struct ble_em_acl_buf_elt*) co_list_pop_front(&ble_util_buf_env.rx_free);

    if(elt != NULL)
    {
        buf_ptr = elt->buf_ptr;
    }

    return buf_ptr;
}

 void ble_util_buf_rx_free(uint16_t buf)
{

    if(PATCH_FUN[BLE_UTIL_BUF_RX_FREE_ID]){
        ((void (*)(uint16_t buf))PATCH_FUN[BLE_UTIL_BUF_RX_FREE_ID])( buf);
        return;
    }
    // Find associated pool element index
    uint8_t index = (buf - BLE_ACL_RX_BUF_HEADER_SPACE - EM_BLE_DATARXBUF_OFFSET) / EM_BLE_DATARXBUF_SIZE;
    struct ble_em_acl_buf_elt * p_elt = &(ble_util_buf_env.rx_pool[index]);
    // Check that the buffer address is in the buffer section
    ASSERT_INFO(index < EM_BLE_DATARXBUF_NB, index, buf);

    GLOBAL_INT_DISABLE();
    // check if buffer can be automatically assigned to a RX descriptor
    if(!lld_rxdesc_buf_ready(p_elt->buf_ptr))
    {
        // Push to free list
        co_list_push_back(&ble_util_buf_env.rx_free, &(p_elt->hdr));
    }
    GLOBAL_INT_RESTORE();
}

 uint16_t ble_util_buf_acl_tx_alloc(void)
{

    if(PATCH_FUN[BLE_UTIL_BUF_ACL_TX_ALLOC_ID]){
        return ((uint16_t (*)(void))PATCH_FUN[BLE_UTIL_BUF_ACL_TX_ALLOC_ID])();
    }
    uint16_t buf_ptr = 0;
    // Get free element from free list
    struct ble_em_acl_buf_elt* elt;

    GLOBAL_INT_DISABLE();
    elt = (struct ble_em_acl_buf_elt*) co_list_pop_front(&ble_util_buf_env.acl_tx_free);
    GLOBAL_INT_RESTORE();

    if(elt != NULL)
    {
        buf_ptr = elt->buf_ptr;
    }

    return buf_ptr;
}

 struct ble_em_acl_buf_elt* ble_util_buf_acl_tx_elt_get(uint16_t buf)
{

    if(PATCH_FUN[BLE_UTIL_BUF_ACL_TX_ELT_GET_ID]){
        return ((struct ble_em_acl_buf_elt* (*)(uint16_t buf))PATCH_FUN[BLE_UTIL_BUF_ACL_TX_ELT_GET_ID])( buf);
    }
    // Find associated pool element index
    uint8_t index = (buf - EM_BLE_ACLTXBUF_OFFSET) / EM_BLE_ACLTXBUF_SIZE;

    // Check that the buffer address is in the buffer section
    ASSERT_INFO(index < EM_BLE_ACLTXBUF_NB, index, buf);

    return &(ble_util_buf_env.acl_tx_pool[index]);
}


 void ble_util_buf_acl_tx_free(uint16_t buf)
{

    if(PATCH_FUN[BLE_UTIL_BUF_ACL_TX_FREE_ID]){
        ((void (*)(uint16_t buf))PATCH_FUN[BLE_UTIL_BUF_ACL_TX_FREE_ID])( buf);
        return;
    }
    // Find associated pool element index
    uint8_t index = (buf - EM_BLE_ACLTXBUF_OFFSET) / EM_BLE_ACLTXBUF_SIZE;

    // Check that the buffer address is in the buffer section
    ASSERT_INFO(index < EM_BLE_ACLTXBUF_NB, index, buf);

    // Push to free list
    GLOBAL_INT_DISABLE();
    co_list_push_back(&ble_util_buf_env.acl_tx_free, &ble_util_buf_env.acl_tx_pool[index].hdr);
    GLOBAL_INT_RESTORE();
}

 uint16_t ble_util_buf_adv_tx_alloc(void)
{

    if(PATCH_FUN[BLE_UTIL_BUF_ADV_TX_ALLOC_ID]){
        return ((uint16_t (*)(void))PATCH_FUN[BLE_UTIL_BUF_ADV_TX_ALLOC_ID])();
    }
    uint16_t buf_ptr = 0;
    struct ble_em_adv_buf_elt* elt;

    // Get free element from free list
    GLOBAL_INT_DISABLE();
    elt = (struct ble_em_adv_buf_elt*) co_list_pop_front(&ble_util_buf_env.adv_tx_free);
    GLOBAL_INT_RESTORE();

    if(elt != NULL)
    {
        buf_ptr = elt->buf_ptr;
    }

    return buf_ptr;
}

 void ble_util_buf_adv_tx_free(uint16_t buf)
{

    if(PATCH_FUN[BLE_UTIL_BUF_ADV_TX_FREE_ID]){
        ((void (*)(uint16_t buf))PATCH_FUN[BLE_UTIL_BUF_ADV_TX_FREE_ID])( buf);
        return;
    }
    // Find associated pool element index
    uint8_t index = (buf - EM_BLE_ADVDATATXBUF_OFFSET) / EM_BLE_ADVDATATXBUF_SIZE;

    // Check that the buffer address is in the buffer section
    ASSERT_INFO(index < EM_BLE_ADVDATATXBUF_NB, index, buf);

    // Push to free list
    GLOBAL_INT_DISABLE();
    co_list_push_back(&ble_util_buf_env.adv_tx_free, &ble_util_buf_env.adv_tx_pool[index].hdr);
    GLOBAL_INT_RESTORE();
}

#if (BLE_ISO_PRESENT)
uint8_t ble_util_buf_iso_alloc(void)
{
    // Get free element from free list
    struct ble_em_iso_buf_elt* elt = (struct ble_em_iso_buf_elt*) co_list_pop_front(&ble_util_buf_env.iso_free);
    uint8_t index = BLE_UTIL_ISO_INDEX_INVALID;
    if(elt != NULL)
    {
        index = elt->buf_idx;
    }

    return index;
}

uint16_t ble_util_buf_iso_emptr_get(uint8_t index)
{
    ASSERT_INFO(index < EM_BLE_ISO_BUF_NB, index, 0);
    return ble_util_buf_env.iso_pool[index].em_ptr;
}

void ble_util_buf_iso_free(uint8_t index)
{
    ASSERT_INFO(index < EM_BLE_ISO_BUF_NB, index, 0);
    // Push to free list
    co_list_push_back(&ble_util_buf_env.iso_free, &ble_util_buf_env.iso_pool[index].hdr);
}

uint8_t ble_util_isodesc_alloc(void)
{
    uint8_t desc_idx = BLE_UTIL_ISO_INDEX_INVALID;

    // Get free element from free list
    struct ble_em_isodesc_elt *p_elt = (struct ble_em_isodesc_elt *)co_list_pop_front(&ble_util_buf_env.isodesc_free);

    if(p_elt)
    {
        desc_idx = p_elt->desc_idx;
    }
    else
    {
        ASSERT_ERR(0);
    }

    return (desc_idx);
}


void ble_util_isodesc_free(uint8_t desc_idx)
{
    if(desc_idx < EM_BLE_ISO_DESC_NB)
    {
        // Push to free list
        co_list_push_back(&ble_util_buf_env.isodesc_free, &ble_util_buf_env.isodesc_pool[desc_idx].hdr);
    }
    else
    {
        ASSERT_INFO(0, desc_idx, 0);
    }
}

#if (BLE_CIS | BLE_BIS)
uint16_t ble_util_hop_seq_alloc(void)
{
    uint16_t em_ptr = 0;
    // Get free element from free list
    struct ble_em_hop_seq_elt* elt = (struct ble_em_hop_seq_elt*) co_list_pop_front(&ble_util_buf_env.hop_seq_free);

    if(elt != NULL)
    {
        em_ptr = elt->em_ptr;
    }
    else
    {
        ASSERT_ERR(0);
    }

    return em_ptr;
}

void ble_util_hop_seq_free(uint16_t em_ptr)
{
    uint8_t index;
    ASSERT_INFO((em_ptr >= EM_BLE_ISO_HOP_SEQ_OFFSET) && (em_ptr < EM_BLE_ISO_HOP_SEQ_END), em_ptr, 0);

    index = ((em_ptr - EM_BLE_ISO_HOP_SEQ_OFFSET) / EM_BLE_ISO_HOP_SEQ_SIZE);

    // Push to free list
    co_list_push_back(&ble_util_buf_env.hop_seq_free, &ble_util_buf_env.hop_seq_pool[index].hdr);
}
#endif // (BLE_CIS | BLE_BIS)
#endif // (BLE_ISO_PRESENT)


/// @} BLE_UTIL_BUF
