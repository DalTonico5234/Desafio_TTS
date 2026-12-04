#ifndef SYSTICK_H
#define SYSTICK_H
/**
 * @file     systick.h
 * @brief    SysTick emulation for ATmega328P using Timer1
 * @version  V1.0
 * @date     04/12/2026
 *
 * @note     Same interface as CMSIS SysTick_Config. Application must define
 *           SysTick_Handler, called every ticks clock cycles
 * @note     Direct access to registers
 *
 * @author   Leonardo Rezende (2024102899)
 * @author   Leonardo Roxo (2024101213)
 *
 ******************************************************************************/

#include <stdint.h>

/// CPU clock frequency (Arduino UNO). Normally defined in command line
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/// Same name used in CMSIS
#define SystemCoreClock F_CPU

/**
 * @brief SysTick API
 *
 */
//@{
uint32_t SysTick_Config(uint32_t ticks);
void     SysTick_Handler(void);         // Defined by application
//@}
#endif
