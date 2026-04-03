#ifndef MAIN_H
#define MAIN_H

#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

#define STATUS_LED_GPIO_Port    GPIOA
#define STATUS_LED_Pin          GPIO_PIN_5

void Error_Handler(void);

#endif
