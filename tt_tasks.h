#ifndef TT_TASKS_H
#define TT_TASKS_H
/**
 * @file     tt_tasks.h
 * @brief    Time Triggered Kernel
 * @version  V2.0
 * @date     04/12/2026
 *
 * @note     Direct access to registers
 * @note     No library except avr-libc is used (no Arduino library)
 *
 * @author   Hans Schneebeli (V1.0)
 * @author   Leonardo Rezende (2024102899)
 * @author   Leonardo Roxo (2024101213)
 *
 ******************************************************************************/

#include <stdint.h>

/// Returned when there is no free entry in task table or task number is invalid
#define TASK_ERROR  (0xFFFFFFFFUL)

/**
 * @brief TTE API
 *
 */
//@{
uint32_t Task_Init(void);
uint32_t Task_Add(void (*task)(void), uint32_t period, uint32_t delay);
uint32_t Task_Delete(uint32_t taskno); // Use with caution
uint32_t Task_Dispatch(void);
void     Task_Update(void);
uint32_t Task_ModifyPeriod(uint32_t taskno, uint32_t newperiod);
//@}
#endif
