#ifndef __UI_SPO2PAGE_H
#define __UI_SPO2PAGE_H

#include "ui.h"

extern lv_obj_t * ui_SPO2Page;
extern lv_obj_t * ui_SPO2NumLabel;
extern lv_obj_t * ui_SPO2UnitLabel;
extern lv_obj_t * ui_SPO2NoticeLabel;
extern lv_obj_t * ui_SPO2Icon;

extern Page_t Page_SPO2;

void ui_SPO2Page_screen_init(void);
void ui_SPO2Page_screen_deinit(void);

#endif
