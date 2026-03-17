#ifndef __DataSave_H
#define __DataSave_H

#include "BL24C02.h"
#include "string.h"
#include "delay.h"

void EEPROM_Init(void);
uint8_t EEPROM_Check(void);
uint8_t SettingSave(uint8_t *buf,uint8_t addr,uint8_t lenth);
uint8_t SettingGet(uint8_t *buf,uint8_t addr,uint8_t lenth);

#endif
