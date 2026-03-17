#include "ui_TimerPage.h"
#include "ui.h"
#include "ui_helpers.h"

///////////////////// Page Manager //////////////////
Page_t Page_Timer = {ui_TimerPage_screen_init, ui_TimerPage_screen_deinit, &ui_TimerPage};

///////////////////// VARIABLES ////////////////////
lv_obj_t * ui_TimerPage;
lv_obj_t * ui_TimerMeter;
lv_obj_t * ui_TimerStartBtn;
lv_obj_t * ui_TimerReBtn;
lv_obj_t * ui_TimerStartLabel;
lv_obj_t * ui_TimerReLabel;
lv_obj_t * ui_TimerMinLabel;
lv_obj_t * ui_TimerSecColonLabel;
lv_obj_t * ui_TimerSecLabel;
lv_obj_t * ui_TimerMilSecColonLabel;
lv_obj_t * ui_TimerMilSecLabel;

lv_timer_t * ui_TimerPageTimer;

uint8_t ui_TimerPageFlag=0;
uint8_t ui_TimerPage_min=0;
uint8_t ui_TimerPage_sec=0;
uint8_t ui_TimerPage_10ms=0;
uint8_t ui_TimerPage_ms=0;

///////////////////// Data Init ////////////////////

//变量初始化
static void ui_TimerPage_Data_init(void)
{
    ui_TimerPageFlag=0;
    ui_TimerPage_min=0;
    ui_TimerPage_sec=0;
	ui_TimerPage_10ms=0;
    ui_TimerPage_ms=0;
}

/////////////////////// Timer //////////////////////

//刷新屏幕上的值
static void LabelRefresh_timer(lv_timer_t *timer)
{
    uint8_t strbuf[2];

    sprintf(strbuf,"%02d",ui_TimerPage_min);
    lv_label_set_text(ui_TimerMinLabel,strbuf);
    sprintf(strbuf,"%02d",ui_TimerPage_sec);
    lv_label_set_text(ui_TimerSecLabel, strbuf);
    sprintf(strbuf,"%02d",ui_TimerPage_10ms);
    lv_label_set_text(ui_TimerMilSecLabel, strbuf);
}


///////////////////// FUNCTIONS ////////////////////

//开始按钮回调
void ui_event_TimerStartBtn(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    //开始按钮被勾选，按钮当前为选中状态
    if(event_code == LV_EVENT_VALUE_CHANGED && lv_obj_has_state(target,LV_STATE_CHECKED))
    {
        //计时标志位置1
        ui_TimerPageFlag = 1;
        
        //将开始按钮中的图标改成停止图标
        lv_label_set_text(ui_TimerStartLabel,LV_SYMBOL_PAUSE);

        //启动软件定时器
        lv_timer_resume(ui_TimerPageTimer);
    }
    if(event_code == LV_EVENT_VALUE_CHANGED && !lv_obj_has_state(target,LV_STATE_CHECKED))
    {
        //计时标志位清零
        ui_TimerPageFlag = 0;

        //将停止按钮中的图标改为启动按钮
        lv_label_set_text(ui_TimerStartLabel,LV_SYMBOL_PLAY);
        
        //暂停软件定时器
        lv_timer_pause(ui_TimerPageTimer);
    }
}

//重置按钮回调
void ui_event_TimerReBtn(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    //点击按钮，且开始按钮状态为非选中
    if(event_code == LV_EVENT_CLICKED && !lv_obj_has_state(ui_TimerStartBtn,LV_STATE_CHECKED))
    {
        //暂停软件定时器，将变量清零
        lv_timer_pause(ui_TimerPageTimer);
        lv_label_set_text(ui_TimerMinLabel,"00");
        lv_label_set_text(ui_TimerSecLabel,"00");
        lv_label_set_text(ui_TimerMilSecLabel,"00");

        ui_TimerPage_min = 0;
        ui_TimerPage_sec = 0;
        ui_TimerPage_10ms = 0;
        ui_TimerPage_ms = 0;
    }
}

///////////////////// SCREEN init ////////////////////

void ui_TimerPage_screen_init(void)
{
    //变量初始化
    ui_TimerPage_Data_init();

    //创建计时页面
    ui_TimerPage = lv_obj_create(NULL);

    //仪表盘创建
    ui_TimerMeter = lv_meter_create(ui_TimerPage);
    lv_obj_set_size(ui_TimerMeter,240,240);
    lv_obj_center(ui_TimerMeter);

    //移除默认样式
    lv_obj_remove_style(ui_TimerMeter,NULL,LV_PART_INDICATOR);

    //刻度轴
    lv_meter_scale_t * scale_min = lv_meter_add_scale(ui_TimerMeter);

    //刻度轴属性
    lv_meter_set_scale_ticks(ui_TimerMeter,scale_min,61,1,10,lv_palette_main(LV_PALETTE_BLUE));
    lv_meter_set_scale_range(ui_TimerMeter,scale_min,0,60,360,270);

    //开始按钮
    ui_TimerStartBtn = lv_btn_create(ui_TimerMeter);
    lv_obj_set_width(ui_TimerStartBtn, 60);
    lv_obj_set_height(ui_TimerStartBtn, 60);
    lv_obj_set_style_radius(ui_TimerStartBtn, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_TimerStartBtn, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_align(ui_TimerStartBtn, LV_ALIGN_CENTER);
    lv_obj_set_pos(ui_TimerStartBtn,40,50);
    lv_obj_add_flag(ui_TimerStartBtn, LV_OBJ_FLAG_CHECKABLE | LV_OBJ_FLAG_SCROLL_ON_FOCUS);     /// Flags
    lv_obj_clear_flag(ui_TimerStartBtn, LV_OBJ_FLAG_SCROLLABLE);      /// Flags

    //重置按钮
    ui_TimerReBtn = lv_btn_create(ui_TimerMeter);
    lv_obj_set_width(ui_TimerReBtn, 60);
    lv_obj_set_height(ui_TimerReBtn, 60);
    lv_obj_set_style_radius(ui_TimerReBtn, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_TimerReBtn, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_align(ui_TimerReBtn, LV_ALIGN_CENTER);
    lv_obj_set_pos(ui_TimerReBtn,-40,50);

    //开始按钮的图标
    ui_TimerStartLabel = lv_label_create(ui_TimerStartBtn);
    lv_label_set_text(ui_TimerStartLabel, LV_SYMBOL_PLAY);//LV_SYMBOL_PAUSE
    lv_obj_center(ui_TimerStartLabel);
    lv_obj_set_style_text_font(ui_TimerStartLabel, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);

    //重置按钮图标
    ui_TimerReLabel = lv_label_create(ui_TimerReBtn);
    lv_label_set_text(ui_TimerReLabel, LV_SYMBOL_REFRESH);
    lv_obj_center(ui_TimerReLabel);
    lv_obj_set_style_text_font(ui_TimerReLabel, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);

    //分
    ui_TimerMinLabel = lv_label_create(ui_TimerMeter);
    lv_obj_set_align(ui_TimerMinLabel, LV_ALIGN_CENTER);
    lv_obj_set_pos(ui_TimerMinLabel,-60,-20);
    lv_label_set_text(ui_TimerMinLabel, "00");
    lv_obj_set_style_text_font(ui_TimerMinLabel, &ui_font_Cuyuan38, LV_PART_MAIN | LV_STATE_DEFAULT);

    //:
    ui_TimerSecColonLabel = lv_label_create(ui_TimerMeter);
    lv_obj_set_align(ui_TimerSecColonLabel, LV_ALIGN_CENTER);
    lv_obj_set_pos(ui_TimerSecColonLabel,-30,-20);
    lv_label_set_text(ui_TimerSecColonLabel, ":");
    lv_obj_set_style_text_font(ui_TimerSecColonLabel, &ui_font_Cuyuan38, LV_PART_MAIN | LV_STATE_DEFAULT);

    //秒
    ui_TimerSecLabel = lv_label_create(ui_TimerMeter);
    lv_obj_set_align(ui_TimerSecLabel, LV_ALIGN_CENTER);
    lv_obj_set_pos(ui_TimerSecLabel,0,-20);
    lv_label_set_text(ui_TimerSecLabel, "00");
    lv_obj_set_style_text_font(ui_TimerSecLabel, &ui_font_Cuyuan38, LV_PART_MAIN | LV_STATE_DEFAULT);

    //"."
    ui_TimerMilSecColonLabel = lv_label_create(ui_TimerMeter);
    lv_obj_set_align(ui_TimerMilSecColonLabel, LV_ALIGN_CENTER);
    lv_obj_set_pos(ui_TimerMilSecColonLabel,30,-20);
    lv_label_set_text(ui_TimerMilSecColonLabel, ".");
    lv_obj_set_style_text_font(ui_TimerMilSecColonLabel, &ui_font_Cuyuan38, LV_PART_MAIN | LV_STATE_DEFAULT);

    //10ms
    ui_TimerMilSecLabel = lv_label_create(ui_TimerMeter);
    lv_obj_set_align(ui_TimerMilSecLabel, LV_ALIGN_CENTER);
    lv_obj_set_pos(ui_TimerMilSecLabel,60,-20);
    lv_label_set_text(ui_TimerMilSecLabel, "00");
    lv_obj_set_style_text_font(ui_TimerMilSecLabel, &ui_font_Cuyuan38, LV_PART_MAIN | LV_STATE_DEFAULT);

    //事件回调
    lv_obj_add_event_cb(ui_TimerStartBtn, ui_event_TimerStartBtn, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_TimerReBtn, ui_event_TimerReBtn, LV_EVENT_ALL, NULL);

    //定时器回调
    ui_TimerPageTimer = lv_timer_create(LabelRefresh_timer,10,NULL);
    
    //暂停软件定时器
    lv_timer_pause(ui_TimerPageTimer);
}

//反初始化
void ui_TimerPage_screen_deinit(void)
{
    lv_timer_del(ui_TimerPageTimer);
}