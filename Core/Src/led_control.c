/*
 * led_control.c
 *
 *  Created on: Sep 25, 2025
 *      Author: ngocrc
 */


#include "led_control.h"
#include "com_service.h"
#include "main.h"
#include "usbd_cdc_if.h"

QueueHandle_t led_control_system_state;

static void StartLedControlTask(void *argument);

void led_control_init()
{
	/* create a queue to hold 1 element */
	led_control_system_state = xQueueCreate(1, sizeof(com_system_state_t));

    TaskHandle_t xHandle = NULL;

    /* Create the task, storing the handle. */
    BaseType_t ret = xTaskCreate(
        StartLedControlTask,        /* Function that implements the task. */
        "LedControlTask",           /* Text name for the task. */
        128,                        /* Stack size in words, not bytes. */
        NULL,                       /* Parameter passed into the task. */
        24,                         /* Priority at which the task is created. */
        &xHandle);                  /* Used to pass out the created task's handle. */
}

static void StartLedControlTask(void *argument)
{
    com_system_state_t system_state = SYSTEM_STATE_RESET;

    for(;;)
    {
        if(system_state == SYSTEM_STATE_RESET)
        {
            TickType_t blink_period = 100 / portTICK_PERIOD_MS;

            do
            {
                HAL_GPIO_TogglePin(BUILT_IN_LED_GPIO_Port, BUILT_IN_LED_Pin);
            }
            while(pdPASS != xQueueReceive(led_control_system_state, &system_state, blink_period));
        }
        else
        {
            /* turn on built-in LED */
            HAL_GPIO_WritePin(BUILT_IN_LED_GPIO_Port, BUILT_IN_LED_Pin, GPIO_PIN_RESET);

            /* wait for new state */
            xQueueReceive(led_control_system_state, &system_state, portMAX_DELAY);
        }
    }
}
