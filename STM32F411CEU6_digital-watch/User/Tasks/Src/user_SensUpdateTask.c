#include "user_SensUpdateTask.h"
#include "stm32f4xx.h"
#include "user_Tasksinit.h"
#include "HrAlgorythm.h"
#include "PageManager.h"
#include "em70x8.h"
#include "HWDataAccess.h"
#include "ui_HomePage.h"
#include "ui_MenuPage.h"
#include "ui_SetPage.h"
#include "ui_HRPage.h"
#include "ui_SPO2Page.h"
#include "ui_ENVPage.h"
#include "ui_CompassPage.h"

uint32_t user_HR_timecount=0;

void SensorDataUpdateTask(void *argument)														
{
	uint8_t IdleBreakstr=0;
	uint8_t Datastr=0;
	uint8_t HomeUpdataStr=0;
	while(1)
	{
		if(osMessageQueueGet(HomeUpdata_MessageQueue,&HomeUpdataStr,NULL,0)==osOK)				//判断是否在首页更新消息队列中获取到消息
		{
			HWInterface.Power.power_remain=HWInterface.Power.BatCalculate();					//计算剩余电量
			if(HWInterface.Power.power_remain>0 && HWInterface.Power.power_remain<100)			//剩余电量在允许的区间
			{}
			else
			{HWInterface.Power.power_remain=0;}													//点亮不在允许范围，清零
			
			if(!(HWInterface.IMU.ConnectionError))												//是否正常
			{
				HWInterface.IMU.Steps=HWInterface.IMU.GetSteps();								//获取最新步数，存在结构体中
			}
			
			if(!(HWInterface.AHT21.ConnectionError))
			{
				float humi,temp;									
				HWInterface.AHT21.GetHumiTemp(&humi,&temp);										//计算温湿度
				if(temp>-10 && temp<50 && humi>0 &&humi<100)									//温湿度在允许范围
				{
					HWInterface.AHT21.humidity=humi;											//将湿度存在结构体中
					HWInterface.AHT21.temperature=temp;											//将温度存在结构体中
				}
			}
			
			osMessageQueuePut(DataSave_MessageQueue,&Datastr,0,1);								//发送数据保存消息队列，保存数据
		}
		
		//判断当前页面是否为血氧页面
		if(Page_Get_NowPage()->page_obj == &ui_SPO2Page)
		{
			osMessageQueuePut(IdleBreak_MessageQueue, &IdleBreakstr, 0, 1);

			if(0)
			{
				//SPO2 messure
			}
		}
		
		//判断当前页面是否为环境页面
		else if(Page_Get_NowPage()->page_obj == &ui_EnvPage)
		{
			//发送退出空闲状态消息
			osMessageQueuePut(IdleBreak_MessageQueue, &IdleBreakstr, 0, 1);
			//receive the sensor wakeup message, sensor wakeup
			if(!HWInterface.AHT21.ConnectionError)
			{
				//获取温湿度
				float humi,temp;
				HWInterface.AHT21.GetHumiTemp(&humi,&temp);
				
				//温湿度符合标准，将其赋值给结构体中相应变量
				if(temp>-10 && temp<50 && humi>0 && humi<100)
				{
					HWInterface.AHT21.temperature = (int8_t)temp;
					HWInterface.AHT21.humidity = (int8_t)humi;
				}
			}
		}
		
		//判断当前页面是否是指南针页面
		else if(Page_Get_NowPage()->page_obj == &ui_CompassPage)
		{
			osMessageQueuePut(IdleBreak_MessageQueue, &IdleBreakstr, 0, 1);

			//唤醒LSM303
			LSM303DLH_Wakeup();

			if(!HWInterface.Ecompass.ConnectionError)
			{
				//加速度计数据和磁力计数据
				int16_t Xa,Ya,Za,Xm,Ym,Zm;
				LSM303_ReadAcceleration(&Xa,&Ya,&Za);
				LSM303_ReadMagnetic(&Xm,&Ym,&Zm);
				
				//计算方位角
				float temp = Azimuth_Calculate(Xa,Ya,Za,Xm,Ym,Zm)+0;//0 offset
				
				//负角度修正
				if(temp<0)
				{temp+=360;}
				
				//更新全局变量
				if(temp>=0 && temp<=360)
				{
					HWInterface.Ecompass.direction = (uint16_t)temp;
				}
			}

			//气压高度
			if(!HWInterface.Barometer.ConnectionError)
			{
				//计算海拔高度
				float alti = Altitude_Calculate();
				//check
				if(1)
				{
					HWInterface.Barometer.altitude = (int16_t)alti;
				}
			}
		}
		
		osDelay(500);
	}
}

void HRDataTask(void *argument)
{
	uint8_t IdleBreakstr=0;
	uint8_t hr_temp=0;
	while(1)
	{
	    //判断当前页面是否是心率
		if(Page_Get_NowPage()->page_obj == &ui_HRPage)
		{
			osMessageQueuePut(Idle_MessageQueue,&IdleBreakstr,0,1);
			EM7028_hrs_Enable();
			if(!HWInterface.HR_meter.ConnectionError)
			{
				vTaskSuspendAll();
				hr_temp = HR_Calculate(EM7028_Get_HRS1(),user_HR_timecount);
				xTaskResumeAll();
				if(HWInterface.HR_meter.HrRate != hr_temp && hr_temp>50 && hr_temp<120)
				{
					HWInterface.HR_meter.HrRate = hr_temp;
				}
			}
		}	
		osDelay(50);
	}
}
void MPUCheckTask(void *argument)
{
	while(1)
	{
		if(HWInterface.IMU.wrist_is_enable)													//是否开启抬腕亮表功能
		{
			if(MPU_isHorizontal())															//判断此时手是否抬起
			{
				HWInterface.IMU.wrist_state = WRIST_UP;										//更新结构体中的抬手标志位
			}
			else
			{
				if(HWInterface.IMU.wrist_state == WRIST_UP)									//检测到没抬手，但上次是抬手状态，此时是放下状态
				{
					HWInterface.IMU.wrist_state = WRIST_DOWN;								//更新标志位
					
					//判断当前页面是否是主页面、设置页面、菜单页面，如果是，则发送休眠消息
					if( Page_Get_NowPage()->page_obj == &ui_HomePage  ||
						Page_Get_NowPage()->page_obj == &ui_MenuPage  ||
						Page_Get_NowPage()->page_obj == &ui_SetPage)
						{
							uint8_t Stopstr;
							osMessageQueuePut(Stop_MessageQueue, &Stopstr, 0, 1);//sleep
						}
				}
				HWInterface.IMU.wrist_state = WRIST_DOWN;									//确定将标志位置为wrist_down
			}
		}
		osDelay(300);
	}
}