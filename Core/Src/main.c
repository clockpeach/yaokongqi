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
#include "adc.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "AD.h"
#include "Key.h"
#include "Timer.h"
#include "Delay.h"
#include "OLED.h"
#include "NRF24L01.h"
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
uint8_t KeyNum;							/* 按键键值（1~12，0 表示无按键）*/

uint16_t AD_LH, AD_LV, AD_RH, AD_RV;		/* 左/右摇杆水平、垂直通道 ADC 原始值(0~4095)*/
int8_t   LH, LV, RH, RV;					/* 处理后的摇杆量*/
uint8_t  KEY;							/* 按键值*/

volatile uint8_t Flag;					/* 通用标志位（在定时器中断里修改，必须加 volatile）*/

uint8_t  SendFlag;						/* 本次发送结果*/
uint8_t  SuccessRatio;					/* 通信成功率(0~100)*/

uint8_t  Mode;							/* 工作模式*/
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
int8_t  DataProcess(uint16_t ADValue);
uint8_t CalculateSuccessRatio(uint8_t SendFlag);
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
  MX_ADC1_Init();
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */
  /* 使能 DWT 周期计数器，供 Delay_us 使用 */
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;

  /* BSP 模块初始化（依赖上面 MX_xxx_Init 已配置好的外设） */
  Key_Init();
  Timer_Init();
  AD_Init();
  OLED_Init();
  NRF24L01_Init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    KeyNum = Key_GetNum();
		if (KeyNum)
		{
			KEY = KeyNum;
		}
		if (KeyNum == 9)
		{
			Mode = !Mode;
			OLED_Clear();
		}
		
		AD_LH = 2048;	/* 读取失败时当作中位 */
		AD_LV = 2048;
		AD_RH = 2048;
		AD_RV = 2048;
		AD_GetValue(ADC_CHANNEL_0, &AD_LH);   //读取PA0,对应左摇杆横向值
		AD_GetValue(ADC_CHANNEL_1, &AD_LV);   //读取PA1，对应左摇杆纵向值
		AD_GetValue(ADC_CHANNEL_2, &AD_RH);
		AD_GetValue(ADC_CHANNEL_3, &AD_RV);
		
		/*摇杆数据处理*/
		/*调用DataProcess函数，将0~4095的AD值转换为-100~100的摇杆值*/
		LH = DataProcess(AD_LH);
		LV = DataProcess(AD_LV);
		RH = DataProcess(AD_RH);
		RV = DataProcess(AD_RV);
		
		if (Flag == 1)
		{
			NRF24L01_TxPacket[0] = Mode;
		  NRF24L01_TxPacket[1] = LH;
		  NRF24L01_TxPacket[2] = LV;
		  NRF24L01_TxPacket[3] = RH;
			NRF24L01_TxPacket[4] = RV;
			NRF24L01_TxPacket[5] = KEY;
		
		  SendFlag = NRF24L01_Send();
			
		  SuccessRatio = CalculateSuccessRatio(SendFlag);
			
		  if (SendFlag == 1)
		  {
			KEY = 0;
		  }
			
			Flag = 0;
	  }
		
		OLED_Printf(0, 0, OLED_8X16, "Sig:%02d", SuccessRatio);
		
		if (Mode == 0)
		{
		  OLED_Printf(0, 16, OLED_8X16, "LH:%+04d", LH);
		  OLED_Printf(0, 32, OLED_8X16, "LV:%+04d", LV);
		  OLED_Printf(64, 16, OLED_8X16, "RH:%+04d", RH);
		  OLED_Printf(64, 32, OLED_8X16, "RV:%+04d", RV);
	  }
		else 
		{
			if (NRF24L01_Receive() == 1)
			{
				uint8_t ID = NRF24L01_RxPacket[0];
				if (ID == 0x02)
				{
					int8_t LeftPWM = NRF24L01_RxPacket[1];
					int8_t RightPWM = NRF24L01_RxPacket[2];
					float Angle = *(float *)&NRF24L01_RxPacket[4];
					float LeftSpeed = *(float *)&NRF24L01_RxPacket[8];
					float RightSpeed = *(float *)&NRF24L01_RxPacket[12];
					
					OLED_Printf(0, 16, OLED_8X16, "Angle:%+06.1f", Angle);
					OLED_Printf(0, 32, OLED_8X16, "PWM:%+05d %+05d", LeftPWM, RightPWM);
					OLED_Printf(0, 48, OLED_8X16, "Spd:%+05.1f %+05.1f", LeftSpeed, RightSpeed);
				}
			}
		}
		OLED_Update();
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
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/**
  * @brief  摇杆 ADC 原始值 -> 摇杆量（-100~100，中位附近 ±100 作为死区）
  */
int8_t DataProcess(uint16_t ADValue)
{
	int16_t Value;
	
	Value = ADValue - 2048; //-2048~2047
	
	if (Value > 100)
	{
		Value -= 100;
	}
	else if (Value < -100)
	{
		Value += 100;
	}
	else
	{
		Value = 0;
	}
	//-1948 ~ 1947
	
	Value = Value * 101 / 1949;
	// -100 ~ 100
	
	return Value;
}

/**
  * @brief  通信成功率：统计最近 10 次发送中成功的次数（0~10），每调用一次记录一次
  */
uint8_t CalculateSuccessRatio(uint8_t SendFlag)
{
	static uint8_t SendFlagArray[10];
	static uint8_t p;
	uint8_t i, SuccessCount;
	
	SendFlagArray[p] = SendFlag;
	p ++;
	p %= 10;
	
	SuccessCount = 0;
	for (i = 0; i < 10; i ++)
	{
		if (SendFlagArray[i] == 1)
		{
			SuccessCount ++;
		}
	}
	return SuccessCount;
}

/**
  * @brief  TIM1 周期中断回调（频率取决于主频与 TIM1 预分频）
  * @note   原来的 TIM1_UP_IRQHandler 不能写在 main.c：
  *         stm32f1xx_it.c 中已有同名函数（非 weak），再定义会报重复定义；
  *         且 TIM_GetITStatus()/TIM_ClearITPendingBit() 是标准库函数，HAL 里没有。
  *         HAL 的入口是 stm32f1xx_it.c -> HAL_TIM_IRQHandler(&htim1) -> 本回调。
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	static uint16_t Count;
	
	if (htim == &htim1)
	{
		Key_Tick();				/*内部计 20 次扫描一次按键*/
		
		Count ++;
		if (Count >= 100)		/*计满 100 次置一次发送标志*/
		{
			Count = 0;
			Flag = 1;
		}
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
