#ifndef MOCK_HAL_H
#define MOCK_HAL_H

#include "hal/hal_i2c.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void mock_hal_reset(void);
void mock_hal_set_temp_raw(uint8_t msb, uint8_t lsb);
void mock_hal_set_i2c_status(hal_i2c_status_t status);

bool mock_hal_get_led(void);
uint32_t mock_hal_get_led_write_count(void);
uint32_t mock_hal_get_led_toggle_count(void);
const char *mock_hal_get_uart_log(void);
uint8_t mock_hal_get_last_i2c_addr(void);
uint8_t mock_hal_get_last_i2c_reg(void);

#endif /* MOCK_HAL_H */
