#ifndef SYSTEM_HEALTH_H
#define SYSTEM_HEALTH_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    SYSTEM_HEALTH_SENSOR = 0,
    SYSTEM_HEALTH_PROCESSING,
    SYSTEM_HEALTH_COMMUNICATION,
    SYSTEM_HEALTH_COUNT
} system_health_task_t;

void SystemHealth_Init(void);
void SystemHealth_MarkAlive(system_health_task_t task_id);
void SystemHealth_ServiceWatchdog(void);
bool SystemHealth_AllTasksHealthy(void);

#endif
