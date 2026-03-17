#ifndef __power_H
#define __power_H

#include "stm32f4xx_hal.h"

#define BAT_CHECK_PORT  GPIOA
#define BAT_CHECK_PIN   GPIO_PIN_1

#define CHARGE_PORT		GPIOA
#define CHARGE_PIN		GPIO_PIN_2

#define POWER_PORT		GPIOA
#define POWER_PIN		GPIO_PIN_3

void Power_Pins_Init(void);
void Power_Enable(void);
void Power_DisEnable(void);
uint8_t ChargeCheck(void);
float BatCheck(void);
float BatCheck_8times(void);
uint8_t PowerCalculate(void);
void Power_Init(void);

#endif
