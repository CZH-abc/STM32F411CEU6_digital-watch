#ifndef __USER_SENSUPDATETASK_H
#define __USER_SENSUPDATETASK_H

#include "stdint.h"

void SensorDataUpdateTask(void *argument);
void HRDataTask(void *argument);
void MPUCheckTask(void *argument);

extern uint32_t user_HR_timecount;

#endif
