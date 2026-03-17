#include "em70x8.h"

#define CLK_ENABLE  __HAL_RCC_GPIOB_CLK_ENABLE()

iic_bus_t EM7028_bus =
{
	.IIC_SCL_PORT=GPIOB,
	.IIC_SDA_PORT=GPIOB,
	.IIC_SCL_PIN=GPIO_PIN_14,
	.IIC_SDA_PIN=GPIO_PIN_13,
};

uint8_t EM7028_ReadOneReg(uint8_t RegAddr)
{
	uint8_t dat;
	dat=IIC_Read_One_Byte(&EM7028_bus,EM7028_ADDR,RegAddr);
	return dat;
}

void EM7028_WriteOneReg(uint8_t RegAddr,uint8_t dat)
{
	IIC_Write_One_Byte(&EM7028_bus,EM7028_ADDR,RegAddr,dat);
}

uint8_t EM7028_Get_ID(void)
{
	return EM7028_ReadOneReg(ID_REG);
}

uint8_t EM7028_hrs_init(void)
{
	uint8_t i=5;
	CLK_ENABLE;
	IICInit(&EM7028_bus);
	while(EM7028_Get_ID() != 0x36 && i)
	{
		HAL_Delay(100);
		i--;
	}
	if(!i){return 1;}
	EM7028_WriteOneReg(HRS_CFG,0x00);			//关闭心率检测（仅就绪，不启动）、启用LED1、红/红外传感器
	EM7028_WriteOneReg(HRS2_DATA_OFFSET,0x00);	// 配置HRS2数据偏移量为0，无补偿
	EM7028_WriteOneReg(HRS2_GAIN_CTRL,0x7f);	// 配置HRS2增益为1，放大倍数默认
	EM7028_WriteOneReg(HRS1_CTRL,0x47);			// 核心配置：HRS1增益1、量程8、频率2.62144MHz、16位精度
	EM7028_WriteOneReg(INT_CTRL,0x00);			// 配置中断禁用、LED电流2.5mA（默认低功耗）
	return 0;
}

uint8_t EM7028_hrs_Enable(void)
{
	uint8_t i = 5;
	while(EM7028_Get_ID() != 0x36 && i)
	{
		HAL_Delay(100);
		i--;
	}
	if(!i){return 1;}
	EM7028_WriteOneReg(HRS_CFG,0x08);			//写入HRS_CFG寄存器为0x08，启动心率检测
	return 0;
}

uint8_t EM7028_hrs_DisEnable(void)
{
	uint8_t i = 5;
	while(EM7028_Get_ID() != 0x36 && i)
	{
		HAL_Delay(100);
		i--;
	}
	if(!i)
	{return 1;}
	EM7028_WriteOneReg(HRS_CFG,0x00);			//写入HRS_CFG寄存器为0x08，关闭心率检测
	return 0;
}

uint16_t EM7028_Get_HRS1(void)
{
	uint16_t DAT;
	DAT=EM7028_ReadOneReg(HRS1_DATA0_H);
	DAT <<= 8;
	DAT |= EM7028_ReadOneReg(HRS1_DATA0_L);
	return DAT;
}