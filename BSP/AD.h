#ifndef __AD_H
#define __AD_H

/* 需要 adc.h 才能拿到 hadc1 与 ADC 相关宏/类型 */
#include "adc.h"

/* 采样时间：1.5 周期对高阻信号源太短，取 55.5 周期（与 CubeMX 配置一致） */
#define AD_SAMPLING_TIME   ADC_SAMPLETIME_55CYCLES_5

/* 单次转换超时时间（ms） */
#define AD_TIMEOUT_MS      10U

/* 初始化前需保证 MX_ADC1_Init() 已被调用（main.c 中已调用） */
HAL_StatusTypeDef AD_Init(void);

/* 采集指定通道的原始值(0~4095)，结果通过 value 输出，返回 HAL 状态 */
HAL_StatusTypeDef AD_GetValue(uint32_t ADC_Channel, uint16_t *value);

#endif
