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
