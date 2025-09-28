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
#include "led_control.h"
#include "string.h"

static ComStatus_t com_write_velocity_service(uint8_t* data);
static ComStatus_t com_read_encoder_service();
static ComStatus_t com_out_of_service();
static ComStatus_t com_set_parameter(uint8_t* data);
static ComStatus_t com_set_system_mode(uint8_t* data);

QueueHandle_t com_pid_target_speeds_queue;
QueueHandle_t com_encoder_delta_counts_queue;
QueueHandle_t main_task_system_state;

void com_init()
{
	/* create a queue to hold 1 element */
	com_pid_target_speeds_queue = xQueueCreate(1, sizeof(com_pid_target_speeds_t));

	/* create a queue to hold 1 element */
	com_encoder_delta_counts_queue = xQueueCreate(1, sizeof(com_encoder_delta_counts_t));

	/* create a queue to hold 1 element */
	main_task_system_state = xQueueCreate(1, sizeof(com_system_state_t));
}

ComStatus_t com_handler(uint8_t* data, uint32_t len)
{
	ComStatus_t status = COM_STATUS_OK;

	if(len == 1 && data[0] == COM_SERVICE_READ_ENCODER)
		status = com_read_encoder_service();
	else if(len == 3 && data[0] == COM_SERVICE_VELOCITY_WRITE)
		status = com_write_velocity_service(data);
	else if(data[0] == COM_SERVICE_SET_PARAMETER)
		com_set_parameter(data);
	else if(data[0] == COM_SERVICE_SET_SYSTEM_MODE)
		status = com_set_system_mode(data);
	else
		status = com_out_of_service(); // send back negative code

	return status;
}

static ComStatus_t com_read_encoder_service()
{
	int8_t data[3];
	BaseType_t pxHigherPriorityTaskWoken;
	static com_encoder_delta_counts_t delta_count = {
		.left = 0,
		.right = 0,
	};
	
	/* update delta_count if there is any, otherwise use old value */
	xQueueReceiveFromISR(com_encoder_delta_counts_queue, &delta_count, &pxHigherPriorityTaskWoken);
	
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

static ComStatus_t com_set_parameter(uint8_t* data)
{
	ComStatus_t ret = COM_STATUS_OK;
	/*
		int max_count_per_loop; 4 bytes
		int frequency; 4 bytes
		double p; 8 bytes
		double i; 8 bytes
		double d; 8 bytes
	*/
	PIDLoop_Attr_t pid_parameter;

	/* make shallow copy */
	memcpy(&pid_parameter, &data[1], sizeof(pid_parameter));
	pid_set_common_parameter(pid_parameter);

	uint8_t buffer[1] = {COM_SERVICE_SET_PARAMETER};

	if(USBD_OK != CDC_Transmit_FS(buffer, sizeof(buffer)))
	{
		ret = COM_STATUS_ERR;
	}

	return ret;
}

static ComStatus_t com_set_system_mode(uint8_t* data)
{
	ComStatus_t ret = COM_STATUS_OK;
	com_system_state_t state = (com_system_state_t)data[1];
	BaseType_t xHigherPriorityTaskWoken[2] = {pdFALSE, pdFALSE};

	if(!(pdPASS == xQueueOverwriteFromISR(led_control_system_state, &state, &xHigherPriorityTaskWoken[0])
		&& pdPASS == xQueueOverwriteFromISR(main_task_system_state, &state, &xHigherPriorityTaskWoken[1])))
	{
		ret = COM_STATUS_ERR;
	}

	uint8_t buffer[1] = {COM_SERVICE_SET_SYSTEM_MODE};

	if(USBD_OK != CDC_Transmit_FS(buffer, sizeof(buffer)))
	{
		ret = COM_STATUS_ERR;
	}

	return ret;
}

static ComStatus_t com_out_of_service()
{
	uint8_t data[1] = {COM_SERVICE_NEGATIVE_RESPONE};

	uint8_t result = CDC_Transmit_FS(data, sizeof(data));

	if(result == USBD_OK)
		return COM_STATUS_OK;

	return COM_STATUS_ERR;
}
