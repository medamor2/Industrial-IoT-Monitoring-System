#include "telemetry_buffer.h"

#include "app_config.h"
#include <string.h>

typedef struct
{
    telemetry_frame_t frames[APP_COMM_BUFFER_DEPTH];
    size_t head;
    size_t tail;
    size_t count;
} telemetry_buffer_state_t;

static telemetry_buffer_state_t s_buffer;

void TelemetryBuffer_Init(void)
{
    memset(&s_buffer, 0, sizeof(s_buffer));
}

bool TelemetryBuffer_Push(const telemetry_frame_t *frame)
{
    if (frame == NULL)
    {
        return false;
    }

    if (s_buffer.count == APP_COMM_BUFFER_DEPTH)
    {
        /*
         * Drop the oldest entry when the buffer is full.
         * This keeps the newest industrial telemetry available for delivery.
         */
        s_buffer.tail = (s_buffer.tail + 1U) % APP_COMM_BUFFER_DEPTH;
        s_buffer.count--;
    }

    s_buffer.frames[s_buffer.head] = *frame;
    s_buffer.head = (s_buffer.head + 1U) % APP_COMM_BUFFER_DEPTH;
    s_buffer.count++;
    return true;
}

bool TelemetryBuffer_Pop(telemetry_frame_t *frame)
{
    if ((frame == NULL) || (s_buffer.count == 0U))
    {
        return false;
    }

    *frame = s_buffer.frames[s_buffer.tail];
    s_buffer.tail = (s_buffer.tail + 1U) % APP_COMM_BUFFER_DEPTH;
    s_buffer.count--;
    return true;
}

size_t TelemetryBuffer_Count(void)
{
    return s_buffer.count;
}