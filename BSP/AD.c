#include "AD.h"

/* 记录当前已配置的通道，避免每次读取都重新配置（0xFFFFFFFF 表示尚未配置） */
static uint32_t s_CurrentChannel = 0xFFFFFFFFU;

/* 配置规则组中的唯一通道（本工程 ScanConvMode 关闭、NbrOfConversion = 1） */
static HAL_StatusTypeDef AD_ConfigChannel(uint32_t channel)
{
	ADC_ChannelConfTypeDef sConfig = {0};

	sConfig.Channel = channel;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = AD_SAMPLING_TIME;

	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
	{
		return HAL_ERROR;
	}

	s_CurrentChannel = channel;
	return HAL_OK;
}

HAL_StatusTypeDef AD_Init(void)
{
	/* 校准要求 ADC 处于停止状态；校准结束后 ADC 保持使能，这是 HAL 的正常行为 */
	if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
	{
		return HAL_ERROR;
	}

	/* 上电默认先配置 PA0(ADC1_IN0)，其它通道在读取时按需切换 */
	s_CurrentChannel = 0xFFFFFFFFU;
	return AD_ConfigChannel(ADC_CHANNEL_0);
}

HAL_StatusTypeDef AD_GetValue(uint32_t ADC_Channel, uint16_t *value)
{
	HAL_StatusTypeDef status;

	if (value == NULL)
	{
		return HAL_ERROR;
	}
	assert_param(IS_ADC_CHANNEL(ADC_Channel));

	/* 只在通道变化时才重新配置，固定通道的高频采样没有额外开销 */
	if (ADC_Channel != s_CurrentChannel)
	{
		status = AD_ConfigChannel(ADC_Channel);
		if (status != HAL_OK)
		{
			return status;
		}
	}

	status = HAL_ADC_Start(&hadc1);
	if (status != HAL_OK)
	{
		return status;
	}

	status = HAL_ADC_PollForConversion(&hadc1, AD_TIMEOUT_MS);
	if (status == HAL_OK)
	{
		*value = (uint16_t)HAL_ADC_GetValue(&hadc1);
	}

	HAL_ADC_Stop(&hadc1);

	return status;
}
