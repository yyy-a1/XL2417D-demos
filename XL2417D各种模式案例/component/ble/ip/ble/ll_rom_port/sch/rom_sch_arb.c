/**
 ****************************************************************************************
 *
 * @file sch_arb.c
 *
 * @brief Scheduling Arbiter module
 *
 * Copyright (C) RivieraWaves 2009-2017
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup SCH_ARB main module
 * @ingroup SCH
 * @brief The SCH_ARB main module.
 *
 *
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

#include "rwip.h"
#include <string.h>          // For mem* functions
#include "arch.h"            // For asserts
#include "co_bt.h"
#include "co_math.h"
#include "co_list.h"
#include "ke_mem.h"
#include "sch_arb.h"
#include "ll.h"
#include "rwip.h"
#include "co_utils.h"

#include "dbg.h"

/*
 * DEFINES
 ****************************************************************************************
 */

/// Undefined timestamp value
#define SCH_ARB_UNDEF_TIME           (0xFFFFFFFF)

/// Maximum difference between 2 timestamps (half of the range)
#define SCH_ARB_MAX_INTERVAL_TIME    ((RWIP_MAX_CLOCK_TIME >> 1) - 1)

/// Margin needed for inserting an activity to the schedule (in half-us)
#define SCH_ARB_SCHED_ACT_MARGIN     (200)

/// Threshold for programming the HW timer (in half-us)
#define SCH_ARB_TIMER_PROG_THR    (500)


/*
 * ENUMERATIONS DEFINITIONS
 ****************************************************************************************
 */

/// Definitions of conflicts between time reservations
enum sch_arb_conflict
{
    START_BEFORE_END_BEFORE,
    START_BEFORE_END_DURING,
    START_BEFORE_END_AFTER,
    START_DURING_END_DURING,
    START_DURING_END_AFTER,
    START_AFTER_END_AFTER,
};


/*
 * STRUCT DEFINITIONS
 ****************************************************************************************
 */
/// Scheduling Arbiter Environment
struct sch_arb_env_tag
{
    /// List of pending element to program
    struct co_list elt_wait;
    /// element programmed
    struct sch_arb_elt_tag *elt_prog;
    /// List of element canceled
    struct co_list elt_canceled;
    /// Immediate scheduling
    bool immediate_sched;
};

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */

/// Scheduling Arbiter environment variable
extern struct sch_arb_env_tag sch_arb_env;

/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

__RAM_CODE void rom_sch_arb_event_start_isr(void)
{
    // Get next element
    struct sch_arb_elt_tag *next_elt = (struct sch_arb_elt_tag *)co_list_pick(&sch_arb_env.elt_wait);
    rwip_time_t current_time = rwip_time_get();

    DBG_SWDIAG(SCH_ARB, EVT_START, 1);DBG_CTR(46);

    // Potentially stop the current event
    if((sch_arb_env.elt_prog) && (next_elt))
    {
        struct sch_arb_elt_tag *current_elt = sch_arb_env.elt_prog;

        // Check if it is time to notify the current event to stop
        if(CLK_DIFF(current_time.hs, next_elt->time.hs) <= (rwip_prog_delay + current_elt->stop_latency))
        {
            // Remove the current element
            sch_arb_env.elt_prog = NULL;

            if(current_elt->cb_stop != NULL)
            {
                // Call back the end of schedule function
                current_elt->cb_stop(current_elt);
            }
        }
    }

    /*
     * __________________________________________________________________________
     * ...................Tn-D-1.............Tn-D+1...................Tn.........
     * ...  prog timer       |      start       |       cancel                ...
     * ______________________|__________________|________________________________
     *
     * Tn-D-1 is one half-slot before the targeted start notification time.
     * Tn-D+1 is one half-slot after the targeted start notification time.
     *
     * For each event in the schedule, the action depends on current time:
     *
     *   - Before Tn-D-1:
     *      - No action from this ISR, a new timer is programmed closer to activity start
     *
     *   - Between Tn-D-1 and Tn-D+1:
     *      - The activity is notified to start
     *
     *   - After Tn-D+1:
     *      - The activity is canceled
     */

    // Check if too late to program the activity
    if(next_elt != NULL)
    {
        // Handling multiple events being delayed in scenarios with long lock interruptions.
        while(1){
            // Check that the current time is no more than one half slot later than the targeted start notification time
            if( CLK_GREATER_THAN_HUS(current_time.hs,
                                    current_time.hus,
                                    CLK_SUB(next_elt->time.hs, rwip_prog_delay-1),
                                    next_elt->time.hus) )
            {
                // Pop the element
                next_elt = (struct sch_arb_elt_tag *)co_list_pop_front(&sch_arb_env.elt_wait);

                // Push element in the canceled list
                co_list_push_back(&sch_arb_env.elt_canceled, &next_elt->hdr);

                //Pick the next element
                next_elt = (struct sch_arb_elt_tag *)co_list_pick(&sch_arb_env.elt_wait);

                if(next_elt != NULL)
                {
                    // Check that the current time is no more than one half slot later than the targeted start notification time
                    if( CLK_GREATER_THAN_HUS(current_time.hs,
                                            current_time.hus,
                                            CLK_SUB(next_elt->time.hs, rwip_prog_delay-1),
                                            next_elt->time.hus) )
                    {
                        // Should not happen that the start instants of 2 events are passed
                        // ASSERT_ERR(0);
                    }
                    else{
                        break;
                    }
                }else{
                    break;
                }
                
            }else{
                break;
            }
        }
    }

    // Check if the activity should be programmed soon
    if (next_elt != NULL)
    {
        // The earliest time to notify a start is 2 half-slots before the targeted activity start
        if (CLK_LOWER_EQ_HUS(CLK_SUB(next_elt->time.hs, rwip_prog_delay + 1),
                             next_elt->time.hus,
                             current_time.hs,
                             current_time.hus))
        {
            // Pop the element
            next_elt = (struct sch_arb_elt_tag *)co_list_pop_front(&sch_arb_env.elt_wait);

            // If a current event is still present, it is notified to stop (before the start notification of the waiting one)
            if(sch_arb_env.elt_prog != NULL)
            {
                if(sch_arb_env.elt_prog->cb_stop != NULL)
                {
                    // Call back the end of schedule function
                    sch_arb_env.elt_prog->cb_stop(sch_arb_env.elt_prog);
                }
            }

            //Set the current element programmed
            sch_arb_env.elt_prog = next_elt;

            if(next_elt->cb_start != NULL)
            {
                TRC_REQ_SCH_ARB_START(next_elt);

                // Call back the end of schedule function
                next_elt->cb_start(next_elt);
            }
            // Check next waiting activity, must not be earlier than the programmed one
            next_elt = (struct sch_arb_elt_tag *)co_list_pick(&sch_arb_env.elt_wait);
            ASSERT_ERR((next_elt == NULL) || CLK_LOWER_EQ(sch_arb_env.elt_prog->time.hs, next_elt->time.hs));
         }
    }

    // Check if element(s) has(have) been canceled
    if(!co_list_is_empty(&sch_arb_env.elt_canceled))
    {
        // request for a SW interrupt
        rwip_sw_int_req();
    }

    // Check if the base time timer should be started
    sch_arb_prog_timer();

    DBG_SWDIAG(SCH_ARB, EVT_START, 0);DBG_CTR(47);
}



///@} SCH_ARB
