#ifndef ADC_H
#define ADC_H
/**
 * @file     adc.h
 * @brief    ADC HAL for Arduino UNO (ATmega328P)
 * @version  V1.0
 * @date     04/12/2026
 *
 * @note     10 bit conversion, AVcc (5 V) as reference
 * @note     Channel 0 = PC0 = Arduino A0
 *
 * @author   Leonardo Rezende (2024102899)
 * @author   Leonardo Roxo (2024101213)
 *
 ******************************************************************************/

#include <stdint.h>

/**
 * @brief ADC API
 *
 */
//@{
void     ADC_Init(uint8_t channels);
uint16_t ADC_Read(uint8_t channel);
//@}
#endif
