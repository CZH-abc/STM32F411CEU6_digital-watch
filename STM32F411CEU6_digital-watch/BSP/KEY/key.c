#include "key.h"
#include "user_Tasksinit.h"
#include "delay.h"

void Key_Port_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct ={0};
	
	__HAL_RCC_GPIOA_CLK_ENABLE();
	
	GPIO_InitStruct.Mode=GPIO_MODE_IT_FALLING;
	GPIO_InitStruct.Pin=KEY1_PIN;
	GPIO_InitStruct.Pull=GPIO_PULLUP;
	GPIO_InitStruct.Speed=GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(KEY1_PORT,&GPIO_InitStruct);
	
	HAL_NVIC_SetPriority(EXTI0_IRQn,0,0);
	HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

uint8_t KeyScan(void)
{
	static uint8_t key_flag=1;		//允许按键按下标志位，1表示允许按键按下，0表示不可以，使用静态变量，值可下次继续使用，不会丢失
	uint8_t key_value=0;			//返回的键值
	if(key_flag && (!KEY1))			//检测到低电平且按键允许按下
	{
		osDelay(3);					//消抖
		if(!KEY1) key_value=1;		
		if(key_value) key_flag=0;	//禁止重复检测
	}
	else
	{
		osDelay(3);
		if(KEY1) key_flag=1;		//重新置标志位
	}
	return key_value;
}
