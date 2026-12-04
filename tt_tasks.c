
/**
 * @file        tt_tasks.c
 * @brief       Time Triggered Executive for ATmega328P (Arduino UNO)
 *
 * @note        Based on the one found in Engineering Reliable Embedded System.
 * @note        Port of tt_tasks-v2.c (Cortex-M) to AVR. Bare metal, no Arduino library
 *
 * @note        Time unit is ticks (periodic timer interrupt)
 *              Task_Update must be called by timer interrupt processing
 *              Task_Dispatch must be called in main loop
 *              All tasks must complete in less than one tick
 *
 * @note        Changes from previous version
 *              - dispatch is initialized (it was undefined when no tick was pending)
 *              - Task_Add uses delay parameter (it was ignored)
 *              - Task_Add returns TASK_ERROR when table is full (1 is a valid index)
 *              - Task_Delete clears delay too (a reused entry kept the old value)
 *              - Task_Delete and Task_ModifyPeriod check taskno (TASK_ERROR
 *                from a failed Task_Add wrote outside task table)
 *              - Activation interval is period ticks (it was period+1)
 *              - __enable_irq/__disable_irq use AVR instructions (sei/cli)
 *
 * @author      Hans Schneebeli (V1.0)
 * @author      Leonardo Rezende (2024102899)
 * @author      Leonardo Roxo (2024101213)
 * @date        04/12/2026
 */

#include <stdint.h>
#include "tt_tasks.h"

/**
 * @brief To avoid inclusion of CPU specific files
 *
 * Same names as CMSIS Core_cmFunc.h, but with AVR instructions
 *
 * @note  __enable_irq always enables interrupts. Do not call
 *        __disable_irq/__enable_irq inside an interrupt routine
 */
///@{
__attribute__((always_inline))
static inline void __enable_irq(void)
{
  __asm volatile ("sei" : : : "memory");
}
__attribute__((always_inline))
static inline void __disable_irq(void)
{
  __asm volatile ("cli" : : : "memory");
}
///@}

/// task tick counter
static volatile uint32_t task_tickcounter = 0;

/**
 * @brief Task Info
 * @note  Time unit is ticks
 */

typedef struct {
    void    (*task)(void);  // pointer to function
    uint32_t    period;     // period, i.e. time between activations
    uint32_t    delay;      // time to next activation
} TaskInfo;


/// Default value for Task Info Table
#ifndef TASK_MAXCNT
#define TASK_MAXCNT 10
#endif

/// Task info table
static TaskInfo taskinfo[TASK_MAXCNT];

/**
 * @brief Task Init
 * @note  Initialization of TTE Kernel
 */
uint32_t
Task_Init(void) {
uint32_t i;
    for(i=0;i<TASK_MAXCNT;i++) {
        Task_Delete(i);
    }
    return 0;
}

/**
 * @brief Task Add
 *
 * @note Add task to Kernel
 * @note delay can be used to serialize task activation and avoid clustering
 *       in a certain time
 * @note Ticks are numbered from 1 (first timer interrupt). When added before
 *       the timer starts, task runs at ticks delay+1, delay+1+period,
 *       delay+1+2*period, ... (with 1 ms tick, delay 0 runs at 1 ms)
 * @note Returns task number or TASK_ERROR when table is full
 */
uint32_t
Task_Add( void (*task)(void), uint32_t period, uint32_t delay ) {
int taskno = 0;

    while( (taskno<TASK_MAXCNT) && taskinfo[taskno].task ) taskno++;
    if( taskno == TASK_MAXCNT ) return TASK_ERROR;

    // No interrupt routine reads taskinfo, so order of stores does not matter
    taskinfo[taskno].period = period;
    taskinfo[taskno].delay  = delay;
    taskinfo[taskno].task   = task;

    return taskno;
}

/**
 * @brief Task Delete
 *
 * @note Remove task from Kernel
 * @note Use with caution because it modifies the scheduling calculation
 * @note Returns 0 if OK, TASK_ERROR if taskno is invalid (e.g. TASK_ERROR
 *       returned by Task_Add)
 */
uint32_t
Task_Delete(uint32_t taskno) {

    if( taskno >= TASK_MAXCNT ) return TASK_ERROR;

    taskinfo[taskno].task   = 0;
    taskinfo[taskno].period = 0;
    taskinfo[taskno].delay  = 0;
    return 0;
}

/**
 * @brief Task Dispatch
 *
 * @note Run tasks if they are ready
 * @note Must be called in main loop
 * @note task_tickcounter has 4 bytes and AVR is a 8 bit CPU. Its test and
 *       decrement must be done with interrupts disabled (critical section)
 * @note If tasks take longer than one tick, the pending ticks are processed
 *       in sequence (no tick is lost)
 */
uint32_t
Task_Dispatch(void) {
int i;
TaskInfo *p;
uint32_t dispatch = 0;

    __disable_irq();
    if( task_tickcounter > 0 ) {
        task_tickcounter--;
        dispatch = 1;
    }
    __enable_irq();


    while( dispatch ) {
        for(i=0;i<TASK_MAXCNT;i++) {
            p = &taskinfo[i];
            if( p->task ) {
                if( p->delay == 0 ) {
                    p->task();      // call task function
                    if( p->period == 0 ) { // one time tasks are dangerous
                        Task_Delete(i);
                    } else {
                        p->delay = p->period-1; // this tick is already counted
                    }
                } else {
                    p->delay--;
                }
            }

        }
        __disable_irq();
        if( task_tickcounter > 0 ) {
            task_tickcounter--;
            dispatch = 1;
        } else {
            dispatch = 0;
        }
        __enable_irq();

    }
    return 0;
}

/**
 * @brief Task Update
 *
 * @note Must be called only in Timer Interrupt Routine
 * @note Almost nothing happens here
 * @note AVR does not nest interrupts, so increment is not interrupted
 *
 */

void
Task_Update(void) {

    task_tickcounter++;

    return;
}


/**
 * @brief Task Modify Period
 *
 * @note CAUTION!!! It can modify all timing calculation
 * @note Returns previous period, or TASK_ERROR if taskno is invalid
 *
 */
uint32_t
Task_ModifyPeriod(uint32_t taskno, uint32_t newperiod) {
uint32_t t;
    if( taskno >= TASK_MAXCNT ) return TASK_ERROR;
    t = taskinfo[taskno].period;
    taskinfo[taskno].period = newperiod;
    return t;
}
