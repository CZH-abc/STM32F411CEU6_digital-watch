#include "iic_hal.h"
#include "delay.h"

void SDA_input_mode(iic_bus_t *bus)
{
	GPIO_InitTypeDef GPIO_InitStructure={0};
	
	GPIO_InitStructure.Pin=bus->IIC_SDA_PIN;
	GPIO_InitStructure.Mode=GPIO_MODE_INPUT;
	GPIO_InitStructure.Pull=GPIO_PULLUP;
	GPIO_InitStructure.Speed=GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(bus->IIC_SDA_PORT,&GPIO_InitStructure);
	
}

void SDA_output_mode(iic_bus_t *bus)
{
	GPIO_InitTypeDef GPIO_InitStructure={0};
	
	GPIO_InitStructure.Pin=bus->IIC_SDA_PIN;
	GPIO_InitStructure.Mode=GPIO_MODE_OUTPUT_OD;
	GPIO_InitStructure.Pull=GPIO_NOPULL;
	GPIO_InitStructure.Speed=GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(bus->IIC_SDA_PORT,&GPIO_InitStructure);
	
}

void SDA_Output(iic_bus_t *bus,uint8_t data)
{
	if(data)
	{
		bus->IIC_SDA_PORT->BSRR|=bus->IIC_SDA_PIN;
	}
	else
	{
		bus->IIC_SDA_PORT->BSRR=(uint32_t)bus->IIC_SDA_PIN<<16;
	}
}

uint8_t SDA_Input(iic_bus_t *bus)
{
	return HAL_GPIO_ReadPin(bus->IIC_SDA_PORT,bus->IIC_SDA_PIN);
}

void SCL_Output(iic_bus_t *bus,uint8_t data)
{
	if(data)
	{
		bus->IIC_SCL_PORT->BSRR|=bus->IIC_SCL_PIN;
	}
	else
	{
		bus->IIC_SCL_PORT->BSRR=(uint32_t)bus->IIC_SCL_PIN<<16;
	}
}

void IICStart(iic_bus_t *bus)
{
	
	SDA_Output(bus,1);
	delay_us(2);
	SCL_Output(bus,1);
	delay_us(1);
	SDA_Output(bus,0);
	delay_us(1);
	SCL_Output(bus,0);
	delay_us(1);
}

void IICStop(iic_bus_t *bus)
{
	SDA_Output(bus,0);
	delay_us(2);
	SCL_Output(bus,1);
	delay_us(1);
	SDA_Output(bus,1);
}
void IICSendACK(iic_bus_t *bus)
{
	SCL_Output(bus,0);
	delay_us(1);
	SDA_Output(bus,0);
	delay_us(1);
	SCL_Output(bus,1);
	delay_us(2);
	SCL_Output(bus,0);
	delay_us(1);
}

void IICSendNOTACK(iic_bus_t *bus)
{
	SCL_Output(bus,0);
	delay_us(1);
	SDA_Output(bus,1);
	delay_us(1);
	SCL_Output(bus,1);
	delay_us(2);
	SCL_Output(bus,0);
}

uint8_t IICRACK(iic_bus_t *bus)
{
	uint8_t timecount=5;
	SDA_input_mode(bus);
	SCL_Output(bus,1);
	delay_us(1);
	while(SDA_Input(bus))
	{
		timecount--;
		if(timecount==0)
		{
			SDA_output_mode(bus);
			return ERROR;
		}
	}
	SDA_output_mode(bus);
	SCL_Output(bus,0);
	delay_us(2);
	return SUCCESS;
}

void IICSendByte(iic_bus_t *bus,uint8_t data)
{
	uint8_t i;
	for(i=0;i<8;i++)
	{
		SCL_Output(bus,0);
		delay_us(2);
		SDA_Output(bus,data&(0x80>>i));
		delay_us(1);
		SCL_Output(bus,1);
		delay_us(1);
	}
	SCL_Output(bus,0);
	delay_us(2);	
}

uint8_t IICReceiveByte(iic_bus_t *bus)
{
	uint8_t data=0,i;
	SDA_input_mode(bus);
	for(i=0;i<8;i++)
	{
		SCL_Output(bus,0);
		delay_us(2);
		SCL_Output(bus,1);
		delay_us(2);
		data|=(SDA_Input(bus)<<(7-i));		
	}
	SCL_Output(bus,0);
	SDA_output_mode(bus);
	return data;
}

uint8_t IIC_Write_One_Byte(iic_bus_t *bus,uint8_t daddr,uint8_t reg,uint8_t data)
{
	IICStart(bus);
	IICSendByte(bus,daddr<<1);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	IICSendByte(bus,reg);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	IICSendByte(bus,data);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	IICStop(bus);
	return 0;
}

uint8_t IIC_Write_Multi_Byte(iic_bus_t *bus,uint8_t daddr,uint8_t reg,uint8_t length,uint8_t *data)
{
	uint8_t i;
	IICStart(bus);
	IICSendByte(bus,daddr<<1);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	IICSendByte(bus,reg);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	for(i=0;i<length;i++)
	{
		IICSendByte(bus,data[i]);
		if(IICRACK(bus))
		{
			IICStop(bus);
			return 1;
		}
	}
	IICStop(bus);
	delay_us(1);
	return 0;
}



uint8_t IIC_Read_One_Byte(iic_bus_t *bus,uint8_t daddr,uint8_t reg)
{
	uint8_t data;
	IICStart(bus);
	IICSendByte(bus,daddr<<1);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	
	IICSendByte(bus,reg);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	
	IICStart(bus);
	IICSendByte(bus,(daddr<<1)+1);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	
	data=IICReceiveByte(bus);
	IICSendNOTACK(bus);
	IICStop(bus);
	return data;
}

uint8_t IIC_Read_Multi_Byte(iic_bus_t *bus,uint8_t daddr,uint8_t reg,uint8_t lenth,uint8_t *data)
{
	uint8_t i;
	IICStart(bus);
	IICSendByte(bus,daddr<<1);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	
	IICSendByte(bus,reg);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	
	IICStart(bus);
	IICSendByte(bus,(daddr<<1)+1);
	if(IICRACK(bus))
	{
		IICStop(bus);
		return 1;
	}
	for(i=0;i<lenth;i++)
	{
		data[i]=IICReceiveByte(bus);
		if(i<lenth-1)
			IICSendACK(bus);
	}
	IICSendNOTACK(bus);
	IICStop(bus);
	return 0;
}

void IICInit(iic_bus_t *bus)
{
	GPIO_InitTypeDef GPIO_InitStructure={0};
	GPIO_InitStructure.Mode=GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pin=bus->IIC_SCL_PIN;
	GPIO_InitStructure.Pull=GPIO_PULLUP;
	GPIO_InitStructure.Speed=GPIO_SPEED_FREQ_HIGH;
	
	HAL_GPIO_Init(bus->IIC_SCL_PORT,&GPIO_InitStructure);
	
	GPIO_InitStructure.Pin=bus->IIC_SDA_PIN;
	HAL_GPIO_Init(bus->IIC_SDA_PORT,&GPIO_InitStructure);
}
