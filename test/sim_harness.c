/**
 * @file    sim_harness.c
 * @brief   Test harness for TTS V2 using simavr (host program, not firmware)
 *
 * @note    Runs tts.elf on a simulated ATmega328P at 16 MHz and logs
 *          LED toggles, 7 segment digit changes, ADC conversion starts and
 *          UART lines. Then checks the intervals between them
 * @note    Potentiometer is simulated: 1000 mV, then 3300 mV after 2.6 s
 *          Expected readings: 1000*1024/5000 = 204 and 3300*1024/5000 = 675
 * @note    Usage: sim_harness tts.elf seconds   (returns 0 if all checks pass)
 *
 * @author  Leonardo Rezende (2024102899)
 * @author  Leonardo Roxo (2024101213)
 * @date    04/12/2026
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sim_avr.h"
#include "sim_elf.h"
#include "avr_ioport.h"
#include "avr_adc.h"
#include "avr_uart.h"

#define FREQ 16000000ULL
static avr_t *avr;
static double ms(void) { return avr->cycle * 1000.0 / FREQ; }

static uint8_t portb, portd;
static double led_last[2] = {-1, -1};
static int led_n[2], led_bad[2];
static const double led_per[2] = {300, 700};
static double adc_last = -1; static int adc_n, adc_bad;
static double uart_last = -1; static int uart_n, uart_bad, uart_first = 1;
static char line[128]; static int linelen;
static int adc_mv = 1000;
static int value_n, value_bad;

/* Potentiometer change and expected readings (V*1024/5000, +-2 counts).
 * After the change, the new value appears in the serial up to one ADC
 * period + one serial period later */
#define CHANGE_MS   2600.0
#define VALUE_LOW   204
#define VALUE_HIGH  675
#define VALUE_TOL   2

static int near(int v, int ref) { return v >= ref - VALUE_TOL && v <= ref + VALUE_TOL; }

static void check_value(const char *s, double now) {
    int v, ok;
    if (sscanf(s, "ADC = %d", &v) != 1) {
        ok = 0;
    } else if (now < CHANGE_MS) {
        ok = near(v, VALUE_LOW);
    } else if (now > CHANGE_MS + 100 + 500) {
        ok = near(v, VALUE_HIGH);
    } else {
        ok = near(v, VALUE_LOW) || near(v, VALUE_HIGH);
    }
    value_n++;
    if (!ok) { value_bad++; printf("  !! unexpected reading \"%s\"\n", s); }
}

static void check(double *last, double now, double per, int *n, int *bad, double tol) {
    if (*last >= 0 && (now - *last < per - tol || now - *last > per + tol)) {
        (*bad)++; printf("  !! interval %.3f ms (expected %.0f)\n", now - *last, per);
    }
    *last = now; (*n)++;
}

static void portb_cb(avr_irq_t *irq, uint32_t v, void *p) {
    (void)irq; (void)p;
    for (int k = 0; k < 2; k++) {
        uint8_t m = 1 << (4 + k);
        if ((v ^ portb) & m) {
            if (led_n[k] < 6 || led_n[k] % 10 == 0)
                printf("%10.3f ms  LED%d -> %d\n", ms(), k + 1, !!(v & m));
            check(&led_last[k], ms(), led_per[k], &led_n[k], &led_bad[k], 0.05);
        }
    }
    portb = v;
}
static void portd_cb(avr_irq_t *irq, uint32_t v, void *p) { (void)irq; (void)p; portd = v; }

static void adc_cb(avr_irq_t *irq, uint32_t v, void *p) {
    (void)irq; (void)v; (void)p;
    check(&adc_last, ms(), 100, &adc_n, &adc_bad, 0.05);
}

static void uart_cb(avr_irq_t *irq, uint32_t v, void *p) {
    (void)irq; (void)p;
    if (v == '\r') return;
    if (v == '\n') {
        line[linelen] = 0;
        printf("%10.3f ms  UART \"%s\"\n", ms(), line);
        /* First ADC line is not checked: it waits in the UART buffer behind
         * the start message, so it ends later (task ran on time) */
        if (strncmp(line, "ADC", 3) == 0) {
            check_value(line, ms());
            if (uart_first) uart_first = 0;
            else check(&uart_last, ms(), 500, &uart_n, &uart_bad, 0.5);
        }
        linelen = 0;
    } else if (linelen < 127) line[linelen++] = v;
}

static int decode(uint8_t code) {
    static const uint8_t tab[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
    for (int i = 0; i < 10; i++) if (tab[i] == code) return i;
    return code == 0 ? -2 : -1;
}

int main(int argc, char **argv) {
    elf_firmware_t f; memset(&f, 0, sizeof f);
    if (argc < 2) { fprintf(stderr, "usage: %s firmware.elf [seconds]\n", argv[0]); return 1; }
    double secs = argc > 2 ? atof(argv[2]) : 5;
    if (elf_read_firmware(argv[1], &f)) { fprintf(stderr, "cannot read elf\n"); return 1; }
    strcpy(f.mmcu, "atmega328p"); f.frequency = FREQ;
    avr = avr_make_mcu_by_name(f.mmcu);
    avr_init(avr);
    avr_load_firmware(avr, &f);
    avr->vcc = avr->avcc = avr->aref = 5000;

    uint32_t fl = 0;
    avr_ioctl(avr, AVR_IOCTL_UART_GET_FLAGS('0'), &fl);
    fl &= ~AVR_UART_FLAG_STDIO;
    avr_ioctl(avr, AVR_IOCTL_UART_SET_FLAGS('0'), &fl);

    avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), IOPORT_IRQ_PIN_ALL), portb_cb, NULL);
    avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), IOPORT_IRQ_PIN_ALL), portd_cb, NULL);
    avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_ADC_GETIRQ, ADC_IRQ_OUT_TRIGGER), adc_cb, NULL);
    avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_OUTPUT), uart_cb, NULL);
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_ADC_GETIRQ, ADC_IRQ_ADC0), adc_mv);

    int lastdigit = -3, digit_n = 0, digit_bad = 0; double lastdigit_t = -1;
    double nextsample = 0; int changed = 0;
    while (avr->cycle < secs * FREQ) {
        int st = avr_run(avr);
        if (st == cpu_Done || st == cpu_Crashed) { printf("CPU state %d\n", st); return 1; }
        if (!changed && ms() > CHANGE_MS) {     /* turn the potentiometer */
            changed = 1; adc_mv = 3300;
            printf("%10.3f ms  -- potentiometer: 1000 mV -> 3300 mV --\n", ms());
            avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_ADC_GETIRQ, ADC_IRQ_ADC0), adc_mv);
        }
        if (ms() >= nextsample) {               /* sample display every 0.25 ms */
            nextsample += 0.25;
            uint8_t code = ((portd >> 2) & 0x3F) | ((portb & 1) << 6);
            int d = decode(code);
            if (d != lastdigit) {
                printf("%10.3f ms  DISPLAY %d (code 0x%02X)\n", ms(), d, code);
                if (d >= 0) {
                    if (lastdigit >= 0 && d != (lastdigit + 1) % 10) digit_bad++;
                    check(&lastdigit_t, ms(), 1000, &digit_n, &digit_bad, 0.5);
                }
                lastdigit = d;
            }
        }
    }
    printf("\nSUMMARY (%.1f s simulated)\n", secs);
    printf("  display changes %3d  bad %d  (1000 ms, 0..9 sequence)\n", digit_n, digit_bad);
    printf("  LED1 toggles    %3d  bad %d  (300 ms)\n", led_n[0], led_bad[0]);
    printf("  LED2 toggles    %3d  bad %d  (700 ms)\n", led_n[1], led_bad[1]);
    printf("  ADC conversions %3d  bad %d  (100 ms)\n", adc_n, adc_bad);
    printf("  UART ADC lines  %3d  bad %d  (500 ms)\n", uart_n, uart_bad);
    printf("  ADC readings    %3d  bad %d  (%d then %d, +-%d)\n",
           value_n, value_bad, VALUE_LOW, VALUE_HIGH, VALUE_TOL);
    if (value_n == 0) { printf("  !! no ADC line received\n"); return 2; }
    return (digit_bad + led_bad[0] + led_bad[1] + adc_bad + uart_bad + value_bad) ? 2 : 0;
}
