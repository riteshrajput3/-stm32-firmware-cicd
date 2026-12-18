#ifndef APP_TEMP_MONITOR_H
#define APP_TEMP_MONITOR_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    TEMP_STATE_IDLE = 0,
    TEMP_STATE_SAMPLING = 1,
    TEMP_STATE_ALERT = 2,
} temp_state_t;

typedef struct {
    temp_state_t state;
    int32_t last_temp_mc;
    int32_t threshold_mc;
    int32_t hysteresis_mc;
    uint8_t sensor_addr;
    uint32_t sample_count;
    uint32_t error_count;
    bool led_state;
} temp_monitor_t;

void temp_monitor_init(temp_monitor_t *mon, uint8_t sensor_addr, int32_t threshold_mc,
                       int32_t hysteresis_mc);
void temp_monitor_step(temp_monitor_t *mon);
temp_state_t temp_monitor_get_state(const temp_monitor_t *mon);
int32_t temp_monitor_get_last_temp_mc(const temp_monitor_t *mon);

#endif /* APP_TEMP_MONITOR_H */
