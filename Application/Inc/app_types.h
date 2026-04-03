#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint16_t adc_temperature_raw;
    uint16_t adc_humidity_raw;
    uint16_t adc_vibration_raw;
    float temperature_c;
    float humidity_percent;
    float vibration_g;
    uint32_t timestamp_ms;
    uint8_t fault_mask;
} sensor_sample_t;

typedef enum
{
    SYSTEM_STATUS_OK = 0,
    SYSTEM_STATUS_WARNING,
    SYSTEM_STATUS_ALARM,
    SYSTEM_STATUS_SENSOR_FAULT,
    SYSTEM_STATUS_COMMS_FAULT
} system_status_t;

typedef struct
{
    uint32_t sequence;
    float temperature_c;
    float humidity_percent;
    float vibration_g;
    float temperature_filtered_c;
    float humidity_filtered_percent;
    float vibration_filtered_g;
    system_status_t status;
    uint8_t fault_mask;
    uint32_t timestamp_ms;
} telemetry_frame_t;

#endif
