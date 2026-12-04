
/**
 * @file        systick.c
 * @brief       SysTick emulation for ATmega328P using Timer1 in CTC mode
 *
 * @note        Timer1 is used because Timer0 is used by Arduino core (millis).
 *              Arduino core is not linked, but this avoids any conflict
 * @note        Prescaler 1 is used when possible (exact period)
 *
 * @author      Leonardo Rezende (2024102899)
 * @author      Leonardo Roxo (2024101213)
 * @date        04/12/2026
 */

#include <stdint.h>
#include <avr/io.h>
#include <avr/interrupt.h>

#include "systick.h"

/**
 * @brief Prescaler table for Timer1
 */
///@{
static const uint16_t prescalertab[]  = { 1, 8, 64, 256, 1024 };
static const uint8_t  clockselecttab[] = {
    (1<<CS10),
    (1<<CS11),
    (1<<CS11)|(1<<CS10),
    (1<<CS12),
    (1<<CS12)|(1<<CS10)
};
#define PRESCALER_N (sizeof(prescalertab)/sizeof(prescalertab[0]))
///@}

/// Minimum interval between interrupts (clock cycles). Smaller values leave
/// almost no time for main loop (ticks = 1 interrupts every cycle)
#define SYSTICK_MINTICKS (1000UL)

/**
 * @brief SysTick Config
 *
 * @note Configures Timer1 to interrupt every ticks clock cycles
 * @note Uses the smallest prescaler where ticks/prescaler fits in 16 bits
 * @note Returns 0 if OK, 1 if ticks is invalid
 *       - less than SYSTICK_MINTICKS
 *       - too large (more than 1024*65536)
 *       - not a multiple of prescaler (period would not be exact)
 * @note Enables interrupts (as CMSIS version, where they are already enabled)
 */
uint32_t
SysTick_Config(uint32_t ticks) {
uint8_t i = 0;
uint32_t top;

    if( ticks < SYSTICK_MINTICKS ) return 1;

    while( (i<PRESCALER_N) && ((ticks/prescalertab[i]) > 65536UL) ) i++;
    if( i == PRESCALER_N ) return 1;
    if( (ticks%prescalertab[i]) != 0 ) return 1;

    top = ticks/prescalertab[i] - 1;

    TCCR1A = 0;                         // normal port operation, no PWM
    TCCR1B = 0;                         // stop timer during configuration
    TCNT1  = 0;
    OCR1A  = (uint16_t) top;            // compare value
    TIFR1  = (1<<OCF1A);                // clear pending flag
    TIMSK1 = (1<<OCIE1A);               // enable compare A interrupt
    TCCR1B = (1<<WGM12)|clockselecttab[i]; // CTC mode (TOP=OCR1A) and start

    sei();
    return 0;
}

/**
 * @brief Timer1 Compare A interrupt routine
 *
 * @note Just calls SysTick_Handler
 */

ISR(TIMER1_COMPA_vect) {

    SysTick_Handler();

}
