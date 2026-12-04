#ifndef LED_H
#define LED_H
/**
 * @file     led.h
 * @brief    LED HAL for Arduino UNO (ATmega328P)
 * @version  V1.0
 * @date     04/12/2026
 *
 * @note     LEDs are connected to PORTB. LED symbols are bit masks
 * @note     Same interface as led.h used in EFM32GG_STK3700 examples
 *
 * @author   Leonardo Rezende (2024102899)
 * @author   Leonardo Roxo (2024101213)
 *
 ******************************************************************************/

#include <stdint.h>

/**
 * @brief LED masks (PORTB)
 */
///@{
#define LED1 (1<<4)     ///< PB4 = Arduino D12
#define LED2 (1<<5)     ///< PB5 = Arduino D13 (on board LED)
///@}

/**
 * @brief LED API
 *
 */
//@{
void LED_Init(uint32_t leds);
void LED_On(uint32_t leds);
void LED_Off(uint32_t leds);
void LED_Toggle(uint32_t leds);
//@}
#endif
