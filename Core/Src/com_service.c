/*
 * com_service.c
 *
 *  Created on: Dec 18, 2024
 *      Author: ngocrc
 */

#include "com_service.h"
#include "motor_controller.h"
#include "usbd_cdc_if.h"
#include "motor_controller.h"
#include "encoder.h"

static ComStatus_t com_write_velocity_service(uint8_t* data);
static ComStatus_t com_read_encoder_service();
static ComStatus_t com_out_of_service();

QueueHandle_t com_pid_target_speeds_queue;
QueueHandle_t com_encoder_delta_counts_queue;

void com_init()
{
	/* create a queue to hold 1 element */
	com_pid_target_speeds_queue = xQueueCreate(1, sizeof(com_pid_target_speeds_t));

	/* create a queue to hold 1 element */
	com_encoder_delta_counts_queue = xQueueCreate(1, sizeof(com_encoder_delta_counts_t));
}

ComStatus_t com_handler(uint8_t* data, uint32_t len)
{
	ComStatus_t status = COM_STATUS_OK;

	if(len == 1 && data[0] == COM_SERVICE_READ_ENCODER)
		status = com_read_encoder_service();
	else if(len == 3 && data[0] == COM_SERVICE_VELOCITY_WRITE)
		status = com_write_velocity_service(data);
	else
		status = com_out_of_service(); // send back negative code

	return status;
}

static ComStatus_t com_read_encoder_service()
{
	int8_t data[3];
	BaseType_t pxHigherPriorityTaskWoken;
	com_encoder_delta_counts_t delta_count;
	
	if(pdFALSE == xQueueReceiveFromISR(com_encoder_delta_counts_queue, &delta_count, &pxHigherPriorityTaskWoken))
	{
		return COM_STATUS_ERR;
	}
	
	/* data[1]: left encoder delta count. data[2]: right encoder delta count */
	data[0] = COM_SERVICE_READ_ENCODER;
	data[1] = delta_count.left;
	data[2] = delta_count.right;

	if(USBD_OK == CDC_Transmit_FS((uint8_t*)&data, sizeof(data)))
		return COM_STATUS_OK;

	return COM_STATUS_ERR;
}

static ComStatus_t com_write_velocity_service(uint8_t* data)
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	
	com_pid_target_speeds_t speed;
	speed.left = (double)((int8_t)data[1]);
	speed.right = (double)((int8_t)data[2]);

	xQueueOverwriteFromISR(com_pid_target_speeds_queue, &speed, &xHigherPriorityTaskWoken);

	uint8_t response[1] = {COM_SERVICE_VELOCITY_WRITE};
	uint8_t result = CDC_Transmit_FS(response, sizeof(response));

	if(result == USBD_OK)
		return COM_STATUS_OK;

	return COM_STATUS_ERR;
}

static ComStatus_t com_out_of_service()
{
	uint8_t data[1] = {COM_SERVICE_NEGATIVE_RESPONE};

	uint8_t result = CDC_Transmit_FS(data, sizeof(data));

	if(result == USBD_OK)
		return COM_STATUS_OK;

	return COM_STATUS_ERR;
}
