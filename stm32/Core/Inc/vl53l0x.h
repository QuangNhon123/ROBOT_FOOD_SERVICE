#ifndef INC_VL53L0X_H_
#define INC_VL53L0X_H_

#include "main.h"

/* Gói dữ liệu chuẩn hóa của cảm biến laser ToF VL53L0X */
typedef struct {
    uint16_t distance_mm;   // Khoảng cách thô theo milimet
    float    distance_cm;   // Khoảng cách quy đổi cm (999.0f nếu ngoài tầm/lỗi)
    uint8_t  range_status;  // Mã trạng thái đo (11 = Range Valid)
    uint8_t  is_valid;      // 1 = Dữ liệu hợp lệ, 0 = Lỗi/quá xa/timeout
} VL53L0X_Data_t;

uint8_t VL53L0X_Init(I2C_HandleTypeDef *hi2c);
void VL53L0X_Update(void);              // Gọi liên tục trong while(1)
VL53L0X_Data_t VL53L0X_GetData(void);
float VL53L0X_GetDistanceCm(void);

#endif /* INC_VL53L0X_H_ */
