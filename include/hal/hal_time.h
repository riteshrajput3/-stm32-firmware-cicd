#ifndef HAL_TIME_H
#define HAL_TIME_H

#include <stdint.h>

void hal_time_init(void);
uint32_t hal_get_tick_ms(void);
void hal_delay_ms(uint32_t ms);

#endif /* HAL_TIME_H */
