#include "usart.h"
#include "tim.h"
#include "stm32f4xx_it.h"
#include "delay.h"

#include "version.h"
#include "HWDataAccess.h"
#include "user_Tasksinit.h"


#include "stdio.h"
#include "rtc.h"

#include "key.h"
#include "DataSave.h"
#include "lcd.h"
#include "lcd_init.h"
#include "CST816.h"


#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"

#include "ui.h"

#include "ui_DateTimeSetPage.h"

void HardwareInitTask(void *argument)
{		//延时函数初始化
		delay_init();
		
		//开启RTC唤醒
		if(HAL_RTCEx_SetWakeUpTimer_IT(&hrtc, 2000, RTC_WAKEUPCLOCK_RTCCLK_DIV16) != HAL_OK)
	    {
			Error_Handler();
		}

		//开启dma串口接收，并开启空闲中断
		HAL_UART_Receive_DMA(&huart1,(uint8_t *)HardInt_receive_str,25);
		__HAL_UART_ENABLE_IT(&huart1,UART_IT_IDLE);
		
		//开启pwm
		HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_1);
		
		//按键初始化
		Key_Port_Init();
		
		//电池初始化
		HWInterface.Power.Init();
		
		//传感器初始化
		uint8_t num = 3;
		while(num && HWInterface.AHT21.ConnectionError)
		{
			num--;
			HWInterface.AHT21.ConnectionError = HWInterface.AHT21.Init();
		}
		
		num = 3;
		while(num && HWInterface.Ecompass.ConnectionError)
		{
			num--;
			HWInterface.Ecompass.ConnectionError = HWInterface.Ecompass.Init();
		}
		if(!HWInterface.Ecompass.ConnectionError)
			HWInterface.Ecompass.Sleep();
		
		num = 3;
		while(num && HWInterface.Barometer.ConnectionError)
		{
			num--;
			HWInterface.Barometer.ConnectionError = HWInterface.Barometer.Init();
		}
		
		num = 3;
		while(num && HWInterface.IMU.ConnectionError)
		{	
			num--;
			HWInterface.IMU.ConnectionError = HWInterface.IMU.Init();
		}
		
		num = 3;
		while(num && HWInterface.HR_meter.ConnectionError)
		{
			num--;
			HWInterface.HR_meter.ConnectionError = HWInterface.HR_meter.Init();
		}
		if(!HWInterface.HR_meter.ConnectionError)
			HWInterface.HR_meter.Sleep();
		
		//EEPROM初始化
		EEPROM_Init();

		//判断是否是第一次上电
		if(!EEPROM_Check())		
		{
			uint8_t recbuf[3];
			SettingGet(recbuf,0x10,2);
			if((recbuf[0]!=0 && recbuf[0]!=1) || (recbuf[1]!=0 && recbuf[1]!=1))
			{
				HWInterface.IMU.wrist_is_enable = 0;
				ui_APPSy_EN = 0;
			}
			else
			{
				HWInterface.IMU.wrist_is_enable = recbuf[0];
				ui_APPSy_EN = recbuf[1];
			}
			
			RTC_DateTypeDef nowdate;
			HAL_RTC_GetDate(&hrtc,&nowdate,RTC_FORMAT_BIN);
			
			SettingGet(recbuf,0x20,3);
			if(recbuf[0] == nowdate.Date)
			{
				uint16_t steps = 0;
				steps = recbuf[1]&0x00ff;
				steps = steps<<8 | recbuf[2];
				if(!HWInterface.IMU.ConnectionError)
				dmp_set_pedometer_step_count((unsigned long)steps);
			}
		}
		//蓝牙初始化
		HWInterface.BLE.Init();
		HWInterface.BLE.Disable();

		//触摸屏初始化
		CST816_Init();
		CST816_RESET();

		//LCD初始化
		LCD_Init();
		delay_ms(5);
		LCD_Fill(0,0,LCD_W,LCD_H,BLACK);
		LCD_Set_Light(50);
		LCD_ShowString(72,LCD_H/2,(uint8_t *)"Welcome!",WHITE,BLACK,24,0);
		uint8_t lcd_buf[15];
		sprintf(lcd_buf,"OV-Watch V%d.%d.%d", watch_version_major(), watch_version_minor(), watch_version_patch());
		LCD_ShowString(34,LCD_H/2+48,(uint8_t *)lcd_buf,WHITE,BLACK,24,0);	
		delay_ms(1000);
		LCD_Fill(0,0,LCD_W,LCD_H,BLACK);
		
		//lvgl初始化
		lv_init();
		lv_port_disp_init();
		lv_port_indev_init();

		//UI初始化
		ui_init();

		//删除任务本身
		vTaskDelete(NULL);
}
