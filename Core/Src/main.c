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
#include "dcmi.h"
#include "dma.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "string.h"
#include "stdbool.h"
#include "stdio.h"
#include "ILI9341_STM32_Driver.h"
#include "ILI9341_GFX.h"
#include "ILI9341_Touchscreen.h"
#include "app_config.h"
#include "buzzer.h"
#include "camera.h"
#include "app_state.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* ปุ่ม (GpioButton / PinButton) ย้ายไปเป็น static ใน states.c */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* ตัวแปร UI/selection (frame_number_selected, photo[], pick, num_photo_use ...)
   ย้ายไปเป็น static ใน states.c แล้ว */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* state machine + buffer/flag ของกล้อง ย้ายไปไว้ที่ states.c (ดู app_state.h)
   CameraBuffer, frame_ready, capture_busy, lcd_busy, currentstate, state_list
   นิยามอยู่ใน states.c และ extern ผ่าน app_state.h */

volatile int32_t camera_status = 0;      /* ผลลัพธ์ของ Camera_Init() */
volatile uint8_t uart_busy = 0;          /* ตั้ง/เคลียร์ใน HAL_UART_TxCpltCallback */

/* ตัวแปร debounce/SysTick ที่ ISR ของ main.c เป็นเจ้าของ (states.c อ้าง extern) */
uint32_t SysTicks = 0;
volatile uint8_t button_pressed = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */
/* Buzzer/Melody/Shutter prototypes อยู่ใน buzzer.h */
/* Camera (Camera_Init/Camera_HardwareReset/I2C_Scan/...) อยู่ใน camera.h */
/* State machine (do_*, state_list, currentstate) อยู่ใน app_state.h */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART3)
    {
        uart_busy = 0;
    }
}

/* ---- โค้ดที่ย้ายออกจาก main.c ----
   - Camera driver (CAM_IO_*, Camera_Init, I2C_Scan ...) -> camera.c
   - Buzzer / Melody / Shutter                           -> buzzer.c
   - ฟังก์ชันวาดจอ (TFT_Draw*, ILI9341_Draw_Image_At)    -> display.c
   - เครื่องพิมพ์ + HAL_UART_Rx/ErrorCallback (USART2)   -> printer.c
   - state machine (do_*, take_pics, CheckButton, draw_*,
     state_list) + ISR TIM3/DCMI                         -> states.c
*/

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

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
  MX_DMA_Init();
  MX_DCMI_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_USART3_UART_Init();
  MX_TIM3_Init();
  MX_SPI5_Init();
  MX_UART5_Init();
  MX_USART2_UART_Init();
  MX_TIM2_Init();
  MX_TIM4_Init();
  MX_TIM5_Init();
  /* USER CODE BEGIN 2 */
  Buzzer_Silence();
   HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);

	HAL_TIM_Base_Start_IT(&htim4);
	HAL_TIM_Base_Start_IT(&htim5);
  ILI9341_Init();
  ILI9341_Set_Rotation(SCREEN_HORIZONTAL_1);
  ILI9341_Fill_Screen(WHITE);

  HAL_Delay(1000);
//  ILI9341_Set_Rotation(SCREEN_HORIZONTAL_1);
//  ILI9341_Draw_Filled_Circle(20, 20, 20, RED);


  if (HAL_TIM_PWM_Start(&htim1,
                            TIM_CHANNEL_1) != HAL_OK)
      {
          Error_Handler();
      }

      HAL_Delay(10);
      Camera_HardwareReset();

		HAL_GPIO_WritePin(CAM_PWDN_GPIO_Port, CAM_PWDN_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(CAM_RST_GPIO_Port,  CAM_RST_Pin,  GPIO_PIN_RESET);
		HAL_Delay(100);
		I2C_Scan("PWDN=1 RST=0");

  camera_status = Camera_Init();

  char b[40];
  snprintf(b, sizeof(b), "Camera_Init=%ld id=0x%04lX\r\n",
		   (long)camera_status, (unsigned long)Camera_GetID());
  HAL_UART_Transmit(&huart3, (uint8_t *)b, strlen(b), 1000);
   if (camera_status != 0)
   {
	   Error_Handler();
   }

   /* กล้องให้ภาพกลับซ้าย-ขวา -> สั่ง mirror แนวนอนให้ภาพตรง */
   Camera_SetMirror(OV5640_MIRROR_FLIP);
  // Camera_SetContrast(-1);
   //
   frame_ready  = 0;
	 capture_busy = 1;
	 HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_SNAPSHOT,
						(uint32_t)CameraBuffer, CAM_SIZE_WORDS);
	 uint32_t t0 = HAL_GetTick();

	 uint32_t vs = 0, hs = 0, lastv = 0, lasth = 0;
	 for (uint32_t i = 0; i < 2000000; i++)
	 {
		 uint32_t sr = hdcmi.Instance->SR;
		 uint32_t v = (sr >> 1) & 1, h = sr & 1;     /* VSYNC, HSYNC pin levels */
		 if (v != lastv) { vs++; lastv = v; }
		 if (h != lasth) { hs++; lasth = h; }
	 }

	 // printer test
//	 uint32_t pe = 0, pl = 0;
//	 for (uint32_t i = 0; i < 2000000; i++)
//	 {
//		 uint32_t v = (GPIOA->IDR & GPIO_PIN_6) ? 1 : 0;   /* change to your PIXCLK pin */
//		 if (v != pl) { pe++; pl = v; }
//	 }
//	 char p[48];
//	 snprintf(p, sizeof(p), "PCLK edges=%lu\r\n", (unsigned long)pe);
//	 HAL_UART_Transmit(&huart3, (uint8_t *)p, strlen(p), 1000);
//
//	 for (int i = 0; i < CAM_WIDTH * CAM_HEIGHT; i++)
//		 CameraBuffer[i] = (i % CAM_WIDTH) * 31 / CAM_WIDTH * 0x0841;
//	 Printer_PrintImage(CameraBuffer, CAM_WIDTH, CAM_HEIGHT);

//	 Printer_Test();

     // buzzer
//	 HAL_TIM_PWM_Start(&BUZ_TIM, BUZ_CH);
//	 Buzzer_Tone(0);

//	 Buzzer_Tone(440);
//	 HAL_Delay(1000);
//	 Buzzer_Tone(0);

//	 ILI9341_Draw_Image((const char*)welcome_img, SCREEN_HORIZONTAL_1);

//	 Melody_Start();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

//	   pin_state = HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_0);
//	   uint8_t tx_data;
//	   if (pin_state == GPIO_PIN_RESET){
//		   HAL_UART_Transmit(&huart3, "0", 1, 1000);
//		   HAL_UART_Transmit(&huart3, "\r\n", 2, 1000);
//
//	   }

	      // Run your state machine
	  state_list[currentstate].do_state();
	  Shutter_Update();                 /* ปิดเสียงชัตเตอร์เมื่อครบเวลา (non-blocking) */
//	  uint8_t TempBtnReading;
//	      TempBtnReading = HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_0); // read the state of the switch into a local variable:
//	          if(TempBtnReading != LastBtnState) // If the switch changed, due to noise or pressing:
//	          {
//	              LastDebounceTime = SysTicks; // reset the debouncing timer
//	          }
//	          if((SysTicks - LastDebounceTime) > DebounceDelay)
//	          {
//	              if(TempBtnReading != BtnState)
//	              {
//	                  BtnState = TempBtnReading;
//	                  if(BtnState == GPIO_PIN_RESET)
//	                  {
//	                	  HAL_UART_Transmit(&huart3, "0", 1, 1000);
//	                	  HAL_UART_Transmit(&huart3, "\r\n", 2, 1000);
//	                  }
//	              }
//	          }
//	          LastBtnState = TempBtnReading;



//	  if (displayFlag) {
//	  			displayFlag = 0;
//	  			displayTime(min, sec);
//	  		}

//	  if (frame_ready)
//	  {
//	      frame_ready = 0;
//
//	      if (print_request)
//	      {
//	          memcpy(PrintBuffer, CameraBuffer, CAM_SIZE_BYTES);   /* before the TFT swap */
//	          print_request = 0;
//	  #if PRINT_SWAP
//	          for (int i = 0; i < CAM_WIDTH * CAM_HEIGHT; i++)
//	              PrintBuffer[i] = __REV16(PrintBuffer[i]);
//	  #endif
//	          TFT_DrawCamera(0, 0, CAM_WIDTH, CAM_HEIGHT, CameraBuffer);
//	          Printer_PrintImage(PrintBuffer, CAM_WIDTH, CAM_HEIGHT);   /* blocks about 3 s */
//	          HAL_UART_Transmit(&huart3, (uint8_t *)"printed\r\n", 9, 100);
//	      }
//	      else
//	      {
//	          TFT_DrawCamera(0, 0, CAM_WIDTH, CAM_HEIGHT, CameraBuffer);
//	      }
//
//	      capture_busy = 1;
//	      HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_SNAPSHOT,
//	                         (uint32_t)CameraBuffer, CAM_SIZE_WORDS);
//	      t0 = HAL_GetTick();
//	  }
//	  else if (capture_busy && (HAL_GetTick() - t0 > 2000))
//	  {
//	      /* your existing NO FRAME block, unchanged */
//	  }
//
//	  uint8_t cmd;
//	  if (HAL_UART_Receive(&huart3, &cmd, 1, 0) == HAL_OK)
//	  {
//	      if (cmd == 'p') print_request = 1;     /* print the next completed frame */
//	  }
//  }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 216;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_7) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void SysTick_CallBack(void)
{
    SysTicks++;
}
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0)
    {
        button_pressed = 1;
    }



}
/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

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
