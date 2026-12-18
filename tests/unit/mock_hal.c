#include "mock_hal.h"

#include "hal/hal_gpio.h"
#include "hal/hal_i2c.h"
#include "hal/hal_uart.h"

#include <string.h>

#define MOCK_UART_BUF_SIZE 2048U

static bool g_led_state = false;
static uint32_t g_led_write_count = 0U;
static uint32_t g_led_toggle_count = 0U;
static char g_uart_log[MOCK_UART_BUF_SIZE];
static size_t g_uart_pos = 0U;
static uint8_t g_temp_raw[2] = {0x19U, 0x00U}; /* 25.0 C */
static hal_i2c_status_t g_i2c_status = HAL_I2C_OK;
static uint8_t g_last_i2c_addr = 0U;
static uint8_t g_last_i2c_reg = 0U;

void mock_hal_reset(void)
{
    g_led_state = false;
    g_led_write_count = 0U;
    g_led_toggle_count = 0U;
    memset(g_uart_log, 0, sizeof(g_uart_log));
    g_uart_pos = 0U;
    g_temp_raw[0] = 0x19U;
    g_temp_raw[1] = 0x00U;
    g_i2c_status = HAL_I2C_OK;
    g_last_i2c_addr = 0U;
    g_last_i2c_reg = 0U;
}

void mock_hal_set_temp_raw(uint8_t msb, uint8_t lsb)
{
    g_temp_raw[0] = msb;
    g_temp_raw[1] = lsb;
}

void mock_hal_set_i2c_status(hal_i2c_status_t status)
{
    g_i2c_status = status;
}

bool mock_hal_get_led(void)
{
    return g_led_state;
}

uint32_t mock_hal_get_led_write_count(void)
{
    return g_led_write_count;
}

uint32_t mock_hal_get_led_toggle_count(void)
{
    return g_led_toggle_count;
}

const char *mock_hal_get_uart_log(void)
{
    return g_uart_log;
}

uint8_t mock_hal_get_last_i2c_addr(void)
{
    return g_last_i2c_addr;
}

uint8_t mock_hal_get_last_i2c_reg(void)
{
    return g_last_i2c_reg;
}

void hal_gpio_init(void) {}

void hal_gpio_write(hal_gpio_pin_t pin, bool high)
{
    if (pin == HAL_GPIO_LED_STATUS) {
        g_led_state = high;
        g_led_write_count++;
    }
}

void hal_gpio_toggle(hal_gpio_pin_t pin)
{
    if (pin == HAL_GPIO_LED_STATUS) {
        g_led_state = !g_led_state;
        g_led_toggle_count++;
    }
}

bool hal_gpio_read(hal_gpio_pin_t pin)
{
    return (pin == HAL_GPIO_LED_STATUS) ? g_led_state : false;
}

void hal_uart_init(uint32_t baudrate)
{
    (void)baudrate;
}

void hal_uart_write(const char *data, size_t len)
{
    if (data == NULL) {
        return;
    }
    for (size_t i = 0U; i < len; i++) {
        if ((g_uart_pos + 1U) < MOCK_UART_BUF_SIZE) {
            g_uart_log[g_uart_pos++] = data[i];
        }
    }
    g_uart_log[g_uart_pos] = '\0';
}

void hal_uart_puts(const char *str)
{
    if (str == NULL) {
        return;
    }
    hal_uart_write(str, strlen(str));
}

void hal_i2c_init(void) {}

hal_i2c_status_t hal_i2c_read_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, size_t len)
{
    g_last_i2c_addr = dev_addr;
    g_last_i2c_reg = reg_addr;

    if (g_i2c_status != HAL_I2C_OK) {
        return g_i2c_status;
    }
    if ((buf == NULL) || (len < 2U)) {
        return HAL_I2C_ERR_PARAM;
    }
    buf[0] = g_temp_raw[0];
    buf[1] = g_temp_raw[1];
    return HAL_I2C_OK;
}
