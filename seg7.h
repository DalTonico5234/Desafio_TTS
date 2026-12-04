#ifndef SEG7_H
#define SEG7_H
/**
 * @file     seg7.h
 * @brief    Seven segment display HAL for Arduino UNO (ATmega328P)
 * @version  V1.0
 * @date     04/12/2026
 *
 * @note     Segments a..f are connected to PD2..PD7 (Arduino D2..D7)
 *           Segment g is connected to PB0 (Arduino D8)
 * @note     Common cathode display. Define SEG7_COMMON_ANODE for common anode
 *
 * @author   Leonardo Rezende (2024102899)
 * @author   Leonardo Roxo (2024101213)
 *
 ******************************************************************************/

#include <stdint.h>

/**
 * @brief SEG7 API
 *
 */
//@{
void SEG7_Init(void);
void SEG7_Write(uint8_t digit);
//@}
#endif
