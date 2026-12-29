/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "hc_sr-04.h"
#include "bmi160.h"
#include "encoder_jgb37.h"
#include "l298n.h"
#include "vl53l0x.h"
#include "pi_comm.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

extern void Motor_SetSpeed(int16_t left_pwm, int16_t right_pwm);
extern int16_t  Encoder_GetDeltaLeft(void);
extern int16_t  Encoder_GetDeltaRight(void);

uint32_t last_tx_ms  = 0;
uint8_t  avoid_state = 0;   // 0: Đi thẳng, 1: Đang xoay né
float    target_yaw  = 0.0f;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM1_Init();
  MX_USART2_UART_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */

  Ultrasonic_Init(&htim4);
  Motor_Init(&htim2);
  Encoder_Init(&htim1, &htim3);
  PiComm_Init (&huart2);

  HAL_Delay(1500);
  VL53L0X_Init(&hi2c1);
  BMI160_Init(&hi2c1);
  BMI160_Calibrate(300);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  // 1. Cập nhật không chặn toàn bộ cảm biến
	      Ultrasonic_Trigger_NonBlocking();
	      VL53L0X_Update();
	      BMI160_Update();

	      HCSR04_Data us = Ultrasonic_GetAll();
	      VL53L0X_Data_t    tof = VL53L0X_GetData();
	      BMI160_Data_t     imu = BMI160_GetData();
	      Pi_Command_t      pi  = PiComm_GetCommand();

	      // 2. Đóng gói và gửi 1 bản tin duy nhất lên Pi mỗi 50ms (20Hz)
	      if (HAL_GetTick() - last_tx_ms >= 50) {
	          last_tx_ms = HAL_GetTick();
	          Robot_Telemetry_t telem = {
	              .us    = us,
	              .tof   = tof,
	              .imu   = imu,
	              .enc_l =  Encoder_GetDeltaLeft(),
	              .enc_r =  Encoder_GetDeltaRight(),
	              .mode  = pi.is_online
	          };
	          // PiComm_SendPacket(&telem);
	          static int32_t sum_l = 0, sum_r = 0;
			  static uint8_t log_cnt = 0;
			  static char uart_tx_buf[160];
			  sum_l += telem.enc_l;
			  sum_r += telem.enc_r;
			  if (++log_cnt >= 4) {
				  log_cnt = 0;
				  int32_t yaw_x10  = (int32_t)(imu.yaw * 10.0f);
				  char    yaw_sign = (yaw_x10 < 0) ? '-' : '+';
				  int32_t yaw_abs  = (yaw_x10 < 0) ? -yaw_x10 : yaw_x10;

				  int len = snprintf(uart_tx_buf, sizeof(uart_tx_buf),
					  "US[F:%d L:%d R:%d] | TOF:%d | ENC[L:%ld R:%ld] | YAW:%c%ld.%ld GZ:%d | ST:%d TGT:%d\r\n",
					  (int)us.front, (int)us.left, (int)us.right,
					  (int)tof.distance_cm,
					  (long)sum_l, (long)sum_r,
					  yaw_sign, (long)(yaw_abs / 10), (long)(yaw_abs % 10),
					  (int)imu.gyro_z,
					  (int)avoid_state, (int)target_yaw);
				  if (len > 0) {
					  if (len >= (int)sizeof(uart_tx_buf)) len = (int)sizeof(uart_tx_buf) - 1;
					  HAL_UART_Transmit(&huart2, (uint8_t *)uart_tx_buf, (uint16_t)len, 30);
				  }
			  }
	      }

	      // 3. Hợp nhất phía trước: lấy giá trị ngắn hơn giữa Siêu âm trước và Laser ToF
	      float front_safe = (us.front < tof.distance_cm) ? us.front : tof.distance_cm;

	      // 4. Phân luồng điều khiển
	      if (pi.is_online) {
	          // --- CHẾ ĐỘ SLAVE (Có Pi): Phanh bảo vệ phần cứng nếu quá gần ---
	          if (front_safe < 12.0f || us.left < 10.0f || us.right < 10.0f) {
	              Motor_SetSpeed(0, 0);
	          } else {
	              int16_t base_pwm = (int16_t)(pi.target_v * 1200.0f);
	              int16_t diff_pwm = (int16_t)(pi.target_w * 350.0f);
	              Motor_SetSpeed(base_pwm - diff_pwm, base_pwm + diff_pwm);
	          }
	      } else {
	    	  // --- CHẾ ĐỘ ĐỘC LẬP (Chưa gắn Pi): Tự né bằng Siêu âm + ToF + BMI160 ---
			  static int8_t   turn_dir = 0;        // +1: quay trái, -1: quay phải, 0: chưa khóa
			  static uint32_t clear_since_ms = 0;  // Đếm thời gian đi thẳng thoáng
			  static uint8_t  turn_steps = 0;      // Đếm số nấc xoay tiếp liên tiếp

			  if (avoid_state == 0) {
				  if (front_safe < 28.0f || us.left < 20.0f || us.right < 20.0f) {
					  // Chỉ chọn chiều rẽ khi chưa khóa hướng (tránh lật trái-phải liên tục)
					  if (turn_dir == 0) {
						  float diff = us.left - us.right;
						  if (diff > 5.0f)       turn_dir = 1;
						  else if (diff < -5.0f) turn_dir = -1;
						  else                   turn_dir = 1; // Gần bằng nhau thì cố định 1 bên
					  }
					  target_yaw = imu.yaw + (turn_dir * 40.0f);
					  if (target_yaw > 180.0f)  target_yaw -= 360.0f;
					  if (target_yaw < -180.0f) target_yaw += 360.0f;
					  avoid_state = 1;
					  clear_since_ms = 0;
				  } else {
					  // Đi thẳng thoáng đủ 1 giây mới nhả khóa hướng
					  if (clear_since_ms == 0) {
						  clear_since_ms = HAL_GetTick();
					  } else if (HAL_GetTick() - clear_since_ms > 1000) {
						  turn_dir = 0;
						  turn_steps = 0;
					  }
					  int16_t trim = (int16_t)(imu.gyro_z * 1.5f);      // 3.0f -> 1.5f
					  Motor_SetSpeed(550 + trim, 550 - trim);           // 450 -> 550
				  }
			  } else {
				  float err = target_yaw - imu.yaw;
				  if (err > 180.0f)  err -= 360.0f;
				  if (err < -180.0f) err += 360.0f;

				  if (err > 8.0f || err < -8.0f) {                  // 6.0f -> 8.0f
					  // Giảm dần tốc độ khi sát góc đích để triệt tiêu vọt lố / lắc
					  float abs_err = (err > 0.0f) ? err : -err;
					  int16_t turn_pwm = (int16_t)(abs_err * 10.0f) + 300; // 220 -> 300
					  if (turn_pwm > 480) turn_pwm = 480;               // 400 -> 480

					  if (err > 0.0f) Motor_SetSpeed(-turn_pwm, turn_pwm);
					  else            Motor_SetSpeed(turn_pwm, -turn_pwm);
				  } else {
					  Motor_SetSpeed(0, 0); // thêm // ở đầu dòng nếu vẫn khựng một nhịp
					  // Nới điều kiện hai bên (24cm) hoặc nếu trước đã thoáng thì thoát đi thẳng
					  if (front_safe > 38.0f && us.left > 24.0f && us.right > 24.0f) {
						  avoid_state = 0;
					  } else if (turn_steps < 6) {
						  // Chưa thoáng thì xoay tiếp CÙNG CHIỀU turn_dir
						  turn_steps++;
						  target_yaw = imu.yaw + (turn_dir * 30.0f);
						  if (target_yaw > 180.0f)  target_yaw -= 360.0f;
						  if (target_yaw < -180.0f) target_yaw += 360.0f;
					  } else if (front_safe > 35.0f) {
						  // Đã quay quá 6 nấc ở ngõ hẹp mà trước thoáng -> cho xe thoát ra
						  avoid_state = 0;
					  }
				  }
			  }
	      }
  /* USER CODE END 3 */
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    Ultrasonic_MeasureECHO(GPIO_Pin);
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
        PiComm_RxCallback(huart);
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
