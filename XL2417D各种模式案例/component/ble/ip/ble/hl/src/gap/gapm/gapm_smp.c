/**
 ****************************************************************************************
 *
 * @file gapm_smp.c
 *
 * @brief Generic Access Profile Manager Security manager handler module.
 *
 * Copyright (C) RivieraWaves 2009-2016
 *
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @addtogroup GAPM_SMP Generic Access Profile Manager Security manager
 * @ingroup GAPM
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"

#if BLE_HOST_PRESENT
#if BLE_HOST_SUPPORT_SMP

#include "rwble_hl.h"
#include "rwip.h"            // Common API to retrieve device parameters

#include <string.h>

#include "co_error.h"
#include "co_bt.h"
#include "co_math.h"
#include "co_version.h"
#include "co_utils.h"        // core utility functions

#include "gap.h"
#include "gapm_msg.h"
#include "gapm_int.h"
#include "../gap_int.h"

#include "ke_mem.h"

#include "hci.h"

#include "ke_timer.h"

#include "aes.h"

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Steps required to generate random address
enum gapm_smp_gen_addr_step
{
    /// Generate random number
    GAPM_SMP_ADDR_RAND,
    /// Compute hash using AES
    GAPM_SMP_ADDR_HASH,
};

/*
 * DEFINES
 ****************************************************************************************
 */


/*
 * MACROS
 ****************************************************************************************
 */

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Call back definition of the function that can handle result of an AES based algorithm
 *
 * @param[in] status       Execution status
 * @param[in] aes_res      16 bytes block result
 * @param[in] src_info     Information provided by requester
 ****************************************************************************************
 */
 #if (MIN_STACK)
 __STATIC void gapm_smp_use_enc_block_cb(uint8_t status, const uint8_t* aes_res, uint32_t src_info)
{
    // Check if a command is currently handled, drop the message if not the case.
    if (ke_state_get(TASK_GAPM) == GAPM_DEVICE_SETUP)
    {
        // nothing to do
    }
    // Use Encryption block
    else if (gapm_get_operation(GAPM_OP_CFG) == GAPM_USE_ENC_BLOCK)
    {
        uint8_t status = GAP_ERR_NO_ERROR;

        // Check the returned status
        if (status == GAP_ERR_NO_ERROR)
        {
            // Indication sent to the requester
            struct gapm_use_enc_block_ind *ind = KE_MSG_ALLOC(GAPM_USE_ENC_BLOCK_IND,
                                                              gapm_get_requester(GAPM_OP_CFG), TASK_GAPM,
                                                              gapm_use_enc_block_ind);

            // Copy the result
            memcpy(&ind->result[0], aes_res, GAP_KEY_LEN);

            // Send the indication
            ke_msg_send(ind);
        }
        else
        {
            status = RW_ERR_HCI_TO_HL(status);
        }

        // Send the command complete event message
        gapm_send_complete_evt(GAPM_OP_CFG, status);
    }
    else
    {
        // Drop the message
        ASSERT_ERR(0);
    }
}
#endif // (MIN_STACK)

#if (BLE_AES_RPA_PRESENT)
 __STATIC void gapm_smp_resolv_res_cb(uint8_t index, uint32_t src_info)
{
    // Check if a command is currently handled, drop the message if not the case.
    if (ke_state_get(TASK_GAPM) == GAPM_DEVICE_SETUP)
    {
        // nothing to do
    }
    // Address resolution
    else if (gapm_get_operation(GAPM_OP_CFG) == GAPM_RESOLV_ADDR)
    {
        uint8_t status = GAP_ERR_NOT_FOUND;
        // Get the command request
        struct gapm_resolv_addr_cmd *cmd = (struct gapm_resolv_addr_cmd *) gapm_get_operation_ptr(GAPM_OP_CFG);

        if(index < cmd->nb_key)
        {
            // Address resolution completed
            // Indicate which key has been used to resolve the random address.
            struct gapm_addr_solved_ind *solved_ind = KE_MSG_ALLOC(GAPM_ADDR_SOLVED_IND,
                                                                   gapm_get_requester(GAPM_OP_CFG), TASK_GAPM,
                                                                   gapm_addr_solved_ind);

            // Provide Address resolved
            memcpy(&(solved_ind->addr), &(cmd->addr.addr[0]), sizeof(gap_addr_t));

            // Provide IRK used for address resolution
            memcpy(&(solved_ind->irk), &(cmd->irk[index]), sizeof(struct gap_sec_key));

            // Send the message
            ke_msg_send(solved_ind);

            status = GAP_ERR_NO_ERROR;
        }

        // Send the command complete event message
        gapm_send_complete_evt(GAPM_OP_CFG, status);
    }
}
#endif


/**
 ****************************************************************************************
 * @brief Call back definition of the function that can handle result of an AES based algorithm
 *
 * @param[in] status       Execution status
 * @param[in] aes_res      16 bytes block result
 * @param[in] src_info     Information provided by requester
 ****************************************************************************************
 */
 #if (MIN_STACK)
 __STATIC void gapm_smp_gen_rand_addr_cb(uint8_t status, const uint8_t* aes_res, uint32_t src_info)
{
    // Check if a command is currently handled, drop the message if not the case.
    if (ke_state_get(TASK_GAPM) == GAPM_DEVICE_SETUP)
    {
        // nothing to do
    }
    // Generation Random Address Operation
    else if (gapm_get_operation(GAPM_OP_CFG) == GAPM_GEN_RAND_ADDR)
    {
        // Check the returned status
        if (status == GAP_ERR_NO_ERROR)
        {
            // Get the command request
            struct gapm_gen_rand_addr_cmd *cmd = (struct gapm_gen_rand_addr_cmd*)gapm_get_operation_ptr(GAPM_OP_CFG);

            if(src_info == GAPM_SMP_ADDR_RAND)
            {

                // Prand' =  0[0:12] || prand (MSB->LSB in prand_bis)
                uint8_t prand_bis[GAP_KEY_LEN];

                // Generate prand value (MSB->LSB required for encryption function)
                memcpy(&cmd->prand[0], aes_res, GAP_ADDR_PRAND_LEN);

                // Set the address type flag, clear the 2 MSBits of prand
                cmd->prand[GAP_ADDR_PRAND_LEN - 1] &= 0x3F;
                // Set the address type value, MSB of prand is the addr_type
                cmd->prand[GAP_ADDR_PRAND_LEN - 1] |= cmd->rnd_type;

                // Clear prand_bis
                memset(&prand_bis[0], 0x00, GAP_KEY_LEN);
                // Copy prand value in prand_bis
                memcpy(&prand_bis[0], &cmd->prand[0], GAP_ADDR_PRAND_LEN);

                // Encrypt the prand value using the IRK value
                aes_encrypt(gapm_get_irk()->key, prand_bis, true, gapm_smp_gen_rand_addr_cb, GAPM_SMP_ADDR_HASH);

            }
            else // if (src_info == GAPM_SMP_ADDR_HASH)
            {
                // Get the command request
                struct gapm_gen_rand_addr_cmd *cmd
                        = (struct gapm_gen_rand_addr_cmd*)gapm_get_operation_ptr(GAPM_OP_CFG);
                // Indication sent to the requester
                struct gapm_dev_bdaddr_ind *ind = KE_MSG_ALLOC(GAPM_DEV_BDADDR_IND,
                                                               gapm_get_requester(GAPM_OP_CFG), TASK_GAPM,
                                                               gapm_dev_bdaddr_ind);

                // Set the prand part - Provided Address is LSB->MSB
                memcpy(&(ind->addr.addr[GAP_ADDR_PRAND_LEN]), &(cmd->prand[0]), GAP_ADDR_PRAND_LEN);

                // Set the hash part
                memcpy(&(ind->addr.addr[0]), aes_res, GAP_ADDR_PRAND_LEN);
                ind->addr.addr_type = ADDR_RAND;

                // Send the indication
                ke_msg_send(ind);

                // completion of address generation
                gapm_send_complete_evt(GAPM_OP_CFG, GAP_ERR_NO_ERROR);
            }
        }
        else
        {
            gapm_send_complete_evt(GAPM_OP_CFG, RW_ERR_HCI_TO_HL(status));
        }
    }
    else
    {
        // Drop the message
        ASSERT_ERR(0);
    }
}
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Call back definition of the function that can handle result of an AES based algorithm
 *
 * @param[in] status       Execution status
 * @param[in] aes_res      16 bytes block result
 * @param[in] src_info     Information provided by requester
 ****************************************************************************************
 */
#if (MIN_STACK)
 __STATIC void gapm_smp_gen_rand_nb_cb(uint8_t status, const uint8_t* aes_res, uint32_t src_info)
{
    // Check if a command is currently handled, drop the message if not the case.
    if (ke_state_get(TASK_GAPM) == GAPM_DEVICE_SETUP)
    {
        // nothing to do
    }
    // Generation Random Number Operation
    else if (gapm_get_operation(GAPM_OP_CFG) == GAPM_GEN_RAND_NB)
    {
        // Status
        uint8_t status = GAP_ERR_NO_ERROR;

        if (status == GAP_ERR_NO_ERROR)
        {
            // Send the generated random number to the requester task.
            struct gapm_gen_rand_nb_ind *ind = KE_MSG_ALLOC(GAPM_GEN_RAND_NB_IND,
                    gapm_get_requester(GAPM_OP_CFG), TASK_GAPM,
                    gapm_gen_rand_nb_ind);

            memcpy(&ind->randnb.nb[0], aes_res, GAP_RAND_NB_LEN);

            ke_msg_send(ind);
        }
        else
        {
            status = RW_ERR_HCI_TO_HL(status);
        }

        // Send a CMP_EVT message with the request status.
        gapm_send_complete_evt(GAPM_OP_CFG, status);
    }
    else
    {
        // Drop the message
        ASSERT_ERR(0);
    }
}
#endif // (MIN_STACK)
/*
 * MESSAGES HANDLERS DEFINITIONS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Handles request of solving a resolvable random address.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
#if (BLE_AES_RPA_PRESENT)
 int gapm_resolv_addr_cmd_handler(ke_msg_id_t const msgid, struct gapm_resolv_addr_cmd *param,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapm_operation supp_ops[] = {GAPM_RESOLV_ADDR, GAPM_NO_OP};
    // check if operation can be executed
    int msg_status = gapm_process_op(GAPM_OP_CFG, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // no need to check GAPM_RESOLV_ADDR operation, this has been done by gapm_process_op

        // check if key are provided and if address is resolvable
        if((param->nb_key == 0) || ((param->addr.addr[BD_ADDR_LEN-1] & BD_ADDR_RND_ADDR_TYPE_MSK) != BD_ADDR_RSLV))
        {
            // Invalid parameter
            gapm_send_complete_evt(GAPM_OP_CFG, GAP_ERR_INVALID_PARAM);
        }
        else
        {
            // start the resolving operation
            aes_rpa_resolve(param->nb_key, (struct irk*) &(param->irk), (struct bd_addr*) &(param->addr), gapm_smp_resolv_res_cb, 0);
        }
    }

    return msg_status;
}
#endif

/**
 ****************************************************************************************
 * @brief Handles request of generating a random address command
 * - GAPM_GEN_RAND_ADDR:  Generate a random address
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
 #if (MIN_STACK)
 int gapm_gen_rand_addr_cmd_handler(ke_msg_id_t const msgid, struct gapm_gen_rand_addr_cmd *param,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapm_operation supp_ops[] = {GAPM_GEN_RAND_ADDR, GAPM_NO_OP};

    // check if operation can be executed
    int msg_status = gapm_process_op(GAPM_OP_CFG, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // no need to check GAPM_GEN_RAND_ADDR operation, this has been done by gapm_process_op

        uint8_t status = GAP_ERR_NO_ERROR;

        // Check the operation code and the address type
        switch (param->rnd_type)
        {
            case (BD_ADDR_STATIC):
            case (BD_ADDR_NON_RSLV):
            case (BD_ADDR_RSLV):
            {
                // Ask for generation of a random number
                aes_rand(gapm_smp_gen_rand_addr_cb, GAPM_SMP_ADDR_RAND);
            } break;

            default:
            {
                status = GAP_ERR_INVALID_PARAM;
            }
            break;
        }

        if(status != GAP_ERR_NO_ERROR)
        {
            gapm_send_complete_evt(GAPM_OP_CFG, status);
        }
    }

    return msg_status;
}

/**
 ****************************************************************************************
 * @brief Command requested to SMP is completed.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapm_use_enc_block_cmd_handler(ke_msg_id_t const msgid, struct gapm_use_enc_block_cmd * param,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{

    // list of handler supported operations
    enum gapm_operation supp_ops[] = {GAPM_USE_ENC_BLOCK, GAPM_GEN_RAND_NB, GAPM_NO_OP};
    // check if operation can be executed
    int msg_status = gapm_process_op(GAPM_OP_CFG, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // no need to check GAPM_USE_ENC_BLOCK, GAPM_GEN_RAND_NB operation, this has been done by gapm_process_op

        switch(msgid)
        {
            case GAPM_USE_ENC_BLOCK_CMD:
            {
                // Ask for AES Execution
                aes_encrypt(param->operand_1, param->operand_2, true, gapm_smp_use_enc_block_cb, 0);
            }
            break;
            case GAPM_GEN_RAND_NB_CMD:
            {
                // Ask for generation of a random number
                aes_rand(gapm_smp_gen_rand_nb_cb, 0);
            }
            break;
            default: /* nothing to do */ break;
        }
    }

    return msg_status;
}
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Handles request of generating a DH Key command
 * - GAPM_GEN_DH_KEY :  Generate a DH Key
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
#if (BLE_SEC_CON)
 int gapm_gen_dh_key_cmd_handler(ke_msg_id_t const msgid, struct gapm_gen_dh_key_cmd * param,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{

    // list of handler supported operations
    enum gapm_operation supp_ops[] = {GAPM_GEN_DH_KEY, GAPM_NO_OP};
    // check if operation can be executed
    int msg_status = gapm_process_op(GAPM_OP_DHKEY, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        struct hci_le_gen_dhkey_v2_cmd *cmd = KE_MSG_ALLOC(HCI_COMMAND, 0, HCI_LE_GEN_DHKEY_V2_CMD_OPCODE, hci_le_gen_dhkey_v2_cmd);

        memcpy((void*)&cmd->public_key[0],(void*)param->operand_1, 32);
        memcpy((void*)&cmd->public_key[32],(void*)param->operand_2, 32);

        cmd->key_type = USE_GEN_PRIV_KEY;

        hci_send_2_controller(cmd);

    }

    return msg_status;
}
#endif
/**
 ****************************************************************************************
 * @brief Handles request of generating a DH Key command
 * - GAPM_GET_PUB_KEY :  Generate a DH Key
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 #if (BLE_SEC_CON)
 int gapm_get_pub_key_cmd_handler(ke_msg_id_t const msgid, struct gapm_get_pub_key_cmd* param,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapm_operation supp_ops[] = {GAPM_GET_PUB_KEY, GAPM_NO_OP};
    // check if operation can be executed
    int msg_status = gapm_process_op(GAPM_OP_DHKEY, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        // Generate a new Public Key.
        hci_basic_cmd_send_2_controller(HCI_LE_RD_LOC_P256_PUB_KEY_CMD_OPCODE);
    }

    return msg_status;
}
#endif
/*
 * HCI EVENT HANDLERS DEFINITIONS
 ****************************************************************************************
 */

#if !(BLE_EMB_PRESENT)


/**
 ****************************************************************************************
 * @brief Send encryption request over HCI
 ****************************************************************************************
 */
void gapm_smp_send_hci_encrypt(const uint8_t *key, const uint8_t* val)
{
    struct hci_le_enc_cmd *cmd = KE_MSG_ALLOC(HCI_COMMAND, 0, HCI_LE_ENC_CMD_OPCODE, hci_le_enc_cmd);

    memcpy(&cmd->key.ltk[0],    key, GAP_KEY_LEN);
    memcpy(&cmd->plain_data[0], val, GAP_KEY_LEN);

    hci_send_2_controller(cmd);
}

/**
 ****************************************************************************************
 * @brief HCI LE Encrypt command complete event handler.
 * The received encrypted data is to be sent to the saved source task ID (which is the
 * origin of the request).
 * @param[in] opcode    Operation code of received message
 * @param[in] param     Pointer to the parameters of the message.
 * @return Received kernel message status (consumed or not).
 ****************************************************************************************
 */
int hci_le_enc_cmd_cmp_evt_handler(uint16_t opcode, struct hci_le_enc_cmd_cmp_evt *param)
{

    // inform AES result handler
    aes_result_handler(param->status, &param->encrypted_data[0]);

    return (KE_MSG_CONSUMED);
}
#endif // !(BLE_EMB_PRESENT)


/**
 ****************************************************************************************
 * @brief Handles the LE generate dh key complete event.
 *
 * @param[in] opcode    Operation code of received message
 * @param[in] param     Pointer to the parameters of the event (32 byte DH Key)
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
#if (BLE_SEC_CON)
 int hci_le_gen_dhkey_cmp_evt_handler(uint16_t opcode, struct hci_le_gen_dhkey_cmp_evt const *param)
{
    // Check if a command is currently handled, drop the message if not the case.
    if (ke_state_get(TASK_GAPM) != GAPM_DEVICE_SETUP)
    {
        if (gapm_get_operation(GAPM_OP_DHKEY)== GAPM_GEN_DH_KEY)
        {
            uint8_t status = GAP_ERR_NO_ERROR;

            // Check the returned status
            if (param->status == GAP_ERR_NO_ERROR)
            {
                // Indication sent to the requester
                struct gapm_gen_dh_key_ind *ind = KE_MSG_ALLOC(GAPM_GEN_DH_KEY_IND,
                                                               gapm_get_requester(GAPM_OP_DHKEY), TASK_GAPM,
                                                               gapm_gen_dh_key_ind);


                memcpy(&ind->result[0], &param->dh_key[0], 32);

                // Send the indication
                ke_msg_send(ind);
            }
            else
            {
                status = RW_ERR_HCI_TO_HL(param->status);
            }

            // Send the command complete event message
            gapm_send_complete_evt(GAPM_OP_DHKEY, status);
        }
    }

    return (KE_MSG_CONSUMED);
}
#endif
/**
 ****************************************************************************************
 * @brief Handles the LE generate dh key command statyus event.
 *
 * @param[in] opcode    Operation code of received message
 * @param[in] param     Pointer to the parameters of the event
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
#if (BLE_SEC_CON)
 int hci_le_gen_dhkey_v2_stat_evt_handler(uint16_t opcode, struct hci_basic_cmd_cmp_evt const *p_event)
{
    // Check if a command is currently handled, drop the message if not the case.
    if (ke_state_get(TASK_GAPM) != GAPM_DEVICE_SETUP)
    {
        if (gapm_get_operation(GAPM_OP_DHKEY)== GAPM_GEN_DH_KEY)
        {
            if (p_event->status != CO_ERROR_NO_ERROR)
            {
                // Send the command complete event message - DH Key generation fails
                gapm_send_complete_evt(GAPM_OP_DHKEY, p_event->status);
            }
        }
    }

    return (KE_MSG_CONSUMED);
}
#endif
#endif //BLE_HOST_SUPPORT_SMP
#endif //BLE_HOST_PRESENT

/// @} GAPM_SMP
