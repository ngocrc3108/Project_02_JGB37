/*
 * com_service.h
 *
 *  Created on: Dec 17, 2024
 *      Author: ngocrc
 */

#ifndef INC_COM_SERVICE_H_
#define INC_COM_SERVICE_H_

#include "stdint.h"
#include "FreeRTOS.h"
#include "queue.h"

typedef enum {
	COM_SERVICE_READ_ENCODER = 0x04,
	COM_SERVICE_VELOCITY_WRITE = 0x05,
	COM_SERVICE_SET_PARAMETER = 0x06,
	COM_SERVICE_SET_SYSTEM_MODE = 0x07,
	COM_SERVICE_NEGATIVE_RESPONE = 0x7F,
} ComService_t;

typedef enum {
	COM_STATUS_OK = 0,
	COM_STATUS_ERR,
} ComStatus_t;

typedef struct com_pid_target_speeds_t
{
	double left;
	double right;
} com_pid_target_speeds_t;

typedef struct com_encoder_delta_counts_t
{
	int8_t left;
	int8_t right;
} com_encoder_delta_counts_t;

typedef enum com_system_state_t
{
	SYSTEM_STATE_RESET = 0,
	SYSTEM_STATE_RUNNING = 1,
} com_system_state_t;

extern QueueHandle_t com_pid_target_speeds_queue;
extern QueueHandle_t com_encoder_delta_counts_queue;
extern QueueHandle_t main_task_system_state;

void com_init();
ComStatus_t com_handler(uint8_t* data, uint32_t len);
void com_get_target_speeds(double* speeds);

#endif /* INC_COM_SERVICE_H_ */
