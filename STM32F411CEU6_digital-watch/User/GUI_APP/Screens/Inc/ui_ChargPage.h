#ifndef __UI_CHARGPAGE_H
#define __UI_CHARGPAGE_H

#include "ui.h"

extern lv_obj_t * ui_ChargPage;
extern lv_obj_t * ui_CharPageBatArc;
extern lv_obj_t * ui_ChargPageBatIcon;
extern lv_obj_t * ui_ChargPageBatNum;
extern lv_obj_t * ui_ChargPagebHourLabel;
extern lv_obj_t * ui_ChargPagebMinLabel;
extern lv_obj_t * ui_ChargPageTimePoint;

extern Page_t Page_Charg;

void ui_ChargPage_screen_init(void);
void ui_ChargPage_screen_deinit(void);

#endif