#include "freertos.h"

#include "main.h"
#include "app_config.h"
#include "app_types.h"
#include "sensor_manager.h"
#include "data_processing.h"
#include "communication.h"
#include "system_health.h"

static TaskHandle_t s_sensorTaskHandle;
static TaskHandle_t s_processingTaskHandle;
static TaskHandle_t s_commTaskHandle;
static QueueHandle_t s_rawQueue;
static QueueHandle_t s_telemetryQueue;

/* Sensor task is woken by the periodic timer interrupt. */
static void StartSensorTask(void *argument)
{
    (void)argument;

    sensor_sample_t sample;

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (SensorManager_ReadSample(&sample))
        {
            if (xQueueSendToBack(s_rawQueue, &sample, 0U) != pdTRUE)
            {
                sensor_sample_t discarded;
                (void)xQueueReceive(s_rawQueue, &discarded, 0U);
                (void)xQueueSendToBack(s_rawQueue, &sample, 0U);
            }

            SystemHealth_MarkAlive(SYSTEM_HEALTH_SENSOR);
        }
    }
}

/* Processing remains a separate task so filtering and status logic can scale. */
static void StartProcessingTask(void *argument)
{
    (void)argument;

    sensor_sample_t raw_sample;
    telemetry_frame_t telemetry;

    for (;;)
    {
        if (xQueueReceive(s_rawQueue, &raw_sample, portMAX_DELAY) == pdTRUE)
        {
            if (DataProcessing_ProcessSample(&raw_sample, &telemetry))
            {
                if (xQueueSendToBack(s_telemetryQueue, &telemetry, 0U) != pdTRUE)
                {
                    telemetry_frame_t discarded;
                    (void)xQueueReceive(s_telemetryQueue, &discarded, 0U);
                    (void)xQueueSendToBack(s_telemetryQueue, &telemetry, 0U);
                }

                SystemHealth_MarkAlive(SYSTEM_HEALTH_PROCESSING);
            }
        }
    }
}

/* Communication task owns the UART link and retries buffered telemetry. */
static void StartCommunicationTask(void *argument)
{
    (void)argument;

    telemetry_frame_t telemetry;
    TickType_t lastLinkCheck = 0U;

    for (;;)
    {
        if (xQueueReceive(s_telemetryQueue, &telemetry, pdMS_TO_TICKS(250U)) == pdTRUE)
        {
            (void)Communication_SendTelemetry(&telemetry);
            SystemHealth_MarkAlive(SYSTEM_HEALTH_COMMUNICATION);
        }

        if ((xTaskGetTickCount() - lastLinkCheck) >= pdMS_TO_TICKS(APP_COMM_PING_PERIOD_MS))
        {
            if (!Communication_CheckLink())
            {
                (void)Communication_FlushBufferedFrames();
            }

            SystemHealth_ServiceWatchdog();
            /* A visible heartbeat helps during bring-up on the bench. */
            HAL_GPIO_TogglePin(STATUS_LED_GPIO_Port, STATUS_LED_Pin);
            lastLinkCheck = xTaskGetTickCount();
        }
    }
}

void MX_FREERTOS_Init(void)
{
    SystemHealth_Init();

    s_rawQueue = xQueueCreate(APP_RAW_QUEUE_DEPTH, sizeof(sensor_sample_t));
    s_telemetryQueue = xQueueCreate(APP_TELEMETRY_QUEUE_DEPTH, sizeof(telemetry_frame_t));

    if ((s_rawQueue == NULL) || (s_telemetryQueue == NULL))
    {
        Error_Handler();
    }

    xTaskCreate(StartSensorTask, "SensorTask", APP_SENSOR_TASK_STACK_WORDS, NULL, tskIDLE_PRIORITY + 3U, &s_sensorTaskHandle);
    xTaskCreate(StartProcessingTask, "ProcessingTask", APP_PROCESSING_TASK_STACK_WORDS, NULL, tskIDLE_PRIORITY + 2U, &s_processingTaskHandle);
    xTaskCreate(StartCommunicationTask, "CommunicationTask", APP_COMM_TASK_STACK_WORDS, NULL, tskIDLE_PRIORITY + 1U, &s_commTaskHandle);

    if ((s_sensorTaskHandle == NULL) || (s_processingTaskHandle == NULL) || (s_commTaskHandle == NULL))
    {
        Error_Handler();
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        vTaskNotifyGiveFromISR(s_sensorTaskHandle, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}
