/**
 * @file main.c
 * @brief PIScanner firmware entry point (milestone M1: toolchain bring-up).
 *
 * Brings up the debug UART, the on-board LED (through the CYW43 chip on the
 * Pico 2 W) and the watchdog, then runs the main super-loop. Scanner, USB and
 * UI modules are added in later milestones (see docs/SPECIFICATION.md, §9).
 */
#include <stdbool.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "hardware/watchdog.h"

#include "board_config.h"
#include "log.h"

static bool led_set(bool on)
{
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
    return on;
}

int main(void)
{
    stdio_init_all();   /* UART0 on GP0/GP1, see CMakeLists.txt */

    LOG_INFO("PIScanner %s booting (%s)", PISCANNER_VERSION, PICO_BOARD);
    if (watchdog_caused_reboot()) {
        LOG_WARN("previous reset was caused by the watchdog");
    }

    /* The on-board LED of the Pico 2 W is wired to the wireless chip. */
    if (cyw43_arch_init() != 0) {
        LOG_ERROR("cyw43_arch_init failed, LED unavailable");
    }

    watchdog_enable(WATCHDOG_TIMEOUT_MS, true /* pause on debug */);

    bool led = false;
    absolute_time_t next_beat = make_timeout_time_ms(HEARTBEAT_PERIOD_MS);

    for (;;) {
        /* Future: tud_task(); scanner_task(); button_task(); app_task(); */

        if (time_reached(next_beat)) {
            led = led_set(!led);
            next_beat = delayed_by_ms(next_beat, HEARTBEAT_PERIOD_MS);
        }

        watchdog_update();
        tight_loop_contents();
    }
}
