/*
 * com_service.c
 *
 *  Created on: Dec 18, 2024
 *      Author: ngocrc
 */

#include "com_service.h"
#include "motor_controller.h"
#include "usbd_cdc_if.h"

static ComStatus_t com_write_velocity_service(uint8_t* data);
static ComStatus_t com_read_encoder_service();
static ComStatus_t com_out_of_service();

/* Since directly updating pid_loop.target_speed in ISR is not safe, this buffer is used to store the value and later user can request to update
 * target_speeds in an ISR safe context (all interrupts are disabled)
 * {left, right}
*/
static double target_speeds[2];

void com_init()
{
	target_speeds[0] = 0;
	target_speeds[1] = 0;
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
	data[0] = COM_SERVICE_READ_ENCODER;
	data[1] = pid_loop_left.encoder.delta_count;
	data[2] = pid_loop_right.encoder.delta_count;

	uint8_t result = CDC_Transmit_FS((uint8_t*)&data, sizeof(data));

	if(result == USBD_OK)
		return COM_STATUS_OK;

	return COM_STATUS_ERR;
}

static ComStatus_t com_write_velocity_service(uint8_t* data)
{
	target_speeds[0] = (double)((int8_t)data[1]);
	target_speeds[1] = (double)((int8_t)data[2]);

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

void com_get_target_speeds(double* speeds)
{
	speeds[0] = target_speeds[0];
	speeds[1] = target_speeds[1];
}