#ifndef __BL24C02_H
#define __BL24C02_H

#include "iic_hal.h"

#define BL_ADDRESS	0x50

void BL24C02_Write(uint8_t addr,uint8_t lenth,uint8_t *buf);
void BL24C02_Read(uint8_t addr,uint8_t lenth,uint8_t *buf);
void BL24C02_Init(void);

#endif
