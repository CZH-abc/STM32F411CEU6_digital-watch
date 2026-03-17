#include "ui_GameMemPage.h"
#include "HWDataAccess.h"

#define MATRIX_SIZE 4

typedef struct 
{
    //矩阵数组，一个冗余位
    uint8_t matrix[MATRIX_SIZE * MATRIX_SIZE + 1];

    //矩阵映射表
    char * btnm_map[MATRIX_SIZE * MATRIX_SIZE + MATRIX_SIZE];
    
    //透明度映射表：控制每个按钮文字的显示/隐藏
    uint8_t label_opa_map[MATRIX_SIZE * MATRIX_SIZE];

    //上次点击的id
    uint8_t previous_id;

    //本次点击的id
    uint8_t present_id;

}memory_game_t;

//数字显示映射表：（0-8）
static char * num_list[] = {"0","1","2","3","4","5","6","7","8"};

void Game_Mem_Init(void);
void list_rand_number(uint8_t arry[], uint8_t max_count, uint8_t count);
void updata_btnm(char * btnm_map[], uint8_t matrix[MATRIX_SIZE * MATRIX_SIZE + 1]);
uint8_t Game_Mem_Finish(void);

///////////////////// Page Manager //////////////////
Page_t Page_GameMem = {ui_GameMemPage_screen_init, ui_GameMemPage_screen_deinit, &ui_GameMem_Page};

///////////////////// VARIABLES ////////////////////
memory_game_t Game_Mem;

lv_obj_t * ui_GameMem_Page;
lv_obj_t * ui_GameMem_BtnM;
lv_obj_t * ui_new_game_btn;

///////////////////// FUNCTIONS ////////////////////
void ui_event_GameMemBtnM_handler(lv_event_t * e)
{
    //判断事件类型和发生的位置
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target =lv_event_get_target(e);

    //按钮为选中状态
    if(event_code ==LV_EVENT_VALUE_CHANGED)
    {
        //获取当前选中按钮的id
        uint16_t id = lv_btnmatrix_get_selected_btn(target);
        Game_Mem.present_id = (uint8_t)id;
        
        //两次id不相同（同一id两次点击无意义）
        if(Game_Mem.present_id != Game_Mem.previous_id)
        {
            //两次点击的数字相同
            if(Game_Mem.matrix[Game_Mem.present_id] == Game_Mem.matrix[Game_Mem.previous_id])
            {
                //将两次所点击的按钮隐藏
                lv_btnmatrix_set_btn_ctrl(ui_GameMem_BtnM,Game_Mem.present_id,LV_BTNMATRIX_CTRL_HIDDEN);
                lv_btnmatrix_set_btn_ctrl(ui_GameMem_BtnM,Game_Mem.previous_id,LV_BTNMATRIX_CTRL_HIDDEN);
            
                //同时将这两个位置的值清零
                Game_Mem.matrix[Game_Mem.present_id] = 0;
                Game_Mem.matrix[Game_Mem.previous_id] = 0;

                //判断游戏是否结束
                if(Game_Mem_Finish())
                {
                    //显示“重玩”按钮
                    lv_obj_clear_flag(ui_new_game_btn,LV_OBJ_FLAG_HIDDEN);
                }
                
                //更新id
                Game_Mem.previous_id =Game_Mem.present_id;
            }
            else
            {
                //将上次点击的数字隐藏，只显示当前数字
                if(Game_Mem.previous_id >=0 && Game_Mem.previous_id < 17)
                {
                    Game_Mem.label_opa_map[Game_Mem.previous_id] = LV_OPA_0;
                }
                Game_Mem.label_opa_map[Game_Mem.present_id] = LV_OPA_100;

                //更新id
                Game_Mem.previous_id = Game_Mem.present_id;
            }
        }
    }

    //按钮绘制前
    if(event_code == LV_EVENT_DRAW_PART_BEGIN)
    {
        //获取绘制描述符
        lv_obj_draw_part_dsc_t *dsc =lv_event_get_param(e);

        //按钮id有效，且包含文字
        if((dsc->id >=0) && (dsc->label_dsc))
        {
            //设置按钮背景颜色和字体颜色
            dsc->rect_dsc->bg_color = lv_color_hex(0xB07010);
            dsc->label_dsc->color = lv_color_white();

            //按按钮id从映射表中取透明度，设置给文字
            dsc->label_dsc->opa = Game_Mem.label_opa_map[dsc->id];
        }
    }
}

void ui_event_NewGameBtn_handler(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    //单击事件
    if(event_code == LV_EVENT_CLICKED)
    {
        //初始化游戏
        Game_Mem_Init();

        //把Game_Mem_Init()生成的新映射表（对应新的随机数字）赋值给按钮矩阵
        lv_btnmatrix_set_map(ui_GameMem_BtnM,Game_Mem.btnm_map);

        //显示按钮矩阵中所有被隐藏的按钮（清除「隐藏」控制位）
        lv_btnmatrix_clear_btn_ctrl_all(ui_GameMem_BtnM,LV_BTNMATRIX_CTRL_HIDDEN);

        //隐藏「新游戏」按钮本身（游戏开始后无需再显示）
        lv_obj_add_flag(ui_new_game_btn,LV_OBJ_FLAG_HIDDEN);
    }
}



///////////////////// SCREEN init ////////////////////
void ui_GameMemPage_screen_init(void)
{
    Game_Mem_Init();

    ui_GameMem_Page = lv_obj_create(NULL);

    //创建4*4按钮矩阵
    ui_GameMem_BtnM = lv_btnmatrix_create(ui_GameMem_Page);
    lv_btnmatrix_set_map(ui_GameMem_BtnM, Game_Mem.btnm_map);
    lv_obj_set_style_text_font(ui_GameMem_BtnM, &ui_font_Cuyuan24, 0);
    lv_btnmatrix_set_one_checked(ui_GameMem_BtnM,true);
    lv_obj_set_style_border_width(ui_GameMem_BtnM,0,0);
    lv_obj_set_style_bg_opa(ui_GameMem_BtnM,0,0);
    lv_obj_set_size(ui_GameMem_BtnM,240,240);
    lv_obj_set_align(ui_GameMem_BtnM,LV_ALIGN_CENTER);
    
    //创建重玩按钮
    ui_new_game_btn = lv_btn_create(ui_GameMem_Page);
    lv_obj_align(ui_new_game_btn, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_size(ui_new_game_btn,90,45);
    lv_obj_t * new_game_btn_label = lv_label_create(ui_new_game_btn);
    lv_label_set_text(new_game_btn_label,"重 玩");
    lv_obj_align(new_game_btn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_font(new_game_btn_label, &ui_font_Cuyuan24, 0);
    lv_obj_add_flag(ui_new_game_btn,LV_OBJ_FLAG_HIDDEN);

    //事件回调
    lv_obj_add_event_cb(ui_GameMem_BtnM,ui_event_GameMemBtnM_handler,LV_EVENT_ALL,NULL);
    lv_obj_add_event_cb(ui_new_game_btn,ui_event_NewGameBtn_handler,LV_EVENT_ALL,NULL);
}

///////////////////// SCREEN deinit ////////////////////
void ui_GameMemPage_screen_deinit(void)
{}

void Game_Mem_Init(void)
{
    //矩阵下标
    uint8_t x;

    //遍历矩阵将内容全部置零
    for(x = 0 ; x < MATRIX_SIZE * MATRIX_SIZE + 1; x++)
        Game_Mem.matrix[x] = 0;
    
    //遍历透明度映射表，调整其透明度
    for(x = 0 ; x < MATRIX_SIZE * MATRIX_SIZE ; x++)
        Game_Mem.label_opa_map[x] = LV_OPA_0;

    //初始化id
    Game_Mem.present_id = -1;
    Game_Mem.previous_id = -1;

    //生成随机数字
    list_rand_number(Game_Mem.matrix,MATRIX_SIZE * MATRIX_SIZE,MATRIX_SIZE * MATRIX_SIZE / 2);

    //更新到按钮映射表
    updata_btnm(Game_Mem.btnm_map,Game_Mem.matrix);
}

//在长度为max_count的数组中，生成打乱的1~count的随机数
void list_rand_number(uint8_t arry[],uint8_t max_count,uint8_t count)
{
    
    int rand_seed;
    
    //随机下标
    int rand_index;
    
    //临时变量
    int temp;

    //用rtc秒来当作随机数种子
    HW_DateTimeTypeDef nowtime;
    HWInterface.RealTimeClock.GetTimeDate(&nowtime);
    rand_seed = nowtime.Seconds;
    srand(rand_seed);

    //按顺序在数组中依次填入 1~count
    for(int i = 0 ;i < max_count ; i++)
    {
        arry[i] = (i % count) + 1;
    }

    //选择一个数组元素，使其与后面的随机一个元素进行交换，交换后选择下一个元素（Fisher-Yates 洗牌算法）
    for(int i = 0 ; i < max_count ; i++)
    {   
        rand_index = i + rand() % ( max_count - i );
        temp = arry[i];
        arry[i] = arry[rand_index];
        arry[rand_index] = temp;
    }
}

//更新矩阵的内容到映射表
void updata_btnm(char *btnm_map[],uint8_t matrix[MATRIX_SIZE * MATRIX_SIZE + 1])
{
    //矩阵下标和映射表下标,注意将btnm_index初始化
    uint8_t matrix_index,btnm_index=0;

    //遍历矩阵
    for(matrix_index = 0 ;matrix_index < MATRIX_SIZE * MATRIX_SIZE ; matrix_index++)
    {
        //给映射表每行末尾加上换行
        if((btnm_index + 1) % (MATRIX_SIZE + 1) == 0)
        {
            btnm_map[btnm_index] = "\n";
            btnm_index ++; 
        }

        //将矩阵内容转化成字符串形式再更新到映射表
        btnm_map[btnm_index] = num_list[ matrix[matrix_index] ];

        //下标++
        btnm_index ++;
    }

    //给映射表最后加上空字符
    btnm_map[MATRIX_SIZE * MATRIX_SIZE + MATRIX_SIZE - 1] = "";
}

//游戏结束
uint8_t Game_Mem_Finish(void)
{
    //遍历矩阵中的所有元素，找到值不为0的元素则代表游戏没结束，返回0;
    for(uint16_t x = 0 ; x< MATRIX_SIZE * MATRIX_SIZE ; x++)
    {
        if(Game_Mem.matrix[x] != 0)
            return 0;
    }
    return 1;
}