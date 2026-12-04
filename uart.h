#ifndef UART_H
#define UART_H
/**
 * @file     uart.h
 * @brief    Interrupt driven UART (transmission only) for ATmega328P
 * @version  V1.0
 * @date     04/12/2026
 *
 * @note     Format 8N1. TXD = PD1 = Arduino D1
 * @note     Functions do not wait: characters are stored in a buffer and
 *           sent by interrupt. So they can be used in tasks (< 1 tick)
 *
 * @author   Leonardo Rezende (2024102899)
 * @author   Leonardo Roxo (2024101213)
 *
 ******************************************************************************/

#include <stdint.h>

/// Transmission buffer size. Capacity is UART_TXBUFSIZE-1 characters
#ifndef UART_TXBUFSIZE
#define UART_TXBUFSIZE 64
#endif

/// Indices have 1 byte (atomic in AVR) and wrap with a mask
#if (UART_TXBUFSIZE < 2) || (UART_TXBUFSIZE > 256) \
    || ((UART_TXBUFSIZE & (UART_TXBUFSIZE-1)) != 0)
#error "UART_TXBUFSIZE must be a power of 2 between 2 and 256"
#endif

/**
 * @brief UART API
 *
 */
//@{
void     UART_Init(uint32_t baudrate);
uint32_t UART_SendChar(char c);
uint32_t UART_SendString(const char *s);
uint32_t UART_SendUInt(uint32_t n);
uint32_t UART_GetFree(void);
//@}
#endif
