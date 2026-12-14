#include "Delay.h"

/**
  * @brief  DWT 内核周期计数器使能（用于微秒级延时）
  * @note   不能再用原来直接改写 SysTick LOAD/VAL/CTRL 的方式，
  *         因为 HAL 依赖 SysTick 提供 1ms 时基（HAL_GetTick / HAL_Delay / HAL_ADC_PollForConversion），
  *         抢占 SysTick 会导致 HAL 的超时判断和 HAL_Delay 全部失效。
  *         这里改用 Cortex-M3 内核自带的 DWT 周期计数器，与 HAL 互不干扰。
  */
static void Delay_DWT_Init(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0U;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
  * @brief  微秒级延时
  * @param  xus 延时时长(us)，范围：0~59000（受 32 位计数器与 72MHz 主频限制）
  * @retval 无
  */
void Delay_us(uint32_t xus)
{
	uint32_t start;
	uint32_t ticks;

	/* 首次调用时自动使能 DWT（main 中若已使能则不会重复操作） */
	if ((DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) == 0U)
	{
		Delay_DWT_Init();
	}

	start = DWT->CYCCNT;
	ticks = xus * (SystemCoreClock / 1000000U);		/* 72MHz 时即 xus * 72 */

	while ((DWT->CYCCNT - start) < ticks)
	{
	}
}

/**
  * @brief  毫秒级延时
  * @param  xms 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_ms(uint32_t xms)
{
	while(xms--)
	{
		Delay_us(1000);
	}
}
 
/**
  * @brief  秒级延时
  * @param  xs 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_s(uint32_t xs)
{
	while(xs--)
	{
		Delay_ms(1000);
	}
} 
