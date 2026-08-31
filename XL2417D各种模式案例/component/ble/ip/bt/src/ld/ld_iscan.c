/**
****************************************************************************************
*
* @file ld_iscan.c
*
* @brief LD Inquiry Scan source code
*
* Copyright (C) RivieraWaves 2009-2015
*
****************************************************************************************
*/

/**
 ****************************************************************************************
 * @addtogroup LDISCAN
 * @ingroup LD
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"    // stack configuration

#include <string.h>

#include "co_utils.h"
#include "co_math.h"

#include "arch.h"
#include "ke_mem.h"
#include "rwip.h"

#include "ld.h"             // link driver API
#include "ld_util.h"        // link driver utilities
#include "ld_int.h"         // link driver internal

#include "dbg.h"

#include "sch_arb.h"            // Scheduling Arbiter
#include "sch_prog.h"           // Scheduling Programmer
#include "sch_slice.h"          // Scheduling Slicer

#include "reg_btcore.h"         // BT core registers
#include "reg_em_bt_cs.h"       // BT EM Control Structure
#include "reg_em_bt_txdesc.h"   // BT EM TX descriptors


/*
 * DEFINES
 *****************************************************************************************
 */

/// Minimum scheduling delay threshold where SW tries to advance the schedule (in BT slots)
#define LD_ISCAN_EVT_DELAY_RESCHED_MIN        30

/// Inquiry scan event automatic rescheduling attempts
#define LD_ISCAN_EVT_AUTO_RESCHED_ATT   4

/// MAX_RAND value used for random back-off
#define LD_ISCAN_MAX_RAND            1023

/// Inquiry Scan event states
enum ISCAN_EVT_STATE
{
    ISCAN_EVT_WAIT,
    ISCAN_EVT_ACTIVE,
    ISCAN_EVT_END,
};

/// Interlace Scan state
enum iscan_inter_state
{
    ISCAN_INTER_WIN0,
    ISCAN_INTER_WIN1,
    ISCAN_INTER_OFF,
};


/*
 * STRUCTURE DEFINITION
 *****************************************************************************************
 */

/// LD ISCAN EIR data information
struct ld_iscan_eir_info
{
    /**
     * FEC_Required
     *
     * 0x00 FEC is not required.
     * 0x01 FEC is required.
     */
    uint8_t fec_req;

    ///Extended_Inquiry_Response length in bytes
    uint8_t eir_len;

    /// Extended_Inquiry_Response packet type
    uint8_t eir_pkt_type;
};

/// LD ISCAN environment structure
struct ld_iscan_env_tag
{
    /// Inquiry scan event
    struct sch_arb_elt_tag evt;

    #if RW_BT_MWS_COEX // Generalized Interlaced Scan Support
    /// bit mask for X input to inquiry scan of MWS occupied channels
    uint32_t mwscoex_xi_mask;
    #endif // RW_BT_MWS_COEX

    /// Remaining slots in current scan window (in 625us BT slots)
    uint32_t win_rem_slots;
    /// LAP to be used for the access code construction (GIAC or DIAC)
    struct lap lap;
    /// State
    uint8_t state;
    /// Amount of time between consecutive inquiry scans in slots (625 us)
    uint16_t iscan_intv;
    /// Amount of time for the duration of the inquiry scan in slots (625 us)
    uint16_t iscan_win;
    /// Interlace scan state (1st window, 2nd window, or no interlace scan)
    uint8_t interlace_state;
    /// Page scan repetition mode
    uint8_t pscan_rep_mode;
    /// Phase in the inquiry scan hop sequence (BB:8.4.3)
    uint8_t phase_offset;
};

/*
 * VARIABLE DEFINITION
 *****************************************************************************************
 */

/// LD ISCAN EIR data information
__STATIC struct ld_iscan_eir_info ld_iscan_eir;

/// LD ISCAN environment variable
__STATIC struct ld_iscan_env_tag* ld_iscan_env;


/*
 * LOCAL FUNCTIONS DECLARATION
 *****************************************************************************************
 */

__STATIC void ld_iscan_frm_cbk(uint32_t timestamp, uint32_t dummy, uint8_t irq_type);
#if RW_BT_MWS_COEX
__STATIC uint8_t ld_iscan_mwscoex_xi_get(uint8_t xi_nom);
#endif //RW_BT_MWS_COEX


/*
 * LOCAL FUNCTIONS DEFINITION
 *****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Cleanup iscan environment
 ****************************************************************************************
 */
__STATIC void ld_iscan_cleanup(void)
{
    // Remove permission/status of CS as now unused
    DBG_MEM_PERM_SET((const void*)(REG_EM_BT_CS_BASE_ADDR + REG_EM_BT_CS_ADDR_GET(EM_BT_CS_ISCAN_INDEX)), REG_EM_BT_CS_SIZE, false, false, false);

    // Free event memory
    ke_free(ld_iscan_env);
    ld_iscan_env = NULL;
}

/**
 ****************************************************************************************
 * @brief Program the activity
 ****************************************************************************************
 */
__STATIC void ld_iscan_prog(uint32_t clock)
{
    // Point to parameters
    struct ld_iscan_env_tag* iscan_par = ld_iscan_env;
    struct sch_arb_elt_tag* evt = &iscan_par->evt;
    uint8_t cs_idx = EM_BT_CS_ISCAN_INDEX;

    // Check to not exceed the maximum value supported by HW
    uint32_t max_win_len_hs = co_min(2*iscan_par->win_rem_slots, (EM_BT_RXWINSZ_MASK >> EM_BT_RXWINSZ_LSB));

    // Prepare CS
    em_bt_wincntl_pack(cs_idx, 1, (max_win_len_hs + 1) >> 1);

    {
        // Push the programming to SCH PROG
        struct sch_prog_params prog_par;
        prog_par.frm_cbk         = &ld_iscan_frm_cbk;
        prog_par.time.hs         = evt->time.hs;
        prog_par.time.hus        = 0;
        prog_par.cs_idx          = cs_idx;
        prog_par.dummy           = cs_idx;
        prog_par.bandwidth       = evt->duration_min;
        prog_par.prio_1          = evt->current_prio;
        prog_par.prio_2          = 0;
        prog_par.prio_3          = rwip_priority[RWIP_PRIO_PSCAN_1ST_PKT_IDX].value;
        prog_par.pti_prio        = BT_PTI_INQRES_IDX;
        prog_par.add.bt.frm_type = SCH_BT_FRAME_TYPE_NORMAL;
        prog_par.mode            = SCH_PROG_BT;
        sch_prog_push(&prog_par);
    }
}

/**
 ****************************************************************************************
 * @brief Handle event start notification
 ****************************************************************************************
 */
__STATIC void ld_iscan_evt_start_cbk(struct sch_arb_elt_tag* evt)
{
    DBG_SWDIAG(INQ, ISCAN_EVT_START, 1);

    ASSERT_ERR((&(ld_iscan_env->evt)) == evt);

    if(evt != NULL)
    {
        // Point to parameters
        struct ld_iscan_env_tag* iscan_par = ld_iscan_env;

        // Program inquiry scan
        ld_iscan_prog(evt->time.hs);

        // Move state
        iscan_par->state = ISCAN_EVT_ACTIVE;
    }
    else
    {
        ASSERT_ERR(0);
    }

    DBG_SWDIAG(INQ, ISCAN_EVT_START, 0);
}

/**
 ****************************************************************************************
 * @brief Handle event canceled notification
 ****************************************************************************************
 */
__STATIC void ld_iscan_evt_canceled_cbk(struct sch_arb_elt_tag* evt)
{
    DBG_SWDIAG(INQ, ISCAN_EVT_CANCELED, 1);

    ASSERT_ERR((&(ld_iscan_env->evt)) == evt);

    if(evt != NULL)
    {
        // Check inquiry scan end
        if(ld_iscan_env->state == ISCAN_EVT_END)
        {
            // Free event memory
            ld_iscan_cleanup();
        }
        else
        {
            // Increment priority
            evt->current_prio += RWIP_PRIO_INC(RWIP_PRIO_ISCAN_DFT_IDX);

            // Reload the automatic rescheduling attempts
            SCH_ARB_ASAP_STG_RESCHED_ATT_SET(evt, LD_ISCAN_EVT_AUTO_RESCHED_ATT);

            // Reschedule ASAP
            if (sch_arb_insert(evt) != SCH_ARB_ERROR_OK)
            {
                ASSERT_ERR(0);
            }
            else
            {
                ld_iscan_env->state = ISCAN_EVT_WAIT;
            }
        }
    }
    else
    {
        ASSERT_ERR(0);
    }

    DBG_SWDIAG(INQ, ISCAN_EVT_CANCELED, 0);
}

/**
 ****************************************************************************************
 * @brief Handle frame interrupt
 ****************************************************************************************
 */
__STATIC void ld_iscan_frm_isr(uint32_t timestamp)
{
    DBG_SWDIAG(INQ, ISCAN_FRM_ISR, 1);

    if(ld_iscan_env != NULL)
    {
        // Point to parameters
        struct sch_arb_elt_tag* evt = &(ld_iscan_env->evt);
        struct ld_iscan_env_tag* iscan_par = ld_iscan_env;

        // Remove event
        sch_arb_remove(evt, true);

        // Check inquiry scan end
        if(iscan_par->state == ISCAN_EVT_END)
        {
            // Free event memory
            ld_iscan_cleanup();
        }
        else
        {
            uint32_t clock = ld_read_clock();
            uint8_t cs_idx = EM_BT_CS_ISCAN_INDEX;

            // Check if ID has been received
            if (em_bt_rxbit_frrxok_getf(EM_BT_CS_ISCAN_INDEX) && em_bt_aclrxstat_rxid_getf(EM_BT_CS_ISCAN_INDEX))
            {
                // Reload a new window
                iscan_par->win_rem_slots = iscan_par->iscan_win;

                // Apply a random back-off period
                uint16_t rand = CO_MOD(co_rand_word(), LD_ISCAN_MAX_RAND);
                evt->time.hs = CO_ALIGN4_HI(CLK_ADD_2(clock, 2*rand));

                // Increment the phase in the inquiry hop sequence
                iscan_par->interlace_state = ISCAN_INTER_WIN0;
                iscan_par->phase_offset++;

                // Register the scan window as active to scheduling parameters
                sch_slice_bg_add(BT_ISCAN);
            }
            else
            {
                int32_t effective_slots = CLK_SUB(clock, timestamp) >> 1;

                if(effective_slots <= iscan_par->win_rem_slots)
                {
                    // Subtract the number of effective scanning slots
                    iscan_par->win_rem_slots -= effective_slots;
                }
                else
                {
                    iscan_par->win_rem_slots = 0;
                }

                // Check if current inquiry scan window is finished
                if(iscan_par->win_rem_slots == 0)
                {
                    // The delay and frequency of the next window depends on the interlace scan state
                    switch (iscan_par->interlace_state)
                    {
                        case ISCAN_INTER_WIN0:
                        {
                            // Increment the phase in the inquiry hop sequence by the interlace offset
                            iscan_par->interlace_state = ISCAN_INTER_WIN1;

                            #if RW_BT_MWS_COEX // Generalized Interlaced Scan Support - enabled for ISCAN_INTER_WIN1
                            if ((ld_mws_inactivity_duration_get()<<3) < iscan_par->iscan_win) // 5ms units * 8 < iscan_win slots
                            {
                                // Control for hop system in generalized interlaced scan: (CLKN16:12 + interlace offset) mod 32
                                uint32_t clk_16to12 = (ld_read_clock() >> 12) & 0x1F;
                                uint8_t Xi = ld_iscan_mwscoex_xi_get((clk_16to12 + iscan_par->phase_offset + INTERLACE_OFFSET_DFT) & 0x1F);
                                iscan_par->phase_offset = (32 + Xi - clk_16to12) & 0x1F;
                            }
                            else
                            #endif // RW_BT_MWS_COEX
                            {
                                iscan_par->phase_offset += INTERLACE_OFFSET_DFT;
                            }

                            // Register the scan window as active to scheduling parameters
                            sch_slice_bg_add(BT_ISCAN);
                        }
                        break;
                        case ISCAN_INTER_WIN1:
                        {
                            // Clear the phase in the inquiry hop sequence
                            iscan_par->interlace_state = ISCAN_INTER_WIN0;
                            iscan_par->phase_offset = 0;
                        } // No break
                        case ISCAN_INTER_OFF:
                        {
                            // Add scan window period
                            int32_t delay = iscan_par->iscan_intv - iscan_par->iscan_win;
                            evt->time.hs = CO_ALIGN4_HI(CLK_ADD_2(clock, 2*delay));

                            // Unregister the scan window from scheduling parameters
                            sch_slice_bg_remove(BT_ISCAN);
                        }
                        break;
                        default:
                        {
                            ASSERT_ERR(0);
                        }
                        break;
                    }

                    // Reload window length
                    iscan_par->win_rem_slots = iscan_par->iscan_win;
                }
                else
                {
                    // Register the scan window as active to scheduling parameters
                    sch_slice_bg_add(BT_ISCAN);
                }
            }

            // Update clock offset (used for the inquiry hopping sequence)
            em_bt_clkoff0_setf(cs_idx, (iscan_par->phase_offset << 12) & EM_BT_CLKOFF0_MASK);
            em_bt_clkoff1_setf(cs_idx, (iscan_par->phase_offset << 12) >> 16);

            // Restore original priority
            evt->current_prio = rwip_priority[RWIP_PRIO_ISCAN_DFT_IDX].value;
            evt->duration_min = co_min(2*iscan_par->win_rem_slots*SLOT_SIZE, sch_slice_params.scan_evt_dur);

            // Check if scan window should be post-poned after ongoing foreground process
            if((sch_slice_params.fg_end_ts != LD_CLOCK_UNDEF) && CLK_DIFF(evt->time.hs, 2*sch_slice_params.fg_end_ts) > 0)
            {
                evt->time.hs = CLK_ADD_2(sch_slice_params.fg_end_ts, 4);
            }

            // Try reschedule
            if (sch_arb_insert(evt) == SCH_ARB_ERROR_OK)
            {
                iscan_par->state = ISCAN_EVT_WAIT;
            }
            else
            {
                ASSERT_ERR(0);
            }
        }
    }
    else
    {
        ASSERT_ERR(0);
    }

    DBG_SWDIAG(INQ, ISCAN_FRM_ISR, 0);
}

/**
 ****************************************************************************************
 * @brief Handle frame interrupt notification
 ****************************************************************************************
 */
__STATIC void ld_iscan_frm_cbk(uint32_t timestamp, uint32_t dummy, uint8_t irq_type)
{
    ASSERT_INFO(dummy == EM_BT_CS_ISCAN_INDEX, dummy, irq_type);

    switch(irq_type)
    {
        case SCH_FRAME_IRQ_EOF:
        case SCH_FRAME_IRQ_EOF_ABORT:
        {
            ld_iscan_frm_isr(timestamp);
        }
        break;
        case SCH_FRAME_IRQ_SKIP:
        {
            // Point to parameters
            struct sch_arb_elt_tag* evt = &(ld_iscan_env->evt);

            // Remove event
            sch_arb_remove(evt, true);

            // Invoke event cancel callback
            ld_iscan_evt_canceled_cbk(evt);
        }
        break;
        default:
        {
            ASSERT_INFO(0, dummy, irq_type);
        }
        break;
    }
}

#if RW_BT_MWS_COEX // Generalized Interlaced Scan Support
/**
 ****************************************************************************************
 * @brief Get a suitable X-input for inquiry scan based on MWS mask
 ****************************************************************************************
 */
__STATIC uint8_t ld_iscan_mwscoex_xi_get(uint8_t xi_nom)
{
    uint32_t iscan_mask;
    uint8_t xi;

    // search higher bits for suitable X input
    iscan_mask = ld_iscan_env->mwscoex_xi_mask >> xi_nom;
    for (xi = xi_nom; (iscan_mask & BIT0) && (xi < 32); xi++)
    {
        iscan_mask >>= 1;
    }

    if (xi == 32) // searched all higher bits
    {
        //search lower bits for suitable X input
        iscan_mask = ld_iscan_env->mwscoex_xi_mask;
        for (xi = 0; (iscan_mask & BIT0) && (xi <= xi_nom); xi++)
        {
            iscan_mask >>= 1;
        }
    }

    return xi;
}
#endif // RW_BT_MWS_COEX

/*
 * EXPORTED FUNCTIONS DEFINITION
 *****************************************************************************************
 */

void ld_iscan_init(void)
{
    struct eir eir_zeros;

    ld_iscan_env = NULL;

    // The initial value of the inquiry response data is all zero octets
    memset(&eir_zeros, 0, sizeof(struct eir));
    em_wr(&eir_zeros, EM_BT_EIRTXBUF_OFFSET, EIR_DATA_SIZE);
}

void ld_iscan_reset(void)
{
    struct eir eir_zeros;

    // Check if inquiry scan is active
    if(ld_iscan_env != NULL)
    {
        // Free event memory
        ke_free(ld_iscan_env);
        ld_iscan_env = NULL;
    }

    // The initial value of the inquiry response data is all zero octets
    // The extended inquiry response data is not preserved over a reset
    memset(&eir_zeros, 0, sizeof(struct eir));
    em_wr(&eir_zeros, EM_BT_EIRTXBUF_OFFSET, EIR_DATA_SIZE);
}

void ld_iscan_restart(void)
{
    // Check if inquiry scan is active
    if(ld_iscan_env != NULL)
    {
        // Point to parameters
        struct sch_arb_elt_tag* evt = &(ld_iscan_env->evt);
        struct ld_iscan_env_tag* iscan_par = ld_iscan_env;

        // Check if event is waiting
        if(iscan_par->state == ISCAN_EVT_WAIT)
        {
            uint32_t clock = ld_read_clock();

            if(CLK_DIFF(clock, evt->time.hs) > 2*LD_ISCAN_EVT_DELAY_RESCHED_MIN)
            {
                // Remove from schedule
                sch_arb_remove(evt, false);

                // Reschedule ASAP
                evt->time.hs = clock;
                sch_arb_insert(evt);
            }
        }
    }
}

uint8_t ld_iscan_start(struct ld_inquiry_scan_params* params)
{
    uint8_t status = CO_ERROR_COMMAND_DISALLOWED;

    // Check if inquiry scan is inactive
    if(ld_iscan_env == NULL)
    {
        // Allocate event
        ld_iscan_env = LD_ALLOC_EVT(ld_iscan_env_tag);

        if(ld_iscan_env != NULL)
        {
            uint32_t clock = ld_read_clock();
            bool eir = (ld_iscan_eir.eir_len > 0);
            uint8_t bch[LD_BCH_SIZE];
            uint8_t cs_idx = EM_BT_CS_ISCAN_INDEX;

            // Point to parameters
            struct sch_arb_elt_tag* evt = &(ld_iscan_env->evt);
            struct ld_iscan_env_tag* iscan_par = ld_iscan_env;

            LD_INIT_EVT(evt, ld_iscan_env_tag);

            // Set permission/status of CS as R/W but uninitialized
            DBG_MEM_PERM_SET((const void*)(REG_EM_BT_CS_BASE_ADDR + REG_EM_BT_CS_ADDR_GET(cs_idx)), REG_EM_BT_CS_SIZE, true, true, true);

            // Initialize event parameters (common part)
            evt->cb_cancel        = &ld_iscan_evt_canceled_cbk;
            evt->cb_start         = &ld_iscan_evt_start_cbk;
            evt->cb_stop          = NULL;
            evt->current_prio        = rwip_priority[RWIP_PRIO_ISCAN_DFT_IDX].value;
            SCH_ARB_ASAP_STG_SET(evt, SCH_ARB_FLAG_ASAP_NO_LIMIT, SCH_ARB_NO_PHASE, LD_ISCAN_EVT_AUTO_RESCHED_ATT, RWIP_PRIO_INC(RWIP_PRIO_ISCAN_DFT_IDX));

            // Initialize event parameters (inquiry scan part)
            iscan_par->lap               = params->lap;
            iscan_par->iscan_intv        = params->iscan_intv;
            iscan_par->iscan_win         = params->iscan_win;
            iscan_par->pscan_rep_mode    = params->page_scan_rep_mode;
            iscan_par->win_rem_slots     = iscan_par->iscan_win;
            iscan_par->interlace_state   = ISCAN_INTER_OFF;
            if((params->iscan_intv >= (2*params->iscan_win)) && (params->iscan_type == INTERLACED_SCAN))
            {
                iscan_par->interlace_state = ISCAN_INTER_WIN0;
            }

            // Compute the BCH with the BD Address (used for FHS for example)
            ld_util_bch_create(&iscan_par->lap.A[0] , &bch[0]);

            // Pack FHS
            ld_util_fhs_pk(EM_BT_ISCANFHSTXBUF_OFFSET, &ld_env.local_bch[0], eir, iscan_par->pscan_rep_mode, &ld_env.local_bd_addr, &ld_env.class_of_dev, 0, MANDATORY_PAGE_SCAN_MODE);

            // Set FHS Tx descriptor fields
            em_bt_txheader_pack(EM_BT_TXDESC_ISCANFHS_INDEX, 1, 1, 1, FHS_TYPE, 0);
            em_bt_txpheader_pack(EM_BT_TXDESC_ISCANFHS_INDEX, 0, FHS_PACKET_SIZE, 0, LLID_START);
            em_bt_txaclbufptr_setf(EM_BT_TXDESC_ISCANFHS_INDEX, 0);
            em_bt_txlmbufptr_setf(EM_BT_TXDESC_ISCANFHS_INDEX, EM_BT_ISCANFHSTXBUF_OFFSET);
            em_bt_txptr_pack(EM_BT_TXDESC_ISCANFHS_INDEX, 0, 0);

            if (eir)
            {
                // Set FHS descriptor next pointer
                em_bt_txptr_nextptr_setf(EM_BT_TXDESC_ISCANFHS_INDEX, REG_EM_ADDR_GET(BT_TXDESC, EM_BT_TXDESC_EIR_INDEX));

                // Set EIR Tx descriptor fields
                em_bt_txheader_pack(EM_BT_TXDESC_EIR_INDEX, 0, 0, 0, ld_iscan_eir.eir_pkt_type, 0);
                em_bt_txpheader_pack(EM_BT_TXDESC_EIR_INDEX, 0, ld_iscan_eir.eir_len, 0, LLID_START);
                em_bt_txaclbufptr_setf(EM_BT_TXDESC_EIR_INDEX, EM_BT_EIRTXBUF_OFFSET);
                em_bt_txlmbufptr_setf(EM_BT_TXDESC_EIR_INDEX, 0);
                em_bt_txptr_pack(EM_BT_TXDESC_EIR_INDEX, 0, REG_EM_ADDR_GET(BT_TXDESC, EM_BT_TXDESC_ISCANFHS_INDEX));
            }

            // Set control structure fields
            em_bt_frcntl_pack(cs_idx, 1 /*fpoll*/, 0 /*fmwspatt*/, RWIP_COEX_GET(INQRES, TXBSY), RWIP_COEX_GET(INQRES, RXBSY), RWIP_COEX_GET(INQRES, DNABORT), 0 /*samen*/, 1 /*lsam_dsb*/, EM_BT_CS_FMT_INQ_RSP);
            em_bt_bdaddr_setf(cs_idx, 0, (iscan_par->lap.A[1] << 8) | iscan_par->lap.A[0]);
            em_bt_bdaddr_setf(cs_idx, 1, (0 << 8) | iscan_par->lap.A[2]);
            em_bt_bdaddr_setf(cs_idx, 2, (0 << 8) | 0);
            em_bt_bch0_setf(cs_idx, (bch[1] << 8) | bch[0]);
            em_bt_bch1_setf(cs_idx, (bch[3] << 8) | bch[2]);
            em_bt_rxmaxbuf_bch2_pack(cs_idx, 0, bch[4] & EM_BT_BCH2_MASK);
            em_bt_pwrcntl_pack(cs_idx, /*fhen*/ 1, /*freq*/ 0, /*txpwr*/ INQ_RSP_TX_PWR);
            em_bt_linkcntl_pack(cs_idx, /*aknena*/ 0, /*afhena*/ 0, /*laap*/ 0, /*whdsb*/ 0, /*acledr*/ 0, /*aclltaddr*/ 0, /*linklbl*/ cs_idx);
            em_bt_txrxcntl_pack(cs_idx, /*rxthr*/ 0, /*rxeir*/ 0, /*rxbcry*/ 0, /*rxcrypt*/ 0, /*stopmod*/ 0, /*nullflt*/ 0, /*extpaen*/ 0, /*txeir*/ eir, /*txbcry*/ 0, /*txcrypt*/ 0);
            em_bt_txdescptr_setf(cs_idx, REG_EM_ADDR_GET(BT_TXDESC, EM_BT_TXDESC_ISCANFHS_INDEX));
            em_bt_acltxstat_pack(cs_idx, /*txtog*/ 0, /*txflush*/ 0, /*fcrc*/ 0, /*fnak*/ 0, /*rswitch*/ 0, /*waitack*/ 0, /*lastnull*/ 0, /*lasttxack*/ 0, /*lasttxseqn*/ 0);
            em_bt_clkoff0_setf(cs_idx, 0);
            em_bt_clkoff1_setf(cs_idx, 0);
            em_bt_loopcntl_pack(cs_idx, /*tonb*/ 1, /*attnb*/ 1);

            // Default clear other control
            em_bt_chmap0_set(cs_idx, 0);
            em_bt_chmap1_set(cs_idx, 0);
            em_bt_chmap2_set(cs_idx, 0);
            em_bt_chmap3_set(cs_idx, 0);
            em_bt_chmap4_set(cs_idx, 0);
            em_bt_maxfrmtime_set(cs_idx, 0);

            // Schedule event ASAP
            evt->time.hs = clock;
            evt->duration_min = co_min(2*iscan_par->win_rem_slots*SLOT_SIZE, sch_slice_params.scan_evt_dur);

            GLOBAL_INT_DISABLE();

            if (sch_arb_insert(evt) == SCH_ARB_ERROR_OK)
            {
                iscan_par->state = ISCAN_EVT_WAIT;
            }
            else
            {
                ASSERT_ERR(0);
            }

            GLOBAL_INT_RESTORE();

            status = CO_ERROR_NO_ERROR;
        }
        else
        {
            ASSERT_ERR(0);
        }
    }

    return (status);
}

uint8_t ld_iscan_stop(void)
{
    uint8_t status = CO_ERROR_COMMAND_DISALLOWED;

    GLOBAL_INT_DISABLE();

    if(ld_iscan_env != NULL)
    {
        // Point to parameters
        struct sch_arb_elt_tag* evt = &(ld_iscan_env->evt);
        struct ld_iscan_env_tag* iscan_par = ld_iscan_env;

        switch(iscan_par->state)
        {
            case ISCAN_EVT_WAIT:
            {
                // Remove event
                sch_arb_remove(evt, false);

                // Free event memory
                ld_iscan_cleanup();
            }
            break;

            case ISCAN_EVT_ACTIVE:
            {
                // Clear frame duration (in case the CS has not been prefetched yet)
                em_bt_wincntl_pack(EM_BT_CS_ISCAN_INDEX, 0, NORMAL_WIN_SIZE);

                // Abort inquiry scan
                bt_rwbtcntl_scan_abort_setf(1);

                // Move state
                iscan_par->state = ISCAN_EVT_END;
            }
            break;

            default:
            {
                // Nothing to do
            }
            break;
        }

        status = CO_ERROR_NO_ERROR;
    }

    GLOBAL_INT_RESTORE();

    return (status);
}

uint8_t ld_iscan_eir_set(uint8_t fec_req, const struct eir *eir_ptr)
{
    // Packet size table. Zeros are added for reserved packet and are needed to get the
    // packet size from the packet type flags
    const uint16_t pkt_size[16] =
    {
        0,
        0,
        0,
        DM1_PACKET_SIZE ,
        DH1_PACKET_SIZE ,
        0 ,
        0 ,
        0 ,
        DV_ACL_PACKET_SIZE,
        AUX1_PACKET_SIZE,
        DM3_PACKET_SIZE ,
        DH3_PACKET_SIZE ,
        0,
        0,
        DM5_PACKET_SIZE ,
        DH5_PACKET_SIZE
    };

    uint8_t status = CO_ERROR_NO_ERROR;
    uint8_t eir_len = 0;
    uint8_t eir_pkt_type = 0;
    uint8_t i = 0;

    if (fec_req > 1)
    {
        status = CO_ERROR_INVALID_HCI_PARAM;
    }
    else
    {
        // Algorithm has been changed for the qualification: look from the end of the data
        // until non-zeros data are found (instead of looking at the data content)
        i = EIR_DATA_SIZE - 1;
        while ((eir_ptr->data[i] == 0) && (i > 0))
        {
            i--;
        }
        eir_len = i + 1;

        eir_pkt_type = 0;
        while (eir_len > pkt_size[eir_pkt_type])
        {
            eir_pkt_type++;
        }

        // skip AUX1 packet, not allowed in EIR
        if (eir_pkt_type == AUX1_TYPE)
        {
            eir_pkt_type = DM3_TYPE;
        }

        // If FEC packet has been required, get the following packet type with FEC
        if (fec_req == 0x01)
        {
            switch(eir_pkt_type)
            {
                case DH1_TYPE:
                    eir_pkt_type = DM3_TYPE;
                    break;
                case DH3_TYPE:
                    eir_pkt_type = DM5_TYPE;
                    break;
                case DH5_TYPE:
                    status= CO_ERROR_EIR_TOO_LARGE;
                    break;
                default:
                    break;
            }
        }

        if (status == CO_ERROR_NO_ERROR)
        {
            // Copy EIR to EM EIR buffer
            em_wr(eir_ptr, EM_BT_EIRTXBUF_OFFSET, EIR_DATA_SIZE);

            ld_iscan_eir.fec_req = fec_req;
            ld_iscan_eir.eir_len = eir_len;
            ld_iscan_eir.eir_pkt_type = eir_pkt_type;

            // Qualification requires "on the fly" update because iscan may be enabled before EIR is set
            if (ld_iscan_env != NULL)
            {
                bool eir = (ld_iscan_eir.eir_len > 0);

                if (eir)
                {
                    // Set FHS descriptor next pointer
                    em_bt_txptr_nextptr_setf(EM_BT_TXDESC_ISCANFHS_INDEX, REG_EM_ADDR_GET(BT_TXDESC, EM_BT_TXDESC_EIR_INDEX));

                    // Set EIR Tx descriptor fields
                    em_bt_txheader_pack(EM_BT_TXDESC_EIR_INDEX, 0, 0, 0, ld_iscan_eir.eir_pkt_type, 0);
                    em_bt_txpheader_pack(EM_BT_TXDESC_EIR_INDEX, 0, ld_iscan_eir.eir_len, 0, LLID_START);
                    em_bt_txaclbufptr_setf(EM_BT_TXDESC_EIR_INDEX, EM_BT_EIRTXBUF_OFFSET);
                    em_bt_txlmbufptr_setf(EM_BT_TXDESC_EIR_INDEX, 0);
                    em_bt_txptr_pack(EM_BT_TXDESC_EIR_INDEX, 0, REG_EM_ADDR_GET(BT_TXDESC, EM_BT_TXDESC_ISCANFHS_INDEX));
                }

                // Update only if current EIR setting is different from the previous one
                if (em_bt_txrxcntl_txeir_getf(EM_BT_CS_ISCAN_INDEX) != eir)
                {
                    // Point to parameters
                    struct ld_iscan_env_tag* iscan_par = ld_iscan_env;

                    // Pack FHS
                    ld_util_fhs_pk(EM_BT_ISCANFHSTXBUF_OFFSET, &ld_env.local_bch[0], eir, iscan_par->pscan_rep_mode, &ld_env.local_bd_addr, &ld_env.class_of_dev, 0, MANDATORY_PAGE_SCAN_MODE);

                    em_bt_txrxcntl_txeir_setf(EM_BT_CS_ISCAN_INDEX, eir);
                }
            }
        }
    }

    return (status);
}

uint8_t ld_iscan_eir_get(uint8_t *fec_req, struct eir *eir_ptr)
{
    // Read EIR from EM EIR buffer
    em_rd(eir_ptr, EM_BT_EIRTXBUF_OFFSET, EIR_DATA_SIZE);

    *fec_req = ld_iscan_eir.fec_req;

    return (CO_ERROR_NO_ERROR);
}

#if RW_BT_MWS_COEX // Generalized Interlaced Scan Support
/**
 ****************************************************************************************
 * @brief Build an X-input mask for inquiry scan based on MWS
 ****************************************************************************************
 */
void ld_iscan_mwscoex_xi_mask_build(struct lap *iac_lap)
{
    uint32_t uap_lap = ((uint32_t)iac_lap->A[2] << 16) + ((uint32_t)iac_lap->A[1] << 8) + iac_lap->A[0];

    // Build Xi mask for inquiry scan in ld_iscan_mwscoex_xi_mask based on IAC lap
    ld_mwscoex_xi_scan_mask_build(&ld_iscan_env->mwscoex_xi_mask, uap_lap);
}
#endif // RW_BT_MWS_COEX


///@} LDISCAN
