
/**
 * @file        led.c
 * @brief       LED HAL for Arduino UNO (ATmega328P)
 *
 * @note        Direct access to registers
 * @note        LEDs are active high (on when pin is high)
 *
 * @author      Leonardo Rezende (2024102899)
 * @author      Leonardo Roxo (2024101213)
 * @date        04/12/2026
 */

#include <stdint.h>
#include <avr/io.h>

#include "led.h"

/**
 * @brief LED Init
 *
 * @note Configure pins as output and turn LEDs off
 */
void
LED_Init(uint32_t leds) {

    DDRB  |=  (uint8_t) leds;
    PORTB &= ~(uint8_t) leds;

}

/**
 * @brief LED On
 */
void
LED_On(uint32_t leds) {

    PORTB |= (uint8_t) leds;

}

/**
 * @brief LED Off
 */
void
LED_Off(uint32_t leds) {

    PORTB &= ~(uint8_t) leds;

}

/**
 * @brief LED Toggle
 *
 * @note Writing 1 to PINx toggles PORTx bit (ATmega328P datasheet, 14.2.2).
 *       It is a single write, so there is no read/modify/write hazard
 */
void
LED_Toggle(uint32_t leds) {

    PINB = (uint8_t) leds;

}
