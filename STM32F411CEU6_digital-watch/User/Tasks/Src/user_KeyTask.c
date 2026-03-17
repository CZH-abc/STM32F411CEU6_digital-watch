#include "user_KeyTask.h"
#include "key.h"
#include "user_Tasksinit.h"
#include "ui_HomePage.h"
#include "PageManager.h"

void KeyTask(void *argument)
{
	uint8_t keystr=0;
	uint8_t IdleBreakstr=0;
	uint8_t Stopstr=0;
	while(1)
	{
		switch(KeyScan())																
		{
			//按键1按下，往按键队列发1，往打断空闲队列发消息
			case 1:																				
				keystr=1;
				osMessageQueuePut(Key_MessageQueue,&keystr,0,1);
				osMessageQueuePut(IdleBreak_MessageQueue,&IdleBreakstr,0,1);
				break;
			case 2:
				//按键2按下，若是主页面，进入睡眠模式，若不是主页面，往按键队列发2，往打断空闲队列发消息
				if(Page_Get_NowPage()->page_obj == &ui_HomePage)
				{
					osMessageQueuePut(Stop_MessageQueue,&Stopstr,0,1);
					break;
				}
				else
				{
					keystr=2;
					osMessageQueuePut(Key_MessageQueue,&keystr,0,1);
					osMessageQueuePut(IdleBreak_MessageQueue,&IdleBreakstr,0,1);
					break;					
				}																				

		}
		osDelay(1);
	}
}