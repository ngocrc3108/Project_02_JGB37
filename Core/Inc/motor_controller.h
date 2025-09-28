/*
 * motor_controller.h
 *
 *  Created on: Dec 15, 2024
 *      Author: ngocrc
 */

#ifndef INC_MOTOR_CONTROLLER_H_
#define INC_MOTOR_CONTROLLER_H_

#include "encoder.h"
#include "motor_driver.h"
#include "pid.h"


typedef struct {
	double speed;
	double pid_speed;
	double target_speed;
	PID_TypeDef pid;
	encoder_t encoder;
	motor_t motor;
} PIDLoop_Typedef;

typedef struct PIDLoop_Attr_t
{
	int max_count_per_loop;
	int frequency;
	double p;
	double i;
	double d;
} PIDLoop_Attr_t;

extern PIDLoop_Typedef pid_loop_left;
extern PIDLoop_Typedef pid_loop_right;


extern void pid_set_common_parameter(PIDLoop_Attr_t param);
extern int pid_get_common_frequency();
extern void pid_loop_init(PIDLoop_Typedef* loop_inst);
extern void pid_loop_handler(PIDLoop_Typedef* loop_inst);
extern void pid_loop_set_speed(PIDLoop_Typedef* loop_inst, double speed);

#endif /* INC_MOTOR_CONTROLLER_H_ */
