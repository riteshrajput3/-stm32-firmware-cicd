#include "hal/hal_gpio.h"
#include "hal/hal_i2c.h"
#include "hal/hal_time.h"
#include "hal/hal_uart.h"
#include "stm32f446xx_regs.h"

#define SYSCLK_HZ          16000000UL
#define I2C_TIMEOUT_CYCLES 100000UL

static volatile uint32_t g_tick_ms = 0U;

void SysTick_Handler(void)
{
    g_tick_ms++;
}

void hal_time_init(void)
{
    SYSTICK->LOAD = (SYSCLK_HZ / 1000UL) - 1UL;
    SYSTICK->VAL = 0UL;
    SYSTICK->CTRL = (1UL << 2U) | (1UL << 1U) | (1UL << 0U);
}

uint32_t hal_get_tick_ms(void)
{
    return g_tick_ms;
}

void hal_delay_ms(uint32_t ms)
{
    uint32_t start = g_tick_ms;
    while ((g_tick_ms - start) < ms) {
        __asm volatile("nop");
    }
}

void hal_gpio_init(void)
{
    RCC->AHB1ENR |= (1UL << 0U); /* GPIOAEN */
    /* PA5: output mode (01) */
    GPIOA->MODER &= ~(3UL << (5U * 2U));
    GPIOA->MODER |= (1UL << (5U * 2U));
    GPIOA->OTYPER &= ~(1UL << 5U);
    GPIOA->BSRR = (1UL << (5U + 16U));
}

void hal_gpio_write(hal_gpio_pin_t pin, bool high)
{
    if (pin != HAL_GPIO_LED_STATUS) {
        return;
    }
    if (high) {
        GPIOA->BSRR = (1UL << 5U);
    } else {
        GPIOA->BSRR = (1UL << (5U + 16U));
    }
}

void hal_gpio_toggle(hal_gpio_pin_t pin)
{
    if (pin != HAL_GPIO_LED_STATUS) {
        return;
    }
    if ((GPIOA->ODR & (1UL << 5U)) != 0UL) {
        GPIOA->BSRR = (1UL << (5U + 16U));
    } else {
        GPIOA->BSRR = (1UL << 5U);
    }
}

bool hal_gpio_read(hal_gpio_pin_t pin)
{
    if (pin != HAL_GPIO_LED_STATUS) {
        return false;
    }
    return (GPIOA->ODR & (1UL << 5U)) != 0UL;
}

void hal_uart_init(uint32_t baudrate)
{
    RCC->AHB1ENR |= (1UL << 0U);  /* GPIOAEN */
    RCC->APB1ENR |= (1UL << 17U); /* USART2EN */

    /* PA2 (TX), PA3 (RX) -> Alternate Function 7 */
    GPIOA->MODER &= ~((3UL << (2U * 2U)) | (3UL << (3U * 2U)));
    GPIOA->MODER |= ((2UL << (2U * 2U)) | (2UL << (3U * 2U)));
    GPIOA->AFR[0] &= ~((0xFUL << (2U * 4U)) | (0xFUL << (3U * 4U)));
    GPIOA->AFR[0] |= ((7UL << (2U * 4U)) | (7UL << (3U * 4U)));

    USART2->CR1 = 0UL;
    USART2->BRR = (baudrate > 0UL) ? (SYSCLK_HZ / baudrate) : (SYSCLK_HZ / 115200UL);
    USART2->CR1 = (1UL << 13U) | (1UL << 3U) | (1UL << 2U); /* UE | TE | RE */
}

void hal_uart_write(const char *data, size_t len)
{
    size_t i;
    if (data == NULL) {
        return;
    }
    for (i = 0U; i < len; i++) {
        while ((USART2->SR & (1UL << 7U)) == 0UL) {
            __asm volatile("nop");
        }
        USART2->DR = (uint32_t)(uint8_t)data[i];
    }
    while ((USART2->SR & (1UL << 6U)) == 0UL) {
        __asm volatile("nop");
    }
}

void hal_uart_puts(const char *str)
{
    size_t len = 0U;
    if (str == NULL) {
        return;
    }
    while (str[len] != '\0') {
        len++;
    }
    hal_uart_write(str, len);
}

void hal_i2c_init(void)
{
    RCC->AHB1ENR |= (1UL << 1U);  /* GPIOBEN */
    RCC->APB1ENR |= (1UL << 21U); /* I2C1EN */

    /* PB8 (SCL), PB9 (SDA) -> AF4, open-drain, pull-up */
    GPIOB->MODER &= ~((3UL << (8U * 2U)) | (3UL << (9U * 2U)));
    GPIOB->MODER |= ((2UL << (8U * 2U)) | (2UL << (9U * 2U)));
    GPIOB->OTYPER |= (1UL << 8U) | (1UL << 9U);
    GPIOB->PUPDR &= ~((3UL << (8U * 2U)) | (3UL << (9U * 2U)));
    GPIOB->PUPDR |= ((1UL << (8U * 2U)) | (1UL << (9U * 2U)));
    GPIOB->AFR[1] &= ~((0xFUL << 0U) | (0xFUL << 4U));
    GPIOB->AFR[1] |= ((4UL << 0U) | (4UL << 4U));

    I2C1->CR1 = (1UL << 15U); /* SWRST */
    I2C1->CR1 = 0UL;
    I2C1->CR2 = 16UL;   /* 16 MHz APB1 */
    I2C1->CCR = 80UL;   /* 100 kHz */
    I2C1->TRISE = 17UL; /* 1000 ns / 62.5 ns + 1 */
    I2C1->CR1 = (1UL << 0U); /* PE */
}

static hal_i2c_status_t i2c_wait_sr1(uint32_t flag)
{
    uint32_t timeout = I2C_TIMEOUT_CYCLES;
    while ((I2C1->SR1 & flag) == 0UL) {
        if ((I2C1->SR1 & (1UL << 10U)) != 0UL) {
            I2C1->SR1 &= ~(1UL << 10U);
            I2C1->CR1 |= (1UL << 9U); /* STOP */
            return HAL_I2C_ERR_NACK;
        }
        if (timeout == 0UL) {
            I2C1->CR1 |= (1UL << 9U); /* STOP */
            return HAL_I2C_ERR_TIMEOUT;
        }
        timeout--;
    }
    return HAL_I2C_OK;
}

hal_i2c_status_t hal_i2c_read_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, size_t len)
{
    hal_i2c_status_t st;
    uint32_t timeout = I2C_TIMEOUT_CYCLES;
    size_t i;

    if ((buf == NULL) || (len == 0U)) {
        return HAL_I2C_ERR_PARAM;
    }

    while ((I2C1->SR2 & (1UL << 1U)) != 0UL) {
        if (timeout == 0UL) {
            return HAL_I2C_ERR_TIMEOUT;
        }
        timeout--;
    }

    I2C1->CR1 |= (1UL << 10U); /* ACK */
    I2C1->CR1 |= (1UL << 8U);  /* START */
    st = i2c_wait_sr1(1UL << 0U); /* SB */
    if (st != HAL_I2C_OK) {
        return st;
    }

    I2C1->DR = (uint32_t)((uint8_t)(dev_addr << 1U));
    st = i2c_wait_sr1(1UL << 1U); /* ADDR */
    if (st != HAL_I2C_OK) {
        return st;
    }
    (void)I2C1->SR1;
    (void)I2C1->SR2;

    st = i2c_wait_sr1(1UL << 7U); /* TxE */
    if (st != HAL_I2C_OK) {
        return st;
    }
    I2C1->DR = (uint32_t)reg_addr;

    st = i2c_wait_sr1(1UL << 7U); /* TxE */
    if (st != HAL_I2C_OK) {
        return st;
    }

    I2C1->CR1 |= (1UL << 8U); /* Repeated START */
    st = i2c_wait_sr1(1UL << 0U); /* SB */
    if (st != HAL_I2C_OK) {
        return st;
    }

    I2C1->DR = (uint32_t)((uint8_t)((dev_addr << 1U) | 1U));
    st = i2c_wait_sr1(1UL << 1U); /* ADDR */
    if (st != HAL_I2C_OK) {
        return st;
    }

    if (len == 1U) {
        I2C1->CR1 &= ~(1UL << 10U); /* NACK */
        (void)I2C1->SR1;
        (void)I2C1->SR2;
        I2C1->CR1 |= (1UL << 9U); /* STOP */
    } else {
        (void)I2C1->SR1;
        (void)I2C1->SR2;
    }

    for (i = 0U; i < len; i++) {
        if ((len > 1U) && (i == (len - 1U))) {
            I2C1->CR1 &= ~(1UL << 10U); /* NACK */
            I2C1->CR1 |= (1UL << 9U);   /* STOP */
        }
        st = i2c_wait_sr1(1UL << 6U); /* RxNE */
        if (st != HAL_I2C_OK) {
            return st;
        }
        buf[i] = (uint8_t)(I2C1->DR & 0xFFUL);
    }

    return HAL_I2C_OK;
}
