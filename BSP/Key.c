#include "Key.h"
#include "Delay.h"

uint8_t Key_Num;

void Key_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	/*PA4/5/6/7、PA11/12 上拉输入*/
	GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_11 | GPIO_PIN_12;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/*PB0/1/2/10、PB5/6 上拉输入*/
	GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_10 | GPIO_PIN_5 | GPIO_PIN_6;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

uint8_t Key_GetNum(void)
{
	uint8_t Temp;
	if (Key_Num)
	{
		Temp = Key_Num;
		Key_Num = 0;
		return Temp;
	}
	return 0;
}

/*按键表：端口 / 引脚 / 键值（顺序与原 if 判断一致）*/
static const struct
{
	GPIO_TypeDef *Port;
	uint16_t Pin;
	uint8_t Num;
} Key_Table[] =
{
	{GPIOA, GPIO_PIN_6,  1},
	{GPIOA, GPIO_PIN_7,  2},
	{GPIOB, GPIO_PIN_0,  3},
	{GPIOB, GPIO_PIN_1,  4},
	{GPIOB, GPIO_PIN_2,  5},
	{GPIOB, GPIO_PIN_10, 6},
	{GPIOA, GPIO_PIN_11, 7},
	{GPIOA, GPIO_PIN_12, 8},
	{GPIOB, GPIO_PIN_5,  9},
	{GPIOB, GPIO_PIN_6,  10},
	{GPIOA, GPIO_PIN_4,  11},
	{GPIOA, GPIO_PIN_5,  12},
};

uint8_t Key_GetState(void)
{
	uint8_t i;

	for (i = 0; i < sizeof(Key_Table) / sizeof(Key_Table[0]); i++)
	{
		/*上拉输入，按下为低电平*/
		if (HAL_GPIO_ReadPin(Key_Table[i].Port, Key_Table[i].Pin) == GPIO_PIN_RESET)
		{
			return Key_Table[i].Num;
		}
	}
	return 0;
}

void Key_Tick(void)
{
	static uint8_t Count;
	static uint8_t CurrState, PrevState;
	
	Count ++;
	if (Count >= 20)
	{
		Count = 0;
		
		PrevState = CurrState;
		CurrState = Key_GetState();
		
		if (CurrState == 0 && PrevState != 0)
		{
			Key_Num = PrevState;
		}
	}
}
