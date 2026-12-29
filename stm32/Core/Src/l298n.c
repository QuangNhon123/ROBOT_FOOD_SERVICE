/*
 * l298n.c
 *
 *  Created on: Nov 21, 2026
 *      Author: Admin
 */


#include "l298n.h"
#include <stdlib.h>

static TIM_HandleTypeDef *pwm_timer;

void Motor_Init(TIM_HandleTypeDef *htim_pwm) {
    pwm_timer = htim_pwm;
    pwm_timer = htim_pwm;

    // PA15 -> ENA (Động cơ phải)
    if (HAL_TIM_PWM_Start(pwm_timer, TIM_CHANNEL_1) != HAL_OK)
    {
           Error_Handler();
    }
    // PB3 -> ENB (Động cơ trái)
    if (HAL_TIM_PWM_Start(pwm_timer, TIM_CHANNEL_2) != HAL_OK)
    {
           Error_Handler();
    }
    Motor_SetSpeed(0, 0);
}

void Motor_SetSpeed(int16_t left_speed, int16_t right_speed) {
    /* Giới hạn dải tốc độ [-100, 100] */
    if (left_speed > 1000) left_speed = 1000;
    if (left_speed < -1000) left_speed = -1000;
    if (right_speed > 1000) right_speed = 1000;
    if (right_speed < -1000) right_speed = -1000;

    /* 1. Điều khiển động cơ PHẢI (ENA = TIM2_CH1, IN1 = PB7, IN2 = PB6) */
    if (right_speed > 0) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);
    } else if (right_speed < 0) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7 | GPIO_PIN_6, GPIO_PIN_RESET);
    }
    __HAL_TIM_SET_COMPARE(pwm_timer, TIM_CHANNEL_1, abs(right_speed));

    /* 2. Điều khiển động cơ TRÁI (ENB = TIM2_CH2, IN3 = PB5 , IN4 = PB4) */
    if (left_speed > 0) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET);
    } else if (left_speed < 0) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5 | GPIO_PIN_4, GPIO_PIN_RESET);
    }
    __HAL_TIM_SET_COMPARE(pwm_timer, TIM_CHANNEL_2, abs(left_speed));
}
