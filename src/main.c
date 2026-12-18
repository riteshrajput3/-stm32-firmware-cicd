#include "app/temp_monitor.h"
#include "hal/hal_gpio.h"
#include "hal/hal_i2c.h"
#include "hal/hal_time.h"
#include "hal/hal_uart.h"

#define SENSOR_I2C_ADDR    0x48U
#define ALERT_THRESHOLD_MC 30000
#define ALERT_HYST_MC      2000
#define SAMPLE_PERIOD_MS   200U

int main(void)
{
    temp_monitor_t monitor;

    hal_time_init();
    hal_gpio_init();
    hal_uart_init(115200U);
    hal_i2c_init();

    temp_monitor_init(&monitor, SENSOR_I2C_ADDR, ALERT_THRESHOLD_MC, ALERT_HYST_MC);

    while (1) {
        temp_monitor_step(&monitor);
        hal_delay_ms(SAMPLE_PERIOD_MS);
    }

    return 0;
}
