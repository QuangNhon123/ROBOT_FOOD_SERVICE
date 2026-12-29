#include "hc_sr-04.h"

static TIM_HandleTypeDef *us_timer;
static uint32_t last_trigger_ms = 0;
static uint8_t  current_index = 0;
static int8_t   last_triggered_idx = -1; // Lưu kênh vừa bắn xung ở chu kỳ trước

static HCSR04_Sensor_t sensors[US_TOTAL_COUNT] = {
    [US_FRONT] = { GPIOB, GPIO_PIN_14, GPIOB, GPIO_PIN_15, 1, 0, 0, 999.0f },
    [US_LEFT]  = { GPIOB, GPIO_PIN_12, GPIOB, GPIO_PIN_13, 1, 0, 0, 999.0f },
    [US_RIGHT] = { GPIOB, GPIO_PIN_10, GPIOB, GPIO_PIN_11, 1, 0, 0, 999.0f }
};

static void delay_us(uint16_t us) {
    uint16_t start = __HAL_TIM_GET_COUNTER(us_timer);
    while ((uint16_t)(__HAL_TIM_GET_COUNTER(us_timer) - start) < us);
}

void Ultrasonic_Init(TIM_HandleTypeDef *htim_us) {
    us_timer = htim_us;
    HAL_TIM_Base_Start(us_timer);
}

void Ultrasonic_Trigger_NonBlocking(void) {
    if (HAL_GetTick() - last_trigger_ms < 30) return;
    last_trigger_ms = HAL_GetTick();

    /*Nếu quá 30ms không thấy xung về -> gán 999.0f */
    if (last_triggered_idx >= 0 && !sensors[last_triggered_idx].echo_done) {
        sensors[last_triggered_idx].distance_cm = 999.0f;
    }

    /*Tìm cảm biến tiếp theo đang bật (enabled == 1) và phát xung kích */
    for (uint8_t i = 0; i < US_TOTAL_COUNT; i++) {
        uint8_t idx = (current_index + i) % US_TOTAL_COUNT;
        if (sensors[idx].enabled) {
            current_index = (idx + 1) % US_TOTAL_COUNT;
            last_triggered_idx = (int8_t)idx;
            sensors[idx].echo_done = 0;

            HAL_GPIO_WritePin(sensors[idx].trig_port, sensors[idx].trig_pin, GPIO_PIN_SET);
            delay_us(12);
            HAL_GPIO_WritePin(sensors[idx].trig_port, sensors[idx].trig_pin, GPIO_PIN_RESET);
            break;
        }
    }
}

void Ultrasonic_MeasureECHO(uint16_t GPIO_Pin) {
    for (uint8_t i = 0; i < US_TOTAL_COUNT; i++) {
        if (!sensors[i].enabled || sensors[i].echo_pin != GPIO_Pin) continue;

        if (HAL_GPIO_ReadPin(sensors[i].echo_port, GPIO_Pin) == GPIO_PIN_SET) {
            sensors[i].t_rising = __HAL_TIM_GET_COUNTER(us_timer);
        } else {
            uint16_t pulse_us = (uint16_t)(__HAL_TIM_GET_COUNTER(us_timer) - sensors[i].t_rising);
            if (pulse_us > 100 && pulse_us < 25000) {
                sensors[i].distance_cm = (pulse_us * 0.0343f) * 0.5f;
            } else {
                sensors[i].distance_cm = 999.0f;
            }
            sensors[i].echo_done = 1;
        }
        break;
    }
}

float Ultrasonic_GetDistance(Ultrasonic_ID_t id) {
    if (id >= US_TOTAL_COUNT || !sensors[id].enabled) return 999.0f;
    return sensors[id].distance_cm;
}

HCSR04_Data Ultrasonic_GetAll(void) {
    HCSR04_Data data;
    data.front = sensors[US_FRONT].enabled ? sensors[US_FRONT].distance_cm : 999.0f;
    data.left  = sensors[US_LEFT].enabled  ? sensors[US_LEFT].distance_cm  : 999.0f;
    data.right = sensors[US_RIGHT].enabled ? sensors[US_RIGHT].distance_cm : 999.0f;

    data.active_mask = 0;
    for (uint8_t i = 0; i < US_TOTAL_COUNT; i++) {
        if (sensors[i].enabled) {
            data.active_mask |= (1U << i);
        }
    }
    return data;
}
