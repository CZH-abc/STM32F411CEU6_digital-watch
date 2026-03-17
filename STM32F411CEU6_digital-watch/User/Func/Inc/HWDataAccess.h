#ifndef __HWDATAACCESS_H
#define __HWDATAACCESS_H

#define HW_USE_HARDWARE    1		//硬件定义总开关

#if  HW_USE_HARDWARE				
	#define HW_USE_RTC     1
	#define HW_USE_BLE     0
	#define HW_USE_BAT	   0
	#define HW_USE_LCD     1
	#define HW_USE_IMU     0
	#define HW_USE_AHT21   0
	#define HW_USE_SPL06   0
	#define HW_USE_LSM303  0
	#define HW_USE_EM7028  0
#endif

#if HW_USE_RTC
	#include "rtc.h"
#endif

#if HW_USE_BLE
	#include "kt6328.h"
#endif

#if HW_USE_BAT
	#include "power.h"
#endif

#if HW_USE_LCD
	#include "lcd_init.h"
#endif

#if HW_USE_IMU
	#include "MPU6050.h"
	#include "inv_mpu.h"
	#include "inv_mpu_dmp_motion_driver.h"
#endif

#if HW_USE_AHT21
	#include "AHT21.h"
#endif

#if HW_USE_SPL06
	#include "SPL06_001.h"
#endif

#if HW_USE_LSM303
	#include "LSM303.h"
#endif

#if HW_USE_EM7028
	#include "em70x8.h"
#endif

typedef struct
{
	uint8_t WeekDay;
	uint8_t Month;
	uint8_t Date;
	uint8_t Year;
	uint8_t Hours;
	uint8_t Minutes;
	uint8_t Seconds;
}HW_DateTimeTypeDef;	

typedef struct
{
	void (*GetTimeDate)(HW_DateTimeTypeDef *nowdatetime);
	void (*SetDate)(uint8_t year,uint8_t month,uint8_t date);
	void (*SetTime)(uint8_t hours,uint8_t minutes,uint8_t seconds);
	uint8_t (*CalculateWeekday)(uint8_t setyear, uint8_t setmonth, uint8_t setday, uint8_t century);
}HW_RTC_InterfaceTypeDef;

typedef struct
{
	void (*Init)(void);
	void (*Enable)(void);
	void (*Disable)(void);
}HW_BLE_InterfaceTypeDef;

typedef struct
{
	uint8_t power_remain;
	void (*Init)(void);
	void (*Shutdown)(void);
	uint8_t (*BatCalculate)(void);
}HW_Power_InterfaceTypeDef;

typedef struct
{
	void (*SetLight)(uint8_t dc);
}HW_LCD_InterfaceTypeDef;

#define WRIST_UP    1
#define WRIST_DOWN  0

typedef struct
{
	uint8_t ConnectionError;			//判断初始化是否成功
	uint16_t Steps;						//步数
	
	uint8_t wrist_state;				//标记 记录当前的抬腕状态
	uint8_t wrist_is_enable;			//标记「抬腕唤醒功能是否开启」
	
	uint8_t (*Init)(void);				//初始化
	void (*WristEnable)(void);			//开启抬腕亮表功能
	void (*WristDisable)(void);			//关闭抬腕亮表功能
	int (*SetSteps)(uint32_t count);	//设置步数
	uint16_t (*GetSteps)(void);			//获取步数
}HW_IMU_InterfaceTypeDef;

typedef struct
{
	uint8_t ConnectionError;
	uint8_t temperature;
	uint8_t humidity;
	uint8_t (*Init)(void);
	void (*GetHumiTemp)(float *humi, float *temp);
}HW_AHT21_InterfaceTypeDef;				//温湿度传感器

typedef struct
{
	uint8_t ConnectionError;
	uint16_t altitude;
	uint8_t (*Init)(void);
	
}HW_Barometer_InterfaceTypeDef;			//SPL06-001 气压计

typedef struct
{
	uint8_t ConnectionError;
	uint16_t direction;
	uint8_t (*Init)(void);
	void (*Sleep)(void);
}HW_Ecompass_InterfaceTypeDef;			//LSM_303 指南针

typedef struct
{
	uint8_t ConnectionError;
	uint8_t HrRate;
	uint8_t SPO2;
	uint8_t (*Init)(void);
	void (*Sleep)(void);
}HW_HRmeter_InterfaceTypeDef;			//EM7028 心率

typedef struct
{
	HW_RTC_InterfaceTypeDef RealTimeClock;
	HW_BLE_InterfaceTypeDef BLE;
	HW_Power_InterfaceTypeDef Power;
	HW_LCD_InterfaceTypeDef LCD;
	HW_IMU_InterfaceTypeDef IMU;
    HW_AHT21_InterfaceTypeDef AHT21;
    HW_Barometer_InterfaceTypeDef Barometer;
    HW_Ecompass_InterfaceTypeDef Ecompass;
    HW_HRmeter_InterfaceTypeDef HR_meter;
}HW_InterfaceTypeDef;

extern HW_InterfaceTypeDef HWInterface;

#endif
