#include "user_ScrRenewTask.h"
#include "user_TasksInit.h"
#include "PageManager.h"
#include "em70x8.h"
#include "LSM303.h"

void ScrRenewTask(void *argument)
{
	uint8_t keystr=0;
	while(1)
	{
		if(osMessageQueueGet(Key_MessageQueue,&keystr,0,1)==osOK)			//按键是否按下
		{
			if(keystr == 1)													//按键一按下
			{
				//回退上一页，关闭心率采集和三轴加速度+磁力计
				Page_Back();
				EM7028_hrs_DisEnable();
				LSM303DLH_Sleep();				
			}
			else if(keystr == 2)											//按键二按下
			{
				//回退主页面，关闭心率采集和三轴加速度+磁力计
				Page_Back_Bottom();
				EM7028_hrs_DisEnable();
				LSM303DLH_Sleep();
			}
		}
		osDelay(10);
	}
}