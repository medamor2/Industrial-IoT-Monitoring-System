#include "communication.h"

#include "app_config.h"
#include "main.h"
#include "data_processing.h"
#include "telemetry_buffer.h"
#include <stdio.h>
#include <string.h>

extern UART_HandleTypeDef huart2;

typedef struct
{
    bool linked;
    uint32_t retry_counter;
} communication_state_t;

static communication_state_t s_comm;

static bool Communication_TransmitLine(const char *line)
{
    if (HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)strlen(line), APP_COMM_LINK_TIMEOUT_MS) != HAL_OK)
    {
        return false;
    }

    return true;
}

static bool Communication_FormatJson(const telemetry_frame_t *frame, char *buffer, size_t buffer_len)
{
    /* Fixed-format JSON keeps the downstream broker and dashboard parsing simple. */
    int written = snprintf(
        buffer,
        buffer_len,
        "{\"seq\":%lu,\"temperature\":%.2f,\"humidity\":%.2f,\"vibration\":%.3f,\"temperature_filtered\":%.2f,\"humidity_filtered\":%.2f,\"vibration_filtered\":%.3f,\"status\":\"%s\",\"fault_mask\":%u,\"timestamp_ms\":%lu}\r\n",
        (unsigned long)frame->sequence,
        frame->temperature_c,
        frame->humidity_percent,
        frame->vibration_g,
        frame->temperature_filtered_c,
        frame->humidity_filtered_percent,
        frame->vibration_filtered_g,
        DataProcessing_StatusToString(frame->status),
        (unsigned int)frame->fault_mask,
        (unsigned long)frame->timestamp_ms);

    return (written > 0) && ((size_t)written < buffer_len);
}

static bool Communication_SendFrameNow(const telemetry_frame_t *frame)
{
    char json[APP_COMM_MAX_JSON_PAYLOAD];

    if (!Communication_FormatJson(frame, json, sizeof(json)))
    {
        return false;
    }

    if (!Communication_TransmitLine(json))
    {
        return false;
    }

    return true;
}

void Communication_Init(void)
{
    memset(&s_comm, 0, sizeof(s_comm));
    TelemetryBuffer_Init();
    s_comm.linked = false;
    s_comm.retry_counter = 0U;
}

bool Communication_CheckLink(void)
{
    const char *ping = "PING\r\n";
    uint8_t rx[8] = {0};

    if (HAL_UART_Transmit(&huart2, (uint8_t *)ping, (uint16_t)strlen(ping), APP_COMM_LINK_TIMEOUT_MS) != HAL_OK)
    {
        s_comm.linked = false;
        return false;
    }

    if (HAL_UART_Receive(&huart2, rx, 4U, APP_COMM_LINK_TIMEOUT_MS) != HAL_OK)
    {
        s_comm.linked = false;
        return false;
    }

    if ((memcmp(rx, "PONG", 4U) == 0) || (memcmp(rx, "ACK", 3U) == 0))
    {
        s_comm.linked = true;
        s_comm.retry_counter = 0U;
        return true;
    }

    s_comm.linked = false;
    return false;
}

bool Communication_SendTelemetry(const telemetry_frame_t *frame)
{
    if (frame == NULL)
    {
        return false;
    }

    if (s_comm.linked && Communication_SendFrameNow(frame))
    {
        return true;
    }

    TelemetryBuffer_Push(frame);
    s_comm.retry_counter++;

    if (s_comm.retry_counter >= APP_COMM_RETRY_LIMIT)
    {
        s_comm.linked = false;
        s_comm.retry_counter = 0U;
    }

    return false;
}

bool Communication_FlushBufferedFrames(void)
{
    telemetry_frame_t frame;
    bool all_sent = true;

    while (TelemetryBuffer_Pop(&frame))
    {
        if (!Communication_SendFrameNow(&frame))
        {
            TelemetryBuffer_Push(&frame);
            s_comm.linked = false;
            all_sent = false;
            break;
        }
    }

    return all_sent;
}

size_t Communication_GetBufferedFrameCount(void)
{
    return TelemetryBuffer_Count();
}
