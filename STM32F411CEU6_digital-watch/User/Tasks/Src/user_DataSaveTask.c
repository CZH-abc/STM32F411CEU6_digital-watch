#include "user_DataSaveTask.h"
#include "main.h"
#include "user_Tasksinit.h"
#include "HWDataAccess.h"
#include "DataSave.h"
#include "rtc.h"
#include "ui_DateTimeSetPage.h"

void DataSaveTask(void *argument)
{
	uint8_t Datastr=0;
	while(1)
	{
		//获取数据保存消息
		if(osMessageQueueGet(DataSave_MessageQueue,&Datastr,NULL,1)==osOK)			//判断数据保存队列中是否存在消息
		{
			//获取抬腕标志位和串口标志位
			uint8_t dat[3];								
			dat[0] = HWInterface.IMU.wrist_is_enable;
			dat[1] = ui_APPSy_EN;

			//将两个标志位保存到EEPROM
			SettingSave(dat,0x10,2);
			
			RTC_DateTypeDef nowdate;
			HAL_RTC_GetDate(&hrtc,&nowdate,RTC_FORMAT_BIN);							//从rtc中获取日期
	
			SettingGet(dat,0x20,3);													//将保存在EEPROM中的数据拿出来
			if(dat[0] != nowdate.Date)												//判断是否隔天
			{
				if(!HWInterface.IMU.ConnectionError)								
					HWInterface.IMU.SetSteps(0);									//设置步数为0
				dat[0] = nowdate.Date;												//更新最新日期
				dat[1] = 0;															//步数清零
				dat[2] = 0;															//步数清零
				SettingSave(dat,0x20,3);											//将此时的缓存保存进入EEPROM芯片
			}
			else
			{
				uint16_t temp = HWInterface.IMU.GetSteps();							//获取步数
				dat[0] = nowdate.Date;												//日期
				dat[2] = temp & 0xff;												//第八位数据
				dat[1] = temp>>8 & 0xff;											//获取高八位数据
				SettingSave(dat,0x20,3);											//将数据保存到EEPROM芯片中
			}
		}
		osDelay(100);
	}
}