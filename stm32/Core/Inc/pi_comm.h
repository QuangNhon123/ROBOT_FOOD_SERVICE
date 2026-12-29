#ifndef INC_PI_COMM_H_
#define INC_PI_COMM_H_

#include "main.h"
#include "hc_sr-04.h"
#include "vl53l0x.h"
#include "bmi160.h"

/* Dữ liệu gói tin gửi lên Raspberry Pi */
typedef struct {
    HCSR04_Data us;       // front, left, right, active_mask
    VL53L0X_Data_t   tof;      // distance_mm, distance_cm, range_status, is_valid
    BMI160_Data_t     imu;      // yaw, gyro_z, accel_x
    int32_t           enc_l;    // Xung Encoder trái
    int32_t           enc_r;    // Xung Encoder phải
    uint8_t           mode;     // 0: Tự hành độc lập, 1: Slave theo Pi
} Robot_Telemetry_t;

/* Lệnh vận tốc nhận từ Raspberry Pi */
typedef struct {
    float   target_v;           // m/s
    float   target_w;           // rad/s
    uint8_t is_online;          // 1 = Đang nhận lệnh Pi, 0 = Offline/timeout
} Pi_Command_t;

void PiComm_Init(UART_HandleTypeDef *huart);
void PiComm_SendPacket(const Robot_Telemetry_t *pkt);
Pi_Command_t PiComm_GetCommand(void);
void PiComm_RxCallback(UART_HandleTypeDef *huart);

#endif /* INC_PI_COMM_H_ */
