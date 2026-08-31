/**
 ****************************************************************************************
 *
 * @file gapc_smp.c
 *
 * @brief GAPC_SMP implementation.
 *
 * Copyright (C) RivieraWaves 2009-2016
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup SMP Security Manager Protocol
 * @ingroup HOST
 * @brief Security Manager Protocol.
 *
 * The SMP is responsible for the over-all security policies of BLE.
 * It defines methods for pairing and key distribution, handles encryption,
 * data signing and privacy features such as random addressing generation and resolution.
 *
 * Pairing is performed to exchange pairing features and generate a short term
 * key for link encryption.
 * A transport specific key distribution is performed to
 * share the keys that can be used to encrypt the link in the future
 * reconnection process, signed data verification and random address
 * resolution.
 *
 * There exist 3 phases in the complete security procedure:
 * 1. Feature exchange (IO capabilities, OOB flags, Authentication Requirements, Key distributions)
 * 2. Short Term Key generation
 *    Generation method depends on exchanged features:
 *     - Just Works - use Temporary key = 0
 *     - PassKey Entry - use Temporary Key = 6-digit provided by user
 *     - Out of Band (OOB) - use Temporary Key = 16-octet key, available form OOB source
 * 3. Transport Specific Key Distribution (TKDP)(LTK+EDIV+RAND_NB, IRK+ADDR, CSRK)
 *---------------------------------------------------------------------
 * @addtogroup GAPC_SMP Security Manager Protocol Controller
 * @ingroup SMP
 * @brief Security Manager Protocol Controller.
 *
 * This block handles control of SM procedures for several possible existing connections,
 * for which the security procedure may be conducted simultaneously.
 *
 * It allows flow control for HCI access to encryption and random number generation, used
 * at different moments in the procedure.
 *
 * It handles PDU creation and sending through L2CAP, also their reception from L2CAP
 * and interpretation.
 *
 * Other small utilities such as maximum key size determination and TKDP organization are
 * implemented in GAPC_SMP.
 * @{
 *
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

#if BLE_HOST_PRESENT
#if BLE_HOST_SUPPORT_SMP
#if (BLE_CENTRAL || BLE_PERIPHERAL)

#include "co_math.h"
#include "co_error.h"
#include "co_endian.h"
#include "co_utils.h"

#include <string.h>

#include "ke_timer.h"
#include "gap.h"
#include "gapc.h"
#include "gapm.h"
#include "gapc_int.h"
#include "../gap_int.h"


#include "l2cap.h"
#include "../../inc/l2cap_smp.h" // Should Only be included there (L2CAP protocol defines)
#include "co_buf.h"

#include "ke_mem.h"

#include "hci.h"
#include "aes.h"

/*
 * MACROS
 ****************************************************************************************
 */
/// Authentication Request mask
#define GAPC_SMP_MASK_AUTH_REQ(req)                (req & 0x07)

/// Mask a Pairing Failed reason value with the provided mask.
#define GAPC_SMP_ERR_TO_HL_ERR(mask, reason)  ((GAPC_SMP_## mask ##_ERR_MASK) | reason)

/// Handler definition of L2CAP packet
#define HANDLER(name, hdl, pack) \
    [name##_OPCODE]   = { (gapc_smp_handler_func_t) hdl##_handler, pack, name##_LEN }


/*
 * DEFINES
 ****************************************************************************************
 */

/// Mask applied to a Pairing Failed error triggered by us.
#define GAPC_SMP_LOC_ERR_MASK                        (0x60)
/// Mask applied to a Pairing Failed error triggered by the peer device.
#define GAPC_SMP_REM_ERR_MASK                        (0x70)

/// Minimum Encryption key size
#define GAPC_SMP_MIN_ENC_SIZE_LEN                      (7)
/// Maximum Encryption Key size
#define GAPC_SMP_MAX_ENC_SIZE_LEN                     (16)

/// Pairing Request and Pairing Response PDU Length
#define GAPC_SMP_CODE_PAIRING_REQ_RESP_LEN             (7)



#define GAPC_SMP_PUBLIC_KEY_256_COORD_LEN            0x20

/// Timer State Masks
enum gapc_smp_timer_state
{
    /// Timeout Timer
    GAPC_SMP_TIMER_TIMEOUT_POS                    = 0,
    GAPC_SMP_TIMER_TIMEOUT_BIT                    = 0x01,
    /// Repeated Attempts Timer
    GAPC_SMP_TIMER_REP_ATT_POS                    = 1,
    GAPC_SMP_TIMER_REP_ATT_BIT                    = 0x02,
    /// Blocked because of SMP Timeout
    GAPC_SMP_TIMER_TIMEOUT_BLOCKED_POS            = 2,
    GAPC_SMP_TIMER_TIMEOUT_BLOCKED_BIT            = 0x04,
};

/// Information of pairing
enum gapc_smp_info
{
    /// Used to know if LTK has been exchanged
    GAPC_SMP_LTK_EXCH_POS         = 0,
    GAPC_SMP_LTK_EXCH_BIT         = 0x01,
    /// Local DH Key Computed
    GAPC_SMP_LOC_DHKEY_COMP_POS   = 1,
    GAPC_SMP_LOC_DHKEY_COMP_BIT   = 0x02,
    /// OOB Data, Passkey or TK value received from application
    GAPC_SMP_APP_DATA_RX_POS      = 2,
    GAPC_SMP_APP_DATA_RX_BIT      = 0x04,
    /// OOB Data Confirm value properly computed
    GAPC_SMP_OOB_CFM_COMP_POS     = 3,
    GAPC_SMP_OOB_CFM_COMP_BIT     = 0x08,
};

/// GAPC_SMP Internal State Code
enum gapc_smp_state
{
    GAPC_SMP_STATE_RESERVED     = 0x00,

    // ------------------------------------
    // Pairing Features Exchange Phase
    // ------------------------------------

    /// Is waiting for the pairing response
    GAPC_SMP_W4_PAIRING_RSP,
    /// Is waiting for the pairing features
    GAPC_SMP_W4_PAIRING_FEAT,

    /// Wait for local public key (generation) - Secure Connections
    GAPC_SMP_SC_W4_LOC_PUBLIC_KEY,

    /// Wait for public key reception - Secure Connections
    GAPC_SMP_SC_W4_REM_PUBLIC_KEY,

    /// Wait for computation of local pairing confirm value
    GAPC_SMP_W4_COMP_LOC_CONFIRM,

    /// Wait for computation of remote pairing confirm value
    GAPC_SMP_W4_COMP_REM_CONFIRM,

    /// Wait for Pairing confirm from peer device
    GAPC_SMP_W4_PAIRING_CONFIRM,

    /// Wait for pairing random from peer device
    GAPC_SMP_W4_PAIRING_RAND,

    /// Wait for computation of DH-Key value - Secure Connections
    GAPC_SMP_W4_COMP_DHKEY_KEY,

    /// Wait for numeric comparison acceptance by host - Secure Connections
    GAPC_SMP_W4_NC_ACCEPT,

    //-----------------------------
    // Secure Connections - Phase 2
    //-----------------------------

    /// Wait for computation of local DH-Key Check
    GAPC_SMP_W4_COMP_LOC_DHKEY_CHECK,

    /// Wait for computation of remote DH-Key Check value
    GAPC_SMP_W4_COMP_REM_DHKEY_CHECK,

    /// Wait reception of DH-Key Check from peer device
    GAPC_SMP_W4_DHKEY_CHECK,

    // ------------------------------------
    // Encryption Phase
    // ------------------------------------

    /// Waiting the change encryption event with STK
    GAPC_SMP_W4_ENC_STK,
    /// Waiting the change encryption event with SC_LTK
    GAPC_SMP_W4_ENC_SC_LTK,

    // ------------------------------------
    // Transport Keys Distribution Phase
    // ------------------------------------

    /// Default pairing remote waiting state
    GAPC_SMP_W4_APP,
    /// Is waiting for the LTK from application
    GAPC_SMP_W4_APP_LTK,
    /// Is waiting for the Identity Resolving Key from application
    GAPC_SMP_W4_APP_IRK,
    /// Is waiting for the CSRK from application
    GAPC_SMP_W4_APP_CSRK,

    /// Default pairing remote waiting state
    GAPC_SMP_W4_REM,
    /// Is waiting for the remote LTK
    GAPC_SMP_W4_REM_LTK,
    /// Is waiting for the remote EDIV and Rand Value
    GAPC_SMP_W4_REM_MST_ID,
    /// Is waiting for the remote IRK
    GAPC_SMP_W4_REM_IRK,
    /// Is waiting for the remote BD Address
    GAPC_SMP_W4_REM_BD_ADDR,
    /// Is waiting for the remote CSRK
    GAPC_SMP_W4_REM_CSRK,

    // ------------------------------------
    //  Encryption Procedure  LTK
    // ------------------------------------
    /// Is waiting the change encryption event with LTK
    GAPC_SMP_W4_ENC_LTK,
};

/// Aes step that can be used
enum gapc_smp_aes_step
{
    /// compute local remote value
    GAPC_SMP_COMP_LOC_RAND,
    /// compute local confirm value
    GAPC_SMP_COMP_LOC_CFM,
    /// compute remote confirm value
    GAPC_SMP_COMP_REM_CFM,
    /// compute STK valuee
    GAPC_SMP_COMP_STK,
    /// Compute Numeric value for numeric comparison - Secure connection
    GAPC_SMP_COMP_NUM_VAL,

    /// compute local Rand R value - Secure connection
    GAPC_SMP_COMP_LOC_RAND_R,
    /// computation of local MAC key
    GAPC_SMP_COMP_LOC_MAC_KEY,
    /// Use to compute local DH-Key Check
    GAPC_SMP_COMP_LOC_DHKEY_CHECK,
    /// Use compute remote DH-Key Check - Secure connection
    GAPC_SMP_COMP_REM_DHKEY_CHECK,
};

/// Repeated Attempts Attack Detection status
enum gapc_smp_attempts_status
{
    /// No attack has been detected
    GAPC_SMP_REP_ATTEMPTS_NO_ERROR = 0,
    /// An attack has already been detected, drop the message
    GAPC_SMP_REP_ATTEMPTS_ATTACK,
    /// An attack has been detected, an indication has been sent to the HL
    GAPC_SMP_REP_ATTEMPS_ATTACK_DETECTED,
    /// Repeated Attempt detected, need to send a Pairing Failed PDU to the peer device
    GAPC_SMP_REP_ATTEMPT
};

/// STK generation methods
enum gapc_smp_method
{
    ///Just Works Method
    GAPC_SMP_METH_JW = 0x00,
    ///PassKey Entry Method
    GAPC_SMP_METH_PK,
    ////OOB Method
    GAPC_SMP_METH_OOB,
    ////Numeric Comparison
    GAPC_SMP_METH_NC
};

enum
{
    /// Use of STK in start encryption command
    GAPC_SMP_USE_STK     = 0x00,
    /// Use of LTK in start encryption command
    GAPC_SMP_USE_LTK
};

/// Parameters of the AES Execution request
enum gapc_smp_aes_info
{
    /// Connection Index
    GAPC_SMP_AES_CON_IDX_LSB  = 0,
    GAPC_SMP_AES_CON_IDX_MASK = 0x000000FF,

    /// Step of AES based algorithm for SMP
    GAPC_SMP_AES_STEP_LSB     = 8,
    GAPC_SMP_AES_STEP_MASK    = 0x0000FF00,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */


/// Pairing Information
typedef struct gapc_smp_pair_info
{
    /// TK during Phase 2, LTK or IRK during Phase 3
    struct gap_sec_key  key;
    /// Pairing request command
    struct gapc_pairing pair_req_feat;
    /// Pairing response feature
    struct gapc_pairing pair_rsp_feat;
    /// Local Random number value
    uint8_t             loc_rand[RAND_VAL_LEN];
    /// Remote random number value
    uint8_t             rem_rand[RAND_VAL_LEN];
    /// Confirm value to check
    uint8_t             conf_value[GAP_KEY_LEN];
    /// Pairing Method
    uint8_t             pair_method;
    /// Pairing level
    uint8_t             pairing_lvl;
    /// Key to be exchanged (transmitted or to be received)
    uint8_t             keys_dist;

    /// Local public key value
    public_key_t        local_public_key;
    /// Peer public key value
    public_key_t        peer_public_key;
    /// Computed MAC Key
    uint8_t             mac_key[GAP_KEY_LEN];
    /// local DH-Key Value
    uint8_t             dh_key_local[DH_KEY_LEN];
    /// Local DH-Key Check
    uint8_t             dh_key_check_local[DHKEY_CHECK_LEN];
    /// Peer  DH-Key Check
    uint8_t             dh_key_check_peer[DHKEY_CHECK_LEN];

    /// Passkey management cursor
    uint8_t             passkey_bit_cursor;
    /// Passkey value
    uint32_t            passkey;

    /// Required for OOB Peer R value
    uint8_t             peer_r[GAP_KEY_LEN];
    /// Required for OOB Local R value
    uint8_t             local_r[GAP_KEY_LEN];

    /// state information of pairing (@see enum gapc_smp_info)
    uint8_t             info;
} gapc_smp_pair_info_t;

/**
 ****************************************************************************************
 * @brief Callback used to handle L2CAP SMP message
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
typedef uint8_t (*gapc_smp_handler_func_t)(uint8_t conidx, l2cap_smp_pdu_t* p_pdu, co_buf_t* p_buf);


/// L2CAP PDU handler information for packing/unpacking and function handler
typedef struct gapc_smp_handler_info
{
    /// Message handler
    gapc_smp_handler_func_t    handler;
    /// Pack/Unpack format string
    const char*                 pack_format;
    /// Length of L2CAP PDU
    uint16_t                    length;
} gapc_smp_handler_info_t;

/*
 * PRIVATE VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// GAPC_SMP table for pairing method used for different IO capabilities, 1st conidx = R, 2nd = I
__STATIC const uint8_t gapc_smp_pair_method[GAP_IO_CAP_LAST][GAP_IO_CAP_LAST] =
{
    [GAP_IO_CAP_DISPLAY_ONLY][GAP_IO_CAP_DISPLAY_ONLY]             = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_DISPLAY_ONLY][GAP_IO_CAP_DISPLAY_YES_NO]           = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_DISPLAY_ONLY][GAP_IO_CAP_KB_ONLY]                  = GAPC_SMP_METH_PK,
    [GAP_IO_CAP_DISPLAY_ONLY][GAP_IO_CAP_NO_INPUT_NO_OUTPUT]       = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_DISPLAY_ONLY][GAP_IO_CAP_KB_DISPLAY]               = GAPC_SMP_METH_PK,

    [GAP_IO_CAP_DISPLAY_YES_NO][GAP_IO_CAP_DISPLAY_ONLY]           = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_DISPLAY_YES_NO][GAP_IO_CAP_DISPLAY_YES_NO]         = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_DISPLAY_YES_NO][GAP_IO_CAP_KB_ONLY]                = GAPC_SMP_METH_PK,
    [GAP_IO_CAP_DISPLAY_YES_NO][GAP_IO_CAP_NO_INPUT_NO_OUTPUT]     = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_DISPLAY_YES_NO][GAP_IO_CAP_KB_DISPLAY]             = GAPC_SMP_METH_PK,

    [GAP_IO_CAP_KB_ONLY][GAP_IO_CAP_DISPLAY_ONLY]                  = GAPC_SMP_METH_PK,
    [GAP_IO_CAP_KB_ONLY][GAP_IO_CAP_DISPLAY_YES_NO]                = GAPC_SMP_METH_PK,
    [GAP_IO_CAP_KB_ONLY][GAP_IO_CAP_KB_ONLY]                       = GAPC_SMP_METH_PK,
    [GAP_IO_CAP_KB_ONLY][GAP_IO_CAP_NO_INPUT_NO_OUTPUT]            = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_KB_ONLY][GAP_IO_CAP_KB_DISPLAY]                    = GAPC_SMP_METH_PK,

    [GAP_IO_CAP_NO_INPUT_NO_OUTPUT][GAP_IO_CAP_DISPLAY_ONLY]       = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_NO_INPUT_NO_OUTPUT][GAP_IO_CAP_DISPLAY_YES_NO]     = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_NO_INPUT_NO_OUTPUT][GAP_IO_CAP_KB_ONLY]            = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_NO_INPUT_NO_OUTPUT][GAP_IO_CAP_NO_INPUT_NO_OUTPUT] = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_NO_INPUT_NO_OUTPUT][GAP_IO_CAP_KB_DISPLAY]         = GAPC_SMP_METH_JW,

    [GAP_IO_CAP_KB_DISPLAY][GAP_IO_CAP_DISPLAY_ONLY]               = GAPC_SMP_METH_PK,
    [GAP_IO_CAP_KB_DISPLAY][GAP_IO_CAP_DISPLAY_YES_NO]             = GAPC_SMP_METH_PK,
    [GAP_IO_CAP_KB_DISPLAY][GAP_IO_CAP_KB_ONLY]                    = GAPC_SMP_METH_PK,
    [GAP_IO_CAP_KB_DISPLAY][GAP_IO_CAP_NO_INPUT_NO_OUTPUT]         = GAPC_SMP_METH_JW,
    [GAP_IO_CAP_KB_DISPLAY][GAP_IO_CAP_KB_DISPLAY]                 = GAPC_SMP_METH_PK,
};

/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */
__STATIC uint8_t gapc_smp_get_next_passkey_bit(gapc_smp_pair_info_t *p_pair);
__STATIC void gapc_smp_generate_rand(uint8_t conidx, uint8_t state);
__STATIC void gapc_smp_comp_cnf_val(uint8_t conidx, uint8_t role, bool local);
__STATIC void gapc_smp_generate_stk(uint8_t conidx, uint8_t role);
__STATIC void gapc_smp_comp_f4(uint8_t conidx, const uint8_t* u, const uint8_t* v, const uint8_t* x, uint8_t z,
                               uint8_t state);
__STATIC void gapc_smp_comp_f5(uint8_t conidx, const uint8_t* w, const uint8_t* n1, const uint8_t* n2,
                               const uint8_t* a1, const uint8_t* a2, uint8_t state);
__STATIC void gapc_smp_comp_f6(uint8_t conidx, const uint8_t* w, const uint8_t* n1, const uint8_t* n2, const uint8_t* r,
                               const uint8_t* iocap, const uint8_t* a1, const uint8_t* a2, uint8_t state);
__STATIC void gapc_smp_comp_g2(uint8_t conidx, const uint8_t* u, const uint8_t* v, const uint8_t* x, const uint8_t* y,
                               uint8_t state);
__STATIC void gapc_smp_initiate_dhkey_check(uint8_t conidx);
__STATIC void gapc_smp_init_mac_key_calculation(uint8_t conidx);
__STATIC void gapc_smp_initiate_dhkey_verification(uint8_t conidx);
__STATIC void gapc_smp_pairing_end(uint8_t conidx, uint8_t role, uint8_t status, bool start_ra_timer);
__STATIC void gapc_smp_rep_attempt_timer_start(uint8_t conidx);
__STATIC void gapc_smp_tkdp_send_start(uint8_t conidx, uint8_t role);
__STATIC void gapc_smp_tkdp_send_continue(uint8_t conidx, uint8_t role);
__STATIC void gapc_smp_tkdp_rcp_start(uint8_t conidx, uint8_t role);
__STATIC void gapc_smp_tkdp_rcp_continue(uint8_t conidx, uint8_t role);
__STATIC void gapc_smp_key_press_notification_ind(uint8_t conidx, uint8_t notification_type);

__STATIC void gapc_smp_pair_fail_send(uint8_t conidx, uint8_t status);
__STATIC void gapc_smp_pair_cfm_send(uint8_t conidx, const uint8_t* conf_val);
__STATIC void gapc_smp_pair_rand_send(uint8_t conidx, const uint8_t* rand_nb);
__STATIC void gapc_smp_id_info_send(uint8_t conidx, const uint8_t* irk);
__STATIC void gapc_smp_id_addr_info_send(uint8_t conidx);
__STATIC void gapc_smp_dhkey_check_send(uint8_t conidx, const uint8_t* dh_key_chk);
#if (BLE_CENTRAL)
__STATIC bool gapc_smp_check_pairing_feat(struct gapc_pairing *pair_feat);
#endif // (BLE_CENTRAL)
__STATIC void gapc_smp_send_pairing_ind(uint8_t conidx, uint8_t ind_type, void *value);
__STATIC uint8_t gapc_smp_check_repeated_attempts(uint8_t conidx);
__STATIC bool gapc_smp_check_max_key_size(uint8_t conidx);
__STATIC bool gapc_smp_check_key_distrib(uint8_t conidx, uint8_t sec_level);
__STATIC void gapc_smp_get_key_sec_prop(uint8_t conidx);
__STATIC bool gapc_smp_is_sec_mode_reached(uint8_t conidx, uint8_t role);
__STATIC void gapc_smp_send_get_pub_key_cmd(uint8_t conidx);
__STATIC void gapc_smp_send_gen_dh_key_cmd(uint8_t conidx, uint8_t *operand_1, uint8_t *operand_2);
__STATIC void gapc_smp_send_pairing_req_ind(uint8_t conidx, uint8_t req_type);




/*
 * L2CAP SMP PDU MESSAGE HANDERS
 ****************************************************************************************
 */
__STATIC uint8_t l2cap_smp_default_handler(uint8_t conidx, l2cap_smp_pdu_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_pairing_req_handler(uint8_t conidx, l2cap_smp_pairing_req_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_pairing_rsp_handler(uint8_t conidx, l2cap_smp_pairing_rsp_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_pairing_cfm_handler(uint8_t conidx, l2cap_smp_pairing_cfm_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_pairing_random_handler(uint8_t conidx, l2cap_smp_pairing_random_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_pairing_failed_handler(uint8_t conidx, l2cap_smp_pairing_failed_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_encryption_inf_handler(uint8_t conidx, l2cap_smp_encryption_inf_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_master_id_handler(uint8_t conidx, l2cap_smp_master_id_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_identity_inf_handler(uint8_t conidx, l2cap_smp_identity_inf_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_id_addr_inf_handler(uint8_t conidx, l2cap_smp_id_addr_inf_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_signing_inf_handler(uint8_t conidx, l2cap_smp_signing_inf_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_security_req_handler(uint8_t conidx, l2cap_smp_security_req_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_public_key_handler(uint8_t conidx, l2cap_smp_public_key_t* p_pdu, co_buf_t* p_buf);
__STATIC uint8_t l2cap_smp_dhkey_check_handler(uint8_t conidx, l2cap_smp_dhkey_check_t* p_pdu, co_buf_t* p_buf);
#if (MIN_STACK)
__STATIC uint8_t l2cap_smp_keypress_ntf_handler(uint8_t conidx, l2cap_smp_keypress_ntf_t* p_pdu, co_buf_t* p_buf);
#endif // (MIN_STACK)

__STATIC void gapc_smp_sdu_rx_cb(uint8_t conidx, uint8_t chan_lid, uint16_t status, co_buf_t* p_sdu);
__STATIC void gapc_smp_sdu_sent_cb(uint8_t conidx, uint16_t dummy, uint8_t chan_lid, uint16_t status, co_buf_t* p_sdu);
__STATIC void gapc_smp_pdu_send(uint8_t conidx, l2cap_smp_pdu_t* pdu);

__STATIC void gapc_smp_trans_timer_stop(uint8_t conidx);
__STATIC void gapc_smp_trans_timer_start(uint8_t conidx);

/// Security packet format
__STATIC const gapc_smp_handler_info_t l2cap_smp_handler[L2CAP_SMP_OPCODE_MAX] =
{
    // Reserved code
    HANDLER(L2CAP_SMP_RESERVED,         l2cap_smp_default,           NULL),
    // Pairing Request
    // [iocap | oob | auth | max Key | IKeyX | RKeyX]
    HANDLER(L2CAP_SMP_PAIRING_REQ,      l2cap_smp_pairing_req,      "BBBBBB"),
    // Pairing Response
    // [iocap | oob | auth | max Key | IKeyX | RKeyX]
    HANDLER(L2CAP_SMP_PAIRING_RSP,      l2cap_smp_pairing_rsp,      "BBBBBB"),
    // Pairing Confirm
    // [confirm]
    HANDLER(L2CAP_SMP_PAIRING_CFM,      l2cap_smp_pairing_cfm,      "16B"),
    // Pairing Random
    // [random]
    HANDLER(L2CAP_SMP_PAIRING_RANDOM,   l2cap_smp_pairing_random,   "16B"),
    // Pairing Failed
    // [reason]
    HANDLER(L2CAP_SMP_PAIRING_FAILED,   l2cap_smp_pairing_failed,   "B"),
    // Encryption Information
    // [LTK]
    HANDLER(L2CAP_SMP_ENCRYPTION_INF,   l2cap_smp_encryption_inf,   "16B"),
    // Master Identification
    // [ediv | rand]
    HANDLER(L2CAP_SMP_MASTER_ID,        l2cap_smp_master_id,        "H8B"),
    // Identity Information
    // [IRK]
    HANDLER(L2CAP_SMP_IDENTITY_INF,     l2cap_smp_identity_inf,     "16B"),
    // Identity Address Information
    // [Addr_type | Addr]
    HANDLER(L2CAP_SMP_ID_ADDR_INF,      l2cap_smp_id_addr_inf,      "B6B"),
    // Signing Information
    // [CSRK]
    HANDLER(L2CAP_SMP_SIGNING_INF,      l2cap_smp_signing_inf,      "16B"),
    // Security Request
    // [auth]
    HANDLER(L2CAP_SMP_SECURITY_REQ,     l2cap_smp_security_req,     "B"),
#if (BLE_SEC_CON)
    // Pairing Public Key
    // [public key X | public key Y]
    HANDLER(L2CAP_SMP_PUBLIC_KEY,       l2cap_smp_public_key,       "32B32B"),
#endif // (BLE_SEC_CON)
    // DHkey Check
    // [DHkey]
#if (BLE_SEC_CON)
    HANDLER(L2CAP_SMP_DHKEY_CHECK,      l2cap_smp_dhkey_check,      "16B"),
#endif // (BLE_SEC_CON)
	#if (MIN_STACK)
    // Key Press Notification
    // [Notification Type]
    HANDLER(L2CAP_SMP_KEYPRESS_NTF,     l2cap_smp_keypress_ntf,     "B"),
	#endif // (MIN_STACK)
};

/// Signaling channel callback definition
__STATIC const l2cap_chan_cb_t gapc_smp_chan_cb =
{
        .cb_sdu_rx   = gapc_smp_sdu_rx_cb,
        .cb_sdu_sent = gapc_smp_sdu_sent_cb,
};


/**
 ****************************************************************************************
 * @brief Callback used to handle UNKNOWN PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_default_handler(uint8_t conidx, l2cap_smp_pdu_t* p_pdu, co_buf_t* p_buf)
{
    // Nothing to do

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle PAIRING REQUEST PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_pairing_req_handler(uint8_t conidx, l2cap_smp_pairing_req_t* p_pdu, co_buf_t* p_buf)
{
    uint8_t status = GAP_ERR_NO_ERROR;
    #if (BLE_PERIPHERAL)
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    if (gapc_get_role(conidx) == ROLE_SLAVE)
    {
		#if (MIN_STACK)
        // Check IO Capabilities value
        if ((p_pdu->iocap) > GAP_IO_CAP_KB_DISPLAY)
        {
            status = L2CAP_SMP_ERR_INVALID_PARAM;
        }
        // Check Authentication Requirements
        else if (   ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_NO_MITM_NO_BOND)
                && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth))  != GAP_AUTH_REQ_NO_MITM_BOND)
                && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth))  != GAP_AUTH_REQ_MITM_NO_BOND)
                && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth))  != GAP_AUTH_REQ_MITM_BOND))
        {
            status = L2CAP_SMP_ERR_INVALID_PARAM;
        }
        // Check Out Of Band status
        else if (   ((p_pdu->oob) != GAP_OOB_AUTH_DATA_NOT_PRESENT)
                 && ((p_pdu->oob) != GAP_OOB_AUTH_DATA_PRESENT) )
        {
            status = L2CAP_SMP_ERR_INVALID_PARAM;
        }
        // Check Encryption Key Size
        else if (   (p_pdu->key_size < GAPC_SMP_MIN_ENC_SIZE_LEN)
                 || (p_pdu->key_size > GAPC_SMP_MAX_ENC_SIZE_LEN))
        {
            status = L2CAP_SMP_ERR_ENC_KEY_SIZE;
        }
        else
		#endif // (MIN_STACK)
        {
            // Check the repeated attempts status
            switch(gapc_smp_check_repeated_attempts(conidx))
            {
                case GAPC_SMP_REP_ATTEMPTS_NO_ERROR:
                {
                    // Check if a pairing procedure is currently in progress
                    // The current operation might be a signature
                    if (p_con->smp.pair == NULL)
                    {
                        // pairing not supported at all
                        if(!gapm_is_legacy_pairing_supp() && !gapm_is_sec_con_pairing_supp())
                        {
                            status = L2CAP_SMP_ERR_PAIRING_NOT_SUPP;
                        }
                        // check that minimum pairing authentication requirements are present
                        else if(((p_pdu->auth & GAP_AUTH_SEC_CON) == 0) && !gapm_is_legacy_pairing_supp())
                        {
                            uint8_t local_status = GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_AUTH_REQ);
                            status = L2CAP_SMP_ERR_AUTH_REQ;

                            gapc_smp_send_pairing_ind(conidx, GAPC_PAIRING_FAILED, (void *)&local_status);
                        }
                        else
                        {
                            // generate a local bond command to update correctly internal state machine
                            struct gapc_bond_cmd *cmd = KE_MSG_ALLOC(GAPC_BOND_CMD, KE_BUILD_ID(TASK_GAPC, conidx),
                                                                     KE_BUILD_ID(TASK_GAPC, conidx), gapc_bond_cmd);
                            cmd->operation = GAPC_BOND;

                            // Keep the packet for later use
                            memcpy(&(cmd->pairing), &(p_pdu->iocap), GAPC_SMP_CODE_PAIRING_REQ_RESP_LEN - 1);

                            ke_msg_send(cmd);
                        }
                    }
                    // else drop the packet, a pairing procedure is in progress
                } break;

                case GAPC_SMP_REP_ATTEMPT: { status = L2CAP_SMP_ERR_REPEATED_ATTEMPTS; } break;
                default:                   { /* Nothing to do, ignore PDU */       } break;
            }
        }
        // else ignore the request
    }
    // else ignore the request
    #endif //(BLE_PERIPHERAL)
    return (status);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle PAIRING RESPONSE PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_pairing_rsp_handler(uint8_t conidx, l2cap_smp_pairing_rsp_t* p_pdu, co_buf_t* p_buf)
{
    uint8_t status = GAP_ERR_NO_ERROR;

    #if (BLE_CENTRAL)
    do
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];

        // Check IO Capabilities value
        if ((p_pdu->iocap) > GAP_IO_CAP_KB_DISPLAY)
        {
            status = L2CAP_SMP_ERR_INVALID_PARAM;
            break;
        }

        // Check Authentication Requirements
        if (   ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_NO_MITM_NO_BOND)
            && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_NO_MITM_BOND)
            && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_MITM_NO_BOND)
            && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_MITM_BOND))
        {
            status = L2CAP_SMP_ERR_INVALID_PARAM;
            break;
        }

        // Check Out Of Band status
        if (   ((p_pdu->oob) != GAP_OOB_AUTH_DATA_NOT_PRESENT)
            && ((p_pdu->oob) != GAP_OOB_AUTH_DATA_PRESENT) )
        {
            status = L2CAP_SMP_ERR_INVALID_PARAM;
            break;
        }

        // Check Encryption Key Size
        if (   (p_pdu->key_size < GAPC_SMP_MIN_ENC_SIZE_LEN)
            || (p_pdu->key_size > GAPC_SMP_MAX_ENC_SIZE_LEN))
        {
            status = L2CAP_SMP_ERR_ENC_KEY_SIZE;
            break;
        }

        // ignore message if not master
        if(gapc_get_role(conidx) != ROLE_MASTER)
        {
            break;
        }

        // Check if the device was waiting for the Pairing Response PDU
        if (p_con->smp.state != GAPC_SMP_W4_PAIRING_RSP)
        {
            break; // ignore
        }

        ASSERT_ERR(p_con->smp.pair != NULL);

        // check pairing feature
        if (!gapc_smp_check_pairing_feat((struct gapc_pairing *)&p_pdu->iocap))
        {
            status = L2CAP_SMP_ERR_INVALID_PARAM;
            break;
        }
        ASSERT_ERR(gapc_get_operation(conidx, GAPC_OP_SMP) == GAPC_BOND);

        // Keep the packet for confirm calculation use
        memcpy(&p_con->smp.pair->pair_rsp_feat,
                &(p_pdu->iocap), GAPC_SMP_CODE_PAIRING_REQ_RESP_LEN - 1);

        // Check if secure connection must be used
        if (   (p_con->smp.pair->pair_rsp_feat.auth & GAP_AUTH_SEC_CON)
            && (p_con->smp.pair->pair_req_feat.auth & GAP_AUTH_SEC_CON))

        {
            SETB(p_con->fields, GAPC_SC_EN, true);
        }

        // Check that secure connection mode is not required
        if (!GETB(p_con->fields, GAPC_SC_EN) && !gapm_is_legacy_pairing_supp())
        {
            status = L2CAP_SMP_ERR_AUTH_REQ;
            break;
        }

        // Check the encryption key size
        if (!gapc_smp_check_max_key_size(conidx))
        {
            status = L2CAP_SMP_ERR_ENC_KEY_SIZE;
            break;
        }
        // Check if the negociated key distribution allows to reach the required security level
        if (!gapc_smp_check_key_distrib(conidx, p_con->smp.pair->pair_req_feat.sec_req))
        {
            status = L2CAP_SMP_ERR_UNSPECIFIED_REASON;
            break;
        }

        // Select security properties and STK generation type
        gapc_smp_get_key_sec_prop(conidx);

        // Check if the required security mode can be reached
        if (!gapc_smp_is_sec_mode_reached(conidx, ROLE_MASTER))
        {
            /*
             * The pairing procedure cannot be performed as authentication requirements cannot
             * be met due to IO capabilities of one or both devices.
             */
            status = L2CAP_SMP_ERR_AUTH_REQ;
            break;
        }
#if (BLE_SEC_CON)
        if (GETB(p_con->fields, GAPC_SC_EN))
        {
            // Read Local Public key
            gapc_smp_send_get_pub_key_cmd(conidx);
            p_con->smp.state = GAPC_SMP_SC_W4_LOC_PUBLIC_KEY;
        }
        else
#endif // (BLE_SEC_CON)
        {
            p_con->smp.state = GAPC_SMP_W4_COMP_LOC_CONFIRM;

            // If Just Works, the TK is 0
            if (p_con->smp.pair->pair_method != GAPC_SMP_METH_JW)
            {
                // Send a TK request to the HL
                gapc_smp_send_pairing_req_ind(conidx, GAPC_TK_EXCH);
            }
            else
            {
                SETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX, true);

                // Start Rand Number Generation
                gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
            }
        }
    } while(0);
    #else  // !(BLE_CENTRAL)
    status = L2CAP_SMP_ERR_UNSPECIFIED_REASON;
    #endif // (BLE_CENTRAL)

    return (status);

}

/**
 ****************************************************************************************
 * @brief Callback used to handle PAIRING CONFIRM PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_pairing_cfm_handler(uint8_t conidx, l2cap_smp_pairing_cfm_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t role = gapc_get_role(conidx);

    if(p_con->smp.pair != NULL)
    {
        memcpy(&(p_con->smp.pair->conf_value[0]), &(p_pdu->cfm_val[0]), CFM_LEN);

        if (p_con->smp.state == GAPC_SMP_W4_PAIRING_CONFIRM)
        {
            if(!GETB(p_con->fields, GAPC_SC_EN))
            {
                #if (BLE_CENTRAL)
                if (role == ROLE_MASTER)
                {
                    // Send the generated random value
                    gapc_smp_pair_rand_send(conidx, p_con->smp.pair->loc_rand);
                    // Update the internal state
                    p_con->smp.state = GAPC_SMP_W4_PAIRING_RAND;

                    // else ignore the message
                }
                else    // role == ROLE_SLAVE
                #endif //(BLE_CENTRAL)
                {
                    // Update the internal state
                    p_con->smp.state = GAPC_SMP_W4_COMP_LOC_CONFIRM;

                    #if (BLE_PERIPHERAL)
                    if (GETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX))
                    {
                        // Generate random number
                        gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                    }
                    #endif //(BLE_PERIPHERAL)
                }
            }
			#if (BLE_SEC_CON)
            else
            {
                // Handling for Secure Connections
                if ((p_con->smp.pair->pair_method == GAPC_SMP_METH_JW) || (p_con->smp.pair->pair_method == GAPC_SMP_METH_NC))
                {
                    #if (BLE_CENTRAL)
                    if (role == ROLE_MASTER)
                    {
                        // Start the generation of a Random number Nb
                        p_con->smp.state = GAPC_SMP_W4_COMP_LOC_CONFIRM;
                        gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                    }
                    #endif //(BLE_CENTRAL)
                }
                else if (p_con->smp.pair->pair_method == GAPC_SMP_METH_PK)
                {
                    #if (BLE_PERIPHERAL)
                    if (role == ROLE_SLAVE)
                    {
                        p_con->smp.state = GAPC_SMP_W4_COMP_LOC_CONFIRM;

                        if (GETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX))
                        {
                            // Request Random Number from HCI
                            gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                        }
                    }
                    else // role == ROLE_MASTER
                    #endif //(BLE_PERIPHERAL)
                    {
                        #if (BLE_CENTRAL)
                        p_con->smp.state = GAPC_SMP_W4_PAIRING_RAND;
                        // Send locally generated Random number to peer.
                        gapc_smp_pair_rand_send(conidx, p_con->smp.pair->loc_rand);
                        #endif //(BLE_CENTRAL)
                    }
                }
            }
			#endif // (BLE_SEC_CON)
        }
    }

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle PAIRING RANDOM PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_pairing_random_handler(uint8_t conidx, l2cap_smp_pairing_random_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;

    if(p_pair != NULL)
    {
        uint8_t role = gapc_get_role(conidx);
        uint8_t auth_type = p_pair->pair_method;

        // Store the random number
        memcpy(&(p_pair->rem_rand[0]), &(p_pdu->random[0]), RAND_VAL_LEN);

        // Check if the device was waiting for a master identifier
        if (p_con->smp.state == GAPC_SMP_W4_PAIRING_RAND)
        {
            p_con->smp.state = GAPC_SMP_W4_COMP_REM_CONFIRM;

            if(!GETB(p_con->fields, GAPC_SC_EN))
            {
                // Start the check confirm value procedure
                gapc_smp_comp_cnf_val(conidx, role, false);
            }
			#if (BLE_SEC_CON)
            else if ((auth_type == GAPC_SMP_METH_JW) || (auth_type == GAPC_SMP_METH_NC))
            {
                if(role == ROLE_SLAVE)
                {
                    // Send the localy generated random value
                    gapc_smp_pair_rand_send(conidx, p_pair->loc_rand);

                    if (p_pair->pair_method == GAPC_SMP_METH_NC)
                    {
                        // Im a slave so !
                        gapc_smp_comp_g2(conidx, p_pair->peer_public_key.x, p_pair->local_public_key.x,
                                                 p_pair->rem_rand, p_pair->loc_rand, GAPC_SMP_COMP_NUM_VAL);
                    }
                    else
                    {
                        p_con->smp.state = GAPC_SMP_W4_DHKEY_CHECK;
                    }
                }
                else
                {
                    // Check the commitment
                    // Begin the Local Commitment check
                    // Cb = f4(Pkb,Pka,Nb,0)
                    gapc_smp_comp_f4(conidx, p_pair->peer_public_key.x, p_pair->local_public_key.x,
                                             p_pair->rem_rand, 0, GAPC_SMP_COMP_REM_CFM);
                }
            }
            else if (auth_type == GAPC_SMP_METH_PK)
            {
                // If slave  Cai = f4(Pka,Pkb,Nai,rbi)
                // If Master Cbi = f4(Pkb,Pka,Nai,rai)
                gapc_smp_comp_f4(conidx, p_pair->peer_public_key.x, p_pair->local_public_key.x, p_pair->rem_rand,
                                         gapc_smp_get_next_passkey_bit(p_pair), GAPC_SMP_COMP_REM_CFM);
            }
            else if (auth_type == GAPC_SMP_METH_OOB)
            {
                if (role == ROLE_SLAVE)
                {
                    // The slave can Rx the Rand(Na) from the master at any point in its OOB state machine
                    // generation of local rand (Nb)
                    if (GETB(p_con->smp.pair->info, GAPC_SMP_OOB_CFM_COMP))
                    {
                        p_con->smp.state = GAPC_SMP_W4_COMP_LOC_CONFIRM;
                        gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                    }
                    // Else Have to wait until the verification of peers commitment Ca is complete
                }
                else
                {
                    // Master will only validly Rx the Rand(Nb) in this state.
                    p_con->smp.state = GAPC_SMP_W4_COMP_LOC_DHKEY_CHECK;
                    if(GETB(p_con->smp.pair->info, GAPC_SMP_LOC_DHKEY_COMP))
                    {
                        // Begin the next phase of Secure Connection Authentication
                        gapc_smp_init_mac_key_calculation(conidx);
                    }
                }
            }
			#endif // (BLE_SEC_CON)
        }
    }

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle PAIRING FAILED PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_pairing_failed_handler(uint8_t conidx, l2cap_smp_pairing_failed_t* p_pdu, co_buf_t* p_buf)
{
    uint8_t reason = p_pdu->reason;
    uint8_t status;
#if (MIN_STACK)
    if (   (reason < L2CAP_SMP_ERR_PASSKEY_ENTRY_FAILED)
        || (reason > L2CAP_SMP_ERR_CROSS_TRANSPORT_KEY_GENERATION_NOT_ALLOWED))
    {
        // change the reason code because outside of known error codes.
        reason = L2CAP_SMP_ERR_UNSPECIFIED_REASON;
    }
#endif // (MIN_STACK)
    status = GAPC_SMP_ERR_TO_HL_ERR(REM, reason);

    // Check if a pairing procedure is in progress
    if (gapc_env.p_con[conidx]->smp.pair != NULL)
    {
        uint8_t role = gapc_get_role(conidx);

        // Inform the HL that an error has occurred.
        gapc_smp_pairing_end(conidx, role, status, false);
    }
    else
    {
        gapc_smp_send_pairing_ind(conidx, GAPC_PAIRING_FAILED, (void *)&status);
    }
    // else ignore the message

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle ENCRYPTION INFOPDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_encryption_inf_handler(uint8_t conidx, l2cap_smp_encryption_inf_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    // Check if the device was waiting for a master identifier
    if (p_con->smp.state == GAPC_SMP_W4_REM_LTK)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        // Store the LTK and wait for the BD Address
        memcpy(&(p_con->smp.pair->key.key[0]), &(p_pdu->ltk[0]), GAP_KEY_LEN);

        // Check the next step of the TKDP
        gapc_smp_tkdp_rcp_continue(conidx, gapc_get_role(conidx));
    }
    // else ignore the message

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle MASTER IDENTIFICATION PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_master_id_handler(uint8_t conidx, l2cap_smp_master_id_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // Check if the device was waiting for a master identifier
    if (p_con->smp.state == GAPC_SMP_W4_REM_MST_ID)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        struct gapc_ltk ltk;

        // Copy the EDIV
        ltk.ediv = co_read16p(&(p_pdu->ediv));
        // Copy the Rand Number
        memcpy(&(ltk.randnb.nb[0]), &(p_pdu->nb[0]), GAP_RAND_NB_LEN);
        // Copy the LTK
        memcpy(&(ltk.ltk.key[0]), &(p_con->smp.pair->key.key[0]), GAP_KEY_LEN);
        // Copy key size
        ltk.key_size = gapc_enc_keysize_get(conidx);
        // Send the LTK, the EDIV and the Rand Nb to the HL
        gapc_smp_send_pairing_ind(conidx, GAPC_LTK_EXCH, (void *)&ltk);

        // Check the next step of the TKDP
        gapc_smp_tkdp_rcp_continue(conidx, gapc_get_role(conidx));
    }
    // else ignore the message

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle IDENTITY INFORMATION PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_identity_inf_handler(uint8_t conidx, l2cap_smp_identity_inf_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // Check if the device was waiting for a BD Address
    if (p_con->smp.state == GAPC_SMP_W4_REM_IRK)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        // Store the IRK and wait for the BD Address
        memcpy(&(p_con->smp.pair->key.key[0]), &(p_pdu->irk[0]), GAP_KEY_LEN);

        // Check the next step of the TKDP
        gapc_smp_tkdp_rcp_continue(conidx, gapc_get_role(conidx));
    }
    // else ignore the message

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle IDENTITY ADDRESS INFORMATION PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_id_addr_inf_handler(uint8_t conidx, l2cap_smp_id_addr_inf_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // Check if the device was waiting for a BD Address
    if (p_con->smp.state == GAPC_SMP_W4_REM_BD_ADDR)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        struct gapc_irk irk;

        // Copy the BD Address
        memcpy(&(irk.addr.addr[0]), &(p_pdu->addr), BD_ADDR_LEN);
        // Copy the BD Address Type
        irk.addr.addr_type = p_pdu->addr_type;
        // Copy the IRK
        memcpy(&(irk.irk.key[0]), &(p_con->smp.pair->key.key[0]), GAP_KEY_LEN);

        // Send the IRK and the BD Address to the HL
        gapc_smp_send_pairing_ind(conidx, GAPC_IRK_EXCH, (void *)&irk);

        // Check the next step of the TKDP
        gapc_smp_tkdp_rcp_continue(conidx, gapc_get_role(conidx));
    }
    // else ignore the message

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle SIGNING INFORMATION PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_signing_inf_handler(uint8_t conidx, l2cap_smp_signing_inf_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // Check if the device was waiting for a CSRK
    if (p_con->smp.state == GAPC_SMP_W4_REM_CSRK)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        // Send the CSRK to the HL
        gapc_smp_send_pairing_ind(conidx, GAPC_CSRK_EXCH, (void *)&(p_pdu->csrk[0]));

        // Check the next step of the TKDP
        gapc_smp_tkdp_rcp_continue(conidx, gapc_get_role(conidx));
    }
    // else ignore the message

    return (GAP_ERR_NO_ERROR);
}

/**
 ****************************************************************************************
 * @brief Callback used to handle SECURITY REQUEST PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_security_req_handler(uint8_t conidx, l2cap_smp_security_req_t* p_pdu, co_buf_t* p_buf)
{
    uint8_t status = GAP_ERR_NO_ERROR;
    #if (BLE_CENTRAL)
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    if (   ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_NO_MITM_NO_BOND)
        && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_NO_MITM_BOND)
        && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_MITM_NO_BOND)
        && ((GAPC_SMP_MASK_AUTH_REQ(p_pdu->auth)) != GAP_AUTH_REQ_MITM_BOND))
    {
        status = L2CAP_SMP_ERR_INVALID_PARAM;
    }
    else if (gapc_get_role(conidx) == ROLE_MASTER)
    {
        // Check the repeated attempts status
        if (gapc_smp_check_repeated_attempts(conidx) == GAPC_SMP_REP_ATTEMPTS_NO_ERROR)
        {
            if(((p_pdu->auth & GAP_AUTH_SEC_CON) == 0) && !gapm_is_legacy_pairing_supp())
            {
                uint8_t local_status = GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_AUTH_REQ);
                status = L2CAP_SMP_ERR_AUTH_REQ;

                // Send a Pairing Failed PDU to the slave device
                gapc_smp_send_pairing_ind(conidx, GAPC_PAIRING_FAILED, (void *)&local_status);
            }
            else
            {
                // Check if a pairing procedure is currently in progress
                // The current operation might be a signature
                if (p_con->smp.pair == NULL)
                {
                    // Inform the HL that the slave wants to start a pairing or an encryption procedure
                    struct gapc_security_ind *req_ind = KE_MSG_ALLOC(GAPC_SECURITY_IND, gapc_get_dest_task(conidx),
                                                                     KE_BUILD_ID(TASK_GAPC, conidx),
                                                                     gapc_security_ind);

                    req_ind->auth = (p_pdu->auth & GAP_AUTH_REQ_MASK);
                    ke_msg_send(req_ind);
                }
                else
                {
                    // Ignore the request
                    ASSERT_ERR(gapc_get_operation(conidx, GAPC_OP_SMP) == GAPC_BOND);
                }
            }
        }
        // else ignore the request
    }
    // else ignore the request
    #endif // (BLE_CENTRAL)
    return (status);
}

#if (BLE_SEC_CON)
/**
 ****************************************************************************************
 * @brief Callback used to handle PAIRING PUBLIC KEYS PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 __STATIC uint8_t l2cap_smp_public_key_handler(uint8_t conidx, l2cap_smp_public_key_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // Check if pairing is taking place.
    // Check State..
    // Malloc memory for the Public Keys.


    // If (role == MASTER)
    //   copy Peers Public Key
    //   initiate computation of DHkey
    // else
    //   copy Public Keys
    //   initiate computation of DHkey
    //   Transmit Local Public Keys

    // Next Action is dependent on the Association Model Selected.
    // A /Just Works || Numeric Comparison || PassKey)
    //    Begin Initiate Random Number
    // B/ Wait for OOB Data

    if (p_con->smp.state == GAPC_SMP_SC_W4_REM_PUBLIC_KEY)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        // Stored The Public Key X and Y co-ordinates.
        memcpy(&(p_con->smp.pair->peer_public_key.x[0]), &(p_pdu->x[0]), GAPC_SMP_PUBLIC_KEY_256_COORD_LEN);
        memcpy(&(p_con->smp.pair->peer_public_key.y[0]), &(p_pdu->y[0]), GAPC_SMP_PUBLIC_KEY_256_COORD_LEN);

        #if (BLE_PERIPHERAL)
        if (gapc_get_role(conidx) == ROLE_SLAVE)
        {
            // Read local pubic key
            gapc_smp_send_get_pub_key_cmd(conidx);
            p_con->smp.state = GAPC_SMP_SC_W4_LOC_PUBLIC_KEY;
        }
        else
        #endif // (BLE_PERIPHERAL)
        {
            #if (BLE_CENTRAL)
            gapc_smp_send_gen_dh_key_cmd(conidx, &(p_con->smp.pair->peer_public_key.x[0]),
                                                 &(p_con->smp.pair->peer_public_key.y[0]));


            // Next State is dependent on the Association Model.
            switch(p_con->smp.pair->pair_method)
            {
                case GAPC_SMP_METH_JW:
                case GAPC_SMP_METH_NC:
                {
                    SETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX, true);
                    // In the master we wait until we Rx the slave confirm - Cb, before we generate the local loca_rand.
                    p_con->smp.state = GAPC_SMP_W4_PAIRING_CONFIRM;
                } break;

                case GAPC_SMP_METH_PK:
                {
                    // Send a TK request to the HL - Assume Passkey is generated by Application if needed
                    gapc_smp_send_pairing_req_ind(conidx, GAPC_TK_EXCH);
                    p_con->smp.state = GAPC_SMP_W4_COMP_LOC_CONFIRM;

                } break;

                case GAPC_SMP_METH_OOB :
                {
                    p_con->smp.state = GAPC_SMP_W4_COMP_LOC_CONFIRM;

                    // OOB Data Present
                    if (p_con->smp.pair->pair_req_feat.oob == GAP_OOB_AUTH_DATA_PRESENT)
                    {
                        // Start the generation of a Random number R
                        gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND_R);
                    }
                    else
                    {
                        // Set the local commitment = 0
                        memset(&p_con->smp.pair->local_r[0], 0, 16);
                        memset(&p_con->smp.pair->conf_value, 0, 16);

                        gapc_smp_send_pairing_req_ind(conidx, GAPC_OOB_EXCH);
                    }
                } break;

                default: {/*  Nothing to do */ } break;
            }
            #endif // (BLE_CENTRAL)
        }
    }
    else
    {
        // Received UnExpected PUBLIC Key
        // inform that pairing failed
        gapc_smp_pair_fail_send(conidx, L2CAP_SMP_ERR_UNSPECIFIED_REASON);
        // stop pairing
        gapc_smp_pairing_end(conidx, gapc_get_role(conidx), GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_UNSPECIFIED_REASON), true);
    }

    return (GAP_ERR_NO_ERROR);
}
#endif // (BLE_SEC_CON)

/**
 ****************************************************************************************
 * @brief Callback used to handle PAIRING DHKEY CHECK PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
 #if (BLE_SEC_CON)
 __STATIC uint8_t l2cap_smp_dhkey_check_handler(uint8_t conidx, l2cap_smp_dhkey_check_t* p_pdu, co_buf_t* p_buf)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t role        = gapc_get_role(conidx);

    if((p_con->smp.pair != NULL) && (p_con->smp.state == GAPC_SMP_W4_DHKEY_CHECK))
    {
        // Save the Peers DHkey Check.
        memcpy(p_con->smp.pair->dh_key_check_peer, &(p_pdu->check[0]), DHKEY_CHECK_LEN);

        if (role == MASTER_ROLE)
        {
            p_con->smp.state = GAPC_SMP_W4_COMP_REM_DHKEY_CHECK;
            gapc_smp_initiate_dhkey_verification(conidx);
        }
        else
        {
            p_con->smp.state = GAPC_SMP_W4_COMP_LOC_DHKEY_CHECK;
            if(GETB(p_con->smp.pair->info, GAPC_SMP_LOC_DHKEY_COMP))
            {
                // Begin the next phase of Secure Connection Authentication
                gapc_smp_init_mac_key_calculation(conidx);
            }
        }
    }

    return (GAP_ERR_NO_ERROR);
}
 #endif // (BLE_SEC_CON)
/**
 ****************************************************************************************
 * @brief Callback used to handle PAIRING KEY-PRESS NOTIFICATION PDU
 *
 * @param[in] conidx         Connection Index
 * @param[in] p_pdu          L2CAP PDU information received
 * @param[in] p_buf          Buffer that contains remaining data (not extracted)
 *
 * @return Execution status of the message handler
 ****************************************************************************************
 */
#if (MIN_STACK)
 __STATIC uint8_t l2cap_smp_keypress_ntf_handler(uint8_t conidx, l2cap_smp_keypress_ntf_t* p_pdu, co_buf_t* p_buf)
{
    uint8_t status = GAP_ERR_NO_ERROR;
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    // check value
    if(p_pdu->ntf_type > GAPC_KEY_NTF_ENTRY_COMPLETED)
    {
        status = L2CAP_SMP_ERR_INVALID_PARAM;
    }

    // Check if we are waiting the TK (Pairing procedure on going)
    else if ((p_con->smp.state > GAPC_SMP_STATE_RESERVED) && (p_con->smp.state < GAPC_SMP_W4_ENC_LTK))
    {
        if(GETB(p_con->smp.timer_state, GAPC_SMP_TIMER_TIMEOUT))
        {
            gapc_smp_trans_timer_start(conidx);
        }

        // Send KeyPress Notification to the API
        gapc_smp_key_press_notification_ind(conidx, p_pdu->ntf_type);
    }
    else
    {
        ASSERT_ERR(0);
    }

    return (status);
}
#endif // (MIN_STACK)

/**
 ****************************************************************************************
 * @brief The received SDU buffer must be acquired by upper application module before
 *        function return.
 *        When SDU process is done, the corresponding SDU buffer must be release to
 *        allocate new reception credits onto a L2CAP dynamic channel.
 *
 * @param[in] conidx    Connection Index
 * @param[in] chan_lid  Connected L2CAP channel local index
 * @param[in] status    Reception status
 * @param[in] p_sdu     Buffer that contains SDU data
 ****************************************************************************************
 */
 __STATIC void gapc_smp_sdu_rx_cb(uint8_t conidx, uint8_t chan_lid, uint16_t status, co_buf_t* p_sdu)
{
    // do nothing if a complete SIG header has not been received
    if(co_buf_data_len(p_sdu) >= L2CAP_SMP_HEADER_LEN)
    {
        // extract header information
        uint8_t  opcode = co_buf_data(p_sdu)[0];
        co_buf_head_release(p_sdu, L2CAP_SMP_HEADER_LEN);

        if(   (status == GAP_ERR_NO_ERROR)
           // command can be understood
           && (   (opcode >= L2CAP_SMP_OPCODE_MAX) ||  (l2cap_smp_handler[opcode].pack_format == NULL)
               // check length received is acceptable
               || (co_buf_data_len(p_sdu) < l2cap_smp_handler[opcode].length))
               )
        {
            status = L2CAP_ERR_INVALID_PDU;
        }

        // No error detected during message reception
        if(status == GAP_ERR_NO_ERROR)
        {
            uint16_t pdu_len = sizeof(l2cap_smp_pdu_t);
            l2cap_smp_pdu_t pdu;

            pdu.code   = opcode;

            // Perform PDU unpacking
            if(co_util_unpack(((uint8_t*) &(pdu)) + 1, co_buf_data(p_sdu), &pdu_len, l2cap_smp_handler[opcode].length,
                              l2cap_smp_handler[opcode].pack_format) == CO_UTIL_PACK_OK)
            {
                co_buf_head_release(p_sdu, l2cap_smp_handler[opcode].length);

                // call message handler
                status = l2cap_smp_handler[opcode].handler(conidx, &pdu, p_sdu);

                // If an error is detected
                if (status != GAP_ERR_NO_ERROR)
                {
                    // Send PDU fail to peer (status is L2CAP_SMP_ERR_INVALID_PARAM)
                    gapc_smp_pair_fail_send(conidx, status);

                    /*
                     * Check if upper layers need to be informed about the error:
                     *      => No error sent if code is PAIRING_REQUEST or SECURITY_REQUEST
                     */
                    if ((pdu.code != L2CAP_SMP_PAIRING_REQ_OPCODE) && (pdu.code != L2CAP_SMP_SECURITY_REQ_OPCODE))
                    {
                        // Inform HL about the pairing failed - PDU are received only during Pairing
                        gapc_smp_pairing_end(conidx, gapc_get_role(conidx), GAPC_SMP_ERR_TO_HL_ERR(LOC, status), true);
                    }
                }
            }
        }
    }

    // Ignore malformated messages
}

/**
 ****************************************************************************************
 * @brief Function called when SDU has been transmitted or if an error occurs
 *
 * @param[in] conidx    Connection Index
 * @param[in] dummy     Dummy parameter provided by upper layer for command execution
 * @param[in] chan_lid  L2CAP channel local index
 * @param[in] status    Status of the operation (@see enum hl_err)
 * @param[in] p_sdu     Pointer to SDU transmitted
 ****************************************************************************************
 */
 __STATIC void gapc_smp_sdu_sent_cb(uint8_t conidx, uint16_t dummy, uint8_t chan_lid, uint16_t status, co_buf_t* p_sdu)
{
    #if (BLE_PERIPHERAL)
    if (gapc_get_operation(conidx, GAPC_OP_SMP) == GAPC_SECURITY_REQ)
    {
        // Security request performed
        gapc_send_complete_evt(conidx, GAPC_OP_SMP, GAP_ERR_NO_ERROR);
    }
    else if (gapc_get_operation(conidx, GAPC_OP_LINK_INFO) == GAPC_KEY_PRESS_NOTIFICATION)
    {
        // Keypress notification
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, GAP_ERR_NO_ERROR);
    }
    #endif //(BLE_PERIPHERAL)
}


/**
 ****************************************************************************************
 * @brief Send a SMP PDU to the peer device
 *
 * @param[in] conidx        Connection Index
 * @param[in] p_pdu         PDU to transmit
 ****************************************************************************************
 */
 __STATIC void gapc_smp_pdu_send(uint8_t conidx, l2cap_smp_pdu_t *p_pdu)
{
    uint8_t status = GAP_ERR_COMMAND_DISALLOWED;
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    ASSERT_ERR(p_con != NULL);

    // stop any on-going transaction timer
    gapc_smp_trans_timer_stop(conidx);

    // check if PDU transmission is supported
    if((p_pdu->code < L2CAP_SMP_OPCODE_MAX) && (l2cap_smp_handler[p_pdu->code].length != 0))
    {
        co_buf_t* p_sdu = NULL;
        uint16_t  sdu_len = l2cap_smp_handler[p_pdu->code].length;

        // allocated buffer - ensure that SIG header and reject optional parameters can be added
        if(co_buf_alloc(&p_sdu, L2CAP_BUFFER_HEADER_LEN + L2CAP_SMP_HEADER_LEN, sdu_len,
                        L2CAP_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
        {
            // Perform PDU packing
            if(co_util_pack(co_buf_data(p_sdu), ((uint8_t*) &(p_pdu->code) + 1), &(sdu_len), sizeof(l2cap_smp_pdu_t),
                            l2cap_smp_handler[p_pdu->code].pack_format) == CO_UTIL_PACK_OK)
            {
                // Push SMP OPCODE
                co_buf_head_reserve(p_sdu, 1);
                co_buf_data(p_sdu)[0] = p_pdu->code;

                // Send SMP PDU packet
                status = l2cap_chan_sdu_send(conidx, 0, p_con->smp.chan_lid, 0, p_sdu);
            }
            else
            {
                status = GAP_ERR_PROTOCOL_PROBLEM;
            }

            // release buffer
            co_buf_release(p_sdu);
        }
        else
        {
            status = GAP_ERR_INSUFF_RESOURCES;
        }
    }

    if(status !=  GAP_ERR_NO_ERROR)
    {
        // Inform the HL that an error has occurred.
        gapc_smp_pairing_end(conidx, gapc_get_role(conidx), GAP_ERR_INSUFF_RESOURCES, false);
    }
    else
    {
        // Start the Timeout Timer (SEC_REQ and PAIRING_FAILED don't need an answer)
        if (   (p_pdu->code != L2CAP_SMP_SECURITY_REQ_OPCODE) && (p_pdu->code != L2CAP_SMP_PAIRING_FAILED_OPCODE)
            && (p_pdu->code != L2CAP_SMP_KEYPRESS_NTF_OPCODE))
        {
            gapc_smp_trans_timer_start(conidx);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Stop the SMP Transaction timer timer
 *
 * @param[in] conidx        Connection Index
 ****************************************************************************************
 */
 __STATIC void gapc_smp_trans_timer_stop(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_sdt_stop(&(p_con->smp.trans_timer));
    SETB(p_con->smp.timer_state, GAPC_SMP_TIMER_TIMEOUT, false);
}

/**
 ****************************************************************************************
 * @brief Start the SMP Transaction timer timer
 *
 * @param[in] conidx        Connection Index
 ****************************************************************************************
 */
 __STATIC void gapc_smp_trans_timer_start(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_sdt_timer_set(&(p_con->smp.trans_timer), GAP_SMP_TRANS_TIMEOUT_MS);
    SETB(p_con->smp.timer_state, GAPC_SMP_TIMER_TIMEOUT, true);
}

/**
 ****************************************************************************************
 * @brief Start the timer used to detect a Repeated Attempts attack
 *
 * @param[in] conidx        Connection Index
 ****************************************************************************************
 */
 __STATIC void gapc_smp_rep_attempt_timer_start(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    // Start the timer
    gapc_sdt_timer_set(&(p_con->smp.rep_attempt_timer), p_con->smp.rep_att_timer_val);

    // Set the status in the environment
    SETB(p_con->smp.timer_state, GAPC_SMP_TIMER_REP_ATT, true);
}



/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handles SMP Transaction or Repeatead attempt timeout expiration
 *
 * @param[in] conidx        Connection Index
 ****************************************************************************************
 */
 void gapc_smp_timeout_handler(gapc_sdt_t* p_hdl, uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    // Transaction timer
    if(p_hdl == &(p_con->smp.trans_timer))
    {
        // Disable the timer state in the environment
        SETB(p_con->smp.timer_state,  GAPC_SMP_TIMER_TIMEOUT, false);
        // No more SM procedure may occur
        SETB(p_con->smp.timer_state, GAPC_SMP_TIMER_TIMEOUT_BLOCKED, true);

        // Inform the HL that an error has occurred.
        gapc_smp_pairing_end(conidx, gapc_get_role(conidx), GAP_ERR_TIMEOUT, false);
    }
    // Repeated attempt timer
    else
    {
        ASSERT_ERR(GETB(p_con->smp.timer_state, GAPC_SMP_TIMER_REP_ATT));

        // Reset the timer value
        p_con->smp.rep_att_timer_val = GAPC_SMP_REP_ATTEMPTS_TIMER_DEF_VAL_MS;
        // Update the timer flag
        SETB(p_con->smp.timer_state, GAPC_SMP_TIMER_REP_ATT, false);
    }
}


/**
 ****************************************************************************************
 * @brief Send a request to the controller to start the encryption procedure.
 *
 * @param[in] conidx      Connection Index
 * @param[in] operand_1   First operand
 * @param[in] operand_2   Second operand
 ****************************************************************************************
 */
 __STATIC void gapc_smp_send_start_enc_cmd(uint8_t conidx, uint8_t key_type, const uint8_t *key, const uint8_t *randnb,
                                          uint16_t ediv)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    struct hci_le_en_enc_cmd *cmd = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_EN_ENC_CMD_OPCODE, hci_le_en_enc_cmd);

    cmd->conhdl = gapc_get_conhdl(conidx);

    if (key_type == GAPC_SMP_USE_STK)
    {
        // Set EDIV value to 0
        cmd->enc_div = 0;
        // Set Random Number value to 0
        memset(&cmd->nb.nb[0], 0x00, GAP_RAND_NB_LEN);
    }
    else if (key_type == GAPC_SMP_USE_LTK) // GAPC_SMP_USE_LTK
    {
        if (GETB(p_con->fields, GAPC_SC_EN))
        {
            // Set EDIV value to 0
            cmd->enc_div = 0;
            // Set Random Number value to 0
            memset(&cmd->nb.nb[0], 0x00, GAP_RAND_NB_LEN);
        }
		#if (BLE_SEC_CON)
        else
        {
            // Set EDIV value
            cmd->enc_div = ediv;
            // Set Random Number
            memcpy(&cmd->nb.nb[0], randnb, GAP_RAND_NB_LEN);
            p_con->smp.state = GAPC_SMP_W4_ENC_LTK;
        }
		#endif // (BLE_SEC_CON)
    }

    // Copy the key
    memcpy(&cmd->ltk.ltk[0], key, GAP_KEY_LEN);

    hci_send_2_controller(cmd);

    // Set state to encrypting
    gapc_update_state(conidx, GAPC_ENCRYPT_BUSY, true);
}

#if (BLE_PERIPHERAL)
/**
 ****************************************************************************************
 * @brief Send the LTK provided by the HL to the controller.
 *
 * @param[in] conidx      Connection Index
 * @param[in] found       Indicate if the requested LTK has been found by the application
 * @param[in] key         Found LTK, used only if found is set to true
 ****************************************************************************************
 */
 __STATIC void gapc_smp_send_ltk_req_rsp(uint8_t conidx, bool found, const uint8_t *key)
{
    if (found)
    {
        // Reply that the encryption key has been found
        struct hci_le_ltk_req_reply_cmd *cmd = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_LTK_REQ_REPLY_CMD_OPCODE,
                                                            hci_le_ltk_req_reply_cmd);

        cmd->conhdl = gapc_get_conhdl(conidx);

        // Copy the found key
        memcpy(&cmd->ltk.ltk[0], key, GAP_KEY_LEN);

        hci_send_2_controller(cmd);

        // Set state to encrypting
        gapc_update_state(conidx, GAPC_ENCRYPT_BUSY, true);
    }
    else
    {
        // Reply that the encryption key has not been found
        struct hci_basic_conhdl_cmd *neg_cmd = KE_MSG_ALLOC(HCI_COMMAND, conidx, HCI_LE_LTK_REQ_NEG_REPLY_CMD_OPCODE,
                                                            hci_basic_conhdl_cmd);

        neg_cmd->conhdl = gapc_get_conhdl(conidx);

        hci_send_2_controller(neg_cmd);
    }
}
#endif // (BLE_PERIPHERAL)

/**
 ****************************************************************************************
 * @brief Send a GAPC_SMP_PAIRING_REQ_IND message to the HL
 *
 * @param[in] conidx      Connection Index
 * @param[in] req_type    Kind of request
 ****************************************************************************************
 */
 __STATIC void gapc_smp_send_pairing_req_ind(uint8_t conidx, uint8_t req_type)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;

    ASSERT_ERR(p_pair != NULL);

    struct gapc_bond_req_ind *req_ind = KE_MSG_ALLOC(GAPC_BOND_REQ_IND, gapc_get_dest_task(conidx),
                                                     KE_BUILD_ID(TASK_GAPC, conidx), gapc_bond_req_ind);

    req_ind->request = req_type;

    switch (req_type)
    {
        case (GAPC_PAIRING_REQ):
        {
            req_ind->data.auth_req = (p_pair->pair_req_feat.auth) & GAP_AUTH_REQ_MASK;

            // Update the internal state
            p_con->smp.state = GAPC_SMP_W4_PAIRING_FEAT;
        } break;

        case (GAPC_LTK_EXCH):
        {
            // Provide the key size
            req_ind->data.key_size = gapc_enc_keysize_get(conidx);
        } break;

        case (GAPC_CSRK_EXCH):
        {
            // Update the internal state
            p_con->smp.state = GAPC_SMP_W4_APP_CSRK;
        } break;

        case (GAPC_NC_EXCH) :
           {
            if (p_pair->pair_method == GAPC_SMP_METH_NC)
            {
                req_ind->data.nc_data.value[0] = (p_pair->passkey & 0xFF);
                req_ind->data.nc_data.value[1] = (p_pair->passkey & 0xFF00)>>8;
                req_ind->data.nc_data.value[2] = (p_pair->passkey & 0xFF0000)>>16;
                req_ind->data.nc_data.value[3] = 0;
            }
        }
        break;

        case (GAPC_TK_EXCH):
        {
            ASSERT_ERR(p_pair != NULL);

            // Both have OOB -> The length of the TK shall be 16 bytes
            if ((p_pair->pair_req_feat.oob == GAP_OOB_AUTH_DATA_PRESENT) &&
                (p_pair->pair_rsp_feat.oob == GAP_OOB_AUTH_DATA_PRESENT))
            {

                req_ind->data.tk_type = GAP_TK_OOB;
            }
            else
            {
                /*
                 * If we are here, the method is Passkey Entry
                 * Specification Vol 3, Part H, 2.3.5.1: Selecting STK Generation Method
                 */
                if (gapc_get_role(conidx) == ROLE_MASTER)
                {
                    if (((p_pair->pair_rsp_feat.iocap == GAP_IO_CAP_KB_ONLY) ||
                         (p_pair->pair_rsp_feat.iocap == GAP_IO_CAP_KB_DISPLAY)) &&
                         (p_pair->pair_req_feat.iocap != GAP_IO_CAP_KB_ONLY))
                    {
                        // The application shall display the PIN Code
                        req_ind->data.tk_type = GAP_TK_DISPLAY;
                    }
                    else
                    {
                        // The use shall enter the key using the keyboard
                        req_ind->data.tk_type = GAP_TK_KEY_ENTRY;
                    }
                }
                else    // role == ROLE_SLAVE
                {
                    if ((p_pair->pair_rsp_feat.iocap == GAP_IO_CAP_DISPLAY_ONLY)   ||
                        (p_pair->pair_rsp_feat.iocap == GAP_IO_CAP_DISPLAY_YES_NO) ||
                       ((p_pair->pair_rsp_feat.iocap == GAP_IO_CAP_KB_DISPLAY) &&
                        (p_pair->pair_req_feat.iocap == GAP_IO_CAP_KB_ONLY) ))
                    {
                        // The application shall display the PIN Code
                        req_ind->data.tk_type = GAP_TK_DISPLAY;
                    }
                    else
                    {
                        // The use shall enter the key using the keyboard
                        req_ind->data.tk_type = GAP_TK_KEY_ENTRY;
                    }
                }
            }
        } break;

        case (GAPC_IRK_EXCH):
        {
            // Do nothing
        } break;
        case (GAPC_OOB_EXCH):
        {
            memcpy(req_ind->data.oob_data.conf,&p_pair->conf_value[0],16);
            memcpy(req_ind->data.oob_data.rand,&p_pair->local_r[0],16);
        }
        break;
        default:
        {
            ASSERT_ERR(0);
        } break;
    }

    ke_msg_send(req_ind);
}

/**
 ****************************************************************************************
 * @brief Send a GAPC_SMP_PAIRING_IND message to the HL
 *
 * @param[in] conidx      Connection Index
 * @param[in] ind_type    Kind of indication
 * @param[in] value       Value to indicate (keys, ...)
 ****************************************************************************************
 */
 __STATIC void gapc_smp_send_pairing_ind(uint8_t conidx, uint8_t ind_type, void *value)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    struct gapc_bond_ind *ind = KE_MSG_ALLOC(GAPC_BOND_IND,
            gapc_get_dest_task(conidx), KE_BUILD_ID(TASK_GAPC, conidx), gapc_bond_ind);

    ind->info = ind_type;

    switch (ind_type)
    {
        case (GAPC_PAIRING_FAILED):
        {
            ind->data.reason = *(uint8_t *)value;
            // clear secure connection enable bit
            SETB(p_con->fields, GAPC_SC_EN, false);
        } break;

        case (GAPC_PAIRING_SUCCEED):
        {
            gapc_smp_pair_info_t *p_pair = p_con->smp.pair;
            ASSERT_ERR(p_pair != NULL);
            ind->data.pairing.level       = p_pair->pairing_lvl;
            ind->data.pairing.ltk_present = GETB(p_pair->info, GAPC_SMP_LTK_EXCH);
            // update link security level
            gapc_sec_lvl_set(conidx, true, p_pair->pairing_lvl, GETB(p_pair->info, GAPC_SMP_LTK_EXCH));
            // clear secure connection enable bit
            SETB(p_con->fields, GAPC_SC_EN, false);
        } break;

        case (GAPC_LTK_EXCH):
        {
            memcpy(&ind->data.ltk, value, sizeof(struct gapc_ltk));
        } break;

        case (GAPC_IRK_EXCH):
        {
            memcpy(&ind->data.irk, value, sizeof(struct gapc_irk));
        } break;

        case (GAPC_CSRK_EXCH):
        {
            memcpy(&ind->data.csrk.key[0], value, GAP_KEY_LEN);
            // update connection environment variables
            memcpy(&(p_con->bond.csrk[GAPC_SMP_INFO_PEER]), value, GAP_KEY_LEN);
            // reset sign counter
            p_con->bond.sign_counter[GAPC_SMP_INFO_PEER] = 0;
        } break;

        default:
        {
            ASSERT_ERR(0);
        } break;
    }

    ke_msg_send(ind);
}

#if (BLE_CENTRAL)
/**
 ****************************************************************************************
 * @brief Check if the provided pairing features are within the specified range.
 *
 * @param[in] pair_feat   Pairing Features values to check
 *
 * @param[out] true if features are valid, else false
 ****************************************************************************************
 */
 __STATIC bool gapc_smp_check_pairing_feat(struct gapc_pairing *pair_feat)
{
    // Returned status
    bool status = true;

    // Check IO Capabilities value
    if (pair_feat->iocap > GAP_IO_CAP_KB_DISPLAY)
    {
        status = false;
    }
    // Check Out Of Band status
    else if (((pair_feat->oob) != GAP_OOB_AUTH_DATA_NOT_PRESENT) &&
             ((pair_feat->oob) != GAP_OOB_AUTH_DATA_PRESENT) )
    {
        status = false;
    }
    // Check Key Distribution
    else if ((pair_feat->ikey_dist > GAP_KDIST_LAST) ||
             (pair_feat->rkey_dist > GAP_KDIST_LAST))
    {
        status = false;
    }

    return (status);
}
#endif // (BLE_CENTRAL)

/**
 ****************************************************************************************
 * @brief Check if an attack by repeated attempts has been triggered by the peer device
 *
 * @param[in] conidx   Connection Index
 ****************************************************************************************
 */
 __STATIC uint8_t gapc_smp_check_repeated_attempts(uint8_t conidx)
{
    // Returned status
    uint8_t status = GAPC_SMP_REP_ATTEMPTS_NO_ERROR;
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    if (GETB(p_con->smp.timer_state, GAPC_SMP_TIMER_REP_ATT))
    {
        // Check if an attack has already been detected
        if (p_con->smp.rep_att_timer_val != GAPC_SMP_REP_ATTEMPTS_TIMER_MAX_VAL_MS)
        {
            // The timer value shall be increased exponentially if a repeated attempt occurs
            p_con->smp.rep_att_timer_val *= GAPC_SMP_REP_ATTEMPTS_TIMER_MULT;

            // Check if the timer value is upper than the max limit
            if (p_con->smp.rep_att_timer_val >= GAPC_SMP_REP_ATTEMPTS_TIMER_MAX_VAL_MS)
            {
                p_con->smp.rep_att_timer_val = GAPC_SMP_REP_ATTEMPTS_TIMER_MAX_VAL_MS;

                // Inform application about repeated attempt problem
                struct gapc_bond_ind* bond_ind = KE_MSG_ALLOC(GAPC_BOND_IND, gapc_get_dest_task(conidx),
                                                    KE_BUILD_ID(TASK_GAPC, conidx), gapc_bond_ind);
                bond_ind->info = GAPC_REPEATED_ATTEMPT;
                ke_msg_send(bond_ind);
            }

            status = GAPC_SMP_REP_ATTEMPT;
        }
        else
        {
            // New attack attempt, the pairing request PDU will be dropped
            status = GAPC_SMP_REP_ATTEMPTS_ATTACK;
        }

        // Restart the timer
        gapc_smp_rep_attempt_timer_start(conidx);
    }
    // else status is GAP_ERR_NO_ERROR

    return (status);
}
/**
 ****************************************************************************************
 * @brief Compute and check the encryption key size to use during the connection.
 *
 * @param[in] conidx   Connection Index
 *
 * @param[out] true if the resultant EKS is within the specified range [7-16 bytes], else false
 ****************************************************************************************
 */
 __STATIC bool gapc_smp_check_max_key_size(uint8_t conidx)
{
    // Returned status
    bool status = false;
    // Negociated key size (min value between both sent key sizes)
    uint8_t size;
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;

    ASSERT_ERR(p_pair != NULL);

    // The lower size shall be kept as key size.
    if (p_pair->pair_req_feat.key_size < p_pair->pair_rsp_feat.key_size)
    {
        size = p_pair->pair_req_feat.key_size;
    }
    else
    {
        size = p_pair->pair_rsp_feat.key_size;
    }

    // If the key size is below the negociated size, reject it
    if ((size >= GAPC_SMP_MIN_ENC_SIZE_LEN) && (size <= GAPC_SMP_MAX_ENC_SIZE_LEN))
    {
        status = true;
        p_con->smp.key_size = size;
    }

    return (status);
}


/**
 ****************************************************************************************
 * @brief Check if the keys distribution scheme is compliant with the required security
 *        level
 *
 * @param[in] conidx      Connection Index
 * @param[in] sec_level   Security level required by the device.
 ****************************************************************************************
 */
 __STATIC bool gapc_smp_check_key_distrib(uint8_t conidx, uint8_t sec_level)
{
    // Returned status
    bool status = true;
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;

    // Keys distributed by the initiator
    uint8_t i_keys    = p_pair->pair_req_feat.ikey_dist & p_pair->pair_rsp_feat.ikey_dist;
    // Keys distributed by the responder
    uint8_t r_keys    = p_pair->pair_req_feat.rkey_dist & p_pair->pair_rsp_feat.rkey_dist;

    // If both device are bondable check that at least one key is distributed
    if (   ((p_pair->pair_req_feat.auth & GAP_AUTH_BOND) == GAP_AUTH_BOND)
        && ((p_pair->pair_rsp_feat.auth & GAP_AUTH_BOND) == GAP_AUTH_BOND))
    {
        if (!GETB(p_con->fields, GAPC_SC_EN) && ((i_keys == GAP_KDIST_NONE) && (r_keys == GAP_KDIST_NONE)))
        {
            status = false;
        }
    }
#if (BLE_SEC_CON)
    if (GETB(p_con->fields, GAPC_SC_EN))
    {
        //GAP_SEC1_SEC_CON_PAIR_ENC
        SETB(p_pair->info, GAPC_SMP_LTK_EXCH, true);
    }
    else
#endif // (BLE_SEC_CON)
    {
        // check if an LTK has been echanged
        if (!(   ((i_keys & GAP_KDIST_ENCKEY) == GAP_KDIST_ENCKEY)
              || ((r_keys & GAP_KDIST_ENCKEY) == GAP_KDIST_ENCKEY)))
        {
            SETB(p_pair->info, GAPC_SMP_LTK_EXCH, false);
        }
        else
        {
            SETB(p_pair->info, GAPC_SMP_LTK_EXCH, true);
        }
    }

    // If a security mode 1 is required, check if a LTK is distributed
    if ((sec_level == GAP_SEC1_NOAUTH_PAIR_ENC) || (sec_level == GAP_SEC1_AUTH_PAIR_ENC))
    {
        if (!GETB(p_pair->info, GAPC_SMP_LTK_EXCH))
        {
            status = false;
        }
    }

    // If a security mode 2 is required, check if a CSRK is distributed
    if ((sec_level == GAP_SEC2_NOAUTH_DATA_SGN) || (sec_level == GAP_SEC2_AUTH_DATA_SGN))
    {
        if (!(   ((i_keys & GAP_KDIST_SIGNKEY) == GAP_KDIST_SIGNKEY)
              || ((r_keys & GAP_KDIST_SIGNKEY) == GAP_KDIST_SIGNKEY)))
        {
            status = false;
        }
    }

    return (status);
}



/**
 ****************************************************************************************
 * @brief Start to send the keys defined during the pairing features exchange procedure.
 *
 * @param[in] conidx        Connection Index
 * @param[in] role          Current role of the device
 ****************************************************************************************
 */
 __STATIC void gapc_smp_tkdp_send_start(uint8_t conidx, uint8_t role)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;

    // Use generic variable for the master or slave key distribution
    ASSERT_ERR(p_pair != NULL);

    if (role == ROLE_MASTER)
    {
        p_pair->keys_dist = p_pair->pair_req_feat.ikey_dist & p_pair->pair_rsp_feat.ikey_dist;
    }
    else
    {
        p_pair->keys_dist = p_pair->pair_req_feat.rkey_dist & p_pair->pair_rsp_feat.rkey_dist;
    }

    // default key exchange state
    p_con->smp.state = GAPC_SMP_W4_APP;

    // execute sending state of key exchange
    gapc_smp_tkdp_send_continue(conidx, role);
}

/**
 ****************************************************************************************
 * @brief Define the next step of TKDP procedure (sending side).
 *
 * @param[in] conidx        Connection Index
 * @param[in] role          Current role of the device
 ****************************************************************************************
 */
 __STATIC void gapc_smp_tkdp_send_continue(uint8_t conidx, uint8_t role)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;

    // Use generic variable for the master or slave key distribution
    ASSERT_ERR(p_pair != NULL);

    switch (p_con->smp.state)
    {
        // answer from application received
        case GAPC_SMP_W4_APP_LTK:
        case GAPC_SMP_W4_APP_IRK:
        case GAPC_SMP_W4_APP_CSRK:
        {
            // return into default state to continue key exchange
            p_con->smp.state = GAPC_SMP_W4_APP;
        } break;

        // nothing more expected, so continue key exchange procedure
        case GAPC_SMP_W4_APP:
        {
            // nothing to do
        } break;

        default:
        {
            ASSERT_INFO(0, p_con->smp.state, p_pair->keys_dist);
        } break;
    }

    // default state check if key are expected
    while(p_con->smp.state == GAPC_SMP_W4_APP)
    {
        // LTK expected
        if ((p_pair->keys_dist & GAP_KDIST_ENCKEY) == GAP_KDIST_ENCKEY)
        {
            p_pair->keys_dist &= ~GAP_KDIST_ENCKEY;

            if(!GETB(p_con->fields, GAPC_SC_EN))
            {
                // LTK need to be retrieved from the HL
                gapc_smp_send_pairing_req_ind(conidx, GAPC_LTK_EXCH);

                // Update the internal state
                p_con->smp.state = GAPC_SMP_W4_APP_LTK;
            }
        }
        // IRK Expected
        else if ((p_pair->keys_dist & GAP_KDIST_IDKEY) == GAP_KDIST_IDKEY)
        {
            p_pair->keys_dist &= ~GAP_KDIST_IDKEY;

            // Check if Controller Privacy is being used
            if(gapm_priv_cfg_get() & GAPM_PRIV_CFG_PRIV_EN_BIT)
            {
                // Ask for the IRK
                gapc_smp_send_pairing_req_ind(conidx, GAPC_IRK_EXCH);
                p_con->smp.state = GAPC_SMP_W4_APP_IRK;
            }
            else
            {
                // Send the IRK to the peer device
                gapc_smp_id_info_send(conidx, gapm_get_irk()->key);
                // Send the BD Address to the peer device
                gapc_smp_id_addr_info_send(conidx);
            }
        }
        // CSRK Expected
        else if ((p_pair->keys_dist & GAP_KDIST_SIGNKEY) == GAP_KDIST_SIGNKEY)
        {
            p_pair->keys_dist &= ~GAP_KDIST_SIGNKEY;

            p_con->smp.state = GAPC_SMP_W4_APP_CSRK;
            // Ask for the CSRK
            gapc_smp_send_pairing_req_ind(conidx, GAPC_CSRK_EXCH);
        }
        // All keys have been exchanged
        else
        {
            if (role == ROLE_MASTER)
            {
                // Pairing is over
                gapc_smp_pairing_end(conidx, role, GAP_ERR_NO_ERROR, false);
            }
            else // role == ROLE_SLAVE
            {
                // Slave will now receive keys (if expected)
                gapc_smp_tkdp_rcp_start(conidx, role);
            }
            break;
        }
    }
}

/**
 ****************************************************************************************
 * @brief Put the task in a state allowing to receive the keys defined during the pairing
 *        features exchange procedure.
 *
 * @param[in] conidx        Connection Index
 * @param[in] role          Current role of the device
 ****************************************************************************************
 */
 __STATIC void gapc_smp_tkdp_rcp_start(uint8_t conidx, uint8_t role)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;

    // Use generic variable for the master or slave key distribution
    ASSERT_ERR(p_pair != NULL);

    if (role == ROLE_MASTER)
    {
        p_pair->keys_dist = p_pair->pair_req_feat.rkey_dist & p_pair->pair_rsp_feat.rkey_dist;
    }
    else
    {
        p_pair->keys_dist = p_pair->pair_req_feat.ikey_dist & p_pair->pair_rsp_feat.ikey_dist;
    }

    p_con->smp.state = GAPC_SMP_W4_REM;

    // start reception execution
    gapc_smp_tkdp_rcp_continue(conidx, role);
}

/**
 ****************************************************************************************
 * @brief Define the next step of TKDP procedure (reception side).
 *
 * @param[in] conidx        Connection Index
 * @param[in] role          Current role of the device
 ****************************************************************************************
 */
 __STATIC void gapc_smp_tkdp_rcp_continue(uint8_t conidx, uint8_t role)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;
    ASSERT_ERR(p_pair != NULL);

    switch (p_con->smp.state)
    {
        // LTK shall always be followed by the EDIV and the Rand values
        case GAPC_SMP_W4_REM_LTK:
        {
            // Wait for the Master ID PDU
            p_con->smp.state = GAPC_SMP_W4_REM_MST_ID;
        } break;

        // IRK shall always be followed by the BD Address
        case GAPC_SMP_W4_REM_IRK:
        {
            // Wait for the peer device BD Address
            p_con->smp.state = GAPC_SMP_W4_REM_BD_ADDR;
        } break;

        case GAPC_SMP_W4_REM_MST_ID:
        case GAPC_SMP_W4_REM_BD_ADDR:
        case GAPC_SMP_W4_REM_CSRK:
        {
            // return into default state to continue key exchange
            p_con->smp.state = GAPC_SMP_W4_REM;
        } break;

        // nothing more expected, so continue key exchange procedure
        case GAPC_SMP_W4_REM:
        {
           // nothing to do
        } break;

        default:
        {
            ASSERT_INFO(0, p_con->smp.state, p_pair->keys_dist);
        } break;
    }

    // default state check if key are expected
    if(p_con->smp.state == GAPC_SMP_W4_REM)
    {
		#if (BLE_SEC_CON)
        // LTK not expected for secure connection
        if(GETB(p_con->fields, GAPC_SC_EN))
        {
            p_pair->keys_dist &= ~GAP_KDIST_ENCKEY;
        }
		#endif // (BLE_SEC_CON)

        // LTK expected
        if ((p_pair->keys_dist & GAP_KDIST_ENCKEY) == GAP_KDIST_ENCKEY)
        {
            p_con->smp.state = GAPC_SMP_W4_REM_LTK;
            p_pair->keys_dist &= ~GAP_KDIST_ENCKEY;
        }
        // IRK Expected
        else if ((p_pair->keys_dist & GAP_KDIST_IDKEY) == GAP_KDIST_IDKEY)
        {
            p_con->smp.state = GAPC_SMP_W4_REM_IRK;
            p_pair->keys_dist &= ~GAP_KDIST_IDKEY;
        }
        // CSRK Expected
        else if ((p_pair->keys_dist & GAP_KDIST_SIGNKEY) == GAP_KDIST_SIGNKEY)
        {
            p_con->smp.state = GAPC_SMP_W4_REM_CSRK;
            p_pair->keys_dist &= ~GAP_KDIST_SIGNKEY;
        }
        // All keys have been exchanged
        else
        {
            if (role == ROLE_MASTER)
            {
                // Slave device has sent all his keys, send his own keys
                gapc_smp_tkdp_send_start(conidx, ROLE_MASTER);
            }
            else    // role = ROLE_SLAVE
            {
                // All keys have been exchanged, pairing is over
                gapc_smp_pairing_end(conidx, role, GAP_ERR_NO_ERROR, false);
            }
        }
    }
}


/**
 ****************************************************************************************
 * @brief Determine the method which will be used to generate the STK during a pairing
 *        procedure
 *
 * @param[in] conidx        Connection Index
 ****************************************************************************************
 */
 __STATIC void gapc_smp_get_key_sec_prop(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;
    ASSERT_ERR(p_pair != NULL);

    if (!GETB(p_con->fields, GAPC_SC_EN))
    {
        // Check if the TK will be OOB data
        if ((p_pair->pair_req_feat.oob == GAP_OOB_AUTH_DATA_PRESENT) &&
                (p_pair->pair_rsp_feat.oob == GAP_OOB_AUTH_DATA_PRESENT))
        {
            // Will have to get the TK from host
            p_pair->pair_method  = GAPC_SMP_METH_OOB;
        }
        // Both have no MITM set in authentication requirements
        else if (((p_pair->pair_req_feat.auth & GAP_AUTH_MITM) == 0x00) &&
                ((p_pair->pair_rsp_feat.auth & GAP_AUTH_MITM) == 0x00))
        {
            // Will have to use TK = 0, no need to ask Host
            p_pair->pair_method  = GAPC_SMP_METH_JW;
        }
        // In function of IOs, the PASSKEY ENTRY or JW methods will be used
        else
        {
            p_pair->pair_method = gapc_smp_pair_method[p_pair->pair_rsp_feat.iocap][p_pair->pair_req_feat.iocap];
        }

        // Security properties of the STK and all distributed keys
        switch (p_pair->pair_method)
        {
            case (GAPC_SMP_METH_OOB):
            case (GAPC_SMP_METH_PK):
            {
                // All distributed keys will have these properties
                p_pair->pairing_lvl = GAP_PAIRING_AUTH;
            } break;

            case (GAPC_SMP_METH_JW):
            {
                // All distributed keys will have these properties
                p_pair->pairing_lvl = GAP_PAIRING_UNAUTH;
            } break;

            default:
            {
                ASSERT_ERR(0);
            } break;
        }
    }
	#if (BLE_SEC_CON)
    else // Secure Connections
    {
        if (   (p_pair->pair_req_feat.oob == GAP_OOB_AUTH_DATA_PRESENT)
            || (p_pair->pair_rsp_feat.oob == GAP_OOB_AUTH_DATA_PRESENT))
        {
            // Will have to get the TK from host
            p_pair->pair_method  = GAPC_SMP_METH_OOB;
        }
        // Both have no MITM set in authentication requirements
        else if (((p_pair->pair_req_feat.auth & GAP_AUTH_MITM) == 0x00) &&
                ((p_pair->pair_rsp_feat.auth & GAP_AUTH_MITM) == 0x00))
        {
            // Will have to use TK = 0, no need to ask Host
            p_pair->pair_method  = GAPC_SMP_METH_JW;
        }
        else
        {
            p_pair->pair_method = gapc_smp_pair_method[p_pair->pair_rsp_feat.iocap][p_pair->pair_req_feat.iocap];

            if (   (   (p_pair->pair_rsp_feat.iocap == GAP_IO_CAP_DISPLAY_YES_NO)
                    || (p_pair->pair_rsp_feat.iocap == GAP_IO_CAP_KB_DISPLAY))
                && (   (p_pair->pair_req_feat.iocap == GAP_IO_CAP_DISPLAY_YES_NO)
                    || (p_pair->pair_req_feat.iocap == GAP_IO_CAP_KB_DISPLAY)))
            {
                p_pair->pair_method = GAPC_SMP_METH_NC;
            }
        }
        // Security properties of the STK and all distributed keys
        switch (p_pair->pair_method)
        {
            case (GAPC_SMP_METH_OOB):
            case (GAPC_SMP_METH_PK):
            case (GAPC_SMP_METH_NC):
            {
                // All distributed keys will have these properties
                p_pair->pairing_lvl = GAP_PAIRING_SECURE_CON;
            } break;

            case (GAPC_SMP_METH_JW):
            {
                // All distributed keys will have these properties
                p_pair->pairing_lvl = GAP_PAIRING_UNAUTH;
            } break;

            default:
            {
                ASSERT_ERR(0);
            } break;
        }

    }
	#endif // (BLE_SEC_CON)
    // Check if both devices are bondable
    if (((p_pair->pair_req_feat.auth & GAP_AUTH_BOND) == GAP_AUTH_BOND) &&
        ((p_pair->pair_rsp_feat.auth & GAP_AUTH_BOND) == GAP_AUTH_BOND))
    {
        SETB(p_pair->pairing_lvl, GAP_PAIRING_BOND_PRESENT, true);
    }
}

/**
 ****************************************************************************************
 * @brief Check if the security mode requested by the application or the peer device can
 *        be reached with the exchanged pairing features.
 *
 * @param[in] conidx        Connection Index
 * @param[in] role          Current role of the device
 ****************************************************************************************
 */
 __STATIC bool gapc_smp_is_sec_mode_reached(uint8_t conidx, uint8_t role)
{
    // Returned status
    bool reached;
    // Requested Security Mode
    uint8_t secmode;
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    ASSERT_ERR(p_con->smp.pair != NULL);
    uint8_t pairing_lvl = p_con->smp.pair->pairing_lvl;
    // remove bond presence
    SETB(pairing_lvl, GAP_PAIRING_BOND_PRESENT, false);

    // Retrieve the requested security level
    if (role == ROLE_MASTER)
    {
        secmode = p_con->smp.pair->pair_req_feat.sec_req;
    }
    else // role == ROLE_SLAVE
    {
        secmode = p_con->smp.pair->pair_rsp_feat.sec_req;
    }

    // check if security requirement are OK according to pairing authentication level
    switch(secmode)
    {
        case GAP_NO_SEC:
        case GAP_SEC1_NOAUTH_PAIR_ENC:
        case GAP_SEC2_NOAUTH_DATA_SGN:
        {
            reached = true;
        } break;
        case GAP_SEC1_AUTH_PAIR_ENC:
        case GAP_SEC2_AUTH_DATA_SGN:
        {
            reached = ((pairing_lvl == GAP_PAIRING_AUTH) || (pairing_lvl == GAP_PAIRING_SECURE_CON));
        } break;
        case GAP_SEC1_SEC_CON_PAIR_ENC:
        {
            reached = (pairing_lvl == GAP_PAIRING_SECURE_CON);
        } break;
        default:
        {
            reached = false;
        } break;
    }

    return (reached);
}

/**
 ****************************************************************************************
 * @brief Define what to do once a start encryption procedure has been successfully finished.
 *
 * @param[in] conidx        Connection Index
 * @param[in] role          Current role of the device
 * @param[in] status        Status
 ****************************************************************************************
 */
 __STATIC void gapc_smp_handle_enc_change_evt(uint8_t conidx, uint8_t role, uint8_t status)
{
    uint8_t int_status = GAP_ERR_NO_ERROR;
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    // Clear encrypt state bit
    gapc_update_state(conidx, GAPC_ENCRYPT_BUSY, false);

    if (status == CO_ERROR_PIN_MISSING)
    {
        // The peer device cannot find the keys to start encryption
        int_status = SMP_ERR_ENC_KEY_MISSING;
    }
    else if (status == CO_ERROR_UNSUPPORTED)
    {
        // The peer device doesn't support encryption
        int_status = SMP_ERR_ENC_NOT_SUPPORTED;
    }
    else if (status == CO_ERROR_LMP_RSP_TIMEOUT)
    {
        // The encryption didn't because a timeout has occurred
        int_status = SMP_ERR_ENC_TIMEOUT;
    }
    else if (status != CO_ERROR_NO_ERROR)
    {
        // The encryption didn't because a connection timeout has occurred
        int_status = RW_ERR_HCI_TO_HL(status);
    }

    if (int_status == GAP_ERR_NO_ERROR)
    {
        // informs that link is now encrypted
        SETB(p_con->fields, GAPC_ENCRYPTED, true);

        #if (BLE_GATT_CLI)
        // Inform Client that link is encrypted
        gapc_cli_link_encrypted(conidx);
        #endif // (BLE_GATT_CLI)
    }

    switch (p_con->smp.state)
    {
        case (GAPC_SMP_W4_ENC_LTK):
        {
            ASSERT_ERR(gapc_get_operation(conidx, GAPC_OP_SMP) == GAPC_ENCRYPT);

            if (int_status == GAP_ERR_NO_ERROR)
            {
                // send an indication to security application
                struct gapc_encrypt_ind* ind = KE_MSG_ALLOC(GAPC_ENCRYPT_IND, gapc_get_dest_task(conidx),
                                                            KE_BUILD_ID(TASK_GAPC, conidx), gapc_encrypt_ind);

                // Retrieve pairing level
                ind->pairing_lvl = gapc_pairing_lvl_get(conidx);

                // send message.
                ke_msg_send(ind);
            }

            // Reset the internal state
            p_con->smp.state = GAPC_SMP_STATE_RESERVED;

            // Inform the application about the error
            gapc_send_complete_evt(conidx, GAPC_OP_SMP, int_status);

        } break;

        case (GAPC_SMP_W4_ENC_STK):
        case (GAPC_SMP_W4_ENC_SC_LTK) :
        {
            ASSERT_ERR(gapc_get_operation(conidx, GAPC_OP_SMP) == GAPC_BOND);
            ASSERT_ERR(p_con->smp.pair != NULL);

            if (int_status == GAP_ERR_NO_ERROR)
            {
                if (p_con->smp.state == GAPC_SMP_W4_ENC_SC_LTK)
                {
                    // Check if pairing information should be bond or not, if yes, provide key to the application.
                    if (((p_con->smp.pair->pair_req_feat.auth & GAP_AUTH_BOND) == GAP_AUTH_BOND) &&
                        ((p_con->smp.pair->pair_rsp_feat.auth & GAP_AUTH_BOND) == GAP_AUTH_BOND))
                    {
                        struct gapc_bond_ind* ind = KE_MSG_ALLOC(GAPC_BOND_IND,
                                gapc_get_dest_task(conidx), KE_BUILD_ID(TASK_GAPC, conidx), gapc_bond_ind);

                        ind->info = GAPC_LTK_EXCH;

                        memcpy(&ind->data.ltk.ltk.key[0],&p_con->smp.pair->key.key[0], sizeof(struct gapc_ltk));
                        memset(&ind->data.ltk.randnb.nb[0],0x00,GAP_RAND_NB_LEN);
                        ind->data.ltk.ediv = 0x00;

                        ke_msg_send(ind);
                    }
                }

                if(role == ROLE_MASTER)
                {
                    /*
                     * Phase 2 of the pairing is now over, start Transport Keys Distribution.
                     * The master will received the slave's keys.
                     */
                    gapc_smp_tkdp_rcp_start(conidx, ROLE_MASTER);
                }
                else
                {
                    /*
                     * Phase 2 of the pairing is now over, start Transport Keys Distribution.
                     * The slave begins to send its keys.
                     */
                    gapc_smp_tkdp_send_start(conidx, ROLE_SLAVE);
                }
            }
            else
            {
                // Inform the HL that the pairing failed
                gapc_smp_pairing_end(conidx, role, int_status, false);
            }
        } break;

        default:
        {
            // Do nothing, this event can be triggered by LL during disconnection,
            // just ignore it.
        } break;
    }
}

#if (BLE_SEC_CON)
/**
 ****************************************************************************************
 * @brief Send a GAPM_GET_PUB_KEY_CMD message to the SMPM. Shall be use to read local public key
 *
 * @param[in] conidx      Connection Index
 * @param[in] operand_1   X co-ordinate
 * @param[in] operand_2   Y co-ordinate
 ****************************************************************************************
 */
 __STATIC void gapc_smp_send_get_pub_key_cmd(uint8_t conidx)
{
    struct gapm_get_pub_key_cmd *p_cmd = KE_MSG_ALLOC(GAPM_GET_PUB_KEY_CMD,
                                                   TASK_GAPM, KE_BUILD_ID(TASK_GAPC, conidx),
                                                   gapm_get_pub_key_cmd);
    p_cmd->operation = GAPM_GET_PUB_KEY;

    ke_msg_send(p_cmd);
}
#endif // (BLE_SEC_CON)

#if (BLE_SEC_CON)
/**
 ****************************************************************************************
 * @brief Send a GAPM_GEN_DH_KEY_CMD message to the SMPM. Shall be use when we need to
 *        generate a DH KEy
 *
 * @param[in] conidx      Connection Index
 * @param[in] operand_1   X co-ordinate
 * @param[in] operand_2   Y co-ordinate
 ****************************************************************************************
 */
 __STATIC void gapc_smp_send_gen_dh_key_cmd(uint8_t conidx, uint8_t *operand_1, uint8_t *operand_2)
{
    struct gapm_gen_dh_key_cmd *cmd = KE_MSG_ALLOC(GAPM_GEN_DH_KEY_CMD,
                                                   TASK_GAPM, KE_BUILD_ID(TASK_GAPC, conidx),
                                                   gapm_gen_dh_key_cmd);
    cmd->operation = GAPM_GEN_DH_KEY;
    // Set operand_1 value
    memcpy(&cmd->operand_1[0], operand_1, GAP_P256_KEY_LEN);
    // Set operand_2 value
    memcpy(&cmd->operand_2[0], operand_2, GAP_P256_KEY_LEN);

    ke_msg_send(cmd);
}
#endif // (BLE_SEC_CON)

/**
 ****************************************************************************************
 * Handle result of AES Based function
 *
 * @param status    AES Execution status
 * @param aes_res   Result of AES function based function
 * @param aes_info  Dummy parameter used to retrieve requester information
 ****************************************************************************************
 */
 __STATIC void gapc_smp_aes_res_cb(uint8_t status, const uint8_t* aes_res, uint32_t aes_info)
{
    uint8_t conidx = GETF(aes_info, GAPC_SMP_AES_CON_IDX);
    uint8_t role   = gapc_get_role(conidx);
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    // check task state
    if (   (p_con == NULL) || (gapc_get_operation(conidx, GAPC_OP_SMP) != GAPC_BOND))
    {
        // Nothing to do
    }
    // check if an error occurs
    else if (status != CO_ERROR_NO_ERROR)
    {
        gapc_smp_pairing_end(conidx, role, RW_ERR_HCI_TO_HL(status), false);
    }
    // handle result
    else
    {
        gapc_smp_pair_info_t *p_pair = p_con->smp.pair;
        uint8_t pair_method = p_pair->pair_method;
        ASSERT_ERR(p_pair != NULL);

        switch (GETF(aes_info, GAPC_SMP_AES_STEP))
        {
            // Signature Procedure
            case GAPC_SMP_COMP_LOC_RAND:
            {
                memcpy(&p_pair->loc_rand[0], aes_res, RAND_VAL_LEN);

                if(!GETB(p_con->fields, GAPC_SC_EN))
                {
                    // Random value has been generated => start confirm value generation
                    gapc_smp_comp_cnf_val(conidx, role, true);
                }
				#if (BLE_SEC_CON)
                else if ((pair_method == GAPC_SMP_METH_JW) || (pair_method == GAPC_SMP_METH_NC))
                {
                    if (role == ROLE_SLAVE)
                    {
                        // Cb = f4(Pkb,Pka,Nb,0)
                        gapc_smp_comp_f4(conidx, p_pair->local_public_key.x, p_pair->peer_public_key.x,
                                                 p_pair->loc_rand, 0, GAPC_SMP_COMP_LOC_CFM);
                    }
                    else
                    {
                        // Send local Rand to peer.
                        gapc_smp_pair_rand_send(conidx, p_pair->loc_rand);
                        p_con->smp.state = GAPC_SMP_W4_PAIRING_RAND;
                    }
                }
                else if (pair_method == GAPC_SMP_METH_PK)
                {
                    // Begin the Local Commitment determination -
                    // if master:  Cb = f4(Pka,Pkb,Nai,rai)
                    // if slave: Cb = f4(Pkb,Pka,Nbi,rbi)
                    gapc_smp_comp_f4(conidx, p_pair->local_public_key.x, p_pair->peer_public_key.x,
                                             p_pair->loc_rand, gapc_smp_get_next_passkey_bit(p_pair),
                                             GAPC_SMP_COMP_LOC_CFM);
                }
                else if  (pair_method == GAPC_SMP_METH_OOB)
                {
                    // Send Rand(Na) to Peer
                    gapc_smp_pair_rand_send(conidx, p_pair->loc_rand);

                    p_con->smp.state = (role == ROLE_MASTER) ? GAPC_SMP_W4_PAIRING_RAND : GAPC_SMP_W4_DHKEY_CHECK;
                }
				#endif // (BLE_SEC_CON)
            } break;

            case GAPC_SMP_COMP_LOC_CFM:
            {
                if(!GETB(p_con->fields, GAPC_SC_EN))
                {
                    // ** Confirm value has been generated, next step is to send it to the peer device

                    // In any role, the confirm value is sent right after calculation
                    gapc_smp_pair_cfm_send(conidx, aes_res);

                    // The slave device shall send its own confirm value upon reception of the master confirm value.
                    p_con->smp.state = (role == ROLE_MASTER) ? GAPC_SMP_W4_PAIRING_CONFIRM : GAPC_SMP_W4_PAIRING_RAND;
                }
				#if (BLE_SEC_CON)
                else if ((pair_method == GAPC_SMP_METH_JW) || (pair_method == GAPC_SMP_METH_NC))
                {
                    ASSERT_INFO(role == ROLE_SLAVE, conidx, pair_method);

                    gapc_smp_pair_cfm_send(conidx, aes_res);

                    // Now Wait for the Random Na from the master
                    p_con->smp.state = GAPC_SMP_W4_PAIRING_RAND;
                }
                else if (pair_method == GAPC_SMP_METH_PK)
                {
                    // Send pairing confirm with computed value
                    gapc_smp_pair_cfm_send(conidx, aes_res);

                    // Update state
                    p_con->smp.state = (role == ROLE_MASTER) ? GAPC_SMP_W4_PAIRING_CONFIRM : GAPC_SMP_W4_PAIRING_RAND;
                }
                else if  (pair_method == GAPC_SMP_METH_OOB)
                {
                    // store computed value
                    memcpy(&p_pair->conf_value[0], aes_res, GAP_KEY_LEN);

                    gapc_smp_send_pairing_req_ind(conidx, GAPC_OOB_EXCH);
                }
				#endif // (BLE_SEC_CON)
            } break;

            case GAPC_SMP_COMP_REM_CFM:
            {
                // ** COMPARE CONFIRM VALUES
                if (!memcmp(&(p_pair->conf_value[0]), &(aes_res[0]), GAP_KEY_LEN))
                {
                    if(!GETB(p_con->fields, GAPC_SC_EN))
                    {
                        p_con->smp.state = GAPC_SMP_W4_ENC_STK;

                        #if (BLE_PERIPHERAL)
                        if (role == ROLE_SLAVE)
                        {
                            // If slave, this calculation is made prior to sending the Rand value
                            gapc_smp_pair_rand_send(conidx, p_pair->loc_rand);
                        }
                        else // role = ROLE_MASTER
                        #endif //(BLE_PERIPHERAL)
                        {
                            #if (BLE_CENTRAL)
                            gapc_smp_generate_stk(conidx, ROLE_MASTER);
                            #endif //(BLE_CENTRAL)
                        }
                    }
					#if (BLE_SEC_CON)
                    else if ((pair_method == GAPC_SMP_METH_JW) || (pair_method == GAPC_SMP_METH_NC))
                    {
                        if (pair_method == GAPC_SMP_METH_NC)
                        {
                            // Determine Va = g2(Pka,Pkb,Na,Nb)
                            gapc_smp_comp_g2(conidx, p_pair->local_public_key.x, p_pair->peer_public_key.x,
                                                     p_pair->loc_rand, p_pair->rem_rand, GAPC_SMP_COMP_NUM_VAL);
                        }
                        else if (pair_method == GAPC_SMP_METH_JW)
                        {
                            if((gapc_get_role(conidx) == ROLE_MASTER))
                            {
                                if(GETB(p_con->smp.pair->info, GAPC_SMP_LOC_DHKEY_COMP))
                                {
                                    // Begin the next phase of Secure Connection Authentication
                                    gapc_smp_init_mac_key_calculation(conidx);
                                }

                                p_con->smp.state = GAPC_SMP_W4_COMP_LOC_DHKEY_CHECK;
                            }
                            else
                            {
                                p_con->smp.state = GAPC_SMP_W4_DHKEY_CHECK;
                            }
                        }
                    }
                    else if (pair_method == GAPC_SMP_METH_PK)
                    {
                        if (role == ROLE_SLAVE)
                        {
                            // Send the locally generated rand to the peer
                            gapc_smp_pair_rand_send(conidx, p_pair->loc_rand);
                        }

                        // Check the PassKey bit counter to see if this is the last round
                        if (p_pair->passkey_bit_cursor != 19)
                        {
                            p_pair->passkey_bit_cursor++;
                            if (role == ROLE_MASTER)
                            {
                                gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                            }
                            else
                            {
                                p_con->smp.state = GAPC_SMP_W4_PAIRING_CONFIRM;
                            }
                        }
                        else
                        {
                            // Advance to the DHkey Check phase which is common to all Auth-Methods
                            if((gapc_get_role(conidx) == ROLE_MASTER))
                            {
                                if(GETB(p_con->smp.pair->info, GAPC_SMP_LOC_DHKEY_COMP))
                                {
                                    // Begin the next phase of Secure Connection Authentication
                                    gapc_smp_init_mac_key_calculation(conidx);
                                }

                                p_con->smp.state = GAPC_SMP_W4_COMP_LOC_DHKEY_CHECK;
                            }
                            else
                            {
                                p_con->smp.state = GAPC_SMP_W4_DHKEY_CHECK;
                            }
                        }
                    }
                    else if  (pair_method == GAPC_SMP_METH_OOB)
                    {
                        SETB(p_con->smp.pair->info, GAPC_SMP_OOB_CFM_COMP, true);

                        // Get a local Random number
                        if ((role == ROLE_MASTER) || (p_con->smp.state == GAPC_SMP_W4_COMP_LOC_CONFIRM))
                        {
                            gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                        }
                    }
					#endif // (BLE_SEC_CON)
                }
                else
                {
                    gapc_smp_pair_fail_send(conidx, L2CAP_SMP_ERR_CONF_VAL_FAILED);
                    // Start the Repeated Attempts timer
                    gapc_smp_pairing_end(conidx, role, GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_CONF_VAL_FAILED), true);
                }
            } break;
            case (GAPC_SMP_COMP_STK):
            {
                // Counter
                uint8_t ltk[GAP_KEY_LEN];
                uint8_t key_size = gapc_enc_keysize_get(conidx);

                // Mask the right bytes to respect key size
                memcpy(ltk, aes_res, key_size);
                memset(&(ltk[key_size]), 0, GAP_KEY_LEN - key_size);

                #if (BLE_CENTRAL)
                // If Master, start encryption using STK
                if (role == ROLE_MASTER)
                {
                    // Send a Start Encryption Request using the STK
                    gapc_smp_send_start_enc_cmd(conidx, GAPC_SMP_USE_STK, ltk, NULL, 0);
                }
                // If slave, STK was calculated for LTK_REQ_REPLY
                else
                #endif //(BLE_CENTRAL)
                {
                    #if (BLE_PERIPHERAL)
                    gapc_smp_send_ltk_req_rsp(conidx, true, ltk);
                    #endif //(BLE_PERIPHERAL)
                }
            } break;

            #if (BLE_SEC_CON)
			case GAPC_SMP_COMP_LOC_RAND_R:
            {
                // Begin the Local Commitment determination - Ca = f4(Pka,Pka,Na,0)
                memcpy(&p_pair->local_r[GAP_RAND_NB_LEN], aes_res, GAP_RAND_NB_LEN);

                // Ca = (PKa, PKa, ra, 0) if slave
                // Cb = (PKb, PKb, rb, 0) if master
                gapc_smp_comp_f4(conidx, p_pair->local_public_key.x, p_pair->local_public_key.x,
                                         p_pair->local_r, 0, GAPC_SMP_COMP_LOC_CFM);
            }
            break;
			
            case GAPC_SMP_COMP_NUM_VAL:
            {
                ASSERT_INFO(pair_method == GAPC_SMP_METH_NC, conidx, pair_method);
                // If AES_CMAC complete then G2 is complete
                // we need to determine the number for comparison - Va.

                // Write the First 4 bytes of AES Result to TK.

                // Note ! we use the uint32_t for passkey to store the Numeric Value
                p_pair->passkey = (co_read32p(&aes_res[0]))% 0xF4240;

                // Change State to Wait for Response from Application.
                p_con->smp.state = GAPC_SMP_W4_NC_ACCEPT;
                gapc_smp_send_pairing_req_ind(conidx,GAPC_NC_EXCH);
            } break;

            case GAPC_SMP_COMP_LOC_MAC_KEY:
            {
                uint8_t key_size = gapc_enc_keysize_get(conidx);
                memcpy(p_pair->mac_key,  &(aes_res[0]),           GAP_KEY_LEN);
                memcpy(p_pair->key.key, &(aes_res[GAP_KEY_LEN]), key_size);
                memset(&(p_pair->key.key[key_size]), 0, GAP_KEY_LEN - key_size);

                // Begin the DHKey Check.
                gapc_smp_initiate_dhkey_check(conidx);
            } break;

            case GAPC_SMP_COMP_LOC_DHKEY_CHECK:
            {
                // Store local DHKeyCheck - will need it later
                // Store the DHkey_Check -
                memcpy(p_pair->dh_key_check_local, aes_res, GAP_KEY_LEN);

                if (role == ROLE_MASTER)
                {
                    // Send the DHKeyCheck to the peer device
                    gapc_smp_dhkey_check_send(conidx, aes_res);
                    // Change State to
                    p_con->smp.state = GAPC_SMP_W4_DHKEY_CHECK;
                }
                else
                {
                    p_con->smp.state = GAPC_SMP_W4_COMP_REM_DHKEY_CHECK;
                    gapc_smp_initiate_dhkey_verification(conidx);
                }
            }
            break;
            case GAPC_SMP_COMP_REM_DHKEY_CHECK:
            {
                // Compare DHKey Check transmitted by peer against check for peer calculated locally
                if(!memcmp(aes_res,p_pair->dh_key_check_peer, 16))
                {
                    if (role == ROLE_SLAVE)
                    {
                        // Send the Local DHKeyCheck to the peer device
                        gapc_smp_dhkey_check_send(conidx, p_pair->dh_key_check_local);

                        // Wait for the Encryption to be initiated by the Master
                        p_con->smp.state = GAPC_SMP_W4_ENC_SC_LTK;
                    }
                    // Master Role
                    else
                    {
                        uint8_t random[GAP_KEY_LEN];
                        memset(random, 0x00, GAP_KEY_LEN);
                        // Begin to encrypt the link..
                        gapc_smp_send_start_enc_cmd(conidx, GAPC_SMP_USE_LTK, &p_pair->key.key[0], &random[0], 0x00);
                        p_con->smp.state = GAPC_SMP_W4_ENC_SC_LTK;
                    }
                }
                else
                {
                    gapc_smp_pair_fail_send(conidx, L2CAP_SMP_ERR_DHKEY_CHECK_FAILED);
                    gapc_smp_pairing_end(conidx, role, GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_DHKEY_CHECK_FAILED), true);
                }
            }
            break;
			#endif // (BLE_SEC_CON)
            default:
            {
                ASSERT_INFO(0, p_con->smp.state, role);
            }
            break;
        }
    }
}

/**
 ****************************************************************************************
 * @brief Generate the random value exchanged during the pairing procedure (phase 2)
 *
 * @param[in] conidx   Connection Index
 * @param[in] state    New state of the GAPC_SMP task.
 ****************************************************************************************
 */
 __STATIC void gapc_smp_generate_rand(uint8_t conidx, uint8_t state)
{
    uint32_t aes_info = 0;

    SETF(aes_info, GAPC_SMP_AES_CON_IDX, conidx);
    SETF(aes_info, GAPC_SMP_AES_STEP, state);

    aes_rand(gapc_smp_aes_res_cb, aes_info);
}

/**
 ****************************************************************************************
 * @brief Compute the Confirmation value (Local or remote)
 *
 * @param conidx Connection Index
 * @param role   Device Role
 * @param local  True if for local confirmation computation, False for remote verification
 ****************************************************************************************
 */
 __STATIC void gapc_smp_comp_cnf_val(uint8_t conidx, uint8_t role, bool local)
{
    uint32_t aes_info = 0;
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;

    // P1 value (LSB->MSB)
    uint8_t p1[GAP_KEY_LEN];
    // P2
    uint8_t p2[CFM_LEN];
    // Offset
    uint8_t offset = 0;

    //
    //  p1 = PRES || PREQ || 0 || RAT || 0 || IAT
    //      PRES = Pairing Response Command
    //      PREQ = Pairing Request Command
    //      RAT  = Responding device address type
    //      IAT  = Initiating Device Address Type
    //
    //  p2 = 0[0:4] || IA || RA
    //      RA  = Responding device address
    //      IA  = Initiating Device address
    //
    memset(&p1[0], 0x00, GAP_KEY_LEN);
    memset(&p2[0], 0x00, GAP_KEY_LEN);

    /*
     * Initiating Device Address Type
     * Responding Device Address Type
     */
    if (role == ROLE_MASTER)
    {
        p1[offset]     = gapc_get_bdaddr(conidx, GAPC_SMP_INFO_LOCAL)->addr_type;
        p1[offset + 1] = gapc_get_bdaddr(conidx, GAPC_SMP_INFO_PEER)->addr_type;

        memcpy(&p2[0], &(gapc_get_bdaddr(conidx, GAPC_SMP_INFO_PEER)->addr), BD_ADDR_LEN);
        memcpy(&p2[BD_ADDR_LEN], &(gapc_get_bdaddr(conidx, GAPC_SMP_INFO_LOCAL)->addr), BD_ADDR_LEN);
    }
    else    // role == ROLE_SLAVE
    {
        p1[offset]     = gapc_get_bdaddr(conidx, GAPC_SMP_INFO_PEER)->addr_type;
        p1[offset + 1] = gapc_get_bdaddr(conidx, GAPC_SMP_INFO_LOCAL)->addr_type;

        memcpy(&p2[0], &(gapc_get_bdaddr(conidx, GAPC_SMP_INFO_LOCAL)->addr), BD_ADDR_LEN);
        memcpy(&p2[BD_ADDR_LEN], &(gapc_get_bdaddr(conidx, GAPC_SMP_INFO_PEER)->addr), BD_ADDR_LEN);
    }

    offset += 2;

    /*
     * Pairing Request Command
     */
    p1[offset] = L2CAP_SMP_PAIRING_REQ_OPCODE;
    offset++;

    memcpy(&p1[offset], &p_pair->pair_req_feat, GAPC_SMP_CODE_PAIRING_REQ_RESP_LEN - 1);
    offset += (GAPC_SMP_CODE_PAIRING_REQ_RESP_LEN - 1);

    /*
     * Pairing Response Command
     */
    p1[offset] = L2CAP_SMP_PAIRING_RSP_OPCODE;
    offset++;
    memcpy(&p1[offset], &p_pair->pair_rsp_feat, GAPC_SMP_CODE_PAIRING_REQ_RESP_LEN - 1);

    SETF(aes_info, GAPC_SMP_AES_CON_IDX, conidx);
    SETF(aes_info, GAPC_SMP_AES_STEP,   (local ? GAPC_SMP_COMP_LOC_CFM : GAPC_SMP_COMP_REM_CFM));

    // execute C1 function
    aes_c1(p_pair->key.key, (local ? p_pair->loc_rand : p_pair->rem_rand), p1, p2, gapc_smp_aes_res_cb, aes_info);
}

/**
 ****************************************************************************************
 * @brief Generate the STK used to encrypt a link after the pairing procedure
 *
 * @param[in] conidx   Connection Index
 * @param[in] role     Current role of the device
 ****************************************************************************************
 */
 __STATIC void gapc_smp_generate_stk(uint8_t conidx, uint8_t role)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint32_t aes_info = 0;
    gapc_smp_pair_info_t *p_pair = p_con->smp.pair;
    /**
     * ********************************************
     * CALCULATE STK
     *      STK = AES_128(TK, r) with:
     *            r = LSB64(Srand) || LSB64(Mrand)
     * ********************************************
     */

    uint8_t r[GAP_KEY_LEN];

    if (role == ROLE_MASTER)
    {
        memcpy(&(r[0]), &(p_pair->loc_rand[0]), (RAND_VAL_LEN/2));
        memcpy(&(r[RAND_VAL_LEN/2]), &(p_pair->rem_rand[0]), (RAND_VAL_LEN/2));
    }
    else    // role == ROLE_SLAVE
    {
        memcpy(&(r[0]), &(p_pair->rem_rand[0]), (RAND_VAL_LEN/2));
        memcpy(&(r[RAND_VAL_LEN/2]), &(p_pair->loc_rand[0]), (RAND_VAL_LEN/2));
    }

    // Set the state
    SETF(aes_info, GAPC_SMP_AES_CON_IDX, conidx);
    SETF(aes_info, GAPC_SMP_AES_STEP,    GAPC_SMP_COMP_STK);

    // Execute AES
    aes_encrypt(&p_pair->key.key[0], &r[0], true, gapc_smp_aes_res_cb, aes_info);
}

/**
 ****************************************************************************************
 * @brief Compute LE Secure Connections Confirm Value Generation Function f4
 *
 * @param[in] conidx   Connection Index
 * @param[in] u        U is 256 bits
 * @param[in] v        V is 256 bits
 * @param[in] x        X is 128 bits
 * @param[in] z        Z is   8 bits
 * @param[in] state    New state of the GAPC_SMP task.
 ****************************************************************************************
 */
#if (MIN_STACK)
 __STATIC void gapc_smp_comp_f4(uint8_t conidx, const uint8_t* u, const uint8_t* v, const uint8_t* x, uint8_t z,
                               uint8_t state)
{
    uint32_t aes_info = 0;

    SETF(aes_info, GAPC_SMP_AES_CON_IDX, conidx);
    SETF(aes_info, GAPC_SMP_AES_STEP, state);

    aes_f4(u, v, x, z, gapc_smp_aes_res_cb, aes_info);
}
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Compute LE Secure Connections Key Generation Function f5
 *
 * @param[in] conidx   Connection Index
 * @param[in] w        W  is 256 bits
 * @param[in] n1       N1 is 128 bits
 * @param[in] n2       N2 is 128 bits
 * @param[in] a1       A1 is  56 bits
 * @param[in] a2       A2 is  56 bits
 * @param[in] state    New state of the GAPC_SMP task.
 ****************************************************************************************
 */
 __STATIC void gapc_smp_comp_f5(uint8_t conidx, const uint8_t* w, const uint8_t* n1, const uint8_t* n2,
                               const uint8_t* a1, const uint8_t* a2, uint8_t state)
{
    uint32_t aes_info = 0;

    SETF(aes_info, GAPC_SMP_AES_CON_IDX, conidx);
    SETF(aes_info, GAPC_SMP_AES_STEP, state);

    aes_f5(w, n1, n2, a1, a2, gapc_smp_aes_res_cb, aes_info);
}


/**
 ****************************************************************************************
 * @brief Compute LE Secure Connections Check Value Generation Function f6
 *
 * @param[in] conidx   Connection Index
 * @param[in] w        W     is 128 bits
 * @param[in] n1       N1    is 128 bits
 * @param[in] n2       N2    is 128 bits
 * @param[in] r        R     is 128 bits
 * @param[in] iocap    IOcap is  24 bits
 * @param[in] a1       A1    is  56 bits
 * @param[in] a2       A2    is  56 bits
 * @param[in] state    New state of the GAPC_SMP task.
 ****************************************************************************************
 */
 __STATIC void gapc_smp_comp_f6(uint8_t conidx, const uint8_t* w, const uint8_t* n1, const uint8_t* n2, const uint8_t* r,
                               const uint8_t* iocap, const uint8_t* a1, const uint8_t* a2, uint8_t state)
{
    uint32_t aes_info = 0;

    SETF(aes_info, GAPC_SMP_AES_CON_IDX, conidx);
    SETF(aes_info, GAPC_SMP_AES_STEP, state);

    aes_f6(w, n1, n2, r, iocap, a1, a2, gapc_smp_aes_res_cb, aes_info);
}

/**
 ****************************************************************************************
 * @brief Compute LE Secure Connections Numeric Comparison Value Generation Function g2
 *
 * @param[in] conidx   Connection Index
 * @param[in] u        U     is 256 bits
 * @param[in] v        V     is 256 bits
 * @param[in] x        X     is 128 bits
 * @param[in] y        Y     is 128 bits
 * @param[in] state    New state of the GAPC_SMP task.
 ****************************************************************************************
 */
 __STATIC void gapc_smp_comp_g2(uint8_t conidx, const uint8_t* u, const uint8_t* v, const uint8_t* x, const uint8_t* y,
                               uint8_t state)
{
    uint32_t aes_info = 0;

    SETF(aes_info, GAPC_SMP_AES_CON_IDX, conidx);
    SETF(aes_info, GAPC_SMP_AES_STEP, state);

    aes_g2(u, v, x, y, gapc_smp_aes_res_cb, aes_info);
}

/**
 ****************************************************************************************
 * @brief Initiate DHKey Check algorithm
 *
 * @param[in] conidx        Connection Index
 ****************************************************************************************
 */
 __STATIC void gapc_smp_initiate_dhkey_check(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t* p_mac_key;
    uint8_t  iocap_local[3];
    uint8_t* n_local = &p_con->smp.pair->loc_rand[0];
    uint8_t* n_peer  = &p_con->smp.pair->rem_rand[0];
    uint8_t  addr_local[7];
    uint8_t  addr_peer[7];

    p_mac_key = &p_con->smp.pair->mac_key[0];

    // Construct the Address for local and peer.
    memcpy(&addr_local[0], &p_con->src[GAPC_SMP_INFO_LOCAL].addr, 6);
    memcpy(&addr_peer[0],  &p_con->src[GAPC_SMP_INFO_PEER].addr,  6);

    addr_local[6] = p_con->src[GAPC_SMP_INFO_LOCAL].addr_type;
    addr_peer[6]  = p_con->src[GAPC_SMP_INFO_PEER].addr_type;

    /* IOcap is  three octets with the most significant octet as the AuthReq parameter,
     * the middle octet as the OOB data flag and the least significant octet as the IO
     * capability parameter.
     */

    if (gapc_get_role(conidx) == ROLE_MASTER)
    {
        iocap_local[2] = p_con->smp.pair->pair_req_feat.auth;
        iocap_local[1] = p_con->smp.pair->pair_req_feat.oob;
        iocap_local[0] = p_con->smp.pair->pair_req_feat.iocap;
    }
    else
    {
        iocap_local[2] = p_con->smp.pair->pair_rsp_feat.auth;
        iocap_local[1] = p_con->smp.pair->pair_rsp_feat.oob;
        iocap_local[0] = p_con->smp.pair->pair_rsp_feat.iocap;
    }

    /* The DHkey Check is performed using f6.
     *  Kept as separate function as the inputs to F6 are dependent on the Association model used for the pairing.
     *
     *  --------------------------------------------
     *  |  Numeric Comparison/Just Works
     *  --------------------------------------------
     *  |    Ea = f6(MacKey, Na, Nb, 0,IOcapA, A, B)
     *  |    Eb = f6(MacKey, Nb, Na, 0,IOcapB, B, A)
     *  |
     *  |    E = f6(MaxKey,Nlocal,Npeer,IOcap_local,Addr_local,Addr_Peer)
     *  |===========================================
     *  |  Out Of Band
     *  --------------------------------------------
     *  |    Ea = f6(MacKey, Na, Nb, rb,IOcapA, A, B)
     *  |    Eb = f6(MacKey, Nb, Na, ra,IOcapB, B, A)
     *  |===========================================
     *  |  PassKey
     *  --------------------------------------------
     *  |    Ea = f6(MacKey, Na20, Nb20, rb,IOcapA, A, B)
     *  |    Eb = f6(MacKey, Nb20, Na20, ra,IOcapB, B, A)
     *  |===========================================
     ******************************************************/

    switch(p_con->smp.pair->pair_method)
    {
        case GAPC_SMP_METH_NC:
        case GAPC_SMP_METH_JW:
        {
            uint8_t r_zero[16];
            memset(r_zero,0x00,16);
            gapc_smp_comp_f6(conidx, p_mac_key, n_local, n_peer, r_zero, iocap_local, addr_local, addr_peer, GAPC_SMP_COMP_LOC_DHKEY_CHECK);
        } break;
#if (MIN_STACK)
        case GAPC_SMP_METH_PK:
        {
            uint8_t* r = &p_con->smp.pair->local_r[0];
            gapc_smp_comp_f6(conidx, p_mac_key, n_local, n_peer, r, iocap_local, addr_local, addr_peer, GAPC_SMP_COMP_LOC_DHKEY_CHECK);
        } break;

        case GAPC_SMP_METH_OOB:
        {
            uint8_t* r = &p_con->smp.pair->peer_r[0];
            gapc_smp_comp_f6(conidx, p_mac_key, n_local,n_peer, r, iocap_local, addr_local, addr_peer, GAPC_SMP_COMP_LOC_DHKEY_CHECK);
        } break;
#endif // (MIN_STACK)
        default: { /* nothing to do */ }  break;
    }
}

/**
 ****************************************************************************************
 * @brief Handle reception of a DH Key from HCI
 *
 * @param[in] conidx        Connection Index
 * @param[in] status        Indicates if HCI request Succeeded or Failed
 * @param[in] dh_key        Diffie Helman Key - 32 Bytes
 ****************************************************************************************
 */
#if (MIN_STACK)
 __STATIC void gapc_smp_handle_dh_key_check_complete(uint8_t conidx,const uint8_t* dh_key)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // check that pairing is still on-going
    if(p_con->smp.pair != NULL)
    {
        // mark local DHKey calculated
        SETB(p_con->smp.pair->info, GAPC_SMP_LOC_DHKEY_COMP, true);
        memcpy((void*)&p_con->smp.pair->dh_key_local[0],dh_key,DH_KEY_LEN);

        if (p_con->smp.state == GAPC_SMP_W4_COMP_LOC_DHKEY_CHECK)
        {
            // calculate mac key
            gapc_smp_init_mac_key_calculation(conidx);
        }
    }
}
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Initiates the f5 algorithm to calculate the MacKey and LTK for a link
 *
 * @param[in] conidx        Connection Index
 *
 ****************************************************************************************
 */
 __STATIC void gapc_smp_init_mac_key_calculation(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t role        = gapc_get_role(conidx);

    // Begin f5
    // MacKey || LTK = f5(DHKey, N_master, N_slave, BD_ADDR_master, BD_ADDR_slave)
    uint8_t* dh_key = &p_con->smp.pair->dh_key_local[0];

    uint8_t* n_master;
    uint8_t* n_slave;
    uint8_t  addr_master[7];
    uint8_t  addr_slave[7];

    if (role == ROLE_MASTER)
    {
        n_master = &p_con->smp.pair->loc_rand[0];
        n_slave  = &p_con->smp.pair->rem_rand[0];

        memcpy(&addr_master[0], &p_con->src[GAPC_SMP_INFO_LOCAL].addr, 6);
        memcpy(&addr_slave[0],  &p_con->src[GAPC_SMP_INFO_PEER].addr,  6);

        addr_master[6] = p_con->src[GAPC_SMP_INFO_LOCAL].addr_type;
        addr_slave[6]  = p_con->src[GAPC_SMP_INFO_PEER].addr_type;
    }
    else
    {
        n_master = &p_con->smp.pair->rem_rand[0];
        n_slave  = &p_con->smp.pair->loc_rand[0];

        memcpy(&addr_master[0], &p_con->src[GAPC_SMP_INFO_PEER].addr,  6);
        memcpy(&addr_slave[0],  &p_con->src[GAPC_SMP_INFO_LOCAL].addr, 6);

        addr_master[6] = p_con->src[GAPC_SMP_INFO_PEER].addr_type;
        addr_slave[6]  = p_con->src[GAPC_SMP_INFO_LOCAL].addr_type;
    }

    gapc_smp_comp_f5(conidx, dh_key, n_master, n_slave, addr_master, addr_slave, GAPC_SMP_COMP_LOC_MAC_KEY);
}


/**
 ****************************************************************************************
 * @brief Initiates the f6 algorithm to verify a DH Key Check.
 *
 * @param[in] conidx        Connection Index
 *
 ****************************************************************************************
 */
#if (MIN_STACK)
 __STATIC void gapc_smp_initiate_dhkey_verification(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    uint8_t* p_mac_key;
    uint8_t  iocap_peer[3];

    uint8_t* n_local = &p_con->smp.pair->loc_rand[0];
    uint8_t* n_peer  = &p_con->smp.pair->rem_rand[0];
    uint8_t  addr_local[7];
    uint8_t  addr_peer[7];

    p_mac_key = &p_con->smp.pair->mac_key[0];

    // Construct the Address for local and peer.
    memcpy(&addr_local[0], &p_con->src[GAPC_SMP_INFO_LOCAL].addr, 6);
    memcpy(&addr_peer[0],  &p_con->src[GAPC_SMP_INFO_PEER].addr,  6);

    addr_local[6] = p_con->src[GAPC_SMP_INFO_LOCAL].addr_type;
    addr_peer[6]  = p_con->src[GAPC_SMP_INFO_PEER].addr_type;

    /* IOcap is  three octets with the most significant octet as the AuthReq parameter,
     * the middle octet as the OOB data flag and the least significant octet as the IO
     * capability parameter.
     */

    if (gapc_get_role(conidx) == ROLE_MASTER)
    {
        iocap_peer[2] = p_con->smp.pair->pair_rsp_feat.auth;
        iocap_peer[1] = p_con->smp.pair->pair_rsp_feat.oob;
        iocap_peer[0] = p_con->smp.pair->pair_rsp_feat.iocap;
    }
    else
    {
        iocap_peer[2] = p_con->smp.pair->pair_req_feat.auth;
        iocap_peer[1] = p_con->smp.pair->pair_req_feat.oob;
        iocap_peer[0] = p_con->smp.pair->pair_req_feat.iocap;
    }

    //  The DHkey Check is performed using f6.
    //   Kept as separate function as the inputs to F6 are dependent on the Association model used for the pairing.
    //
    //   --------------------------------------------
    //   |  Numeric Comparison/Just Works
    //   --------------------------------------------
    //   |    Ea = f6(MacKey, Na, Nb, 0,IOcapA, A, B)
    //   |    Eb = f6(MacKey, Nb, Na, 0,IOcapB, B, A)
    //   |
    //   |    E = f6(MacKey,Npeer,Nlocal,IOcap_peer,Addr_Peer,Addr_local)
    //   |===========================================
    //   |  Out Of Band
    //   --------------------------------------------
    //   |    Ea = f6(MacKey, Na, Nb, rb,IOcapA, A, B)
    //   |    Eb = f6(MacKey, Nb, Na, ra,IOcapB, B, A)
    //   |===========================================
    //   |  PassKey
    //   --------------------------------------------
    //   |    Ea = f6(MacKey, Na20, Nb20, rb,IOcapA, A, B)
    //   |    Eb = f6(MacKey, Nb20, Na20, ra,IOcapB, B, A)
    //   |===========================================

    switch(p_con->smp.pair->pair_method)
    {
        case GAPC_SMP_METH_NC:
        case GAPC_SMP_METH_JW:
        {
            uint8_t r_zero[16];
            memset(r_zero, 0x00, 16);
            // Normal Code
            gapc_smp_comp_f6(conidx, p_mac_key, n_peer, n_local, r_zero, iocap_peer, addr_peer, addr_local, GAPC_SMP_COMP_REM_DHKEY_CHECK);
        } break;

        case GAPC_SMP_METH_PK:
        {
            // Ra = Rb = TK  :- the Passkey stored as a 16 byte array.
            // Passkey passed from the API is contained in the TK.
            uint8_t* r = &p_con->smp.pair->local_r[0];
            gapc_smp_comp_f6(conidx, p_mac_key, n_peer, n_local, r,iocap_peer, addr_peer, addr_local, GAPC_SMP_COMP_REM_DHKEY_CHECK);
        } break;

        case GAPC_SMP_METH_OOB:
        {
            // Check if Eb = f6(MacKey, Nb, Na, Rlocal, IOCapB, B, A)
            uint8_t* r = &p_con->smp.pair->local_r[0];
            gapc_smp_comp_f6(conidx, p_mac_key, n_peer, n_local, r, iocap_peer, addr_peer, addr_local, GAPC_SMP_COMP_REM_DHKEY_CHECK);
        } break;

        default: { /* Nothing to do */ } break;
    }
}
#endif // (MIN_STACK)
/*
 * SMP MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Construct pairing failed PDU and send it
 *
 * @param[in] conidx  Index of task for which the PDU is being built
 * @param[in] status  Pairing failed reason
 *****************************************************************************************
 */
 __STATIC void gapc_smp_pair_fail_send(uint8_t conidx, uint8_t status)
{
    l2cap_smp_pairing_failed_t pdu =
    {
            .code   = L2CAP_SMP_PAIRING_FAILED_OPCODE,
            .reason = status,
    };

    gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
}

/**
 ****************************************************************************************
 * @brief Construct pairing confirm PDU.
 *
 * @param[in] conidx    Index of task for which the PDU is being built
 * @param[in] conf_val  Confirm value
 *****************************************************************************************
 */
 __STATIC void gapc_smp_pair_cfm_send(uint8_t conidx, const uint8_t *conf_val)
{
    l2cap_smp_pairing_cfm_t pdu =
    {
            .code   = L2CAP_SMP_PAIRING_CFM_OPCODE,
    };

    // Pack the confirm value - 16 bytes (Shall be given LSB->MSB)
    memcpy(&(pdu.cfm_val[0]), conf_val, CFM_LEN);

    gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
}

/**
 ****************************************************************************************
 * @brief Construct pairing random PDU.
 *
 * @param[in] conidx  Index of task for which the PDU is being built
 * @param[in] rand_nb Random value
 *****************************************************************************************
 */
 __STATIC void gapc_smp_pair_rand_send(uint8_t conidx, const uint8_t *rand_nb)
{
    l2cap_smp_pairing_random_t pdu =
    {
            .code   = L2CAP_SMP_PAIRING_RANDOM_OPCODE,
    };

    // Pack the random number value - 16 bytes (Shall be given LSB->MSB)
    memcpy(&(pdu.random[0]), rand_nb, RAND_VAL_LEN);

    gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
}

/**
 ****************************************************************************************
 * @brief Construct identification information PDU.
 *
 * @param[in] conidx  Index of task for which the PDU is being built
 * @param[in] irk     Identity resolving key
 *****************************************************************************************
 */
 __STATIC void gapc_smp_id_info_send(uint8_t conidx, const uint8_t* irk)
{
    l2cap_smp_identity_inf_t pdu =
    {
            .code   = L2CAP_SMP_IDENTITY_INF_OPCODE,
    };

    // Pack IRK - 16 bytes (Shall be given LSB->MSB)
    memcpy(&(pdu.irk[0]), irk, GAP_KEY_LEN);

    gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
}

/**
 ****************************************************************************************
 * @brief Construct identification address information PDU.
 *
 * @param[in] conidx  Index of task for which the PDU is being built
 *****************************************************************************************
 */
 __STATIC void gapc_smp_id_addr_info_send(uint8_t conidx)
{
    l2cap_smp_id_addr_inf_t pdu =
    {
            .code   = L2CAP_SMP_ID_ADDR_INF_OPCODE,
    };

    // Pack address type - 1 byte
    pdu.addr_type = GETB(gapm_priv_cfg_get(), GAPM_PRIV_CFG_PRIV_ADDR) ? ADDR_RAND : ADDR_PUBLIC;
    // Pack BD address - 6 bytes (Shall be given LSB->MSB)
    memcpy(&(pdu.addr), gapm_get_bdaddr(), BD_ADDR_LEN);

    gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
}

/**
 ****************************************************************************************
 * @brief Construct DH Key PDU.
 * @param buf  Pointer to buffer where the PDU is packed
 * @param conidx  Index of task for which the PDU is being built
 * @return PDU length
 *****************************************************************************************
 */
#if (MIN_STACK)
 __STATIC void gapc_smp_dhkey_check_send(uint8_t conidx, const uint8_t* dh_key_chk)
{
    l2cap_smp_dhkey_check_t pdu =
    {
            .code   = L2CAP_SMP_DHKEY_CHECK_OPCODE,
    };

    // Pack DH Key - 16 bytes
    memcpy((void*)&(pdu.check[0]), dh_key_chk, DHKEY_CHECK_LEN);

    gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
}
#endif // (MIN_STACK)

/*
 * FUNCTION DEFINITIONS
 ****************************************************************************************
 */

#if (BLE_CENTRAL)
/**
 ****************************************************************************************
 * @brief Handles pairing request from GAP, start the pairing procedure
 *
 * @param[in] conidx     Connection Index
 * @param[in] pairing Pairing Information
 *
 * @return Status of Pairing start
 ****************************************************************************************
 */
 __STATIC uint8_t gapc_smp_pairing_start(uint8_t conidx, struct gapc_pairing  *pairing)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t status = GAP_ERR_NO_ERROR;

    ASSERT_ERR(p_con->smp.pair == NULL);

    do
    {
        gapc_smp_pair_info_t *pair_info;

        /* ------------------------------------------------
         * Check SMP Timeout timer state
         * ------------------------------------------------*/
        if (GETB(p_con->smp.timer_state, GAPC_SMP_TIMER_TIMEOUT_BLOCKED))
        {
            /*
             * Once a timeout has occurred, no security procedure can be initiated until a new
             * physical link has been established.
             */
            status = GAP_ERR_TIMEOUT;
            break;
        }

        /* ------------------------------------------------
         * Check Repeated Attempts Timer state
         * ------------------------------------------------*/
        if (GETB(p_con->smp.timer_state, GAPC_SMP_TIMER_REP_ATT))
        {
            status = GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_REPEATED_ATTEMPTS);
            break;
        }

        /* ------------------------------------------------
         * Check provided parameters
         * ------------------------------------------------*/
        if (!gapc_smp_check_pairing_feat(pairing))
        {
            status = GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_INVALID_PARAM);
            break;
        }

        /* ------------------------------------------------
         * Check Encryption Key Size
         * ------------------------------------------------*/
        if ((pairing->key_size < GAPC_SMP_MIN_ENC_SIZE_LEN) ||
            (pairing->key_size > GAPC_SMP_MAX_ENC_SIZE_LEN))
        {
            status = GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_INVALID_PARAM);
            break;
        }

        /* ------------------------------------------------
         * Check pairing mode accepted
         * ------------------------------------------------*/
        if (   (((pairing->auth & GAP_AUTH_SEC_CON) != 0) && !gapm_is_sec_con_pairing_supp())
            || (((pairing->auth & GAP_AUTH_SEC_CON) == 0) && !gapm_is_legacy_pairing_supp()))
        {
            status = GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_AUTH_REQ);
            break;
        }

        // Allocate memory for the pairing information structure
        p_con->smp.pair = (gapc_smp_pair_info_t*) ke_malloc(sizeof(gapc_smp_pair_info_t), KE_MEM_KE_MSG);
        pair_info = (gapc_smp_pair_info_t *)p_con->smp.pair;

        memset(pair_info, 0x00, sizeof(gapc_smp_pair_info_t));

        // Copy the pairing features
        memcpy(&pair_info->pair_req_feat, pairing, sizeof(struct gapc_pairing));

        // If device is not bondable, useless to ask for keys
        if ((pair_info->pair_req_feat.auth & GAP_AUTH_BOND) != GAP_AUTH_BOND)
        {
            pair_info->pair_req_feat.ikey_dist = 0x00;
            pair_info->pair_req_feat.rkey_dist = 0x00;
        }

        // Send the pairing request pdu
        {
            l2cap_smp_pairing_req_t pdu =
            {
                    .code      = L2CAP_SMP_PAIRING_REQ_OPCODE,
                    .iocap     = pair_info->pair_req_feat.iocap,
                    .oob       = pair_info->pair_req_feat.oob,
                    .auth      = pair_info->pair_req_feat.auth,
                    .key_size  = pair_info->pair_req_feat.key_size,
                    .ikey_dist = pair_info->pair_req_feat.ikey_dist,
                    .rkey_dist = pair_info->pair_req_feat.rkey_dist,
            };

            gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
        }

        // Waiting for the pairing response
        p_con->smp.state = GAPC_SMP_W4_PAIRING_RSP;

    } while (0);

    return (status);
}
#endif //(BLE_CENTRAL)

/**
 ****************************************************************************************
 * @brief Handles TK exchange part of pairing
 *
 * @param[in] conidx     Connection Index
 * @param[in] accept  True if pairing is accepted, False else
 * @param[in] tk      The TK transmitted by application
 *
 * @return status of pairing
 ****************************************************************************************
 */
 __STATIC uint8_t gapc_smp_pairing_tk_exch(uint8_t conidx, bool accept,  struct gap_sec_key *tk)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t status = GAP_ERR_NO_ERROR;

    if(p_con->smp.pair != NULL)
    {
        // TK expected
        if (!GETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX))
        {
            uint8_t role     = gapc_get_role(conidx);
            SETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX, true);

            // If key is null, pairing fails
            if (accept)
            {
				#if (BLE_SEC_CON)
                if (GETB(p_con->fields, GAPC_SC_EN))
                {
                    // In  Secure Connections - the TK exchange is used for Numeric Comparison and Passkey Entry
                    if (p_con->smp.pair->pair_method == GAPC_SMP_METH_PK)
                    {
                        // Init the PassKey
                        // Store the PassKey - 20 bits significant.
                        memcpy(&p_con->smp.pair->local_r[0],tk->key, GAP_KEY_LEN);
                        p_con->smp.pair->passkey = (co_read32p(&(tk->key[0])) % 0xF4240);
                        p_con->smp.pair->passkey_bit_cursor = 0; // First Round

                        if ((role == ROLE_MASTER) || (p_con->smp.state == GAPC_SMP_W4_COMP_LOC_CONFIRM))
                        {
                            gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                        }
                    }
                }
                else
				#endif // (BLE_SEC_CON)
                {
                    // Keep TK
                    memcpy(&p_con->smp.pair->key.key[0], tk, GAP_KEY_LEN);

                    if ((role == ROLE_MASTER) || (p_con->smp.state == GAPC_SMP_W4_COMP_LOC_CONFIRM))
                    {
                        // Generate Random Number
                        gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                    }
                }
            }
            else
            {
                if(p_con->smp.pair->pair_method == GAPC_SMP_METH_PK)
                {
                    // TK could not be retrieved in the Host
                    status = L2CAP_SMP_ERR_PASSKEY_ENTRY_FAILED;
                }
            }
        }
    }
    else
    {
        status = L2CAP_SMP_ERR_UNSPECIFIED_REASON;
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handles LTK exchange part of pairing
 *
 * @param[in] conidx  Connection Index
 * @param[in] ltk     The LTK transmitted by application
 *
 * @return status of pairing
 ****************************************************************************************
 */
 __STATIC uint8_t gapc_smp_pairing_ltk_exch(uint8_t conidx, struct gapc_ltk* ltk)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t status = GAP_ERR_NO_ERROR;
    uint8_t role        = gapc_get_role(conidx);

    // Verify the state
    if (p_con->smp.state == GAPC_SMP_W4_APP_LTK)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        // Counter
        uint8_t counter;

        ASSERT_ERR(gapc_enc_keysize_get(conidx) <= GAP_KEY_LEN);

        // Mask the MSB to respect key size (Key is stored LSB->MSB)
        for (counter = gapc_enc_keysize_get(conidx); counter < GAP_KEY_LEN; counter++)
        {
            ltk->ltk.key[counter] = 0x00;
        }

        // Send the LTK to the peer device
        {
            l2cap_smp_encryption_inf_t pdu =
            {
                    .code      = L2CAP_SMP_ENCRYPTION_INF_OPCODE,
            };

            // Pack LTK - 16 bytes (Shall be given LSB->MSB)
            memcpy(&(pdu.ltk[0]), &(ltk->ltk), GAP_KEY_LEN);

            gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
        }

        // Send the BD Address to the peer device
        {
            l2cap_smp_master_id_t pdu =
            {
                    .code      = L2CAP_SMP_MASTER_ID_OPCODE,
                    .ediv      = ltk->ediv,
            };

            // Pack random number value - 8 bytes (Shall be given LSB->MSB)
            memcpy(&(pdu.nb), ltk->randnb.nb, GAP_RAND_NB_LEN);

            gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
        }

        // continue key exchange execution
        gapc_smp_tkdp_send_continue(conidx, role);
    }
    // Else drop the message

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handles IRK exchange part of pairing
 *
 * @param[in] conidx   Connection Index
 * @param[in] irk      The IRK transmitted by application
 * @param[in] identity Device identity address
 *
 * @return status of pairing
 ****************************************************************************************
 */
 __STATIC int8_t gapc_smp_pairing_irk_exch(uint8_t conidx, struct gap_sec_key* irk, struct gap_bdaddr *identity)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t status = GAP_ERR_NO_ERROR;
    uint8_t role   = gapc_get_role(conidx);

    // Verify the state
    if (p_con->smp.state == GAPC_SMP_W4_APP_IRK)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        // Send the IRK to the peer device
        gapc_smp_id_info_send(conidx, irk->key);
        // Send the BD Address to the peer device
        gapc_smp_id_addr_info_send(conidx);
        // continue key exchange
        gapc_smp_tkdp_send_continue(conidx, role);
    }
    // Else drop the message

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handles OOB exchange part of pairing
 *
 * @param[in] conidx  Connection Index
 * @param[in] accept  Accept or Reject the OOB (reject if OOB reception not available on the device)
 * @param[in] csrk    The OOB Confirm and OOB Rand from the peer
 *
 * @return status of pairing
 ****************************************************************************************
 */
#if (MIN_STACK)
 __STATIC uint8_t gapc_smp_pairing_oob_exch(uint8_t conidx, bool accept, struct gapc_oob *oob)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t status = GAP_ERR_NO_ERROR;

    // Device don't support OOB at all
    if(!accept)
    {
        status = L2CAP_SMP_ERR_OOB_NOT_AVAILABLE;
    }
    // Check if Pairing Method is OOB
    else if (!GETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX))
    {
        public_key_t* Pk = &(p_con->smp.pair->peer_public_key);
        int8_t i;

        SETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX, true);

        // check if received random number is valid or not.
        for (i = (GAP_KEY_LEN-1) ; i >= 0 ; i--)
        {
            if (oob->rand[i] != 0) { break; }
        }

        // Copy the Confirm and Rand values from the peer.
        memcpy(&(p_con->smp.pair->conf_value[0]), &(oob->conf[0]), CFM_LEN);

        if(i >= 0) // random != 0
        {
            memcpy(&(p_con->smp.pair->peer_r[0]), &(oob->rand[0]), RAND_VAL_LEN);

            //  initiate the Verification of the peers confirm.
            // Ca = (PKa, PKa, ra, 0) if master
            // Cb = (PKb, PKb, rb, 0) if slave
            gapc_smp_comp_f4(conidx,Pk->x, Pk->x, &(p_con->smp.pair->peer_r[0]), 0x00, GAPC_SMP_COMP_REM_CFM);
        }
        // do not run F4 if peer device is not able to send oob data
        else
        {
            SETB(p_con->smp.pair->info, GAPC_SMP_OOB_CFM_COMP, true);

            // Get a local Random number
            if ((gapc_get_role(conidx) == ROLE_MASTER) || (p_con->smp.state == GAPC_SMP_W4_COMP_LOC_CONFIRM))
            {
                gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
            }
        }
    }

    return status;
}
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Handles Numeric Value Acceptance as part of pairing
 *
 * @param[in] conidx     Connection Index
 * @param[in] accept  Accept or Reject the numeric comparison
 *
 * @return status of pairing
 ****************************************************************************************
 */
 #if (MIN_STACK)
 __STATIC uint8_t gapc_smp_pairing_nc_exch(uint8_t conidx, uint8_t accept)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t status = GAP_ERR_NO_ERROR;

    if (   (p_con->smp.pair != NULL)
        && (p_con->smp.pair->pair_method == GAPC_SMP_METH_NC)
        && (p_con->smp.state == GAPC_SMP_W4_NC_ACCEPT))
    {
        if (accept)
        {
            if((gapc_get_role(conidx) == ROLE_MASTER))
            {
                if(GETB(p_con->smp.pair->info, GAPC_SMP_LOC_DHKEY_COMP))
                {
                    // Begin the next phase of Secure Connection Authentication
                    gapc_smp_init_mac_key_calculation(conidx);
                }
                p_con->smp.state = GAPC_SMP_W4_COMP_LOC_DHKEY_CHECK;
            }
            else
            {
                p_con->smp.state = GAPC_SMP_W4_DHKEY_CHECK;
            }
        }
        else
        {
            // Pairing Failed -- Send Error to Peer
            status = L2CAP_SMP_ERR_NUMERIC_COMPARISON_FAILED;
        }
    }

    return status;
}

 __STATIC uint8_t gapc_smp_pairing_csrk_exch(uint8_t conidx, struct gap_sec_key *csrk)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t status = GAP_ERR_NO_ERROR;
    uint8_t role        = gapc_get_role(conidx);

    // Verify the state
    if (p_con->smp.state == GAPC_SMP_W4_APP_CSRK)
    {
        ASSERT_ERR(p_con->smp.pair != NULL);

        // update connection environment variables
        memcpy(&(p_con->bond.csrk[GAPC_SMP_INFO_LOCAL].key[0]), csrk, sizeof(struct gap_sec_key));
        // reset sign counter
        p_con->bond.sign_counter[GAPC_SMP_INFO_LOCAL] = 0;

        // Send the PDU to the peer device
        {
            l2cap_smp_signing_inf_t pdu =
            {
                    .code   = L2CAP_SMP_SIGNING_INF_OPCODE,
            };

            // Pack CSRK - 16 bytes (Shall be given LSB->MSB)
            memcpy(&(pdu.csrk[0]), csrk->key, GAP_KEY_LEN);

            gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
        }

        // continue key exchange algorithm
        gapc_smp_tkdp_send_continue(conidx, role);
    }

    return (status);
}
#endif // (MIN_STACK)

/**
 ****************************************************************************************
 * @brief Handles reception of pairing response information
 *
 * @param[in] conidx     Connection Index
 * @param[in] accept  True if pairing is accepted, False else
 * @param[in] feat    Pairing response feature information
 *
 * @return status of pairing
 ****************************************************************************************
 */
 __STATIC uint8_t gapc_smp_pairing_rsp(uint8_t conidx, bool accept, struct gapc_pairing *feat)
{
    uint8_t status = GAP_ERR_NO_ERROR;
    #if (BLE_PERIPHERAL)
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    uint8_t role        = gapc_get_role(conidx);

    struct gapc_pairing * rsp_feat = &(p_con->smp.pair->pair_rsp_feat);
    struct gapc_pairing * req_feat = &(p_con->smp.pair->pair_req_feat);

    // Only the slave device provides its pairing features in a GAPC_SMP_PAIRING_CFM message
    do
    {
        if ((role != ROLE_SLAVE) || (p_con->smp.state != GAPC_SMP_W4_PAIRING_FEAT))
        {
            // Drop the message
            break;
        }

        if (!accept)
        {
            // Pairing will fail due to application error
            status = L2CAP_SMP_ERR_UNSPECIFIED_REASON;
            break;
        }

        ASSERT_ERR(p_con->smp.pair != NULL);

        // Store the pairing features of the slave
        memcpy(rsp_feat, feat, sizeof(struct gapc_pairing));

        // if secure connection not supported, ensure that Secure connection flag is not set
        if(!gapm_is_sec_con_pairing_supp())
        {
            rsp_feat->auth &= ~GAP_AUTH_SEC_CON;
        }

        if ((rsp_feat->auth & GAP_AUTH_SEC_CON) && (req_feat->auth & GAP_AUTH_SEC_CON))
        {
            SETB(p_con->fields, GAPC_SC_EN, true);
        }

        // Check that secure connection mode is not required
        if (!GETB(p_con->fields, GAPC_SC_EN) && !gapm_is_legacy_pairing_supp())
        {
            status = L2CAP_SMP_ERR_AUTH_REQ;
            break;
        }

        /*
         * On legacy pairing If the slave device has not found OOB data for the master while the master has
         * OOB data, the pairing will failed with a OOB Not Available error status
         */
        if ((feat->oob == 0) && (req_feat->oob == 1) && !GETB(p_con->fields, GAPC_SC_EN))
        {
            // OOB status mismatch
            status = L2CAP_SMP_ERR_OOB_NOT_AVAILABLE;
            break;
        }

        if (!gapc_smp_check_max_key_size(conidx))
        {
            // Resultant encryption key size is below the minimal accepted value
            status = L2CAP_SMP_ERR_ENC_KEY_SIZE;
            break;
        }

        if (!gapc_smp_check_key_distrib(conidx, feat->sec_req) && !GETB(p_con->fields, GAPC_SC_EN))
        {
            // The resultant key distribution doesn't match with the provided parameters
            status = L2CAP_SMP_ERR_UNSPECIFIED_REASON;
            break;
        }

        // Select security properties and STK generation type
        gapc_smp_get_key_sec_prop(conidx);

        // Check if the required security mode can be reached
        if (!gapc_smp_is_sec_mode_reached(conidx, ROLE_SLAVE))
        {
            /*
             * The pairing procedure cannot be performed as authentication requirements cannot
             * be met due to IO capabilities of one or both devices.
             */
            status = L2CAP_SMP_ERR_AUTH_REQ;
            break;
        }

        // Adjust the pairing features according on master's
        // If device is not bondable, useless to ask for keys

        if (((rsp_feat->auth & 0x07) == GAP_AUTH_REQ_NO_MITM_NO_BOND) ||
            ((rsp_feat->auth & 0x07) == GAP_AUTH_REQ_MITM_NO_BOND))
        {
            rsp_feat->ikey_dist    = 0x00;
            rsp_feat->rkey_dist    = 0x00;
        }
        else
        {
            rsp_feat->ikey_dist &= req_feat->ikey_dist;
            rsp_feat->rkey_dist &= req_feat->rkey_dist;
        }

        if (status == GAP_ERR_NO_ERROR)
        {
            // Send the pairing response pdu
            {
                l2cap_smp_pairing_rsp_t pdu =
                {
                        .code      = L2CAP_SMP_PAIRING_RSP_OPCODE,
                        .iocap     = rsp_feat->iocap,
                        .oob       = rsp_feat->oob,
                        .auth      = rsp_feat->auth,
                        .key_size  = rsp_feat->key_size,
                        .ikey_dist = rsp_feat->ikey_dist,
                        .rkey_dist = rsp_feat->rkey_dist,
                };

                gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
            }
			#if (BLE_SEC_CON)
            if (GETB(p_con->fields, GAPC_SC_EN))
            {
                p_con->smp.state = GAPC_SMP_SC_W4_REM_PUBLIC_KEY;
            }
            else
			#endif // (BLE_SEC_CON)
            {
                p_con->smp.state = GAPC_SMP_W4_PAIRING_CONFIRM;

                if (p_con->smp.pair->pair_method != GAPC_SMP_METH_JW)
                {
                    // Send a TK request to the HL
                    gapc_smp_send_pairing_req_ind(conidx, GAPC_TK_EXCH);
                }
                else
                {
                    SETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX, true);
                }
            }
        }
    } while (0);
    #endif //(BLE_PERIPHERAL)

    return (status);
}

#if (BLE_PERIPHERAL)
/**
 ****************************************************************************************
 * @brief Handles reception of pairing request information
 *
 * @param[in] conidx  Connection Index
 * @param[in] feat    Pairing request feature information
 ****************************************************************************************
 */
 __STATIC void gapc_smp_pairing_req_handler(uint8_t conidx, struct gapc_pairing *feat)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    ASSERT_ERR(p_con->smp.pair == NULL);

    // Allocate memory for the pairing information structure
    p_con->smp.pair = (gapc_smp_pair_info_t*)ke_malloc(sizeof(gapc_smp_pair_info_t), KE_MEM_KE_MSG);
    ASSERT_ERR(p_con->smp.pair != NULL);
    // Check if memory has been allocated
    gapc_smp_pair_info_t *pair_info = (gapc_smp_pair_info_t *)p_con->smp.pair;

    memset(pair_info, 0x00, sizeof(gapc_smp_pair_info_t));

    // Keep the packet for later use
    memcpy(&(p_con->smp.pair->pair_req_feat), feat, GAPC_SMP_CODE_PAIRING_REQ_RESP_LEN - 1);

    // Inform the HL that a pairing request has been received
    gapc_smp_send_pairing_req_ind(conidx, GAPC_PAIRING_REQ);
}


/**
 ****************************************************************************************
 * @brief Handles request to send a security request to peer device
 *
 * @param[in] conidx     Connection Index
 * @param[in] auth    Requested Authentication Level
 *
 * @return status of the request
 ****************************************************************************************
 */
 __STATIC uint8_t gapc_smp_security_req_send(uint8_t conidx, uint8_t auth)
{
    // Command Status
    uint8_t status      = GAP_ERR_NO_ERROR;

    do
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        /* ------------------------------------------------
         * Check SMP Timeout timer state
         * ------------------------------------------------*/
		#if (MIN_STACK)
        if (GETB(p_con->smp.timer_state, GAPC_SMP_TIMER_TIMEOUT_BLOCKED))
        {
            /*
             * Once a timeout has occurred, no security procedure can be initiated until a new
             * physical link has been established.
             */
            status = GAP_ERR_TIMEOUT;
            break;
        }

        /* ------------------------------------------------
         * Check Repeated Attempts Timer state
         * ------------------------------------------------*/
        if (GETB(p_con->smp.timer_state, GAPC_SMP_TIMER_REP_ATT))
        {
            status = GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_REPEATED_ATTEMPTS);
            break;
        }

        /* ------------------------------------------------
         * Check pairing mode accepted
         * ------------------------------------------------*/
        if (   (((auth & GAP_AUTH_SEC_CON) != 0) && !gapm_is_sec_con_pairing_supp())
            || (((auth & GAP_AUTH_SEC_CON) == 0) && !gapm_is_legacy_pairing_supp()))
        {
            status = GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_AUTH_REQ);
            break;
        }
		#endif // (MIN_STACK)
        // State is either GAPC_SMP_IDLE or GAPC_SMP_BUSY
        // Send the pairing request PDU to the peer device
        {
            l2cap_smp_security_req_t pdu =
            {
                    .code   = L2CAP_SMP_SECURITY_REQ_OPCODE,
                    .auth   = auth,
            };

            gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
        }
    } while (0);

    return (status);
}
#endif //(BLE_PERIPHERAL)



#if (BLE_CENTRAL)
/**
 ****************************************************************************************
 * @brief Master requests to start encryption
 *
 * @param[in] conidx  Connection Index
 * @param[in] ltk     LTK information
 *
 * @return status of the request
 ****************************************************************************************
 */
 __STATIC uint8_t gapc_smp_encrypt_start(uint8_t conidx, struct gapc_ltk *ltk)
{
    // Command Status
    uint8_t status      = GAP_ERR_NO_ERROR;

    // Send start encryption to LL
    gapc_smp_send_start_enc_cmd(conidx, GAPC_SMP_USE_LTK, &(ltk->ltk.key[0]), &(ltk->randnb.nb[0]), ltk->ediv);
    // store encryption key size
    gapc_env.p_con[conidx]->smp.key_size = ltk->key_size;

    return (status);
}
#endif //(BLE_CENTRAL)


#if (BLE_PERIPHERAL)
/**
 ****************************************************************************************
 * @brief Handles reception of encryption request
 *
 * @param[in] conidx     Connection Index
 * @param[in] ltk     LTK to search information
 ****************************************************************************************
 */
 __STATIC void gapc_smp_encrypt_start_handler(uint8_t conidx, struct gapc_ltk *ltk)
{
    // Indicate the host that a LTK is required
    struct gapc_encrypt_req_ind  *ind = KE_MSG_ALLOC(GAPC_ENCRYPT_REQ_IND,
            gapc_get_dest_task(conidx), KE_BUILD_ID(TASK_GAPC, conidx),
            gapc_encrypt_req_ind);

    // Set EDIV
    ind->ediv = ltk->ediv;
    // Set Random Value
    memcpy(&ind->rand_nb, &ltk->randnb, sizeof(rand_nb_t));

    ke_msg_send(ind);
}

/**
 ****************************************************************************************
 * @brief Slave respond to peer device encryption request
 *
 * @param[in] conidx   Connection Index
 * @param[in] accept   Accept or not to start encryption
 * @param[in] ltk      LTK information
 * @param[in] key_size Encryption key size
 ****************************************************************************************
 */
 __STATIC void gapc_smp_encrypt_cfm(uint8_t conidx, bool accept, struct gap_sec_key *ltk, uint8_t key_size)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // Check if a LTK has been found
    if (accept)
    {
        // Update the procedure state value
        p_con->smp.state = GAPC_SMP_W4_ENC_LTK;

        // Send the LTK to the controller so that it can start the encryption
        gapc_smp_send_ltk_req_rsp(conidx, true, (uint8_t *)ltk);

        // Update Link key size
        p_con->smp.key_size = key_size;
    }
    else
    {
        gapc_smp_send_ltk_req_rsp(conidx, false, NULL);

        // Go back to IDLE state
        gapc_send_complete_evt(conidx, GAPC_OP_SMP, LL_ERR_PIN_MISSING);

        // Reset the internal state
        gapc_env.p_con[conidx]->smp.state = GAPC_SMP_STATE_RESERVED;
    }
}
#endif //(BLE_PERIPHERAL)


 uint32_t gapc_smp_sign_count_get(uint8_t conidx, uint8_t src)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    return p_con->bond.sign_counter[src];
}

/**
 ****************************************************************************************
 * @brief Update the current signature counter value
 *
 * @param[in] conidx Connection index
 * @param[in] src    Signature information source (@see enum gapc_smp_addr_src)
 * @param[in] count  New Signature counter value
 ****************************************************************************************
 */
 void gapc_smp_sign_count_set(uint8_t conidx, uint8_t src, uint32_t count)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    p_con->bond.sign_counter[src] = count;

    gapc_bond_info_send(conidx);
}

 const uint8_t* gapc_smp_csrk_get(uint8_t conidx, uint8_t src)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    return p_con->bond.csrk[src].key;
}

/**
 ****************************************************************************************
 * @brief Send an KeyPress Notification Event to the Host
 *
 * @param[in] conidx      Connection Index
 * @param[in] keypress KeyPress Type
 ****************************************************************************************
 */
#if (MIN_STACK)
 __STATIC void gapc_smp_key_press_notification_ind(uint8_t conidx, uint8_t notification_type)
{
    // Indicate the host that the peer has Press a Key
    struct gapc_key_press_notif_ind  *ind = KE_MSG_ALLOC(GAPC_KEY_PRESS_NOTIFICATION_IND,
        gapc_get_dest_task(conidx), KE_BUILD_ID(TASK_GAPC, conidx),
        gapc_key_press_notif_ind);

    // Set keyPress
    ind->notification_type = notification_type;
    ke_msg_send(ind);
}
#endif // (MIN_STACK)

/**
 ****************************************************************************************
 * @brief Determines the next bit of the passkey to be used
 *
 * @param[in] conidx        Connection Index
 *
 ****************************************************************************************
 */
 #if (MIN_STACK)
 __STATIC uint8_t gapc_smp_get_next_passkey_bit(gapc_smp_pair_info_t *p_pair)
{

    uint32_t passkey = p_pair->passkey;
    uint8_t  bit_num = p_pair->passkey_bit_cursor;

    return (((passkey >> bit_num) & 0x01) | 0x80);
}
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Inform the HL that the pairing procedure currently in progress is over.
 *
 * @param[in] conidx          Connection Index
 * @param[in] role            Current role of the device
 * @param[in] status          Status
 * @param[in] start_ra_timer  Indicate if the repeated attempts timer shall be started in
 *                            the case of a pairing failed.
 ****************************************************************************************
 */
 __STATIC void gapc_smp_pairing_end(uint8_t conidx, uint8_t role, uint8_t status, bool start_ra_timer)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    ASSERT_ERR(p_con->smp.pair != NULL);

    if(status == GAP_ERR_NO_ERROR)
    {
        gapc_smp_send_pairing_ind(conidx, GAPC_PAIRING_SUCCEED, (void *)NULL);
    }
    else
    {
        gapc_smp_send_pairing_ind(conidx, GAPC_PAIRING_FAILED, (void *)&status);

        if (start_ra_timer)
        {
            gapc_smp_rep_attempt_timer_start(conidx);
        }
    }

    gapc_send_complete_evt(conidx, GAPC_OP_SMP, GAP_ERR_NO_ERROR);

    if (p_con->smp.pair != NULL)
    {
        // Release the memory allocated for the Pairing Information structure.
        ke_free(p_con->smp.pair);
        p_con->smp.pair = NULL;
    }

    // Reset the internal state
    p_con->smp.state = GAPC_SMP_STATE_RESERVED;

    if(status == GAP_ERR_NO_ERROR)
    {
        // Send Bond data if internal states have been updated
        if(GETB(p_con->fields, GAPC_BONDED) && GETB(p_con->fields, GAPC_BOND_DATA_UPDATED))
        {
            gapc_bond_info_send(conidx);
        }
    }
}


/*
 * Global Function Definitions
 ****************************************************************************************
 */

 void gapc_smp_op_cleanup(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // Release the pairing information structure
    if (p_con->smp.pair != NULL)
    {
        ke_free(p_con->smp.pair);
        p_con->smp.pair = NULL;
    }

    // Stop the timeout timer if needed
    gapc_smp_trans_timer_stop(conidx);

    // Reset the internal state
    p_con->smp.state = GAPC_SMP_STATE_RESERVED;
}

 void gapc_smp_create(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    // Initialize timer for connection
    gapc_sdt_prepare(&(p_con->smp.trans_timer),       conidx, GAPC_SDT_SMP);
    gapc_sdt_prepare(&(p_con->smp.rep_attempt_timer), conidx, GAPC_SDT_SMP);

    // assign a channel to L2CAP transaction
    l2cap_chan_fix_register(conidx, L2CAP_CID_SECURITY, L2CAP_SMP_MTU, &gapc_smp_chan_cb, &(p_con->smp.chan_lid));

    ASSERT_ERR(p_con->smp.chan_lid != L2CAP_INVALID_CHAN_LID);
}

/*
 * TASK Message Handlers
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handles request to Start a bonding procedure.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
 int gapc_bond_cmd_handler(ke_msg_id_t const msgid, struct  gapc_bond_cmd *param, ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_BOND, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_SMP, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        uint8_t status = GAP_ERR_NO_ERROR;

        #if (BLE_CENTRAL)
        // check connection role.
        if(gapc_get_role(conidx) == ROLE_MASTER)
        {
            // request GAPC_SMP to start pairing
            status = gapc_smp_pairing_start(conidx, &(param->pairing));
        }
        else
        #endif // (BLE_CENTRAL)
        {
            #if (BLE_PERIPHERAL)
            // internal
            if(dest_id == src_id)
            {
                // internally handle the pairing request as a BOND command
                gapc_smp_pairing_req_handler(conidx, &(param->pairing));
            }
            else
            {
                /* command supported only by master of the connection. */
                status = GAP_ERR_NOT_SUPPORTED;
            }
            #endif // (BLE_PERIPHERAL)
        }

        // check if pairing has been aborted
        if(status != GAP_ERR_NO_ERROR)
        {
            gapc_send_complete_evt(conidx, GAPC_OP_SMP, status);
        }
    }

    return msg_status;
}

/**
 ****************************************************************************************
 * @brief Handle reception of application confirmation for bonding procedure.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_bond_cfm_handler(ke_msg_id_t const msgid, struct gapc_bond_cfm *cfm,
                          ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Returned message status
    int msg_status = KE_MSG_CONSUMED;
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    // check if message can be proceed
    if(state != GAPC_FREE)
    {
        uint8_t status = GAP_ERR_NO_ERROR;

        switch(cfm->request)
        {
            case GAPC_PAIRING_RSP:
            {
                status = gapc_smp_pairing_rsp(conidx, cfm->accept, &(cfm->data.pairing_feat));
            }
            break;
			#if (MIN_STACK)
            // Connection signature resolving key provided
            case GAPC_CSRK_EXCH:
            {
                status = gapc_smp_pairing_csrk_exch(conidx, &(cfm->data.csrk));
            }
            break;
			#endif // (MIN_STACK)
            // Temporary Key exchange
            case GAPC_TK_EXCH:
            {
                status = gapc_smp_pairing_tk_exch(conidx, cfm->accept, &(cfm->data.tk));
            }
            break;

            // Long Term Key exchange
            case GAPC_LTK_EXCH:
            {
                status = gapc_smp_pairing_ltk_exch(conidx, &(cfm->data.ltk));
            }
            break;

            // Identity Resolving Key exchange
            case GAPC_IRK_EXCH:
            {
                status = gapc_smp_pairing_irk_exch(conidx, &(cfm->data.irk.irk), &(cfm->data.irk.addr));
            }
            break;
			#if (MIN_STACK)
            case GAPC_OOB_EXCH:
            {
                status = gapc_smp_pairing_oob_exch(conidx, cfm->accept, &(cfm->data.oob));
            }
            break;
			
            case GAPC_NC_EXCH :
            {
                status = gapc_smp_pairing_nc_exch(conidx,cfm->accept);
            }
            break;
			#endif // (MIN_STACK)
            // no break;
            default: /* Do nothing and ignore message */ break;
        }

        if ((status != GAP_ERR_NO_ERROR) && (gapc_env.p_con[conidx]->smp.state != GAPC_SMP_STATE_RESERVED))
        {
            // Send the Pairing Failed PDU to the peer device
            gapc_smp_pair_fail_send(conidx, status);
            // Inform the HL that an error has occurred.
            gapc_smp_pairing_end(conidx, gapc_get_role(conidx), GAPC_SMP_ERR_TO_HL_ERR(LOC, status), true);
        }
    }

    return msg_status;
}

/**
 ****************************************************************************************
 * @brief Handles request to Start an Encryption procedure.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
 int gapc_encrypt_cmd_handler(ke_msg_id_t const msgid, struct  gapc_encrypt_cmd *param,
                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_ENCRYPT, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_SMP, param, supp_ops);

    if(msg_status == KE_MSG_NO_FREE)
    {
        uint8_t status = GAP_ERR_NO_ERROR;

        #if (BLE_CENTRAL)
        // check connection role.
        if(gapc_get_role(conidx) == ROLE_MASTER)
        {
            // use GAPC_SMP to start encryption
            status = gapc_smp_encrypt_start(conidx, &(param->ltk));
        }
        else
        #endif // (BLE_CENTRAL)
        {
            #if (BLE_PERIPHERAL)
            // internal
            if(dest_id == src_id)
            {
                // internally handle the encryption request as an ENCRYPT command
                gapc_smp_encrypt_start_handler(conidx, &(param->ltk));
            }
            else
            {
                /* command supported only by master of the connection. */
                status = GAP_ERR_NOT_SUPPORTED;
            }
            #endif // (BLE_PERIPHERAL)
        }

        // check if pairing has been aborted
        if(status != GAP_ERR_NO_ERROR)
        {
            gapc_send_complete_evt(conidx, GAPC_OP_SMP, status);
        }
    }

    return msg_status;
}

#if (BLE_PERIPHERAL)

/**
 ****************************************************************************************
 * @brief Handle reception of application confirmation for encryption procedure.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_encrypt_cfm_handler(ke_msg_id_t const msgid, struct gapc_encrypt_cfm *cfm,
                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Returned message status
    int msg_status = KE_MSG_CONSUMED;
    // Current process state
    uint8_t state = ke_state_get(dest_id);
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);

    // check if message can be proceed
    if((state != GAPC_FREE) && (gapc_get_role(conidx) == ROLE_SLAVE))
    {
        gapc_smp_encrypt_cfm(conidx, cfm->found, &(cfm->ltk), cfm->key_size);
    }

    return msg_status;
}

/**
 ****************************************************************************************
 * @brief Handles request to start security request procedure.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
 int gapc_security_cmd_handler(ke_msg_id_t const msgid, struct  gapc_security_cmd *param,
                              ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = {GAPC_SECURITY_REQ, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_SMP, param, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        uint8_t status;

        // check connection role.
        if(gapc_get_role(conidx) == ROLE_SLAVE)
        {
            // use GAPC_SMP to send security request
            status = gapc_smp_security_req_send(conidx, param->auth);
        }
        else
        {
            /* command supported only by slave of the connection. */
            status = GAP_ERR_NOT_SUPPORTED;
        }

        // check if request should be aborted
        if(status != GAP_ERR_NO_ERROR)
        {
            gapc_send_complete_evt(conidx, GAPC_OP_SMP, status);
        }
    }

    return msg_status;
}
#endif // (BLE_PERIPHERAL)

#if (BLE_SEC_CON)
/**
 ****************************************************************************************
 * @brief Handles Public Key Value result
 *
 * @param[in] msg_id    Id of the message received.
 * @param[in] p_param   Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapm_smpc_pub_key_ind_handler(ke_msg_id_t const msg_id, struct gapm_pub_key_ind* p_param,
                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if (ke_state_get(dest_id) != GAPC_FREE)
    {
        // Recover connection index
        uint8_t conidx = KE_IDX_GET(dest_id);
        gapc_con_t* p_con = gapc_env.p_con[conidx];

        if (p_con->smp.state == GAPC_SMP_SC_W4_LOC_PUBLIC_KEY)
        {
            uint8_t i;

            ASSERT_ERR(p_con->smp.pair != NULL);

            // Stored The local Public Key X and Y co-ordinates.
            memcpy(&(p_con->smp.pair->local_public_key.x[0]), &(p_param->pub_key_x[0]), GAPC_SMP_PUBLIC_KEY_256_COORD_LEN);
            memcpy(&(p_con->smp.pair->local_public_key.y[0]), &(p_param->pub_key_y[0]), GAPC_SMP_PUBLIC_KEY_256_COORD_LEN);

            {
                l2cap_smp_public_key_t pdu =
                {
                        .code   = L2CAP_SMP_PUBLIC_KEY_OPCODE,
                };

                // Note - the Public Key is transmitted Least Significant Octet First
                for (i = 0 ; i < 32 ; i++)
                {
                    pdu.x[i] = p_param->pub_key_x[i];
                    pdu.y[i] = p_param->pub_key_y[i];
                }

                gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);
            }

            #if (BLE_PERIPHERAL)
            if (gapc_get_role(conidx) == ROLE_SLAVE)
            {
                // Generate DH key with public key received from peer device
                gapc_smp_send_gen_dh_key_cmd(conidx, &(p_con->smp.pair->peer_public_key.x[0]),
                                                     &(p_con->smp.pair->peer_public_key.y[0]));

                // Next State is dependent on the Association Model.
                switch(p_con->smp.pair->pair_method)
                {
                    case GAPC_SMP_METH_JW:
                    case GAPC_SMP_METH_NC:
                    {
                        SETB(p_con->smp.pair->info, GAPC_SMP_APP_DATA_RX, true);

                        // Start the generation of a Random number Nb
                        p_con->smp.state = GAPC_SMP_W4_COMP_LOC_CONFIRM;
                        gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND);
                    } break;

                    case GAPC_SMP_METH_PK:
                    {
                        // Send a TK request to the HL - Assume Passkey is generated by Application if needed
                        gapc_smp_send_pairing_req_ind(conidx, GAPC_TK_EXCH);
                        p_con->smp.state = GAPC_SMP_W4_PAIRING_CONFIRM;

                    } break;

                    case GAPC_SMP_METH_OOB :
                    {
                        p_con->smp.state = GAPC_SMP_W4_PAIRING_RAND;

                        // OOB Data Present
                        if (p_con->smp.pair->pair_rsp_feat.oob == GAP_OOB_AUTH_DATA_PRESENT)
                        {
                            // Start the generation of a Random number R
                            gapc_smp_generate_rand(conidx, GAPC_SMP_COMP_LOC_RAND_R);
                        }
                        else
                        {
                            // Set the local commitment = 0
                            memset(&p_con->smp.pair->local_r[0], 0, 16);
                            memset(&p_con->smp.pair->conf_value, 0, 16);

                            gapc_smp_send_pairing_req_ind(conidx, GAPC_OOB_EXCH);
                        }
                    } break;

                    default: {/*  Nothing to do */ } break;
                }
            }
            else
            #endif // (BLE_PERIPHERAL)
            {
                #if (BLE_CENTRAL)
                p_con->smp.state = GAPC_SMP_SC_W4_REM_PUBLIC_KEY;
                #endif // (BLE_CENTRAL)
            }
        }
        // else ignore
    }

    return (KE_MSG_CONSUMED);
}
#endif // (BLE_SEC_CON)

/**
 ****************************************************************************************
 * @brief Handles DH_KEY request
 * @param[in] msgid     Id of the message received.
 * @param[in] req       Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 #if (MIN_STACK)
 int gapc_gen_dh_key_ind_handler(ke_msg_id_t const msgid, struct gapm_gen_dh_key_ind *param,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if (ke_state_get(dest_id) != GAPC_FREE)
    {
        gapc_smp_handle_dh_key_check_complete(conidx,param->result);
    }
    return (KE_MSG_CONSUMED);
}
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Handles Keypress notification request
 * @param[in] msgid     Id of the message received.
 * @param[in] req       Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
#if (MIN_STACK)
 int gapc_key_press_notification_cmd_handler(ke_msg_id_t const msgid, struct gapc_key_press_notif_cmd *param,
                                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Index
    uint8_t conidx = KE_IDX_GET(dest_id);
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    int msg_status = KE_MSG_CONSUMED;
    if (ke_state_get(dest_id) != GAPC_FREE)
    {
        // list of handler supported operations
        enum gapc_operation supp_ops[] = {GAPC_KEY_PRESS_NOTIFICATION, GAPC_NO_OP};

        // check if operation can be executed
        msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, param, supp_ops);

        // Operation can be handled
        if(msg_status == KE_MSG_NO_FREE)
        {
            l2cap_smp_keypress_ntf_t pdu =
            {
                    .code     = L2CAP_SMP_KEYPRESS_NTF_OPCODE,
                    .ntf_type = param->notification_type,
            };

            gapc_smp_pdu_send(conidx, (l2cap_smp_pdu_t*) &pdu);

            // Check if we are waiting the TK (Pairing procedure on going)
            if ((p_con->smp.state > GAPC_SMP_STATE_RESERVED) && (p_con->smp.state < GAPC_SMP_W4_ENC_LTK))
            {
                // check if transaction timer must be restarted
                if(GETB(p_con->smp.timer_state, GAPC_SMP_TIMER_TIMEOUT))
                {
                    gapc_smp_trans_timer_start(conidx);
                }
            }
            else
            {
                ASSERT_ERR(0);
            }
        }
    }
    return msg_status;
}
#endif // (MIN_STACK)
/**
 ****************************************************************************************
 * @brief Handles Encryption Start request from HL (when LTK is known).
 * @param[in] msgid     Id of the message received.
 * @param[in] req       Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int gapc_smp_gapm_cmp_evt_handler(ke_msg_id_t const msgid, struct gapm_cmp_evt *param,
                                  ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if (ke_state_get(dest_id) != GAPC_FREE)
    {
        // Index
        uint8_t conidx = KE_IDX_GET(dest_id);
        if ((param->status != GAP_ERR_NO_ERROR) && (gapc_get_operation(conidx, GAPC_OP_SMP) == GAPC_BOND))
        {
            uint8_t status = (param->operation == GAPM_GEN_DH_KEY)
                           ? L2CAP_SMP_ERR_DHKEY_CHECK_FAILED
                           : L2CAP_SMP_ERR_UNSPECIFIED_REASON;

            // inform that pairing failed
            gapc_smp_pair_fail_send(conidx, status);
            // stop pairing
            gapc_smp_pairing_end(conidx, gapc_get_role(conidx), GAPC_SMP_ERR_TO_HL_ERR(LOC, status), true);
        }
    }

    return (KE_MSG_CONSUMED);
}


/*
 * HCI Message Handlers
 ****************************************************************************************
 */

#if (BLE_CENTRAL)
/**
 ****************************************************************************************
 * @brief Handles common command status events from HCI.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] event     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_SMP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_en_enc_stat_evt_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Connection Index
    uint8_t conidx = KE_IDX_GET(dest_id);

    if (ke_state_get(dest_id) != GAPC_FREE)
    {
        /*
         * The HCI command status event is sent by the LL upon reception of the HCI_LE_START_ENC_CMD
         */
        if (event->status != CO_ERROR_NO_ERROR)
        {
            // Encryption has not be started due to an error in LL
            ASSERT_ERR(gapc_get_operation(conidx, GAPC_OP_SMP) == GAPC_ENCRYPT);
            gapc_send_complete_evt(conidx, GAPC_OP_SMP, RW_ERR_HCI_TO_HL(event->status));
        }
    }

    return (KE_MSG_CONSUMED);
}
#endif //(BLE_CENTRAL)

#if (BLE_PERIPHERAL)
/**
 ****************************************************************************************
 * @brief Handles long term key request from link layer.
 * Link layer checks if host has long term key corresponding to the given EDIV and Rand.
 * Only a slave can receive this event,
 * It is due to session encryption procedure started by Master.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] event     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_SMP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_le_ltk_request_evt_handler(ke_msg_id_t const msgid, struct hci_le_ltk_request_evt const *param,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Recover connection index
    uint8_t conidx = gapc_get_conidx(param->conhdl);
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    if (conidx != GAP_INVALID_CONIDX)
    {
        // Master started encryption with LTK
        if (gapc_get_operation(conidx, GAPC_OP_SMP) != GAPC_BOND)
        {
            // generate a local encrypt command to update correctly internal state machine
            struct gapc_encrypt_cmd *cmd = KE_MSG_ALLOC(GAPC_ENCRYPT_CMD,
                                                        KE_BUILD_ID(TASK_GAPC, conidx), dest_id,
                                                        gapc_encrypt_cmd);
            cmd->operation = GAPC_ENCRYPT;
            cmd->ltk.ediv = param->ediv;
            memcpy(&cmd->ltk.randnb, &param->rand, sizeof(struct rand_nb));

            ke_msg_send(cmd);
        }
        // Master started encryption with STK
        else
        {
            if(GETB(p_con->fields, GAPC_SC_EN) && (p_con->smp.state == GAPC_SMP_W4_ENC_SC_LTK))
            {
                gapc_smp_send_ltk_req_rsp(conidx, true, &p_con->smp.pair->key.key[0]);
            }
            else if (!GETB(p_con->fields, GAPC_SC_EN) && (p_con->smp.state == GAPC_SMP_W4_ENC_STK))
            {
                // Calculate STK
                gapc_smp_generate_stk(conidx, ROLE_SLAVE);
            }
            else
            {
                // Reject Encryption
                gapc_smp_send_ltk_req_rsp(conidx, false, NULL);
                // inform that pairing failed
                gapc_smp_pair_fail_send(conidx, L2CAP_SMP_ERR_UNSPECIFIED_REASON);
                // stop pairing
                gapc_smp_pairing_end(conidx, gapc_get_role(conidx), GAPC_SMP_ERR_TO_HL_ERR(LOC, L2CAP_SMP_ERR_UNSPECIFIED_REASON), true);
            }
        }
    }

    //message is consumed
    return (KE_MSG_CONSUMED);
}
#endif //(BLE_PERIPHERAL)

/**
 ****************************************************************************************
 * @brief Handles the HCI encryption change event.
 *        This event with Ok status will symbolize the end of the link encryption session
 *        for a link that was not encrypted to start with.
 *        It can arrive in two cases
 *         - the un-encrypted link is encrypted with STK after pairing
 *         - the un-encrypted link is encrypted with LTK using existing LTK, wo pairing
 * Both slave and master receive this event, after which, if status OK and no TKDP,
 * they send the host an ENC_STARTED_IND.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] event     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_enc_chg_evt_handler(ke_msg_id_t const msgid, struct hci_enc_change_evt const *param,
                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint8_t conidx = gapc_get_conidx(param->conhdl);

    if (conidx != GAP_INVALID_CONIDX)
    {
        gapc_smp_handle_enc_change_evt(conidx, gapc_get_role(conidx), param->status);
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles the HCI encryption key refresh event.
 *        This event with Ok status will symbolize the end of the link encryption session
 *        with a new key . This can arrive in two cases:
 *         - the pairing and encryption using STK was done on an already encrypted link
 *         - the link encrypted under STK is re-encrypted using LTK.
 *        Any different status will be signaled to the Host as error in encrypting the link.
 * Both slave and master receive this event, after which, if encryption successful,
 * they send the host an ENC_STARTED_IND.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] event     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 int hci_enc_key_refr_evt_handler(ke_msg_id_t const msgid, struct hci_enc_key_ref_cmp_evt const *param,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint8_t conidx = gapc_get_conidx(param->conhdl);

    if (conidx != GAP_INVALID_CONIDX)
    {
        gapc_smp_handle_enc_change_evt(conidx, gapc_get_role(conidx), param->status);
    }

    return (KE_MSG_CONSUMED);
}

#endif //(BLE_CENTRAL || BLE_PERIPHERAL)
#endif //BLE_HOST_SUPPORT_SMP
#endif //BLE_HOST_PRESENT

/// @} GAPC_SMP_API
