#include "system_health.h"

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

extern IWDG_HandleTypeDef hiwdg;

static volatile TickType_t s_lastAlive[SYSTEM_HEALTH_COUNT];

void SystemHealth_Init(void)
{
    memset((void *)s_lastAlive, 0, sizeof(s_lastAlive));
}

void SystemHealth_MarkAlive(system_health_task_t task_id)
{
    if (task_id < SYSTEM_HEALTH_COUNT)
    {
        s_lastAlive[task_id] = xTaskGetTickCount();
    }
}

bool SystemHealth_AllTasksHealthy(void)
{
    const TickType_t now = xTaskGetTickCount();
    const TickType_t timeout = pdMS_TO_TICKS(1500U);

    return ((now - s_lastAlive[SYSTEM_HEALTH_SENSOR] < timeout) &&
            (now - s_lastAlive[SYSTEM_HEALTH_PROCESSING] < timeout) &&
            (now - s_lastAlive[SYSTEM_HEALTH_COMMUNICATION] < timeout));
}

void SystemHealth_ServiceWatchdog(void)
{
    if (SystemHealth_AllTasksHealthy())
    {
        HAL_IWDG_Refresh(&hiwdg);
    }
}
