/**
 * @file log.h
 * @brief Minimal logging to the debug UART (UART0 -> Debug Probe).
 *
 * Compiled out in release builds (NDEBUG defined).
 */
#ifndef PISCANNER_LOG_H
#define PISCANNER_LOG_H

#include <stdio.h>
#include "pico/time.h"

#ifndef NDEBUG
#define LOG(level, fmt, ...) \
    printf("[%8lu] " level " " fmt "\r\n", \
           (unsigned long)to_ms_since_boot(get_absolute_time()), ##__VA_ARGS__)
#else
#define LOG(level, fmt, ...) do { } while (0)
#endif

#define LOG_INFO(fmt, ...)  LOG("INF", fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)  LOG("WRN", fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) LOG("ERR", fmt, ##__VA_ARGS__)

#endif /* PISCANNER_LOG_H */
