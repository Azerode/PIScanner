/**
 * @file board_config.h
 * @brief Pin mapping and hardware constants for PIScanner (Pico 2 W).
 *
 * Single source of truth for the wiring described in
 * docs/SPECIFICATION.md, section 4.1. GP23, GP24, GP25 and GP29 are used by
 * the CYW43439 wireless chip on the Pico 2 W and must not be assigned here.
 */
#ifndef PISCANNER_BOARD_CONFIG_H
#define PISCANNER_BOARD_CONFIG_H

/* --- Scanner (Waveshare Barcode Scanner Module) ------------------------- */
#define SCANNER_UART_ID         uart1
#define SCANNER_UART_TX_PIN     4u      /* Pico TX -> scanner RX (pin 6) */
#define SCANNER_UART_RX_PIN     5u      /* Pico RX <- scanner TX (pin 7) */
#define SCANNER_UART_BAUD       9600u   /* factory default, 8N1 */

/* --- Debug UART (Raspberry Pi Debug Probe, "U" port) -------------------- */
/* Configured by the SDK stdio driver; listed here for reference only.     */
#define DEBUG_UART_TX_PIN       0u      /* pin 1 */
#define DEBUG_UART_RX_PIN       1u      /* pin 2 */
#define DEBUG_UART_BAUD         115200u

/* --- User interface ------------------------------------------------------ */
#define TRIGGER_BUTTON_PIN      15u     /* to GND, internal pull-up (pin 20) */
#define BUZZER_PIN              16u     /* PWM slice 0 A (pin 21) */
#define EXT_LED_PIN             17u     /* optional, via 330 ohm (pin 22) */

/* --- Timing -------------------------------------------------------------- */
#define WATCHDOG_TIMEOUT_MS     8000u
#define HEARTBEAT_PERIOD_MS     500u

#endif /* PISCANNER_BOARD_CONFIG_H */
