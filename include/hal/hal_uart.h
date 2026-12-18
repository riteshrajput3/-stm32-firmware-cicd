#ifndef HAL_UART_H
#define HAL_UART_H

#include <stddef.h>
#include <stdint.h>

void hal_uart_init(uint32_t baudrate);
void hal_uart_write(const char *data, size_t len);
void hal_uart_puts(const char *str);

#endif /* HAL_UART_H */
