/** ***************************************************************************
 * @file    main.c
 * @brief   Time Triggered System (TTS V2) Demo for Arduino UNO (ATmega328P)
 * @version 2.0
 *
 * @note    Bare metal: no Arduino library is used. Tested in Wokwi
 *
 * @note    Five tasks (time unit is tick = 1 ms)
 *          | Task           | Period  | Delay | Action                      |
 *          |----------------|---------|-------|-----------------------------|
 *          | DisplayCounter | 1000 ms | 0     | 7 segment display 0 to 9    |
 *          | Blinker1       |  300 ms | 1     | Toggle LED1 (D12)           |
 *          | Blinker2       |  700 ms | 2     | Toggle LED2 (D13)           |
 *          | ADCReader      |  100 ms | 3     | Read ADC channel 0 (A0)     |
 *          | SerialSender   |  500 ms | 4     | Send last ADC reading (TX)  |
 *
 * @note    Delays serialize task activations, so they do not run in the same
 *          tick. SerialSender runs 1 ms after ADCReader and sends a fresh value
 *
 * @author  Leonardo Rezende (2024102899)
 * @author  Leonardo Roxo (2024101213)
 * @date    04/12/2026
******************************************************************************/

#include <stdint.h>
#include <avr/interrupt.h>

#include "tt_tasks.h"

#include "systick.h"
#include "led.h"
#include "seg7.h"
#include "adc.h"
#include "uart.h"

#define DIVIDER 1000

/// Serial baud rate
#define BAUDRATE 9600

/// ADC channel connected to potentiometer (A0)
#define ADC_CHANNEL 0

/// Maximum length of serial message: "ADC = 1023\r\n"
#define SERIAL_MSGMAX 12

/// UART buffer must hold a whole message, otherwise no message is ever sent
#if (UART_TXBUFSIZE-1) < SERIAL_MSGMAX
#error "UART_TXBUFSIZE too small for SERIAL_MSGMAX"
#endif

/**
 * @brief Task periods and delays (in ticks)
 */
///@{
#define PERIOD_DISPLAY  1000
#define PERIOD_BLINKER1  300
#define PERIOD_BLINKER2  700
#define PERIOD_ADC       100
#define PERIOD_SERIAL    500

#define DELAY_DISPLAY      0
#define DELAY_BLINKER1     1
#define DELAY_BLINKER2     2
#define DELAY_ADC          3
#define DELAY_SERIAL       4
///@}

/**
 * @brief Last ADC reading
 *
 * @note Written by ADCReader and read by SerialSender. Both are tasks and
 *       the kernel is cooperative, so there is no hazard (no volatile needed)
 */
static uint16_t adcvalue = 0;

/** ***************************************************************************
 * @brief  SysTick interrupt handler
 *
 * @note   Just calls Task_Update
 * @note   Called every 1 ms (by Timer1 interrupt routine)
 */

void SysTick_Handler(void) {
    Task_Update();
}

/** ***************************************************************************
 * @brief  Display processing routine
 *
 * @note   Shows 0 to 9 and starts again
 * @note   Called every 1 second
 */

void DisplayCounter(void) {
static uint8_t counter = 0;

    SEG7_Write(counter);
    counter++;
    if( counter > 9 ) counter = 0;
}

/** ***************************************************************************
 * @brief  Blinker processing routines
 *
 * @note   Called every PERIOD_BLINKER1 and PERIOD_BLINKER2 ms
 */

void Blinker1(void) {

    LED_Toggle(LED1);
}

void Blinker2(void) {

    LED_Toggle(LED2);
}

/** ***************************************************************************
 * @brief  ADC processing routine
 *
 * @note   Called every 100 ms
 * @note   Takes about 104 us (less than one tick)
 */

void ADCReader(void) {

    adcvalue = ADC_Read(ADC_CHANNEL);
}

/** ***************************************************************************
 * @brief  Serial processing routine
 *
 * @note   Called every 500 ms
 * @note   Only fills UART buffer. Characters are sent by interrupt
 *         (up to 12 characters, 10 bits each at 9600 bps = 12.5 ms = 12.5 ticks)
 * @note   Message is sent only if it fits completely in buffer. Otherwise
 *         it is skipped (a cut message would be mixed with the next one)
 */

void SerialSender(void) {

    if( UART_GetFree() < SERIAL_MSGMAX )
        // No space for whole message. Skip it
        return;

    UART_SendString("ADC = ");
    UART_SendUInt(adcvalue);
    UART_SendString("\r\n");
}

/** ***************************************************************************
 * @brief  Error handler
 *
 * @note   Called when initialization fails. Never returns
 * @note   Signals error: both LEDs on, '-' on display and message on serial
 *         (interrupts are enabled, so UART can send the message)
 */

void Error_Halt(const char *msg) {

    LED_On(LED1|LED2);
    SEG7_Write(0xFF);                   // invalid digit shows '-'
    sei();
    UART_SendString("TTS V2 error: ");
    UART_SendString(msg);
    UART_SendString("\r\n");
    while (1) {}
}


/*****************************************************************************
 * @brief  Main function
 *
 * @note   Using default clock configuration
 *         CPU clock = 16 MHz (external crystal, Arduino UNO)
 */

int main(void) {
uint32_t err = 0;

    /* Configure peripherals */
    LED_Init(LED1|LED2);
    SEG7_Init();
    ADC_Init(1<<ADC_CHANNEL);
    UART_Init(BAUDRATE);

    /* Initialize Task Kernel */
    Task_Init();
    err |= Task_Add(DisplayCounter,PERIOD_DISPLAY,DELAY_DISPLAY) == TASK_ERROR;
    err |= Task_Add(Blinker1,PERIOD_BLINKER1,DELAY_BLINKER1) == TASK_ERROR;
    err |= Task_Add(Blinker2,PERIOD_BLINKER2,DELAY_BLINKER2) == TASK_ERROR;
    err |= Task_Add(ADCReader,PERIOD_ADC,DELAY_ADC) == TASK_ERROR;
    err |= Task_Add(SerialSender,PERIOD_SERIAL,DELAY_SERIAL) == TASK_ERROR;
    if( err )
        Error_Halt("task table full");

    /* Configure SysTick (Timer1). It also enables interrupts */
    if( SysTick_Config(SystemCoreClock/DIVIDER) )
        Error_Halt("invalid SysTick period");

    UART_SendString("TTS V2 started\r\n");

    /* Dispatch loop */
    while (1) {
        Task_Dispatch();
    }

}
