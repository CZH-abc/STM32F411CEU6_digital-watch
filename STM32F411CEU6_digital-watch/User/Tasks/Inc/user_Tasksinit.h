#ifndef __user_Tasksinit_H
#define __user_Tasksinit_H

#include "FreeRTOS.h"
#include "cmsis_os.h"

void User_Tasks_Init(void);
void TaskTickHook(void);

extern osMessageQueueId_t Key_MessageQueue;
extern osMessageQueueId_t Idle_MessageQueue;
extern osMessageQueueId_t Stop_MessageQueue;
extern osMessageQueueId_t IdleBreak_MessageQueue;
extern osMessageQueueId_t HomeUpdata_MessageQueue;
extern osMessageQueueId_t DataSave_MessageQueue;
#endif
