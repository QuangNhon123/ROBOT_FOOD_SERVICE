/*
 * encoder_jgb27.c
 *
 *  Created on: Nov 21, 2026
 *      Author: Admin
 */

#ifndef SRC_ENCODER_JGB27_C_
#define SRC_ENCODER_JGB27_C_

#include "encoder_jgb37.h"

static TIM_HandleTypeDef *enc_left;
static TIM_HandleTypeDef *enc_right;

void Encoder_Init(TIM_HandleTypeDef *htim_left, TIM_HandleTypeDef *htim_right) {
    enc_left = htim_left;
    enc_right = htim_right;
    HAL_TIM_Encoder_Start(enc_left, TIM_CHANNEL_ALL);   // TIM1 (PA8, PA9)
    HAL_TIM_Encoder_Start(enc_right, TIM_CHANNEL_ALL);  // TIM3 (PA6, PA7)
}

/* Trả về số xung chênh lệch kể từ lần đọc trước và reset bộ đếm về 0 */
int16_t Encoder_GetDeltaLeft(void) {
    int16_t delta = (int16_t)__HAL_TIM_GET_COUNTER(enc_left);
    __HAL_TIM_SET_COUNTER(enc_left, 0);
    return delta;
}

int16_t Encoder_GetDeltaRight(void) {
    int16_t delta = (int16_t)__HAL_TIM_GET_COUNTER(enc_right);
    __HAL_TIM_SET_COUNTER(enc_right, 0);
    return delta;
}

#endif /* SRC_ENCODER_JGB27_C_ */
