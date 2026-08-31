/**
 ****************************************************************************************
 *
 * @file rwble_hl.c
 *
 * @brief Entry points the BLE software
 *
 * Copyright (C) RivieraWaves 2009-2016
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ROOT
 * @{
 ****************************************************************************************
 */


/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <string.h>
#include "rwip_config.h"

#if BLE_HOST_PRESENT

#include "rwip.h"
#include "rwble_hl.h"

#include "gapm.h"
#if (BLE_L2CAP)
#include "../inc/l2cap_hl_api.h"
#endif // (BLE_L2CAP)

#if (BLE_GATT)
#include "../inc/gatt_hl_api.h"
#endif // (BLE_GATT)

#if (BLE_PROFILES)
#include "prf.h"
#endif /* (BLE_PROFILES) */

/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

extern void gapm_init(uint8_t init_type);

#if(!BLE_EMB_PRESENT)
// needed for encryption if controller not present
extern void gapm_smp_send_hci_encrypt(const uint8_t *key, const uint8_t* val);
#endif //(!BLE_EMB_PRESENT)


void rwble_hl_init(uint8_t init_type)
{
    #if(BLE_L2CAP)
    // Initialize L2CAP
    l2cap_init(init_type);
    #endif //(BLE_L2CAP)

    // Initialize GAP
    gapm_init(init_type);

    #if (BLE_GATT)
    // Initialize GATT
    gatt_init(init_type);
    #endif // (BLE_GATT)
}

#if(!BLE_EMB_PRESENT)
/**
 ****************************************************************************************
 * @brief Start AES encryption
 *
 * The exchange memory must be filled before calling this function.
 * This function expect to be called from a BLE Module
 *
 * @param[in] key           AES Encryption key must be 16 bytes
 * @param[in] val           16 bytes value array to encrypt using AES
 ****************************************************************************************
 */
void rwip_aes_encrypt(const uint8_t *key, const uint8_t* val)
{
    // Ask SMP Manager to request encryption over HCI
    gapm_smp_send_hci_encrypt(key, val);
}
#endif // (!BLE_EMB_PRESENT)

#endif //BLE_HOST_PRESENT

/// @} RWBLE
