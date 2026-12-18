#include "app/temp_monitor.h"
#include "mock_hal.h"
#include "unity.h"

#include <string.h>

static temp_monitor_t g_mon;

void setUp(void)
{
    mock_hal_reset();
    temp_monitor_init(&g_mon, 0x48U, 30000, 2000);
}

void tearDown(void) {}

void test_init_sets_idle_and_turns_led_off(void)
{
    TEST_ASSERT_EQUAL_INT(TEMP_STATE_IDLE, temp_monitor_get_state(&g_mon));
    TEST_ASSERT_FALSE(mock_hal_get_led());
    TEST_ASSERT_NOT_NULL(strstr(mock_hal_get_uart_log(), "[IDLE]"));
}

void test_first_step_transitions_idle_to_sampling(void)
{
    temp_monitor_step(&g_mon);
    TEST_ASSERT_EQUAL_INT(TEMP_STATE_SAMPLING, temp_monitor_get_state(&g_mon));
    TEST_ASSERT_NOT_NULL(strstr(mock_hal_get_uart_log(), "[SAMPLING] Entering sampling state"));
}

void test_sampling_below_threshold_stays_sampling_and_logs_temp(void)
{
    /* 25.0 C -> 0x19, 0x00 -> 25000 mC */
    mock_hal_set_temp_raw(0x19U, 0x00U);
    temp_monitor_step(&g_mon); /* IDLE -> SAMPLING */
    temp_monitor_step(&g_mon); /* Read 25.0 C */

    TEST_ASSERT_EQUAL_INT(TEMP_STATE_SAMPLING, temp_monitor_get_state(&g_mon));
    TEST_ASSERT_EQUAL_INT32(25000, temp_monitor_get_last_temp_mc(&g_mon));
    TEST_ASSERT_EQUAL_UINT8(0x48U, mock_hal_get_last_i2c_addr());
    TEST_ASSERT_EQUAL_UINT8(0x00U, mock_hal_get_last_i2c_reg());
    TEST_ASSERT_FALSE(mock_hal_get_led());
    TEST_ASSERT_NOT_NULL(strstr(mock_hal_get_uart_log(), "[SAMPLING] Temp: 25000 mC"));
}

void test_sampling_above_threshold_transitions_to_alert_and_sets_led(void)
{
    /* 32.0 C -> 0x20, 0x00 -> 32000 mC */
    mock_hal_set_temp_raw(0x20U, 0x00U);
    temp_monitor_step(&g_mon); /* IDLE -> SAMPLING */
    temp_monitor_step(&g_mon); /* Read 32.0 C -> ALERT */

    TEST_ASSERT_EQUAL_INT(TEMP_STATE_ALERT, temp_monitor_get_state(&g_mon));
    TEST_ASSERT_EQUAL_INT32(32000, temp_monitor_get_last_temp_mc(&g_mon));
    TEST_ASSERT_TRUE(mock_hal_get_led());
    TEST_ASSERT_NOT_NULL(strstr(mock_hal_get_uart_log(), "[ALERT] Temp: 32000 mC"));
}

void test_alert_toggles_led_while_above_clear_threshold(void)
{
    mock_hal_set_temp_raw(0x20U, 0x00U); /* 32.0 C */
    temp_monitor_step(&g_mon);           /* IDLE -> SAMPLING */
    temp_monitor_step(&g_mon);           /* SAMPLING -> ALERT (LED ON) */
    TEST_ASSERT_TRUE(mock_hal_get_led());

    /* 29.0 C is >= (30000 - 2000 = 28000 mC), so stay in ALERT and toggle LED */
    mock_hal_set_temp_raw(0x1DU, 0x00U);
    temp_monitor_step(&g_mon);
    TEST_ASSERT_EQUAL_INT(TEMP_STATE_ALERT, temp_monitor_get_state(&g_mon));
    TEST_ASSERT_FALSE(mock_hal_get_led());
    TEST_ASSERT_EQUAL_UINT32(1U, mock_hal_get_led_toggle_count());

    temp_monitor_step(&g_mon);
    TEST_ASSERT_TRUE(mock_hal_get_led());
    TEST_ASSERT_EQUAL_UINT32(2U, mock_hal_get_led_toggle_count());
}

void test_alert_clears_when_below_hysteresis_threshold(void)
{
    mock_hal_set_temp_raw(0x20U, 0x00U); /* 32.0 C */
    temp_monitor_step(&g_mon);           /* IDLE -> SAMPLING */
    temp_monitor_step(&g_mon);           /* SAMPLING -> ALERT */
    TEST_ASSERT_EQUAL_INT(TEMP_STATE_ALERT, temp_monitor_get_state(&g_mon));

    /* 27.0 C < 28000 mC -> back to SAMPLING, LED OFF */
    mock_hal_set_temp_raw(0x1BU, 0x00U);
    temp_monitor_step(&g_mon);
    TEST_ASSERT_EQUAL_INT(TEMP_STATE_SAMPLING, temp_monitor_get_state(&g_mon));
    TEST_ASSERT_FALSE(mock_hal_get_led());
    TEST_ASSERT_NOT_NULL(strstr(mock_hal_get_uart_log(), "alert cleared"));
}

void test_i2c_error_increments_error_count_and_logs_error(void)
{
    temp_monitor_step(&g_mon); /* IDLE -> SAMPLING */
    mock_hal_set_i2c_status(HAL_I2C_ERR_TIMEOUT);
    temp_monitor_step(&g_mon);

    TEST_ASSERT_EQUAL_INT(TEMP_STATE_SAMPLING, temp_monitor_get_state(&g_mon));
    TEST_ASSERT_EQUAL_UINT32(1U, g_mon.error_count);
    TEST_ASSERT_NOT_NULL(strstr(mock_hal_get_uart_log(), "[ERROR]"));
}

void test_negative_temperature_decoding(void)
{
    /* -5.0 C in 12-bit TMP102: 0xFB, 0x00 */
    mock_hal_set_temp_raw(0xFBU, 0x00U);
    temp_monitor_step(&g_mon);
    temp_monitor_step(&g_mon);

    TEST_ASSERT_EQUAL_INT32(-5000, temp_monitor_get_last_temp_mc(&g_mon));
    TEST_ASSERT_NOT_NULL(strstr(mock_hal_get_uart_log(), "-5000 mC"));
}

void test_null_pointer_guards(void)
{
    temp_monitor_init(NULL, 0x48U, 30000, 2000);
    temp_monitor_step(NULL);
    TEST_ASSERT_EQUAL_INT(TEMP_STATE_IDLE, temp_monitor_get_state(NULL));
    TEST_ASSERT_EQUAL_INT32(0, temp_monitor_get_last_temp_mc(NULL));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_sets_idle_and_turns_led_off);
    RUN_TEST(test_first_step_transitions_idle_to_sampling);
    RUN_TEST(test_sampling_below_threshold_stays_sampling_and_logs_temp);
    RUN_TEST(test_sampling_above_threshold_transitions_to_alert_and_sets_led);
    RUN_TEST(test_alert_toggles_led_while_above_clear_threshold);
    RUN_TEST(test_alert_clears_when_below_hysteresis_threshold);
    RUN_TEST(test_i2c_error_increments_error_count_and_logs_error);
    RUN_TEST(test_negative_temperature_decoding);
    RUN_TEST(test_null_pointer_guards);
    return UNITY_END();
}
