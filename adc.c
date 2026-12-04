
/**
 * @file        adc.c
 * @brief       ADC HAL for Arduino UNO (ATmega328P)
 *
 * @note        Direct access to registers
 * @note        ADC clock = 16 MHz/128 = 125 kHz (must be 50-200 kHz for 10 bits)
 * @note        A conversion takes 13 ADC clocks = 104 us (first one 25 = 200 us),
 *              much less than one tick (1 ms). So ADC_Read waits (polling)
 *
 * @author      Leonardo Rezende (2024102899)
 * @author      Leonardo Roxo (2024101213)
 * @date        04/12/2026
 */

#include <stdint.h>
#include <avr/io.h>

#include "adc.h"

/**
 * @brief ADC Init
 *
 * @note channels is a bit mask of used channels (0 to 5). Their digital input
 *       buffers are disabled to reduce power consumption
 */
void
ADC_Init(uint8_t channels) {

    PRR   &= ~(1<<PRADC);               // power on ADC
    ADMUX  = (1<<REFS0);                // AVcc reference, right adjusted, channel 0
    ADCSRA = (1<<ADEN)                  // enable ADC
            |(1<<ADPS2)|(1<<ADPS1)|(1<<ADPS0); // prescaler 128
    DIDR0  = channels & 0x3F;           // disable digital input

}

/**
 * @brief ADC Read
 *
 * @note Starts a conversion and waits for it (about 104 us)
 * @note No check is done in channel parameter (Must be less than 8)
 */
uint16_t
ADC_Read(uint8_t channel) {

    ADMUX   = (ADMUX & 0xF0) | (channel & 0x0F);
    ADCSRA |= (1<<ADSC);                // start conversion
    while( ADCSRA & (1<<ADSC) ) {}      // wait end of conversion

    return ADC;                         // ADCL is read before ADCH
}
