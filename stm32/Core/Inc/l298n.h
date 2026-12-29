/*
 * l298n.h
 *
 *  Created on: Nov 21, 2026
 *      Author: Admin
 */

#ifndef INC_L298N_H_
#define INC_L298N_H_


#include "main.h"

void Motor_Init(TIM_HandleTypeDef *htim_pwm);
/* speed nhận giá trị từ -100 (lùi tối đa) đến +100 (tiến tối đa), 0 là dừng */
void Motor_SetSpeed(int16_t left_speed, int16_t right_speed);


#endif /* INC_L298N_H_ */
