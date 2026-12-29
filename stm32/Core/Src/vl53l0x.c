#include "vl53l0x.h"

#define VL53L0X_ADDR                 (0x29 << 1) // 0x52 theo chuẩn 8-bit của STM32 HAL

/* Các thanh ghi cốt lõi */
#define REG_SYSRANGE_START           0x00
#define REG_SYSTEM_INT_CONFIG_GPIO   0x0A
#define REG_SYSTEM_INT_CLEAR         0x0B
#define REG_RESULT_INT_STATUS        0x13
#define REG_RESULT_RANGE_STATUS      0x14        // Đọc 12 byte (0x14 -> 0x1F)
#define REG_MSRC_CONFIG_CONTROL      0x60
#define REG_GPIO_HV_MUX_ACTIVE_HIGH  0x84
#define REG_VHV_EXTSUP_HV            0x89
#define REG_STOP_VARIABLE            0x91
#define REG_MODEL_ID                 0xC0        // Giá trị cố định = 0xEE

#define TOF_POLL_MS                  10          // Kiểm tra cờ dữ liệu mới mỗi 10ms
#define TOF_TIMEOUT_MS               150         // Quá 150ms không có mẫu mới -> báo 999.0f
#define TOF_MIN_MM                   20
#define TOF_MAX_MM                   2000

static I2C_HandleTypeDef *tof_i2c;
static VL53L0X_Data_t tof_data = { 0, 999.0f, 0, 0 };
static uint8_t  stop_variable  = 0;
static uint8_t  is_initialized = 0;
static uint32_t last_poll_ms   = 0;
static uint32_t last_valid_ms  = 0;

static HAL_StatusTypeDef VL53L0X_WriteReg(uint8_t reg, uint8_t val) {
    return HAL_I2C_Mem_Write(tof_i2c, VL53L0X_ADDR, reg, 1, &val, 1, 20);
}

static HAL_StatusTypeDef VL53L0X_ReadReg(uint8_t reg, uint8_t *val) {
    return HAL_I2C_Mem_Read(tof_i2c, VL53L0X_ADDR, reg, 1, val, 1, 20);
}

uint8_t VL53L0X_Init(I2C_HandleTypeDef *hi2c) {
    tof_i2c = hi2c;
    is_initialized = 0;
    uint8_t model_id = 0, tmp = 0;

    /* 1. Kiểm tra Model ID (0xC0 phải trả về 0xEE) */
    if (VL53L0X_ReadReg(REG_MODEL_ID, &model_id) != HAL_OK || model_id != 0xEE) {
        return 0; // Sai dây, thiếu nguồn hoặc lỗi I2C
    }

    /* 2. Bật chế độ điện áp I/O 2.8V cho module breakout phổ thông */
    if (VL53L0X_ReadReg(REG_VHV_EXTSUP_HV, &tmp) == HAL_OK) {
        VL53L0X_WriteReg(REG_VHV_EXTSUP_HV, tmp | 0x01);
    }

    /* 3. Chuyển về I2C Standard Mode và lưu stop_variable bắt buộc trước khi kích đo */
    VL53L0X_WriteReg(0x88, 0x00);
    VL53L0X_WriteReg(0x80, 0x01);
    VL53L0X_WriteReg(0xFF, 0x01);
    VL53L0X_WriteReg(0x00, 0x00);
    if (VL53L0X_ReadReg(REG_STOP_VARIABLE, &stop_variable) != HAL_OK) {
        return 0;
    }
    VL53L0X_WriteReg(0x00, 0x01);
    VL53L0X_WriteReg(0xFF, 0x00);
    VL53L0X_WriteReg(0x80, 0x00);

    /* 4. Tắt kiểm tra ngưỡng MSRC & pre-range để tránh báo lỗi sớm với vật tối màu */
    if (VL53L0X_ReadReg(REG_MSRC_CONFIG_CONTROL, &tmp) == HAL_OK) {
        VL53L0X_WriteReg(REG_MSRC_CONFIG_CONTROL, tmp | 0x12);
    }

    /* [Ghi chú] Để đạt độ chính xác mm tối đa, chèn bước nạp SPAD, Default Tuning
     * và VHV/Phase Ref Calibration từ thư viện ST VL53L0X API hoặc Pololu tại đây. */

    /* 5. Cấu hình cờ báo "New Sample Ready" (0x04) và xóa cờ ngắt cũ */
    VL53L0X_WriteReg(REG_SYSTEM_INT_CONFIG_GPIO, 0x04);
    if (VL53L0X_ReadReg(REG_GPIO_HV_MUX_ACTIVE_HIGH, &tmp) == HAL_OK) {
        VL53L0X_WriteReg(REG_GPIO_HV_MUX_ACTIVE_HIGH, tmp & ~0x10); // Active low
    }
    VL53L0X_WriteReg(REG_SYSTEM_INT_CLEAR, 0x01);

    /* 6. Khởi động chế độ đo liên tục (Continuous Back-to-Back = 0x02) */
    VL53L0X_WriteReg(0x80, 0x01);
    VL53L0X_WriteReg(0xFF, 0x01);
    VL53L0X_WriteReg(0x00, 0x00);
    VL53L0X_WriteReg(REG_STOP_VARIABLE, stop_variable);
    VL53L0X_WriteReg(0x00, 0x01);
    VL53L0X_WriteReg(0xFF, 0x00);
    VL53L0X_WriteReg(0x80, 0x00);
    if (VL53L0X_WriteReg(REG_SYSRANGE_START, 0x02) != HAL_OK) {
        return 0;
    }

    last_poll_ms   = HAL_GetTick();
    last_valid_ms  = HAL_GetTick();
    is_initialized = 1;
    return 1;
}

void VL53L0X_Update(void) {
    /* Nếu chưa gắn hoặc khởi tạo lỗi -> thoát sớm, không gây trễ I2C timeout cho while(1) */
    if (!is_initialized) return;

    uint32_t now = HAL_GetTick();
    if (now - last_poll_ms < TOF_POLL_MS) return;
    last_poll_ms = now;

    /* Kiểm tra bit [2:0] của thanh ghi 0x13 xem có mẫu đo mới chưa */
    uint8_t int_status = 0;
    if (VL53L0X_ReadReg(REG_RESULT_INT_STATUS, &int_status) == HAL_OK) {
        if ((int_status & 0x07) != 0) {
            uint8_t buf[12];
            if (HAL_I2C_Mem_Read(tof_i2c, VL53L0X_ADDR, REG_RESULT_RANGE_STATUS, 1, buf, 12, 20) == HAL_OK) {
                uint8_t  status  = (buf[0] & 0x78) >> 3;
                /* Chú ý: VL53L0X dùng chuẩn Big Endian (byte cao buf[10] đứng trước) */
                uint16_t dist_mm = (uint16_t)(((uint16_t)buf[10] << 8) | buf[11]);

                tof_data.range_status = status;
                tof_data.distance_mm  = dist_mm;

                /* 11 = Range Valid; 8190/8191 = vượt tầm hoặc lỗi phản xạ */
                if (status == 11 && dist_mm >= TOF_MIN_MM && dist_mm <= TOF_MAX_MM) {
                    tof_data.distance_cm = (float)dist_mm * 0.1f;
                    tof_data.is_valid    = 1;
                } else {
                    tof_data.distance_cm = 999.0f;
                    tof_data.is_valid    = 0;
                }
                last_valid_ms = now;
            }
            /* Xóa cờ để cảm biến bật cờ lại cho chu kỳ đo kế tiếp */
            VL53L0X_WriteReg(REG_SYSTEM_INT_CLEAR, 0x01);
        }
    }

    /* Watchdog: nếu quá 150ms không có mẫu mới -> xóa số đo cũ tránh giữ vật cản ảo */
    if (now - last_valid_ms > TOF_TIMEOUT_MS) {
        tof_data.distance_cm = 999.0f;
        tof_data.is_valid    = 0;
    }
}

VL53L0X_Data_t VL53L0X_GetData(void) {
    return tof_data;
}

float VL53L0X_GetDistanceCm(void) {
    return tof_data.distance_cm;
}
