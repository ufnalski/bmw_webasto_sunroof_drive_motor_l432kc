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
#include <stdio.h>
#include <math.h>
#include "ssd1306.h" // https://github.com/afiskon/stm32-ssd1306
#include "mcp9808.h" // https://embeddedespresso.com/temperature-measurement-never-so-easy-with-stm32-and-mcp9808/
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define OLED_REFRESH_RATE 200 // ms

#define MICROS_PER_SLAVE_TICK 5
#define TICKS_PER_REVOLUTION 64 // guesswork

#define SAMPLING_TIME 0.01
#define TIME_CONSTANT 1.0
#define BETA_COEFF ( SAMPLING_TIME / TIME_CONSTANT )

#define PWM_ARR 1000
#define PWM_MID_CCR 500
#define PWM_INCRENEMT 100

#define MOTOR_MAX_TEMP 35.0f
#define MOTOR_REACTIVATION_TEMP 34.0f
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint32_t softTimerOLED;
char lcd_line[32];

uint16_t enc_period;
double speed_raw;
double speed_filtered;

volatile uint16_t pwm_ccr = PWM_MID_CCR;
volatile uint8_t up_down_dir = 0;
volatile uint32_t softTimerDebounce;

float motor_temperature;
uint8_t drive_enable_flag;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
int8_t TIM_ReadEncDir(TIM_TypeDef *TIMx);
double LowPassFilter(double in_lpf);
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
	MX_USART2_UART_Init();
	MX_I2C1_Init();
	MX_TIM1_Init();
	MX_TIM15_Init();
	MX_TIM2_Init();
	MX_TIM6_Init();
	/* USER CODE BEGIN 2 */
	HAL_TIM_Encoder_Start_IT(&htim1, TIM_CHANNEL_ALL);

	HAL_TIM_IC_Start_IT(&htim15, TIM_CHANNEL_1);  // pulse timing for encoder

	HAL_TIM_Base_Start_IT(&htim6);  // digital filter pacing

	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, PWM_MID_CCR);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2); // PWM_L
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, PWM_ARR - PWM_MID_CCR);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4); // PWM_R

	Mcp9808SetResolution(2);

	ssd1306_Init();
	ssd1306_Fill(Black);
	ssd1306_SetCursor(20, 10);
	ssd1306_WriteString("ufnalski.edu.pl", Font_6x8, White);
	ssd1306_SetCursor(20, 30);
	ssd1306_WriteString("Webasto sunroof", Font_6x8, White);
	ssd1306_UpdateScreen();

	HAL_Delay(2000);

	softTimerOLED = HAL_GetTick();
	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{

		if ((HAL_GetTick() - softTimerOLED) > OLED_REFRESH_RATE)
		{
			softTimerOLED = HAL_GetTick();

			motor_temperature = Mcp9808GetTemperature();

			drive_enable_flag = hysteresisCtrl(
					(MOTOR_MAX_TEMP + MOTOR_REACTIVATION_TEMP) / 2
							- motor_temperature,
					MOTOR_MAX_TEMP - MOTOR_REACTIVATION_TEMP);

			if (drive_enable_flag == 1)
			{
				__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, pwm_ccr);
				__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, PWM_ARR - pwm_ccr);
			}
			else
			{
				__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, PWM_MID_CCR);
				__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4,
						PWM_ARR - PWM_MID_CCR);
			}

			HAL_GPIO_TogglePin(LD3_GPIO_Port, LD3_Pin);

			ssd1306_Fill(Black);
			ssd1306_SetCursor(20, 0);
			ssd1306_WriteString("Webasto sunroof", Font_6x8, White);

			ssd1306_SetCursor(23, 12);
			sprintf(lcd_line, "actuator (BMW)");
			ssd1306_WriteString(lcd_line, Font_6x8, White);

			ssd1306_SetCursor(5, 25);
			sprintf(lcd_line, "DIR = %i; T = %.1f%s", TIM_ReadEncDir(TIM1),
					motor_temperature, drive_enable_flag == 0 ? " !" : "");
			ssd1306_WriteString(lcd_line, Font_6x8, White);

			ssd1306_SetCursor(5, 35);
			sprintf(lcd_line, "T_PULSE = %i", enc_period);
			ssd1306_WriteString(lcd_line, Font_6x8, White);

			ssd1306_SetCursor(5, 47);
			sprintf(lcd_line, "W = %.0f [rpm](%d)", speed_raw, pwm_ccr);
			ssd1306_WriteString(lcd_line, Font_6x8, White);

			ssd1306_SetCursor(5, 56);
			sprintf(lcd_line, "W = %.1f [rpm]", speed_filtered);
			ssd1306_WriteString(lcd_line, Font_6x8, White);

			ssd1306_UpdateScreen();
		}
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

	/** Configure the main internal regulator output voltage
	 */
	if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
	{
		Error_Handler();
	}

	/** Configure LSE Drive Capability
	 */
	HAL_PWR_EnableBkUpAccess();
	__HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSE
			| RCC_OSCILLATORTYPE_MSI;
	RCC_OscInitStruct.LSEState = RCC_LSE_ON;
	RCC_OscInitStruct.MSIState = RCC_MSI_ON;
	RCC_OscInitStruct.MSICalibrationValue = 0;
	RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
	RCC_OscInitStruct.PLL.PLLM = 1;
	RCC_OscInitStruct.PLL.PLLN = 40;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
	{
		Error_Handler();
	}

	/** Enable MSI Auto calibration
	 */
	HAL_RCCEx_EnableMSIPLLMode();
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{

	if ((GPIO_Pin == WHITE_BUTTON_Pin)
			&& (HAL_GetTick() - softTimerDebounce > 200))
	{

		softTimerDebounce = HAL_GetTick();
		if (up_down_dir == 0)
		{
			if (pwm_ccr >= PWM_INCRENEMT)
			{
				pwm_ccr -= PWM_INCRENEMT;
			}
			else
			{
				up_down_dir = 1;
			}
		}
		else
		{
			if (PWM_ARR - pwm_ccr >= PWM_INCRENEMT)
			{
				pwm_ccr += PWM_INCRENEMT;
			}
			else
			{
				up_down_dir = 0;
			}
		}

	}

}

int8_t TIM_ReadEncDir(TIM_TypeDef *TIMx)
{

	if (((TIMx->CR1) & (0x00000001 << 4)) == 0)  // DIR bit
	{
		return 1;
	}
	else
	{
		return -1;
	}

}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{

	if (htim->Instance == TIM15)
	{
		enc_period = TIM15->CCR1;
	}

}

double LowPassFilter(double in_lpf)
{

	static double out_lpf = 0;
	if ((in_lpf == INFINITY) || (in_lpf == -INFINITY))
	{
		in_lpf = 0;
	}
	out_lpf = in_lpf * BETA_COEFF + out_lpf * (1 - BETA_COEFF);
	return out_lpf;

}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{

	if (htim->Instance == TIM6)
	{
		speed_raw = ((float) TIM_ReadEncDir(TIM1)) * 1000000.0
				/ TICKS_PER_REVOLUTION / MICROS_PER_SLAVE_TICK / enc_period
				* 60.0;
		speed_filtered = LowPassFilter(speed_raw);
	}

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
