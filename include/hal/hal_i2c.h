#ifndef HAL_I2C_H
#define HAL_I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    HAL_I2C_OK = 0,
    HAL_I2C_ERR_TIMEOUT = -1,
    HAL_I2C_ERR_NACK = -2,
    HAL_I2C_ERR_PARAM = -3,
} hal_i2c_status_t;

void hal_i2c_init(void);
hal_i2c_status_t hal_i2c_read_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, size_t len);

#endif /* HAL_I2C_H */
