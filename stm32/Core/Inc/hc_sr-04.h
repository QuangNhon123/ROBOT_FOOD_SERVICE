/*
 * hc_sr-04.h
 *
 *  Created on: Nov 21, 2026
 *      Author: Admin
 */

#ifndef INC_HC_SR_04_H_
#define INC_HC_SR_04_H_

#include "main.h"

/* Định danh thứ tự các cảm biến siêu âm trên robot */
typedef enum {
    US_FRONT = 0,   // Cảm biến trước (PB14 - PB15)
    US_LEFT  = 1,   // Cảm biến trái  (PB12 - PB13)
    US_RIGHT = 2,   // Cảm biến phải  (PB10 - PB11)
    US_TOTAL_COUNT
} Ultrasonic_ID_t;

/* Cấu trúc quản lý từng cảm biến độc lập */
typedef struct {
    GPIO_TypeDef *trig_port;
    uint16_t      trig_pin;
    GPIO_TypeDef *echo_port;
    uint16_t      echo_pin;
    uint8_t       enabled;        // 1: Đang lắp phần cứng, 0: Chưa lắp
    uint16_t      t_rising;       // Mốc thời gian sườn lên (us)
    volatile uint8_t  echo_done;
    float         distance_cm;    // Khoảng cách đo được (cm)
} HCSR04_Sensor_t;
typedef struct{
	float left;
	float right;
	float front;
	uint8_t active_mask;
}HCSR04_Data;
void Ultrasonic_Init(TIM_HandleTypeDef *htim_us);
void Ultrasonic_Trigger_NonBlocking(void);
void Ultrasonic_MeasureECHO(uint16_t GPIO_Pin);
float Ultrasonic_GetDistance(Ultrasonic_ID_t id);
HCSR04_Data Ultrasonic_GetAll(void);

#endif /* INC_HC_SR_04_H_ */
