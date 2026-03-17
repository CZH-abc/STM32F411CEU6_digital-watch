#ifndef __key_H
#define __key_H

#include "main.h"

#define KEY1_PORT    GPIOA
#define KEY1_PIN     GPIO_PIN_0
#define KEY1		 HAL_GPIO_ReadPin(KEY1_PORT,KEY1_PIN)

uint8_t KeyScan(void);
void Key_Port_Init(void);

#endif
