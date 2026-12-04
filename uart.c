
/**
 * @file        uart.c
 * @brief       Interrupt driven UART (transmission only) for ATmega328P
 *
 * @note        Direct access to registers
 * @note        Circular buffer. txhead is written only by tasks (producer) and
 *              txtail only by interrupt routine (consumer). Both have 1 byte,
 *              so their reads and writes are atomic in AVR
 * @note        When buffer is full, characters are discarded (no waiting)
 * @note        UDRIE0 is set only when buffer is not empty and the interrupt
 *              routine always writes UDR0, clearing UDRIE0 when buffer becomes
 *              empty (same strategy of Arduino HardwareSerial). Servicing UDRE
 *              without writing UDR0 is correct in the ATmega328P, but in Wokwi
 *              (avr8js) servicing clears UDRE flag and transmission stops
 *
 * @author      Leonardo Rezende (2024102899)
 * @author      Leonardo Roxo (2024101213)
 * @date        04/12/2026
 */

#include <stdint.h>
#include <avr/io.h>
#include <avr/interrupt.h>

#include "uart.h"

/// CPU clock frequency (Arduino UNO). Normally defined in command line
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/// Transmission buffer size (Must be a power of 2)
#ifndef UART_TXBUFSIZE
#define UART_TXBUFSIZE 64
#endif

/// Index mask for circular buffer
#define UART_TXMASK (UART_TXBUFSIZE-1)

/**
 * @brief Transmission buffer
 */
///@{
static volatile char    txbuffer[UART_TXBUFSIZE];
static volatile uint8_t txhead = 0;     ///< next free position
static volatile uint8_t txtail = 0;     ///< next character to send
///@}

/**
 * @brief UART Init
 *
 * @note Uses double speed (U2X0) for smaller baud rate error
 * @note UBRR0 is rounded to nearest value
 */
void
UART_Init(uint32_t baudrate) {
uint16_t ubrr;

    ubrr = (uint16_t) ((F_CPU/8 + baudrate/2)/baudrate - 1);

    PRR    &= ~(1<<PRUSART0);           // power on USART0
    UCSR0A  = (1<<U2X0);                // double speed
    UBRR0   = ubrr;
    UCSR0C  = (1<<UCSZ01)|(1<<UCSZ00);  // 8 data bits, no parity, 1 stop bit
    UCSR0B  = (1<<TXEN0);               // enable transmitter only

    txhead = 0;
    txtail = 0;

}

/**
 * @brief UART Send Char
 *
 * @note Stores c in buffer and enables Data Register Empty interrupt
 * @note Returns 0 if OK, 1 if buffer is full (c is discarded)
 * @note Update of txhead and setting of UDRIE0 are done with interrupts
 *       disabled (critical section). So the interrupt routine never runs with
 *       an empty buffer and UCSR0B |= UDRIE0 (Read/Modify/Write) is not
 *       interrupted by UCSR0B &= ~UDRIE0 in the interrupt routine
 */
uint32_t
UART_SendChar(char c) {
uint8_t next;
uint8_t sreg;

    next = (txhead+1)&UART_TXMASK;
    if( next == txtail )
        // No more space for this character
        return 1;

    txbuffer[txhead] = c;

    sreg = SREG;                        // save interrupt state
    cli();
    txhead = next;                      // only now c is visible to interrupt
    UCSR0B |= (1<<UDRIE0);
    SREG = sreg;                        // restore interrupt state

    return 0;
}

/**
 * @brief UART Send String
 *
 * @note Returns number of discarded characters
 */
uint32_t
UART_SendString(const char *s) {
uint32_t lost = 0;

    while( *s ) {
        lost += UART_SendChar(*s++);
    }
    return lost;
}

/**
 * @brief UART Send Unsigned Integer
 *
 * @note Sends n in decimal, without leading zeros
 * @note Returns number of discarded characters
 */
uint32_t
UART_SendUInt(uint32_t n) {
char digits[10];                        // 2^32-1 has 10 digits
int i = 0;
uint32_t lost = 0;

    do {
        digits[i++] = '0' + (n%10);     // least significant first
        n /= 10;
    } while( n );

    while( i > 0 ) {
        lost += UART_SendChar(digits[--i]);
    }
    return lost;
}

/**
 * @brief UART Get Free
 *
 * @note Returns number of free positions in transmission buffer
 * @note Use it to send a message only if it fits completely (otherwise
 *       characters at the end are discarded and message is cut)
 * @note Interrupt routine can only increase free space, so the returned
 *       value is a safe (conservative) value
 */
uint32_t
UART_GetFree(void) {

    return (uint8_t)(txtail-txhead-1)&UART_TXMASK;
}

/**
 * @brief USART0 Data Register Empty interrupt routine
 *
 * @note Sends next character. When buffer becomes empty, disables itself
 *       (in the same call, so it is never called with an empty buffer)
 */

ISR(USART_UDRE_vect) {

    if( txtail != txhead ) {            // always true. Just for safety
        UDR0   = txbuffer[txtail];
        txtail = (txtail+1)&UART_TXMASK;
    }
    if( txtail == txhead ) {
        UCSR0B &= ~(1<<UDRIE0);         // nothing more to send
    }

}
