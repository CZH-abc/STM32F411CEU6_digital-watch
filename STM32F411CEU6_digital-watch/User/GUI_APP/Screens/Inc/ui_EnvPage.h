#ifndef __UI_ENVPAGE_H
#define __UI_ENVPAGE_H

#include "ui.h"

extern lv_obj_t * ui_EnvPage;
extern lv_obj_t * ui_EnvTempBar;
extern lv_obj_t * ui_EnvHumiBar;
extern lv_obj_t * ui_EnvTempNumLabel;
extern lv_obj_t * ui_EnvHumiNumLabel;
extern lv_obj_t * ui_EnvTempUnitLabel;
extern lv_obj_t * ui_EnvHumiUnitLabel;
extern lv_obj_t * ui_EnvHumiIcon;
extern lv_obj_t * ui_EnvTempIcon;

extern Page_t Page_Env;

void ui_EnvPage_screen_init(void);
void ui_EnvPage_screen_deinit(void);


#endif