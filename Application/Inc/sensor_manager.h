#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include "app_types.h"
#include <stdbool.h>
#include <stdint.h>

/*
 * SensorManager owns acquisition-facing behavior.
 * On real hardware it reads DMA-backed ADC samples; in simulation mode it can
 * synthesize reasonable values for bench testing or PC-side smoke tests.
 */
void SensorManager_Init(void);
bool SensorManager_ReadSample(sensor_sample_t *sample);
void SensorManager_SetSimulationMode(bool enabled);
bool SensorManager_IsSimulationMode(void);

#endif
