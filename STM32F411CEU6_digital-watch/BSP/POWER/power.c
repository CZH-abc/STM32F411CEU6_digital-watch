#include "power.h"
#include "adc.h"
#include "delay.h"

#define INTERNAL_RES  0.128
#define CHARGING_CUR  1

void Power_Pins_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	__HAL_RCC_GPIOA_CLK_ENABLE();
	
	HAL_GPIO_WritePin(POWER_PORT,POWER_PIN,GPIO_PIN_RESET);
	
	GPIO_InitStruct.Mode=GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pin=POWER_PIN;
	GPIO_InitStruct.Pull=GPIO_NOPULL;
	GPIO_InitStruct.Speed=GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(POWER_PORT,&GPIO_InitStruct);
	
	GPIO_InitStruct.Mode=GPIO_MODE_IT_RISING_FALLING;
	GPIO_InitStruct.Pin=CHARGE_PIN;
	GPIO_InitStruct.Pull=GPIO_NOPULL;
	GPIO_InitStruct.Speed=GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(CHARGE_PORT,&GPIO_InitStruct);
	
	HAL_NVIC_SetPriority(EXTI2_IRQn,0,0);
	HAL_NVIC_EnableIRQ(EXTI2_IRQn);
}

void Power_Enable(void)
{
	HAL_GPIO_WritePin(POWER_PORT,POWER_PIN,GPIO_PIN_SET);
}

void Power_DisEnable(void)
{
	HAL_GPIO_WritePin(POWER_PORT,POWER_PIN,GPIO_PIN_RESET);
}

uint8_t ChargeCheck(void)
{
	return HAL_GPIO_ReadPin(CHARGE_PORT,CHARGE_PIN);
}

float BatCheck(void)
{
	uint16_t dat=0;
	float BatVoltage;
	HAL_ADC_Start(&hadc1);
	HAL_ADC_PollForConversion(&hadc1,5);
	dat=HAL_ADC_GetValue(&hadc1);
	HAL_ADC_Stop(&hadc1);
	BatVoltage=dat*2*3.3/4096;
	return BatVoltage;
}

float BatCheck_8times(void)
{
	uint32_t dat=0;
	uint8_t i;
	float BatVoltage;
	for(i=0;i<8;i++)
	{
		HAL_ADC_Start(&hadc1);
		HAL_ADC_PollForConversion(&hadc1,5);
		dat+=HAL_ADC_GetValue(&hadc1);
		HAL_ADC_Stop(&hadc1);
		delay_ms(1);
	}
	dat=dat>>3;
	BatVoltage=dat*3.3*2/4096;
	return BatVoltage;
}

uint8_t PowerCalculate(void)
{
	uint8_t power;
	float voltage;
	voltage = BatCheck_8times();
	if(ChargeCheck())
	{voltage-=INTERNAL_RES*CHARGING_CUR;}
	
	if(voltage>=4.2f)
	{power = 100;}
	else if(voltage >= 4.06f && voltage <4.2f)
	{power = 90;}
	else if(voltage >= 3.98f && voltage <4.06f)
	{power = 80;}
	else if(voltage >= 3.92f && voltage <3.98f)
	{power = 70;}
	else if(voltage >= 3.87f && voltage <3.92f)
	{power = 60;}
	else if(voltage >= 3.82f && voltage <3.87f)
	{power = 50;}
	else if(voltage >= 3.79f && voltage <3.82f)
	{power = 40;}
	else if(voltage >= 3.77f && voltage <3.79f)
	{power = 30;}
	else if(voltage >= 3.74f && voltage <3.77f)
	{power = 20;}
	else if(voltage >= 3.68 && voltage <3.74)
	{power = 10;}
	else if(voltage >= 3.45 && voltage <3.68)
	{power = 5;}
	return power;
}

void Power_Init(void)
{
	Power_Pins_Init();
	Power_Enable();
}
