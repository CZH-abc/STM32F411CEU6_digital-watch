#include "ui_CalendarPage.h"
#include "ui.h"
#include "HWDataAccess.h"

///////////////////// Page Manager //////////////////
Page_t Page_Calendar = {ui_CalendarPage_init,ui_CalendarPage_deinit,&ui_CalendarPage};

///////////////////// VARIABLES ////////////////////
lv_obj_t * ui_CalendarPage;
lv_obj_t * ui_CalendarPageCalendar;

///////////////////// FUNCTIONS ////////////////////


///////////////////// SCREEN init ////////////////////
void ui_CalendarPage_init(void)
{
    //先从rtc中获取当前日期
    HW_DateTimeTypeDef DateTime;
    HWInterface.RealTimeClock.GetTimeDate(&DateTime);

    ui_CalendarPage = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_CalendarPage,LV_OBJ_FLAG_SCROLLABLE);

    ui_CalendarPageCalendar = lv_calendar_create(ui_CalendarPage);

    //设置当前日期
    lv_calendar_set_today_date(ui_CalendarPageCalendar,2000+DateTime.Year,DateTime.Month,DateTime.Date);

    //设置当前显示的月份
    lv_calendar_set_showed_date(ui_CalendarPageCalendar,2000+DateTime.Year,DateTime.Month);

    //顶部箭头
    lv_obj_t * ui_CalendarPageCalendar_header = lv_calendar_header_arrow_create(ui_CalendarPageCalendar);
    
    //宽高
    lv_obj_set_width(ui_CalendarPageCalendar,240);
    lv_obj_set_height(ui_CalendarPageCalendar,280);

    //设置对齐方式
    lv_obj_set_align(ui_CalendarPageCalendar,LV_ALIGN_CENTER);

    //设置样式，无圆角，无边框
    lv_obj_set_style_radius(ui_CalendarPageCalendar,0,LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_CalendarPageCalendar,0,LV_PART_MAIN | LV_STATE_DEFAULT);
}

void ui_CalendarPage_deinit(void)
{

}