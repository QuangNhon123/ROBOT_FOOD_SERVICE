#ifndef INC_BMI160_H_
#define INC_BMI160_H_

#include "main.h"

typedef struct {
    float yaw;      // Góc quay đầu xe (độ, -180 đến +180)
    float gyro_z;   // Vận tốc góc trục Z (độ/giây)
    float accel_x;  // Gia tốc dọc thân xe (m/s^2)
} BMI160_Data_t;

uint8_t BMI160_Init(I2C_HandleTypeDef *hi2c);
void BMI160_Calibrate(uint16_t samples); // Gọi lúc xe đứng yên khi khởi động
void BMI160_Update(void);                // Gọi định kỳ mỗi 10ms (100Hz)
BMI160_Data_t BMI160_GetData(void);

#endif
