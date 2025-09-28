/*
 * led_control.h
 *
 *  Created on: Sep 25, 2025
 *      Author: ngocrc
 */

#ifndef INC_LED_CONTROL_H_
#define INC_LED_CONTROL_H_


#include "FreeRTOS.h"
#include "queue.h"

void led_control_init();

extern QueueHandle_t led_control_system_state;

#endif /* INC_LED_CONTROL_H_ */
