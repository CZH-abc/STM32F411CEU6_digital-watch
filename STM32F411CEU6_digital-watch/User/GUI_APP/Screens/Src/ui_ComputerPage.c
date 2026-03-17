#include "ui_ComputerPage.h"
#include "ui.h"
#include "ui_helpers.h"
#include "StrCalculate.h"

///////////////////// Page Manager //////////////////
Page_t Page_Computer = {ui_ComputerPage_screen_init, ui_ComputerPage_screen_deinit, &ui_Computerpage};

///////////////////// VARIABLES ////////////////////

//文本框最大显示长度
#define TEXT_FULL 10 

//缓冲栈，数字栈，符号栈
StrStack_t CalStr;
NumStack_t NumStack;
SymStack_t SymStack;

lv_obj_t * ui_Computerpage;
lv_obj_t * ui_CompageBtnM;
lv_obj_t * ui_CompageTextarea;
lv_obj_t * ui_CompageBackBtn;

//按钮矩阵映射表
static const char * ui_ComPageBtnmap[] ={"1", "2", "3", "\xEF\xBC\x8B", "\n",
                                         "4", "5", "6", "\xEF\xBC\x8D", "\n",
                                         "7", "8", "9", "\xC3\x97", "\n",
                                         ".", "0", "\xEF\xBC\x9D", "\xC3\xB7", ""};

///////////////////// FUNCTIONS ////////////////////
void ui_CompageBtnM_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);

    //绘制事件开始
    if(code == LV_EVENT_DRAW_PART_BEGIN)
    {
        //获取绘制描述符
        lv_obj_draw_part_dsc_t *dsc = lv_event_get_param(e);
        
        //若其中id为3，7，11，14，15
        if(dsc->id == 3 || dsc->id == 7 || dsc->id == 11 || dsc->id == 14 || dsc->id == 15)
        {
            //将其设为圆角
            dsc->rect_dsc->radius = LV_RADIUS_CIRCLE;

            //若当前选中的按钮和绘制按钮相同，按钮颜色改为深蓝，若没有选中，则蓝色
            if(lv_btnmatrix_get_selected_btn(obj) == dsc->id)
            {
                dsc->rect_dsc->bg_color = lv_palette_darken(LV_PALETTE_BLUE,3);
            }
            else
            {
                dsc->rect_dsc->bg_color = lv_palette_main(LV_PALETTE_BLUE);
            }
        }
    }
    //绘制事件结束
    if(code == LV_EVENT_DRAW_MAIN_END)
    {
        lv_obj_draw_part_dsc_t *dsc = lv_event_get_param(e);
    }
    //若点击按钮矩阵中的一个按钮
    if(code ==LV_EVENT_VALUE_CHANGED)
    {
        //获取被点击的按钮id，并获取按钮上的文本内容
        uint8_t btn_id =lv_btnmatrix_get_selected_btn(obj);
        const char *txt =lv_btnmatrix_get_btn_text(obj,btn_id);

        //若获取到的文本内容非空
        if(txt != NULL)
        {
            //显示区域已创建
            if(ui_CompageTextarea != NULL)
            {
                //光标未超出显示范围
                if(lv_textarea_get_cursor_pos(ui_CompageTextarea)<=TEXT_FULL)
                {
                    //将按钮上的内容显示到文本区域
                    lv_textarea_add_text(ui_CompageTextarea,txt);

                    //将字符入栈到缓存栈
                    switch(btn_id)
                    {

                        case 0:
                            strput(&CalStr,'1');
                            break;
                        case 1:
                            strput(&CalStr,'2');
                            break;
                        case 2:
                            strput(&CalStr,'3');
                            break;
                        case 3:
                            strput(&CalStr,'+');
                            break;
                        case 4:
                            strput(&CalStr,'4');
                            break;
                        case 5:
                            strput(&CalStr,'5');
                            break;
                        case 6:
                            strput(&CalStr,'6');
                            break;
                        case 7:
                            strput(&CalStr,'-');
                            break;
                        case 8:
                            strput(&CalStr,'7');
                            break;
                        case 9:
                            strput(&CalStr,'8');
                            break;
                        case 10:
                            strput(&CalStr,'9');
                            break;
                        case 11:
                            strput(&CalStr,'*');
                            break;
                        case 12:
                            strput(&CalStr,'.');
                            break;
                        case 13:
                            strput(&CalStr,'0');
                            break;
                        case 14:
                            // strput(&CalStr,'=');
                            lv_textarea_add_text(ui_CompageTextarea,"\n");
                            // strput(&CalStr,'\n');
                            break;
                        case 15:
                            strput(&CalStr,'/');
                            break;
                    }
                }
            }
        }
        //按下”=“
        if(lv_btnmatrix_get_selected_btn(obj) == 14)
        {
            //若返回值非零，文本区域显示”erro“
            if(StrCalculate(CalStr.strque,&NumStack,&SymStack))
            {
                lv_textarea_add_text(ui_CompageTextarea,"erro");
            }
            else
            {
                char strout[10];

                //若数字为整数，不保留小数
                if(isIntNumber(NumStack.data[NumStack.Top_Point-1]))
                {
                    sprintf(strout,"%.0f",NumStack.data[NumStack.Top_Point-1]);
                }

                //若数字为小数，保留四位小数
                else
                {
                    sprintf(strout,"%.4f",NumStack.data[NumStack.Top_Point-1]);
                }

                //将其显示到文本区域
                lv_textarea_add_text(ui_CompageTextarea,strout);
            }
            
            //清空缓存栈，为下次做准备，同时将按钮矩阵的可点击标志位清除
            strclear(&CalStr);
            lv_obj_clear_flag(ui_CompageBtnM,LV_OBJ_FLAG_CLICKABLE);
        }
    }
}

void ui_CompageBackBtn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj =lv_event_get_target(e);

    //点击回退按钮
    if(code == LV_EVENT_CLICKED)
    {
        //文本区域已创建
        if(ui_CompageTextarea != NULL)
        {
            //缓存栈非空，还没有点击”=“，删除文本区域最后一个字符，同时缓存栈出栈一个字符
            if(!strstack_isEmpty(&CalStr))
            {
                lv_textarea_del_char(ui_CompageTextarea);
                strdel(&CalStr);
            }
            //缓存栈空，已点击”="
            else
            {
                //循环2*TEXT_FULL次，确保完全删除文本区域内容
                for(int i=0;i<(2*TEXT_FULL);i++)
                {
                    lv_textarea_del_char(ui_CompageTextarea);
                }
                //增加可点击标志位
                lv_obj_add_flag(ui_CompageBtnM,LV_OBJ_FLAG_CLICKABLE);
            }
        }
    }
    //长按回退事件
    if(code == LV_EVENT_LONG_PRESSED)
    {
        //若文本区域已创建
        if(ui_CompageTextarea != NULL)
        {   
            //缓存栈非空
            if(!strstack_isEmpty(&CalStr))
            {
                //清空缓存栈
                strclear(&CalStr);

                //将文本区域内容全部删除
                for(int i=0;i<(TEXT_FULL*2);i++)
                {
                    lv_textarea_del_char(ui_CompageTextarea);
                }                
            }
        }
    }
}

///////////////////// SCREEN init ////////////////////
void ui_ComputerPage_screen_init(void)
{
    //将栈都清空
    strclear(&CalStr);
    NumStackClear(&NumStack);
    SymStackClear(&SymStack);
    
    //计算器页面对象，清除可滚动标志位
    ui_Computerpage = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Computerpage,LV_OBJ_FLAG_SCROLLABLE);

    //创建按钮矩阵
    ui_CompageBtnM = lv_btnmatrix_create(ui_Computerpage);

    //为按钮矩阵绑定映射表
    lv_btnmatrix_set_map(ui_CompageBtnM,ui_ComPageBtnmap);

    //字体
    lv_obj_set_style_text_font(ui_CompageBtnM, &ui_font_Cuyuan24, 0);
    
    //设置成单选模式（同一时间只能点一个按钮）
    lv_btnmatrix_set_one_checked(ui_CompageBtnM,true);

    //遍历每个按钮，将所有按钮都设置成禁用长按触发事件
    for(int i=0;i<16;i++)
    {
        lv_btnmatrix_set_btn_ctrl(ui_CompageBtnM,i,LV_BTNMATRIX_CTRL_NO_REPEAT);
    }

    //设置背景边框宽度设置成0，透明度也为0
    lv_obj_set_style_border_width(ui_CompageBtnM,0,0);
    lv_obj_set_style_bg_opa(ui_CompageBtnM,0,0);
    
    //按钮矩阵大小和对齐方式
    lv_obj_set_size(ui_CompageBtnM,240,220);
    lv_obj_set_align(ui_CompageBtnM,LV_ALIGN_BOTTOM_MID);

    //文本显示区域创建
    ui_CompageTextarea = lv_textarea_create(ui_Computerpage);

    //允许显示多行，并将能显示的最大长度设置成TEXT_FULL * 2
    lv_textarea_set_one_line(ui_CompageTextarea,false);
    lv_textarea_set_max_length(ui_CompageTextarea,TEXT_FULL * 2);

    //强制给文本框添加「聚焦状态」（光标会显示，即使无法点击）
    lv_obj_add_state(ui_CompageTextarea, LV_STATE_FOCUSED);

    //将文本框的圆角半径设为 0
    lv_obj_set_style_radius(ui_CompageTextarea,0,0);


    lv_obj_set_style_border_width(ui_CompageTextarea,0,0);
    lv_obj_set_style_bg_color(ui_CompageTextarea, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_CompageTextarea, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_size(ui_CompageTextarea, 200, 60);
    lv_obj_align(ui_CompageTextarea, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_clear_flag(ui_CompageTextarea,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_text_font(ui_CompageTextarea, &ui_font_Cuyuan24, 0);
    lv_textarea_set_align(ui_CompageTextarea, LV_TEXT_ALIGN_RIGHT);

    //回退按钮创建
    ui_CompageBackBtn = lv_btn_create(ui_Computerpage);
    lv_obj_align(ui_CompageBackBtn,LV_ALIGN_RIGHT_MID,-10,-110);
    lv_obj_set_width(ui_CompageBackBtn,40);
    lv_obj_set_height(ui_CompageBackBtn,30);
    lv_obj_set_style_bg_opa(ui_CompageBackBtn, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    //回退按钮其中的图标
    lv_obj_t *btnlabel =lv_label_create(ui_CompageBackBtn);
    lv_label_set_text(btnlabel, LV_SYMBOL_BACKSPACE);
    lv_obj_set_style_text_font(btnlabel, &lv_font_montserrat_24, 0);
    lv_obj_center(btnlabel);

    //事件回调
    lv_obj_add_event_cb(ui_CompageBtnM, ui_CompageBtnM_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_CompageBackBtn, ui_CompageBackBtn_event_cb, LV_EVENT_ALL, NULL);
}

void ui_ComputerPage_screen_deinit(void)
{

}