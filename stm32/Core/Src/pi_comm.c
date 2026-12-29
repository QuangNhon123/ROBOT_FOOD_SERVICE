#include "pi_comm.h"
#include <stdio.h>
#include <string.h>

#define PI_TIMEOUT_MS 500

static UART_HandleTypeDef *pi_uart;
static uint8_t rx_byte;
static char    rx_buf[64];
static uint8_t rx_idx = 0;

static volatile float    cmd_v = 0.0f;
static volatile float    cmd_w = 0.0f;
static volatile uint32_t last_rx_ms = 0;
static volatile uint8_t  has_ever_connected = 0;

void PiComm_Init(UART_HandleTypeDef *huart) {
    pi_uart = huart;
    HAL_UART_Receive_IT(pi_uart, &rx_byte, 1);
}

void PiComm_SendPacket(const Robot_Telemetry_t *pkt) {
    char tx_buf[140];
    // Thứ tự: $TEL,front,left,right,mask,tof_cm,yaw,gz,ax,encL,encR,mode\r\n
    int len = snprintf(tx_buf, sizeof(tx_buf),
                       "$TEL,%.1f,%.1f,%.1f,%u,%.1f,%.2f,%.2f,%.2f,%ld,%ld,%u\r\n",
                       pkt->us.front, pkt->us.left, pkt->us.right, pkt->us.active_mask,
                       pkt->tof.distance_cm,
                       pkt->imu.yaw, pkt->imu.gyro_z, pkt->imu.accel_x,
                       (long)pkt->enc_l, (long)pkt->enc_r, pkt->mode);
    if (len > 0) {
        HAL_UART_Transmit(pi_uart, (uint8_t *)tx_buf, (uint16_t)len, 20);
    }
}

void PiComm_RxCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance != pi_uart->Instance) return;

    if (rx_byte == '\n' || rx_byte == '\r') {
        if (rx_idx > 0) {
            rx_buf[rx_idx] = '\0';
            float v_in = 0.0f, w_in = 0.0f;
            if (sscanf(rx_buf, "CMD:V=%f,W=%f", &v_in, &w_in) == 2) {
                cmd_v = v_in;
                cmd_w = w_in;
                last_rx_ms = HAL_GetTick();
                has_ever_connected = 1;
            }
            rx_idx = 0;
        }
    } else if (rx_idx < sizeof(rx_buf) - 1) {
        rx_buf[rx_idx++] = (char)rx_byte;
    }

    HAL_UART_Receive_IT(pi_uart, &rx_byte, 1);
}

Pi_Command_t PiComm_GetCommand(void) {
    Pi_Command_t out;
    out.target_v  = cmd_v;
    out.target_w  = cmd_w;
    out.is_online = (has_ever_connected && (HAL_GetTick() - last_rx_ms < PI_TIMEOUT_MS)) ? 1 : 0;
    return out;
}
