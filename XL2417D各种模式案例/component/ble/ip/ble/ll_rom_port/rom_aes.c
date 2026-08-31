/**
 ****************************************************************************************
 * *
 * @file aes.c
 *
 * @brief Definition file for AES crypto module functions
 *
 * Copyright (C) RivieraWaves 2017-2018
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup AES
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
 
#include "rwip.h"
#include "reg_ipcore.h"
#include "aes.h"
#if (RWIP_AES_ENCRYPT)
void rom_aes_encrypt(const uint8_t* key, const uint8_t *val, bool copy, void* res_cb, uint32_t src_info)
{
    PATCH_FUN[AES_ENCRYPT_ID] = NULL;
    ip_aescntl_aes_mode_setf(0);
    aes_encrypt(key,val,copy,res_cb,src_info);
    PATCH_FUN[AES_ENCRYPT_ID] = rom_aes_encrypt;
}

void aes_decrypt(const uint8_t* key, const uint8_t *val, bool copy, aes_func_result_cb res_cb, uint32_t src_info)
{
    PATCH_FUN[AES_ENCRYPT_ID] = NULL;
    ip_aescntl_aes_mode_setf(1);
    aes_encrypt(key,val,copy,res_cb,src_info); 
    PATCH_FUN[AES_ENCRYPT_ID] = rom_aes_encrypt;
}

void rom_rwip_aes_encrypt(const uint8_t *key, const uint8_t* val)
{
    PATCH_FUN[RWIP_AES_ENCRYPT_ID] = NULL;    
    rwip_aes_encrypt(key,val);
    PATCH_FUN[RWIP_AES_ENCRYPT_ID] = rom_rwip_aes_encrypt;
}
#endif

 
 
 
 
 