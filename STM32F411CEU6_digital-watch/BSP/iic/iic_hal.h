#ifndef __iic_hal_h
#define __iic_hal_h

#include "stm32f4xx_hal.h"

typedef struct{
	GPIO_TypeDef * IIC_SDA_PORT;
	GPIO_TypeDef * IIC_SCL_PORT;
	uint16_t IIC_SDA_PIN;
	uint16_t IIC_SCL_PIN;
}iic_bus_t;

void IICStart(iic_bus_t *bus);
void IICStop(iic_bus_t *bus);
void IICSendACK(iic_bus_t *bus);
void IICSendNOTACK(iic_bus_t *bus);
uint8_t IICRACK(iic_bus_t *bus);
void IICSendByte(iic_bus_t *bus,uint8_t data);;
uint8_t IICReceiveByte(iic_bus_t *bus);
uint8_t IIC_Write_One_Byte(iic_bus_t *bus,uint8_t daddr,uint8_t reg,uint8_t data);
uint8_t IIC_Write_Multi_Byte(iic_bus_t *bus,uint8_t daddr,uint8_t reg,uint8_t length,uint8_t *data);
uint8_t IIC_Read_One_Byte(iic_bus_t *bus,uint8_t daddr,uint8_t reg);
uint8_t IIC_Read_Multi_Byte(iic_bus_t *bus,uint8_t daddr,uint8_t reg,uint8_t lenth,uint8_t *data);

void IICInit(iic_bus_t *bus);
#endif
