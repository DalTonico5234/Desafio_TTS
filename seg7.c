
/**
 * @file        seg7.c
 * @brief       Seven segment display HAL for Arduino UNO (ATmega328P)
 *
 * @note        Direct access to registers
 * @note        Segment code: bit 0 = a, bit 1 = b, ..., bit 6 = g
 *
 *                   a
 *                 -----
 *              f |     | b
 *                |  g  |
 *                 -----
 *              e |     | c
 *                |     |
 *                 -----
 *                   d
 *
 * @author      Leonardo Rezende (2024102899)
 * @author      Leonardo Roxo (2024101213)
 * @date        04/12/2026
 */

#include <stdint.h>
#include <avr/io.h>

#include "seg7.h"

/**
 * @brief Pin masks
 */
///@{
#define SEG7_PORTD_MASK (0xFC)          ///< a..f = PD2..PD7
#define SEG7_PORTB_MASK (0x01)          ///< g    = PB0
///@}

/// Segment code for digits 0 to 9
static const uint8_t seg7tab[10] = {
    0x3F,       // 0: a b c d e f
    0x06,       // 1:   b c
    0x5B,       // 2: a b   d e   g
    0x4F,       // 3: a b c d     g
    0x66,       // 4:   b c     f g
    0x6D,       // 5: a   c d   f g
    0x7D,       // 6: a   c d e f g
    0x07,       // 7: a b c
    0x7F,       // 8: a b c d e f g
    0x6F        // 9: a b c d   f g
};

/// Segment code for invalid digits (only g = '-')
#define SEG7_INVALID (0x40)

/**
 * @brief SEG7 Init
 *
 * @note Configure pins as output and turn all segments off
 * @note PD0 and PD1 (serial) are not modified
 */
void
SEG7_Init(void) {

    DDRD |= SEG7_PORTD_MASK;
    DDRB |= SEG7_PORTB_MASK;
#ifdef SEG7_COMMON_ANODE
    PORTD |=  SEG7_PORTD_MASK;
    PORTB |=  SEG7_PORTB_MASK;
#else
    PORTD &= ~SEG7_PORTD_MASK;
    PORTB &= ~SEG7_PORTB_MASK;
#endif

}

/**
 * @brief SEG7 Write
 *
 * @note Shows digit (0 to 9). Other values show '-'
 * @note Read/Modify/Write in PORTD and PORTB. No interrupt routine
 *       writes on these ports, so there is no hazard
 */
void
SEG7_Write(uint8_t digit) {
uint8_t s;

    if( digit < 10 )
        s = seg7tab[digit];
    else
        s = SEG7_INVALID;

#ifdef SEG7_COMMON_ANODE
    s = ~s;                             // segment on when pin is low
#endif

    PORTD = (PORTD & ~SEG7_PORTD_MASK) | ((uint8_t)(s<<2) & SEG7_PORTD_MASK);
    PORTB = (PORTB & ~SEG7_PORTB_MASK) | ((s>>6) & SEG7_PORTB_MASK);

}
