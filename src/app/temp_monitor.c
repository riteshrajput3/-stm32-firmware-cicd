#include "app/temp_monitor.h"

#include "hal/hal_gpio.h"
#include "hal/hal_i2c.h"
#include "hal/hal_uart.h"

#include <stddef.h>
#include <stdint.h>

#define TEMP_SENSOR_REG_TEMP 0x00U

static size_t append_str(char *dst, size_t pos, size_t max_len, const char *src)
{
    while ((*src != '\0') && ((pos + 1U) < max_len)) {
        dst[pos] = *src;
        pos++;
        src++;
    }
    return pos;
}

static size_t append_i32(char *dst, size_t pos, size_t max_len, int32_t val)
{
    char buf[12];
    size_t idx = 0U;
    uint32_t uval;

    if (val < 0) {
        if ((pos + 1U) < max_len) {
            dst[pos] = '-';
            pos++;
        }
        uval = (uint32_t)(-(val + 1)) + 1U;
    } else {
        uval = (uint32_t)val;
    }

    do {
        buf[idx] = (char)('0' + (uval % 10U));
        idx++;
        uval /= 10U;
    } while ((uval > 0U) && (idx < sizeof(buf)));

    while ((idx > 0U) && ((pos + 1U) < max_len)) {
        idx--;
        dst[pos] = buf[idx];
        pos++;
    }
    return pos;
}

static void log_state_reading(const char *tag, int32_t temp_mc, const char *suffix)
{
    char line[96];
    size_t pos = 0U;

    pos = append_str(line, pos, sizeof(line), "[");
    pos = append_str(line, pos, sizeof(line), tag);
    pos = append_str(line, pos, sizeof(line), "] Temp: ");
    pos = append_i32(line, pos, sizeof(line), temp_mc);
    pos = append_str(line, pos, sizeof(line), " mC");
    if (suffix != NULL) {
        pos = append_str(line, pos, sizeof(line), suffix);
    }
    pos = append_str(line, pos, sizeof(line), "\r\n");
    line[pos] = '\0';
    hal_uart_puts(line);
}

static int32_t decode_tmp102_mc(const uint8_t raw[2])
{
    uint16_t combined = (uint16_t)(((uint16_t)raw[0] << 8U) | (uint16_t)raw[1]);
    int16_t signed_val = (int16_t)combined;
    int32_t counts = (int32_t)(signed_val >> 4);
    /* 12-bit TMP102: 0.0625 C per LSB = 62.5 mC = (counts * 125) / 2 */
    return (counts * 125) / 2;
}

void temp_monitor_init(temp_monitor_t *mon, uint8_t sensor_addr, int32_t threshold_mc,
                       int32_t hysteresis_mc)
{
    if (mon == NULL) {
        return;
    }
    mon->state = TEMP_STATE_IDLE;
    mon->last_temp_mc = 0;
    mon->threshold_mc = threshold_mc;
    mon->hysteresis_mc = (hysteresis_mc >= 0) ? hysteresis_mc : 0;
    mon->sensor_addr = sensor_addr;
    mon->sample_count = 0U;
    mon->error_count = 0U;
    mon->led_state = false;

    hal_gpio_write(HAL_GPIO_LED_STATUS, false);
    hal_uart_puts("[IDLE] Temperature monitor initialized\r\n");
}

void temp_monitor_step(temp_monitor_t *mon)
{
    uint8_t raw[2] = {0U, 0U};
    hal_i2c_status_t status;
    int32_t temp_mc;

    if (mon == NULL) {
        return;
    }

    if (mon->state == TEMP_STATE_IDLE) {
        mon->state = TEMP_STATE_SAMPLING;
        hal_uart_puts("[SAMPLING] Entering sampling state\r\n");
        return;
    }

    status = hal_i2c_read_reg(mon->sensor_addr, TEMP_SENSOR_REG_TEMP, raw, sizeof(raw));
    if (status != HAL_I2C_OK) {
        mon->error_count++;
        hal_uart_puts("[ERROR] I2C temperature read failed\r\n");
        return;
    }

    temp_mc = decode_tmp102_mc(raw);
    mon->last_temp_mc = temp_mc;
    mon->sample_count++;

    if (mon->state == TEMP_STATE_SAMPLING) {
        if (temp_mc >= mon->threshold_mc) {
            mon->state = TEMP_STATE_ALERT;
            mon->led_state = true;
            hal_gpio_write(HAL_GPIO_LED_STATUS, true);
            log_state_reading("ALERT", temp_mc, " - threshold exceeded, LED ON");
        } else {
            log_state_reading("SAMPLING", temp_mc, NULL);
        }
    } else if (mon->state == TEMP_STATE_ALERT) {
        int32_t clear_threshold = mon->threshold_mc - mon->hysteresis_mc;
        if (temp_mc < clear_threshold) {
            mon->state = TEMP_STATE_SAMPLING;
            mon->led_state = false;
            hal_gpio_write(HAL_GPIO_LED_STATUS, false);
            log_state_reading("SAMPLING", temp_mc, " - alert cleared, LED OFF");
        } else {
            mon->led_state = !mon->led_state;
            hal_gpio_toggle(HAL_GPIO_LED_STATUS);
            log_state_reading("ALERT", temp_mc, " - active");
        }
    } else {
        mon->state = TEMP_STATE_IDLE;
    }
}

temp_state_t temp_monitor_get_state(const temp_monitor_t *mon)
{
    if (mon == NULL) {
        return TEMP_STATE_IDLE;
    }
    return mon->state;
}

int32_t temp_monitor_get_last_temp_mc(const temp_monitor_t *mon)
{
    if (mon == NULL) {
        return 0;
    }
    return mon->last_temp_mc;
}
