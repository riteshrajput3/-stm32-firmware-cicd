#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HAL_GPIO_LED_STATUS = 0,
} hal_gpio_pin_t;

void hal_gpio_init(void);
void hal_gpio_write(hal_gpio_pin_t pin, bool high);
void hal_gpio_toggle(hal_gpio_pin_t pin);
bool hal_gpio_read(hal_gpio_pin_t pin);

#endif /* HAL_GPIO_H */
