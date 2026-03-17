#include "user_Tasksinit.h"
#include "user_KeyTask.h"
#include "user_HardwareInitTask.h"
#include "user_MessageSendTask.h"
#include "user_RunModeTask.h"
#include "user_ScrRenewTask.h"
#include "stm32f4xx.h"
#include "user_SensUpdateTask.h"
#include "user_ChargCheckTask.h"
#include "user_DataSaveTask.h"
#include "lvgl.h"
#include "main.h"
#include "wdog.h"

#include "ui_TimerPage.h"

//软件定时器
osTimerId_t IdleTimerHandle;

//硬件初始化
osThreadId_t HardwareInitTaskHandle;

const osThreadAttr_t HardwareInitTask_attributes = {
  .name = "HardwareInitTask",		  																
  .stack_size = 128 * 10,				  														
  .priority = (osPriority_t) osPriorityHigh3,     													
};

//串口信息发送
osThreadId_t MessageSendTaskHandle;																

const osThreadAttr_t MessageSendTask_attributes = {
  .name = "MessageSendTask",
  .stack_size = 128 * 5,
  .priority = (osPriority_t) osPriorityLow1,
};

//LVGL
osThreadId_t LvHandlerTaskHandle;																

const osThreadAttr_t LvHandlerTask_attributes = {
	.name="LvHandlerTask",
	.stack_size = 128 * 24,
	.priority=(osPriority_t) osPriorityLow,
};

//看门狗
osThreadId_t WDOGFeedTaskHandle;																

const osThreadAttr_t WDOGFeedTask_attributes = {
	.name="WDOGFeedTask",
	.stack_size = 128 * 1,
	.priority=(osPriority_t) osPriorityHigh2,
};

//按键
osThreadId_t KeyTaskHandle;																			

const osThreadAttr_t KeyTask_attributes = {
	.name="KeyTask",
	.stack_size = 128 * 1,
	.priority=(osPriority_t) osPriorityNormal,
};

//进入空闲模式
osThreadId_t IdleEnterTaskHandle;																	

const osThreadAttr_t IdleEnterTask_attributes = {
	.name="IdleEnterTask",
	.stack_size = 128 * 1,
	.priority=(osPriority_t) osPriorityHigh,
};

//停止模式
osThreadId_t StopEnterTaskHandle;															

const osThreadAttr_t StopEnterTask_attributes = {
	.name="StopEnterTask",
	.stack_size = 128 * 16,
	.priority=(osPriority_t) osPriorityHigh1,
};

//返回上一页或主页面
osThreadId_t ScrRenewTaskHandle;								

const osThreadAttr_t ScrRenewTask_attributes = {
	.name="ScrRenewTask",
	.stack_size = 128 * 10,
	.priority=(osPriority_t) osPriorityLow1,
};

//传感器数据刷新
osThreadId_t SensorDataTaskHandle;					

const osThreadAttr_t SensorDataTask_attributes = {
	.name="SensorDataTask",
	.stack_size = 128 * 5,
	.priority=(osPriority_t) osPriorityLow1,
};

//心率
osThreadId_t HRDataTaskTaskHandle;													

const osThreadAttr_t HRDataTask_attributes = {
	.name="HRDataTask",
	.stack_size = 128 * 5,
	.priority=(osPriority_t) osPriorityLow1,
};

//检测是否抬腕
osThreadId_t MPUCheckTaskHandle;								

const osThreadAttr_t MPUCheckTask_attributes = {
	.name="MPUCheckTask",
	.stack_size = 128 * 3,
	.priority=(osPriority_t) osPriorityLow2,
};

//充电页面
osThreadId_t ChargPageEnterTaskHandle;					

const osThreadAttr_t ChargPageEnterTask_attributes = {
	.name="ChargPageEnterTask",
	.stack_size = 128 * 10,
	.priority=(osPriority_t) osPriorityLow1,
};

//数据保存
osThreadId_t DataSaveTaskHandle;					

const osThreadAttr_t DataSaveTask_attributes = {
	.name="DataSaveTask",
	.stack_size = 128 * 10,
	.priority=(osPriority_t) osPriorityLow2,
};

//消息队列
osMessageQueueId_t Key_MessageQueue;
osMessageQueueId_t Idle_MessageQueue;
osMessageQueueId_t Stop_MessageQueue;
osMessageQueueId_t IdleBreak_MessageQueue;
osMessageQueueId_t HomeUpdata_MessageQueue;
osMessageQueueId_t DataSave_MessageQueue;

//函数声明
void LvHandlerTask(void *argument);
void WDOGFeedTask(void *argument);

void User_Tasks_Init(void)																			
{
	//软件定时器，100ms周期性触发
	IdleTimerHandle=osTimerNew(IdleTimerCallback,osTimerPeriodic,NULL,NULL);						
	osTimerStart(IdleTimerHandle,100);      														
		
	Key_MessageQueue=osMessageQueueNew(1,1,NULL);													
	Idle_MessageQueue=osMessageQueueNew(1,1,NULL);													
	Stop_MessageQueue=osMessageQueueNew(1,1,NULL);													
	IdleBreak_MessageQueue=osMessageQueueNew(1,1,NULL);												
	HomeUpdata_MessageQueue=osMessageQueueNew(1, 1, NULL);											
	DataSave_MessageQueue=osMessageQueueNew(1, 1, NULL);											
	
	HardwareInitTaskHandle=osThreadNew(HardwareInitTask,NULL,&HardwareInitTask_attributes);			
	MessageSendTaskHandle=osThreadNew(MessageSendTask,NULL,&MessageSendTask_attributes);			
	LvHandlerTaskHandle=osThreadNew(LvHandlerTask,NULL,&LvHandlerTask_attributes);					
	//WDOGFeedTaskHandle=osThreadNew(WDOGFeedTask,NULL,&WDOGFeedTask_attributes);					
	KeyTaskHandle=osThreadNew(KeyTask,NULL,&KeyTask_attributes);									
	IdleEnterTaskHandle=osThreadNew(IdleEnterTask,NULL,&IdleEnterTask_attributes);					
	StopEnterTaskHandle=osThreadNew(StopEnterTask,NULL,&StopEnterTask_attributes);					
	ScrRenewTaskHandle=osThreadNew(ScrRenewTask,NULL,&ScrRenewTask_attributes);
	SensorDataTaskHandle=osThreadNew(SensorDataUpdateTask,NULL,&SensorDataTask_attributes);						
	HRDataTaskTaskHandle=osThreadNew(HRDataTask,NULL,&HRDataTask_attributes);						
	MPUCheckTaskHandle=osThreadNew(MPUCheckTask,NULL,&MPUCheckTask_attributes);						
	ChargPageEnterTaskHandle=osThreadNew(ChargPageEnterTask,NULL,&ChargPageEnterTask_attributes);	
	DataSaveTaskHandle=osThreadNew(DataSaveTask,NULL,&DataSaveTask_attributes);						

	uint8_t HomeUpdataStr;
	osMessageQueuePut(HomeUpdata_MessageQueue,&HomeUpdataStr,0,1);									
}

//1ms调用1次
void TaskTickHook(void)																				
{
	lv_tick_inc(1);
	if(ui_TimerPageFlag)
	{
		ui_TimerPage_ms++;
		if(ui_TimerPage_ms>=10)
		{
			ui_TimerPage_ms = 0;
			ui_TimerPage_10ms++;
			if(ui_TimerPage_10ms>=100)
			{
				ui_TimerPage_10ms = 0;
				ui_TimerPage_sec++;
				uint8_t IdleBreakstr = 0;
				osMessageQueuePut(IdleBreak_MessageQueue,&IdleBreakstr,0,0);
				if(ui_TimerPage_sec>=60)
				{
					ui_TimerPage_sec = 0;
					ui_TimerPage_min++;
				}
				if(ui_TimerPage_min>=60)
				{
					ui_TimerPage_min = 0;
				}
			}
		}
	}
	user_HR_timecount++;
}

void LvHandlerTask(void *argument)
{
	uint8_t IdleBreak=0;
	while(1)
	{
		lv_task_handler();

		//屏幕空闲时间是否小于10s
		if(lv_disp_get_inactive_time(NULL)<1000)
		{
			//向退出空闲消息队列发送消息
			osMessageQueuePut(IdleBreak_MessageQueue,&IdleBreak,0,0);
		}																			
		osDelay(1);
	}
}

void WDOGFeedTask(void *argument)
{
	WDOG_Port_Init();																
	while(1)
	{
		WDOG_Enable();  															
		WDOG_Feed();    															
		osDelay(100);
	}
}
