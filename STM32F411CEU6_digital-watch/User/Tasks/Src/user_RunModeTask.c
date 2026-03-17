#include "user_RunModeTask.h"
#include "user_Tasksinit.h"

#include "lcd_init.h"
#include "CST816.h"
#include "WDOG.h"
#include "power.h"

#include "usart.h"
#include "MPU6050.h"
#include "key.h"
#include "stm32f4xx_it.h"

#include "HWDataAccess.h"

#include "ui_HomePage.h"
#include "ui_OffTimePage.h"

uint16_t IdleTimerCount=0;

void IdleEnterTask(void *argument)								
{
	uint8_t Idlestr=0;
	uint8_t IdleBreakstr=0;
	while(1)
	{
		if(osMessageQueueGet(Idle_MessageQueue,&Idlestr,0,1)==osOK)						//判断空闲消息队列中是否获取到消息
		{	
			LCD_Set_Light(5);															//亮度调低
		}
		if(osMessageQueueGet(IdleBreak_MessageQueue,&IdleBreakstr,0,1)==osOK)			//判断退出空闲队列获取到消息
		{
			IdleTimerCount=0;															//清零空闲计数值
			LCD_Set_Light(ui_LightSliderValue);										
		}
		osDelay(10);
	}
}

void StopEnterTask(void *argument)
{
	uint8_t Stopstr=0;
	uint8_t Wrist_Flag=0;
	uint8_t HomeUpdataStr;
	while(1)
	{
		if(osMessageQueueGet(Stop_MessageQueue,&Stopstr,NULL,0)==osOK)					//判断停止状态消息队列是否有消息
		{
			Sleep:																		//goto语句，若是误唤醒，则跳转到这
			IdleTimerCount=0;															//清零空闲计数器
			
			HAL_UART_MspDeInit(&huart1);												//串口反初始化，降低功耗
			
			LCD_RES_Clr();																
			LCD_Close_Light();															//关闭背光
			
			CST816_Sleep();																//进入睡眠模式
			
			vTaskSuspendAll();															//进入临界状态，关闭任务调度
			
			WDOG_Disnable();															//关闭看门狗
			CLEAR_BIT(SysTick->CTRL,SysTick_CTRL_TICKINT_Msk);							//关闭systick定时器中断请求
			HAL_PWR_EnterSTOPMode(PWR_MAINREGULATOR_ON,PWR_STOPENTRY_WFI);				//进入停止模式，直到有中断唤醒
			
			SET_BIT(SysTick->CTRL,SysTick_CTRL_TICKINT_Msk);							//恢复sysytick
			HAL_SYSTICK_Config(SystemCoreClock / (1000U / uwTickFreq));					//重新配置时钟
			SystemClock_Config();														//开启时钟
			WDOG_Feed();																//喂狗，防止超时喂狗导致重启
			
			xTaskResumeAll();															//退出临界状态，恢复任务调度

			if(HWInterface.IMU.wrist_is_enable)											//是否开启抬手亮表功能
			{
				uint8_t hor;	
				hor = MPU_isHorizontal();
				if(hor && HWInterface.IMU.wrist_state == WRIST_DOWN)					//本次抬手，上次未抬起
				{
					HWInterface.IMU.wrist_state = WRIST_UP;								//置抬手标志位
					Wrist_Flag=1;														//标志位，标志是从未抬起到抬起的过程，为了后续更好办
				}
				else if(!hor && HWInterface.IMU.wrist_state == WRIST_UP)				//本次未抬手，上次抬手
				{
					HWInterface.IMU.wrist_state = WRIST_DOWN;							//清除标志位
					IdleTimerCount = 0;													//清除计数值
					goto Sleep;															//表明此次是从抬手到放下的动作，不需要唤醒，返回Sleep重新开启停止模式
				}
			}
			if(!KEY1 || Wrist_Flag || HardInt_Charg_flag)								//按键、抬手、充电，三种唤醒方式
			{
				Wrist_Flag = 0;															//清除标志位，代码继续往后运行
			}
			else																		//属于误唤醒，重新返回Sleep重新进入停滞状态
			{
				IdleTimerCount = 0;
				goto Sleep;
			}
			
			HAL_UART_MspInit(&huart1);													//唤醒之后重新初始化串口
			
			LCD_Init();																	//重新初始化LCD
			LCD_Set_Light(ui_LightSliderValue);
			
			CST816_Wakeup();															//唤醒触摸屏
			if(ChargeCheck())															//检测到正在充电，则置充电标志位
			{HardInt_Charg_flag = 1;}
			osMessageQueuePut(HomeUpdata_MessageQueue,&HomeUpdataStr,0,1);				//给主页面消息队列发送消息，刷新主页
		}
		osDelay(100);
	}
}

void IdleTimerCallback(void *argument)													//软件定时器 100ms调用一次
{
	IdleTimerCount++;																	//空闲状态计数
	if(IdleTimerCount==10 * ui_LTimeValue)												//100*100=10000ms，10s。当空闲时间等于10s时，向空闲消息队列发送消息
	{
		uint8_t Idlestr=0;
		osMessageQueuePut(Idle_MessageQueue,&Idlestr,0,1);
	}
	if(IdleTimerCount==10 * ui_TTimeValue)												//当空闲时间等于15s时，清空计数值，进入停止模式
	{
		uint8_t Stopstr=0;
		IdleTimerCount=0;
		osMessageQueuePut(Stop_MessageQueue,&Stopstr,0,1);
	}
}
