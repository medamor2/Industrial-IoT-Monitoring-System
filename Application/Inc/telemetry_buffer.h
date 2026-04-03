#ifndef TELEMETRY_BUFFER_H
#define TELEMETRY_BUFFER_H

#include "app_types.h"
#include <stdbool.h>
#include <stddef.h>

/*
 * Compact ring buffer for deferred telemetry.
 * The communication task uses this when the link is down, so samples are not
 * lost immediately and the push/pop operations stay O(1).
 */
void TelemetryBuffer_Init(void);
bool TelemetryBuffer_Push(const telemetry_frame_t *frame);
bool TelemetryBuffer_Pop(telemetry_frame_t *frame);
size_t TelemetryBuffer_Count(void);

#endif