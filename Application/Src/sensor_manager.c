#include "sensor_manager.h"

#include "app_config.h"
#include "main.h"
#include <string.h>

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim6;

static uint16_t s_adc_dma_buffer[SENSOR_ADC_CHANNEL_COUNT];
static bool s_simulation_mode = true;

static float SensorManager_RawToTemperature(uint16_t raw)
{
    const float voltage_mv = ((float)raw * APP_ADC_REFERENCE_VOLTAGE_MV) / APP_ADC_FULL_SCALE_COUNTS;
    return voltage_mv / APP_LM35_MV_PER_C;
}

static float SensorManager_RawToHumidity(uint16_t raw)
{
    const float min_percent = 10.0f;
    const float span_percent = 80.0f;
    return min_percent + (((float)raw / APP_ADC_FULL_SCALE_COUNTS) * span_percent);
}

static float SensorManager_RawToVibration(uint16_t raw)
{
    const float span_g = 5.0f;
    return ((float)raw / APP_ADC_FULL_SCALE_COUNTS) * span_g;
}

void SensorManager_SetSimulationMode(bool enabled)
{
    s_simulation_mode = enabled;
}

bool SensorManager_IsSimulationMode(void)
{
    return s_simulation_mode;
}

void SensorManager_Init(void)
{
    memset(s_adc_dma_buffer, 0, sizeof(s_adc_dma_buffer));
    /* DMA runs continuously, so the sensor task only consumes the latest frame. */
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)s_adc_dma_buffer, APP_ADC_CHANNEL_COUNT);
}

bool SensorManager_ReadSample(sensor_sample_t *sample)
{
    if (sample == NULL)
    {
        return false;
    }

    memset(sample, 0, sizeof(*sample));

    sample->adc_temperature_raw = s_adc_dma_buffer[0];
    sample->adc_humidity_raw = s_adc_dma_buffer[1];
    sample->adc_vibration_raw = s_adc_dma_buffer[2];
    sample->timestamp_ms = HAL_GetTick();

    sample->temperature_c = SensorManager_RawToTemperature(sample->adc_temperature_raw);
    sample->humidity_percent = SensorManager_RawToHumidity(sample->adc_humidity_raw);
    sample->vibration_g = SensorManager_RawToVibration(sample->adc_vibration_raw);

    if (s_simulation_mode)
    {
        /*
         * Deterministic fallback data keeps the rest of the pipeline testable
         * even when a real sensor is absent on the bench.
         */
        float tick_seconds = (float)(sample->timestamp_ms % 10000U) / 1000.0f;
        sample->temperature_c = 24.0f + (tick_seconds * 0.15f);
        sample->humidity_percent = 52.0f + ((float)(sample->timestamp_ms % 3000U) / 3000.0f) * 8.0f;
        sample->vibration_g = 0.15f + ((float)(sample->adc_vibration_raw) / APP_ADC_FULL_SCALE_COUNTS) * 0.8f;
    }

    sample->fault_mask = 0U;
    return true;
}
