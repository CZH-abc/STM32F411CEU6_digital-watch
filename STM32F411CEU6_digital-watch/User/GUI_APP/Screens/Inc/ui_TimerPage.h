#ifndef __UI_TIMERPAGE_H
#define __UI_TIMERPAGE_H

#include "../../ui.h"

extern lv_obj_t * ui_TimerPage;

extern uint8_t ui_TimerPageFlag;
extern uint8_t ui_TimerPage_min;
extern uint8_t ui_TimerPage_sec;
extern uint8_t ui_TimerPage_10ms;
extern uint8_t ui_TimerPage_ms;

extern Page_t Page_Timer;

void ui_TimerPage_screen_init(void);
void ui_TimerPage_screen_deinit(void);


#endif