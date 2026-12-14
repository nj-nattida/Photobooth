/**
  ******************************************************************************
  * @file           : applog.c
  * @brief          : printf-style debug log ออกทาง USART3 (ย้ายมาจาก main.c)
  ******************************************************************************
  */

#include "applog.h"
#include "usart.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void Log3(const char *fmt, ...)
{
    char b[96];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    if (n > 0) {
        if (n >= (int)sizeof(b)) n = sizeof(b) - 1;
        HAL_UART_Transmit(&huart3, (uint8_t *)b, n, 100);
    }
}
