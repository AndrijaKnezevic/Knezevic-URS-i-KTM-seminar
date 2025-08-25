/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

#define PWM_MAX 4199
#define base_PWM 2300
#define TURN_GAIN 1300
#define ON_Black 1


/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static inline int clamp(int v,int lo,int hi)
{
	return v<lo?lo:(v>hi?hi:v);
}
static void motors_pwm(int L, int D);
static void motors_dir_fwd(void);

extern UART_HandleTypeDef huart2;
int _write(int file, char*ptr, int len)
        {
	(void)file;
	HAL_UART_Transmit(&huart2, (uint8_t*)ptr, len, HAL_MAX_DELAY);
	return len;
		}

extern TIM_HandleTypeDef htim3;
static void motors_pwm(int L, int D)
{
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, clamp(L,0,PWM_MAX));
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, clamp(D,0,PWM_MAX));
}

static void motors_dir_fwd(void)
{
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, 1);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, 0);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, 1);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, 0);
}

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
  MX_TIM3_Init();
  MX_USART2_UART_Init();

  /* USER CODE BEGIN 2 */

  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
  motors_dir_fwd();
  	motors_pwm(0,0);
  	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, 0);
  	printf("STM32F446RE  TIM3 PMW=20 000 HZ  UART2 115200 \r\n");

  	/* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  	uint8_t running = 0;
  	uint8_t lastBtn = 1;
  	uint32_t lastDeb = 0;

  while (1)
  {
	  uint8_t btn = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);
		  if (btn != lastBtn && HAL_GetTick() - lastDeb > 30)
		  {
			  lastDeb = HAL_GetTick();
			  lastBtn = btn;
			  if (btn == 0)
			  {
				  running = !running;
				  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5 , running?1:0);
				  if (!running) motors_pwm(0,0);
				  printf("RUN = %d\r\n"  , running);
			  }
		  }
		  if(!running)
		  {
			  HAL_Delay(5);
			  continue;
		  }
		  uint8_t Ls = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);
		  uint8_t Ds = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1);
		  uint8_t Lc = (Ls == ON_Black);
		  uint8_t Dc = (Ds == ON_Black);

		  int Lpwm = base_PWM, Dpwm= base_PWM;
		  if (Lc && !Dc)
		  {
			  Lpwm = base_PWM - TURN_GAIN;
			  Dpwm = base_PWM + TURN_GAIN;
		  }
		  else if (!Lc && Dc)
		  {
			  Lpwm = base_PWM + TURN_GAIN;
			  Dpwm = base_PWM - TURN_GAIN;
		  }
		  else if(Lc && Dc)
		  {
			  Lpwm = Dpwm = base_PWM/2;
		  }
		  else
		  {
			  Lpwm = Dpwm = base_PWM/2;
		  }
		  motors_pwm(Lpwm, Dpwm);

		  static uint32_t t=0;
		  if (HAL_GetTick() - t > 100)
		{
			t = HAL_GetTick();
			printf("Svijetlo L=%d D=%d | PWM L%d D%d\r\n", Lc, Dc , Lpwm, Dpwm);
		}
		  HAL_Delay(2);

		}
}

    /* USER CODE END WHILE */


    /* USER CODE BEGIN 3 */

  /* USER CODE END 3 */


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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
	  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
	  HAL_Delay(150);
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
