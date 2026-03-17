#ifndef __user_RunModeTask_H
#define __user_RunModeTask_H

#include "main.h"

void IdleEnterTask(void *argument);
void StopEnterTask(void *argument);
void IdleTimerCallback(void *argument);

extern uint16_t IdleTimerCount;

#endif
