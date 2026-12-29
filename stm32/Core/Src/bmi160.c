#include "bmi160.h"

#define BMI160_ADDR      (0x68 << 1) // Đổi thành (0x68 << 1) nếu chân SDO nối GND
#define REG_CHIP_ID      0x00
#define REG_DATA_START   0x0C        // Bắt đầu từ GYRO_X_L (12 byte: 6 Gyro + 6 Accel)
#define REG_CMD          0x7E

static I2C_HandleTypeDef *imu_i2c;
static BMI160_Data_t imu_data = {0};
static float gz_bias = 0.0f;
static uint32_t last_imu_ms = 0;

uint8_t BMI160_Init(I2C_HandleTypeDef *hi2c) {
    imu_i2c = hi2c;
    uint8_t chip_id = 0, cmd = 0;

    HAL_I2C_Mem_Read(imu_i2c, BMI160_ADDR, REG_CHIP_ID, 1, &chip_id, 1, 50);
    if (chip_id != 0xD1) return 0; // Sai địa chỉ hoặc lỗi dây I2C

    cmd = 0x11; // Bật Accelerometer chế độ Normal
    HAL_I2C_Mem_Write(imu_i2c, BMI160_ADDR, REG_CMD, 1, &cmd, 1, 50);
    HAL_Delay(10);

    cmd = 0x15; // Bật Gyroscope chế độ Normal (mặc định +-2000 dps -> 16.4 LSB/dps)
    HAL_I2C_Mem_Write(imu_i2c, BMI160_ADDR, REG_CMD, 1, &cmd, 1, 50);
    HAL_Delay(50);

    last_imu_ms = HAL_GetTick();
    return 1;
}

void BMI160_Calibrate(uint16_t samples) {
    uint8_t buf[6];
    float sum = 0.0f;
    for (uint16_t i = 0; i < samples; i++) {
        if (HAL_I2C_Mem_Read(imu_i2c, BMI160_ADDR, REG_DATA_START, 1, buf, 6, 20) == HAL_OK) {
            int16_t gz_raw = (int16_t)((buf[5] << 8) | buf[4]);
            sum += (float)gz_raw / 16.4f;
        }
        HAL_Delay(5);
    }
    gz_bias = sum / (float)samples;
    imu_data.yaw = 0.0f;
    last_imu_ms = HAL_GetTick();
}

void BMI160_Update(void) {
    uint32_t now = HAL_GetTick();
    uint32_t dt_ms = now - last_imu_ms;
    if (dt_ms < 10) return; // Lấy mẫu 100Hz
    last_imu_ms = now;

    uint8_t buf[12];
    if (HAL_I2C_Mem_Read(imu_i2c, BMI160_ADDR, REG_DATA_START, 1, buf, 12, 10) == HAL_OK) {
        int16_t gz_raw = (int16_t)((buf[5] << 8) | buf[4]);
        int16_t ax_raw = (int16_t)((buf[7] << 8) | buf[6]);

        float gz = -(((float)gz_raw / 16.4f) - gz_bias);
        if (gz > -0.15f && gz < 0.15f) gz = 0.0f; // Lọc vùng chết chống trôi góc

        imu_data.gyro_z  = gz;
        imu_data.accel_x = ((float)ax_raw / 16384.0f) * 9.81f;
        imu_data.yaw    += gz * ((float)dt_ms * 0.001f);

        if (imu_data.yaw > 180.0f)  imu_data.yaw -= 360.0f;
        if (imu_data.yaw < -180.0f) imu_data.yaw += 360.0f;
    }
}

BMI160_Data_t BMI160_GetData(void) {
    return imu_data;
}
