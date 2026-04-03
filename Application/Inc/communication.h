#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include "app_types.h"
#include <stdbool.h>
#include <stddef.h>

/*
 * Communication is the transport boundary.
 * It formats telemetry, performs UART link checks, and buffers data when the
 * ESP32 or downstream MQTT path is unavailable.
 */
void Communication_Init(void);
bool Communication_SendTelemetry(const telemetry_frame_t *frame);
bool Communication_FlushBufferedFrames(void);
bool Communication_CheckLink(void);
size_t Communication_GetBufferedFrameCount(void);

#endif
