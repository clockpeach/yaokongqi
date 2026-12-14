#include "Timer.h"

/**
  * @brief  定时器初始化，启动 TIM1 周期中断
  * @note   时基由 CubeMX 生成的 MX_TIM1_Init() 配置（Prescaler=71, Period=999）：
  *         若主频是 72MHz：72MHz/(71+1)=1MHz，计到 1000 = 1ms
  *         若主频是 16MHz：16MHz/(71+1)≈222kHz，计到 1000 ≈ 4.5ms
  *         中断入口在 stm32f1xx_it.c：TIM1_UP_IRQHandler -> HAL_TIM_IRQHandler(&htim1)
  *         -> HAL_TIM_PeriodElapsedCallback()（实现在 main.c 的 USER CODE 4 中）
  */
void Timer_Init(void)
{
	HAL_TIM_Base_Start_IT(&htim1);
}
