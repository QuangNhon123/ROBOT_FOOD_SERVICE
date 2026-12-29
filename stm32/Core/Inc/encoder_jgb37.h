/*
 * encoder_jgb37.h
 *
 *  Created on: Nov 21, 2026
 *      Author: Admin
 */

#ifndef INC_ENCODER_JGB37_H_
#define INC_ENCODER_JGB37_H_

#include "main.h"

void Encoder_Init(TIM_HandleTypeDef *htim_left, TIM_HandleTypeDef *htim_right);
int16_t Encoder_GetDeltaLeft(void);
int16_t Encoder_GetDeltaRight(void);

#endif /* INC_ENCODER_JGB37_H_ */
