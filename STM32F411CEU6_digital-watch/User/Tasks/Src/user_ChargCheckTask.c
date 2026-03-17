#include "user_ChargCheckTask.h"
#include "stm32f4xx_it.h"
#include "user_RunModeTask.h"
#include "user_Tasksinit.h"
#include "ui_ChargPage.h"
#include "power.h"

void ChargPageEnterTask(void *argument)
{
	while(1)
	{
		if(HardInt_Charg_flag)										//判断充电标志位是否置1
		{
			IdleTimerCount = 0;										//将空闲计数值清零
			HardInt_Charg_flag = 0;									//清除标志位
			
			//当前在充电（插上插头）且当前页面不是充电页面
			if((ChargeCheck()) &&(Page_Get_NowPage()->page_obj != &ui_ChargPage))
			{
				Page_Load(&Page_Charg);
			}

			//当前不在充电（拔下插头）且当前页面是充电页面
			else if((!ChargeCheck()) && (Page_Get_NowPage()->page_obj == &ui_ChargPage))
			{
				Page_Back();
			}
		}
		osDelay(500);
	}
}
