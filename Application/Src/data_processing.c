#include "data_processing.h"

#include "app_config.h"
#include <string.h>

typedef struct
{
    float temperature_filtered;
    float humidity_filtered;
    float vibration_filtered;
    bool initialized;
    uint32_t sequence;
} processing_state_t;

static processing_state_t s_state;

static float DataProcessing_Ema(float previous, float current)
{
    return (APP_FILTER_ALPHA * current) + ((1.0f - APP_FILTER_ALPHA) * previous);
}

void DataProcessing_Init(void)
{
    memset(&s_state, 0, sizeof(s_state));
}

const char *DataProcessing_StatusToString(system_status_t status)
{
    switch (status)
    {
        case SYSTEM_STATUS_OK:
            return "OK";
        case SYSTEM_STATUS_WARNING:
            return "WARNING";
        case SYSTEM_STATUS_ALARM:
            return "ALARM";
        case SYSTEM_STATUS_SENSOR_FAULT:
            return "SENSOR_FAULT";
        case SYSTEM_STATUS_COMMS_FAULT:
            return "COMMS_FAULT";
        default:
            return "UNKNOWN";
    }
}

bool DataProcessing_ProcessSample(const sensor_sample_t *input, telemetry_frame_t *output)
{
    if ((input == NULL) || (output == NULL))
    {
        return false;
    }

    if (!s_state.initialized)
    {
        s_state.temperature_filtered = input->temperature_c;
        s_state.humidity_filtered = input->humidity_percent;
        s_state.vibration_filtered = input->vibration_g;
        s_state.initialized = true;
    }
    else
    {
        s_state.temperature_filtered = DataProcessing_Ema(s_state.temperature_filtered, input->temperature_c);
        s_state.humidity_filtered = DataProcessing_Ema(s_state.humidity_filtered, input->humidity_percent);
        s_state.vibration_filtered = DataProcessing_Ema(s_state.vibration_filtered, input->vibration_g);
    }

    output->sequence = ++s_state.sequence;
    output->temperature_c = input->temperature_c;
    output->humidity_percent = input->humidity_percent;
    output->vibration_g = input->vibration_g;
    output->temperature_filtered_c = s_state.temperature_filtered;
    output->humidity_filtered_percent = s_state.humidity_filtered;
    output->vibration_filtered_g = s_state.vibration_filtered;
    output->fault_mask = input->fault_mask;
    output->timestamp_ms = input->timestamp_ms;

    output->status = SYSTEM_STATUS_OK;

    if (input->fault_mask != 0U)
    {
        output->status = SYSTEM_STATUS_SENSOR_FAULT;
        return true;
    }

    if ((s_state.temperature_filtered >= APP_TEMP_ALARM_THRESHOLD_C) ||
        (s_state.vibration_filtered >= APP_VIBRATION_ALARM_THRESHOLD_G))
    {
        output->status = SYSTEM_STATUS_ALARM;
    }
    else if ((s_state.temperature_filtered >= APP_TEMP_WARNING_THRESHOLD_C) ||
             (s_state.vibration_filtered >= APP_VIBRATION_WARNING_THRESHOLD_G) ||
             (s_state.humidity_filtered >= APP_HUMIDITY_WARNING_THRESHOLD_PCT))
    {
        output->status = SYSTEM_STATUS_WARNING;
    }

    return true;
}
