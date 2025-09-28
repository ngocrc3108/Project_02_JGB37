/*
 * motor_controller.c
 *
 *  Created on: Dec 15, 2024
 *      Author: ngocrc
 */

#include "motor_controller.h"

PIDLoop_Typedef pid_loop_left;
PIDLoop_Typedef pid_loop_right;

static PIDLoop_Attr_t pid_parameter;

void pid_set_common_parameter(PIDLoop_Attr_t param)
{
	pid_parameter = param;
}

int pid_get_common_frequency()
{
	return pid_parameter.frequency;
}

void pid_loop_handler(PIDLoop_Typedef* loop_inst)
{
	loop_inst->speed = (double)loop_inst->encoder.delta_count;

	PID_Compute(&loop_inst->pid);

	motor_move_operate(&loop_inst->motor, (int)((loop_inst->pid_speed / pid_parameter.max_count_per_loop) * MOTOR_MAX_SPEED));
}

void pid_loop_init(PIDLoop_Typedef* loop_inst)
{
  PID(&loop_inst->pid, &loop_inst->speed, &loop_inst->pid_speed, &loop_inst->target_speed,
	pid_parameter.p, pid_parameter.i, pid_parameter.d, _PID_P_ON_E, _PID_CD_DIRECT);
  PID_SetMode(&loop_inst->pid, _PID_MODE_AUTOMATIC);
  PID_SetSampleTime(&loop_inst->pid, 1000.0 / pid_parameter.frequency);
  PID_SetOutputLimits(&loop_inst->pid, -pid_parameter.max_count_per_loop, pid_parameter.max_count_per_loop);
}

void pid_loop_set_speed(PIDLoop_Typedef* loop_inst, double speed)
{
	loop_inst->target_speed = speed;
}
