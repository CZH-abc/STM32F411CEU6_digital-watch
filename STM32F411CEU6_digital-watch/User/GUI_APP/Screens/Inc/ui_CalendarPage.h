#ifndef __CalendarPage_H
#define __CalendarPage_H

#include "ui.h"

extern lv_obj_t * ui_CalendarPage;
extern lv_obj_t * ui_CalendarPageCalendar;

extern Page_t Page_Calendar;

void ui_CalendarPage_init(void);
void ui_CalendarPage_deinit(void);

#endif
