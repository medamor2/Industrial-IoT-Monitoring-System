#ifndef DATA_PROCESSING_H
#define DATA_PROCESSING_H

#include "app_types.h"
#include <stdbool.h>

/*
 * DataProcessing applies the local industrial logic: smoothing, thresholding,
 * and status classification. The module intentionally stays stateless from the
 * perspective of callers, so the RTOS tasks can remain simple.
 */
void DataProcessing_Init(void);
bool DataProcessing_ProcessSample(const sensor_sample_t *input, telemetry_frame_t *output);
const char *DataProcessing_StatusToString(system_status_t status);

#endif
