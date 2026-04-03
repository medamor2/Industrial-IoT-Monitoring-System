#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

/*
 * Centralized application tuning constants.
 * Keeping these in one place makes CubeIDE reconfiguration and field tuning
 * simpler while reducing the chance of mismatched values between modules.
 */

#define APP_ADC_CHANNEL_COUNT               3U

#define APP_COMM_MAX_JSON_PAYLOAD           256U
#define APP_COMM_BUFFER_DEPTH               16U
#define APP_COMM_LINK_TIMEOUT_MS            40U
#define APP_COMM_RETRY_LIMIT                3U
#define APP_COMM_PING_PERIOD_MS             1000U

#define APP_SENSOR_SAMPLE_PERIOD_MS         10U
#define APP_TELEMETRY_QUEUE_DEPTH           8U
#define APP_RAW_QUEUE_DEPTH                 4U

#define APP_SENSOR_TASK_STACK_WORDS         384U
#define APP_PROCESSING_TASK_STACK_WORDS     512U
#define APP_COMM_TASK_STACK_WORDS           640U

#define APP_ADC_REFERENCE_VOLTAGE_MV      3300.0f
#define APP_ADC_FULL_SCALE_COUNTS         4095.0f
#define APP_LM35_MV_PER_C                   10.0f

#define APP_TEMP_WARNING_THRESHOLD_C        60.0f
#define APP_TEMP_ALARM_THRESHOLD_C          70.0f
#define APP_HUMIDITY_WARNING_THRESHOLD_PCT  85.0f
#define APP_VIBRATION_WARNING_THRESHOLD_G    1.50f
#define APP_VIBRATION_ALARM_THRESHOLD_G      2.50f
#define APP_FILTER_ALPHA                    0.20f

#define APP_UART_BAUD_RATE               115200U

/* TIM6 runs from an 84 MHz system clock with a /8400 prescaler in this build. */
#define APP_TIM6_PRESCALER               8399U
#define APP_TIM6_PERIOD_FROM_MS(ms)      (((ms) * 10U) - 1U)

#endif