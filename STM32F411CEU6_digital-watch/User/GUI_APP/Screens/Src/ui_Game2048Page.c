#include "ui_Game2048Page.h"
#include "ui.h"
#include "ui_helpers.h"
#include "HWDataAccess.h"

#define STACK_DEPTH 5

#define MATRIX_SIZE 4

//用于处理数字的合并和移动
typedef struct 
{
    uint16_t Data[STACK_DEPTH];
    uint8_t Top_Point;
}Stack_T;

typedef struct 
{
    //分数
    uint16_t score;

    //按钮矩阵
    uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE];

    //映射表，使用char* (1.LVGL强制要求，2.可以存储不同长度的数字字符串，3.LVGL需要每行结束加‘\n’，包含‘\n’和‘\0’)
    char *btnm_map[MATRIX_SIZE * MATRIX_SIZE + MATRIX_SIZE];

    //游戏结束标志位
    uint8_t game_over;
}ui_Game2048_t;

//字体白色
#define GAME_2048_TEXT_BLACK_COLOR      lv_color_hex(0X000000)

//字体黑色
#define GAME_2048_TEXT_WHITE_COLOR      lv_color_hex(0Xffffff)

#define GAME_2048_NUMBER_EMPTY_COLOR    lv_color_hex(0x023535)
#define GAME_2048_NUMBER_2_COLOR        lv_color_hex(0x023535)
#define GAME_2048_NUMBER_4_COLOR        lv_color_hex(0x265C4B)
#define GAME_2048_NUMBER_8_COLOR        lv_color_hex(0x146551)
#define GAME_2048_NUMBER_16_COLOR       lv_color_hex(0x146551)
#define GAME_2048_NUMBER_32_COLOR       lv_color_hex(0x007566)
#define GAME_2048_NUMBER_64_COLOR       lv_color_hex(0x007566)
#define GAME_2048_NUMBER_128_COLOR      lv_color_hex(0x009A8D)
#define GAME_2048_NUMBER_256_COLOR      lv_color_hex(0x008F8C)
#define GAME_2048_NUMBER_512_COLOR      lv_color_hex(0x0CABAB)
#define GAME_2048_NUMBER_1024_COLOR     lv_color_hex(0x8FC1B5)
#define GAME_2048_NUMBER_2048_COLOR     lv_color_hex(0x8FD1B5)

//矩阵映射
static char * Str2048Nums[]={"2","4","8","16","32","64","128","256","512","1024","2048"};

static void Game_2048_init(void);
static void init_matrix_num(uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE]);
static void update_btnm_map(char * btnm_map[], uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE]);
static void addRandom(uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE]);
static uint8_t move_up(uint16_t * score, uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE]);
static uint8_t move_down(uint16_t * score, uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE]);
static uint8_t move_right(uint16_t * score, uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE]);
static uint8_t move_left(uint16_t * score, uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE]);
static uint8_t game_over(uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE]);
static lv_color_t get_num_color(uint16_t num);

///////////////////// Page Manager //////////////////
Page_t Page_Game_2048 = {ui_Game2048Page_screen_init, ui_Game2048Page_screen_deinit, &ui_Game2048Page};

///////////////////// VARIABLES ////////////////////
ui_Game2048_t Game_2048;

lv_obj_t * ui_Game2048Page;
lv_obj_t * ui_Game2048BtnM;
lv_obj_t * ui_Game2048ScLabel;

///////////////////// FUNCTIONS ////////////////////

static void ui_event_Game2048Page(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);
    if(event_code == LV_EVENT_GESTURE)
    {
        //判断游戏是否结束
        Game_2048.game_over = game_over(Game_2048.matrix);
        if(!Game_2048.game_over)
        {
            //移动标志位
            uint8_t moved = 0;
            
            //左滑
            if(lv_indev_get_gesture_dir(lv_indev_get_act()) == LV_DIR_LEFT)
            {
                moved = move_left(&Game_2048.score,Game_2048.matrix);
            }

            //右滑
            else if(lv_indev_get_gesture_dir(lv_indev_get_act()) == LV_DIR_RIGHT)
            {
                moved = move_right(&Game_2048.score,Game_2048.matrix);
            }

            //上滑
            else if(lv_indev_get_gesture_dir(lv_indev_get_act()) == LV_DIR_TOP)
            {
                moved = move_up(&Game_2048.score,Game_2048.matrix);
            }

            //下滑
            else if(lv_indev_get_gesture_dir(lv_indev_get_act()) == LV_DIR_BOTTOM)
            {
                moved = move_down(&Game_2048.score,Game_2048.matrix);
            }

            //有移动
            if(moved == 1)
            {
                //在矩阵中随机地方生成数字
                addRandom(Game_2048.matrix);

                //更新矩阵到映射表
                update_btnm_map(Game_2048.btnm_map,Game_2048.matrix);
                
                //绑定矩阵映射表
                lv_btnmatrix_set_map(ui_Game2048BtnM,Game_2048.btnm_map);
                
                //更新分数
                uint8_t strbuf[10];
                sprintf(strbuf,"Score:%d",Game_2048.score);
                lv_label_set_text(ui_Game2048ScLabel,strbuf);
            }
        }
    }
}

static void  ui_event_Game2048BtnM(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    //绘制部件开始事件
    if(event_code == LV_EVENT_DRAW_PART_BEGIN)
    {
        //获取绘制事件参数
        lv_obj_draw_part_dsc_t *dsc = lv_event_get_param(e);

        //筛选有效部件(只处理有标签的按键格子)
        if((dsc->id >= 0) && (dsc->label_dsc))
        {
            //行下标，列下标，按键上现实的数值
            uint16_t x,y,num;

            //一维数组转化成二维数组，行坐标id/MATRIX_SIZE，列坐标id%MATRIX_SIZE
            x = (dsc->id) / MATRIX_SIZE;
            y = (dsc->id) % MATRIX_SIZE;

            //计算按钮上对应的数值（2^(Game_2048.matrix[x][y])）
            num = 1 << Game_2048.matrix[x][y];

            //设置对应的背景颜色和字体颜色
            dsc->rect_dsc->bg_color = get_num_color(num);
            if(num>512)
            {
                dsc->label_dsc->color = GAME_2048_TEXT_BLACK_COLOR;
            }
            else
            {
                dsc->label_dsc->color = GAME_2048_TEXT_WHITE_COLOR;
            }
        }
    }

    //绘制部件结束事件，不操作
    if(event_code == LV_EVENT_DRAW_PART_END)
    {
        lv_obj_draw_part_dsc_t *dsc = lv_event_get_param(e);
    }
}

static void  ui_event_new_game_btn(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    //识别长按事件
    if(event_code == LV_EVENT_LONG_PRESSED)
    {
        //初始化并更新分数标签
        Game_2048_init();
        uint8_t strbuf[10];
        sprintf(strbuf,"Score:%d",Game_2048.score);
        lv_label_set_text(ui_Game2048ScLabel,strbuf);
    }
}
///////////////////// SCREEN init ////////////////////
void ui_Game2048Page_screen_init(void)
{
    ui_Game2048Page = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Game2048Page,LV_OBJ_FLAG_SCROLLABLE);

    ui_Game2048BtnM = lv_btnmatrix_create(ui_Game2048Page);

    Game_2048_init();

    lv_obj_set_style_text_font(ui_Game2048BtnM, &ui_font_Cuyuan20, 0);
    lv_btnmatrix_set_one_checked(ui_Game2048BtnM,true);
    lv_obj_clear_flag(ui_Game2048BtnM, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_border_width(ui_Game2048BtnM,0,0);
    lv_obj_set_style_bg_opa(ui_Game2048BtnM,0,0);
    lv_obj_set_size(ui_Game2048BtnM,240,240);
    lv_obj_set_align(ui_Game2048BtnM,LV_ALIGN_BOTTOM_MID);

    lv_obj_t * new_game_btn = lv_btn_create(ui_Game2048Page);
    lv_obj_align(new_game_btn, LV_ALIGN_TOP_LEFT, 12, 8);
    lv_obj_set_size(new_game_btn,85,35);
    lv_obj_t * new_game_btn_label = lv_label_create(new_game_btn);
    lv_label_set_text(new_game_btn_label,"重 玩");
    lv_obj_align(new_game_btn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_font(new_game_btn_label, &ui_font_Cuyuan20, 0);

    //分数显示标签
    ui_Game2048ScLabel = lv_label_create(ui_Game2048Page);
    uint8_t strbuf[10];
    sprintf(strbuf,"Score:%d",Game_2048.score);
    lv_label_set_text(ui_Game2048ScLabel,strbuf);
    lv_obj_align(ui_Game2048ScLabel, LV_ALIGN_TOP_RIGHT, -10, 15);
    lv_obj_set_style_text_font(ui_Game2048ScLabel, &ui_font_Cuyuan20, 0);

    lv_obj_add_event_cb(ui_Game2048Page,ui_event_Game2048Page,LV_EVENT_ALL,NULL);
    lv_obj_add_event_cb(ui_Game2048BtnM, ui_event_Game2048BtnM, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(new_game_btn, ui_event_new_game_btn, LV_EVENT_ALL, NULL);
}

/////////////////// SCREEN deinit ////////////////////
void ui_Game2048Page_screen_deinit(void)
{}

//栈初始化
static void Stack_init(Stack_T* stack)
{
    memset(stack->Data,0,STACK_DEPTH);
    stack->Top_Point = 0;
}

//入栈
static uint8_t Stack_Push(Stack_T *stack,uint16_t data)
{
    if(stack->Top_Point == STACK_DEPTH)
        return -1;
    stack->Data[stack->Top_Point++] = data;
    return 0;
}

//出栈
static uint8_t Stack_pop(Stack_T *stack)
{
    if(stack->Top_Point == 0)
        return -1;
    stack->Data[--stack->Top_Point] = NULL;
    return 0;
}

//判断栈是否空
static uint8_t Stack_isEmpty(Stack_T *stack)
{
    if(stack->Top_Point == 0)
        return 1;
    return 0;
}

//清空栈
static void Stack_Clear(Stack_T *stack)
{
    while (!Stack_isEmpty(stack))
    {
        Stack_pop(stack);
    }
}

//游戏初始化
static void Game_2048_init(void)
{
    //将分数和游戏结束标志位置零
    Game_2048.score = 0;
    Game_2048.game_over = 0;

    //清空映射表
    memset(Game_2048.btnm_map,0,MATRIX_SIZE*MATRIX_SIZE+MATRIX_SIZE);

    //在映射表的对应位置加换行（LVGL要求）
    Game_2048.btnm_map[4] = "\n";
    Game_2048.btnm_map[9] = "\n";
    Game_2048.btnm_map[14] = "\n";
    Game_2048.btnm_map[19] = "";

    //将按钮矩阵初始化
    init_matrix_num(Game_2048.matrix);

    //将按钮矩阵的内容更新到映射表
    update_btnm_map(Game_2048.btnm_map,Game_2048.matrix);

    //为按钮矩阵对象绑定相应映射表
    lv_btnmatrix_set_map(ui_Game2048BtnM,Game_2048.btnm_map);
}

//矩阵初始化
static void init_matrix_num(uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE])
{
    //矩阵行列索引
    uint8_t x,y;

    //初始化矩阵内容
    for(x=0;x<MATRIX_SIZE;x++)
    {
        for(y=0;y<MATRIX_SIZE;y++)
        {
            matrix[x][y] = 0;
        }
    }

    //随机在两个位置生成数字
    addRandom(matrix);
    addRandom(matrix);
}

//在按钮矩阵中随机生成一个数字
static void addRandom(uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE])
{
    //随机数种子初始化标志位
    static uint8_t initialized = 0;

    //横纵坐标
    uint16_t x,y;

    //随机索引和空位置数量
    uint16_t r,len=0;

    //生成的阶数和空白位置坐标，第一列存行坐标，第二列存纵坐标
    uint16_t n,list[MATRIX_SIZE*MATRIX_SIZE][2];

    //使用rtc中的秒来初始化随机数种子
    if(!initialized)
    {
        int time;
        HW_DateTimeTypeDef nowdate;
        HWInterface.RealTimeClock.GetTimeDate(&nowdate);
        time = nowdate.Seconds;
        srand(time);
        initialized = 1;
    }
    //遍历按钮矩阵
    for(x=0;x<MATRIX_SIZE;x++)
    {
        for(y=0;y<MATRIX_SIZE;y++)
        {
            //找到空位置，则将其横纵坐标存储到list中，并将len++
            if(matrix[x][y] == 0)
            {
                list[len][0] = x;
                list[len][1] = y;
                len++;
            }
        }
    }

    //若有空位置，随机选择一个位置，并在该位置生成一个随机数（90%概率生成1，10%概率生成2）
    if(len > 0)
    {
       r = rand() % len;
       x = list[r][0];
       y = list[r][1];

       n = ( rand() % 10 ) / 9 + 1;
       matrix[x][y] = n;
    }
}

//将按钮矩阵中的值更新到映射表
static void update_btnm_map(char * btnm_map[],uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE])
{
    //横纵坐标
    uint8_t x,y;

    //index为按钮映射表下标
    uint8_t index = 0;

    //遍历按钮矩阵
    for(x=0;x<MATRIX_SIZE;x++)
    {
        for(y=0;y<MATRIX_SIZE;y++)
        {
            //跳过换行符
            if((index + 1) % 5 == 0)
                index++;

            //若按钮此时非零，将阶数对应到Str2048Nums并映射到映射表
            if(matrix[x][y]!=0)
            {
                btnm_map[index] = Str2048Nums[matrix[x][y]-1];                
            }

            //若按钮为0，将对应映射表值赋为空格字符串
            else
                btnm_map[index] = " ";

            //处理下一个按钮
            index++;
        }
    }
}

//上滑
static uint8_t move_up(uint16_t * score,uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE])
{
    //行列索引
    uint8_t x,y;

    //移动标志位
    uint8_t moved = 0;

    //数字栈
    Stack_T num_stack;

    //栈初始化
    Stack_init(&num_stack);

    for(y=0;y<MATRIX_SIZE;y++)
    {
        for(x=0;x<MATRIX_SIZE;x++)
        {
            //从下到上遍历，若值非零，入栈
            if(matrix[MATRIX_SIZE-x-1][y] != 0)
            {
                Stack_Push(&num_stack,matrix[MATRIX_SIZE-x-1][y]);
            }
            
            //若当前值为0，当前值下方值非零，且当前值不是最后一行，移动标志位置1，可以移动
            else if(x>0 && matrix[MATRIX_SIZE - x][y] != 0)
            {
                moved = 1;
            }
            
            //若栈中元素至少有两个
            if(num_stack.Top_Point >= 2)
            {
                //若栈顶两元素相等
                if(num_stack.Data[num_stack.Top_Point - 1] == num_stack.Data[num_stack.Top_Point - 2])
                {
                    //将栈顶阶数+1，再将两个相同元素出栈，将+1后的阶数入栈
                    uint16_t temp;
                    temp = num_stack.Data[num_stack.Top_Point - 1] + 1;
                    Stack_pop(&num_stack);
                    Stack_pop(&num_stack);
                    Stack_Push(&num_stack,temp);

                    //分数+2^temp
                    *score += 1<<temp ;

                    //可以合并，移动标志位置1
                    moved = 1;
                }
            }
        }
        //处理完1列之后，若可以移动
        if(moved == 1)
        {
            //从上到下遍历
            for(x = 0;x<MATRIX_SIZE ;x++)
            {
                //若栈非空
                if(!Stack_isEmpty(&num_stack))
                {
                    //将栈顶元素赋值给矩阵
                    matrix[x][y] = num_stack.Data[num_stack.Top_Point - 1];

                    //对应元素出栈
                    Stack_pop(&num_stack);
                }
                //栈空，则将对应位置清零
                else
                {
                    matrix[x][y] = 0;
                }
            }
        }
        //清空栈，为下一列做准备
        Stack_Clear(&num_stack);
    }
    //返回移动标志位
    return moved;
}

//下滑
static uint8_t move_down(uint16_t * score,uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE])
{
    //行列索引
    uint8_t x,y;

    //移动标志位
    uint8_t moved = 0;

    //数字栈
    Stack_T num_stack;

    //栈初始化
    Stack_init(&num_stack);

    for(y=0;y<MATRIX_SIZE;y++)
    {
        for(x=0;x<MATRIX_SIZE;x++)
        {
            //从上到下遍历，若值非零，入栈
            if(matrix[x][y] != 0)
            {
                Stack_Push(&num_stack,matrix[x][y]);
            }
            
            //若当前值为0，当前值上方值非零，且当前值不是第一行，移动标志位置1，可以移动
            else if(x>0 && matrix[x - 1][y] != 0)
            {
                moved = 1;
            }
            
            //若栈中元素至少有两个
            if(num_stack.Top_Point >= 2)
            {
                //若栈顶两元素相等
                if(num_stack.Data[num_stack.Top_Point - 1] == num_stack.Data[num_stack.Top_Point - 2])
                {
                    //将栈顶阶数+1，再将两个相同元素出栈，将+1后的阶数入栈
                    uint16_t temp;
                    temp = num_stack.Data[num_stack.Top_Point - 1] + 1;
                    Stack_pop(&num_stack);
                    Stack_pop(&num_stack);
                    Stack_Push(&num_stack,temp);

                    //分数+2^temp
                    *score += 1<<temp ;

                    //可以合并，移动标志位置1
                    moved = 1;
                }
            }
        }
        //处理完1列之后，若可以移动
        if(moved == 1)
        {
            //从下到上遍历
            for(x = 0;x<MATRIX_SIZE ;x++)
            {
                //若栈非空
                if(!Stack_isEmpty(&num_stack))
                {
                    //将栈顶元素赋值给矩阵
                    matrix[MATRIX_SIZE - x -1][y] = num_stack.Data[num_stack.Top_Point - 1];

                    //对应元素出栈
                    Stack_pop(&num_stack);
                }
                //栈空，则将对应位置清零
                else
                {
                    matrix[MATRIX_SIZE - x -1][y] = 0;
                }
            }
        }
        //清空栈，为下一列做准备
        Stack_Clear(&num_stack);
    }
    //返回移动标志位
    return moved;
}

//左滑
static uint8_t move_left(uint16_t * score,uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE])
{
    //行列索引
    uint8_t x,y;

    //移动标志位
    uint8_t moved = 0;

    //数字栈
    Stack_T num_stack;

    //栈初始化
    Stack_init(&num_stack);

    for(x=0;x<MATRIX_SIZE;x++)
    {
        for(y=0;y<MATRIX_SIZE;y++)
        {
            //从右到左遍历，若值非零，入栈
            if(matrix[x][MATRIX_SIZE - y - 1] != 0)
            {
                Stack_Push(&num_stack,matrix[x][MATRIX_SIZE - y - 1]);
            }
            
            //若当前值为0，当前值右方值非0，且当前不是最后一列，移动标志位置1，可以移动
            else if(y>0 && matrix[x][MATRIX_SIZE - y] != 0)
            {
                moved = 1;
            }
            
            //若栈中元素至少有两个
            if(num_stack.Top_Point >= 2)
            {
                //若栈顶两元素相等
                if(num_stack.Data[num_stack.Top_Point - 1] == num_stack.Data[num_stack.Top_Point - 2])
                {
                    //将栈顶阶数+1，再将两个相同元素出栈，将+1后的阶数入栈
                    uint16_t temp;
                    temp = num_stack.Data[num_stack.Top_Point - 1] + 1;
                    Stack_pop(&num_stack);
                    Stack_pop(&num_stack);
                    Stack_Push(&num_stack,temp);

                    //分数+2^temp
                    *score += 1<<temp ;

                    //可以合并，移动标志位置1
                    moved = 1;
                }
            }
        }
        //处理完1行之后，若可以移动
        if(moved == 1)
        {
            //从左到右遍历
            for(y = 0;y<MATRIX_SIZE ;y++)
            {
                //若栈非空
                if(!Stack_isEmpty(&num_stack))
                {
                    //将栈顶元素赋值给矩阵
                    matrix[x][y] = num_stack.Data[num_stack.Top_Point - 1];

                    //对应元素出栈
                    Stack_pop(&num_stack);
                }
                //栈空，则将对应位置清零
                else
                {
                    matrix[x][y] = 0;
                }
            }
        }
        //清空栈，为下一行做准备
        Stack_Clear(&num_stack);
    }
    //返回移动标志位
    return moved;
}

//右滑
static uint8_t move_right(uint16_t * score,uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE])
{
    //行列索引
    uint8_t x,y;

    //移动标志位
    uint8_t moved = 0;

    //数字栈
    Stack_T num_stack;

    //栈初始化
    Stack_init(&num_stack);
    
    for(x=0;x<MATRIX_SIZE;x++)
    {
        for(y=0;y<MATRIX_SIZE;y++)
        {
            //从左到右遍历，若值非零，入栈
            if(matrix[x][y] != 0)
            {
                Stack_Push(&num_stack,matrix[x][y]);
            }
            
            //若当前值为0，当前值左方值非0，且当前不是第一列，移动标志位置1，可以移动
            else if(y>0 && matrix[x][y - 1] != 0)
            {
                moved = 1;
            }
            
            //若栈中元素至少有两个
            if(num_stack.Top_Point >= 2)
            {
                //若栈顶两元素相等
                if(num_stack.Data[num_stack.Top_Point - 1] == num_stack.Data[num_stack.Top_Point - 2])
                {
                    //将栈顶阶数+1，再将两个相同元素出栈，将+1后的阶数入栈
                    uint16_t temp;
                    temp = num_stack.Data[num_stack.Top_Point - 1] + 1;
                    Stack_pop(&num_stack);
                    Stack_pop(&num_stack);
                    Stack_Push(&num_stack,temp);

                    //分数+2^temp
                    *score += 1<<temp ;

                    //可以合并，移动标志位置1
                    moved = 1;
                }
            }
        }
        //处理完1行之后，若可以移动
        if(moved == 1)
        {
            //从左到右遍历
            for(y = 0;y<MATRIX_SIZE ;y++)
            {
                //若栈非空
                if(!Stack_isEmpty(&num_stack))
                {
                    //将栈顶元素赋值给矩阵
                    matrix[x][MATRIX_SIZE - y - 1] = num_stack.Data[num_stack.Top_Point - 1];

                    //对应元素出栈
                    Stack_pop(&num_stack);
                }
                //栈空，则将对应位置清零
                else
                {
                    matrix[x][MATRIX_SIZE - y - 1] = 0;
                }
            }
        }
        //清空栈，为下一行做准备
        Stack_Clear(&num_stack);
    }
    //返回移动标志位
    return moved;
}

//判断游戏是否结束
static uint8_t game_over(uint16_t matrix[MATRIX_SIZE][MATRIX_SIZE])
{
    uint8_t x,y;
    uint8_t count = 0;
    for(x=0;x<MATRIX_SIZE;x++)
    {
        for(y=0;y<MATRIX_SIZE;y++)
        {
            if(matrix[x][y] == 0)
            {
                count ++;
            }
        }
    }
    if(count == 0)
    {
        return 1;
    }
    return 0;
}

//数字颜色选择
static lv_color_t get_num_color(uint16_t num)
{
    lv_color_t color;

    switch (num)
    {
        case 0:     color = GAME_2048_NUMBER_EMPTY_COLOR;   break;
        case 1:     color = GAME_2048_NUMBER_EMPTY_COLOR;   break;
        case 2:     color = GAME_2048_NUMBER_2_COLOR;       break;
        case 4:     color = GAME_2048_NUMBER_4_COLOR;       break;
        case 8:     color = GAME_2048_NUMBER_8_COLOR;       break;
        case 16:    color = GAME_2048_NUMBER_16_COLOR;      break;
        case 32:    color = GAME_2048_NUMBER_32_COLOR;      break;
        case 64:    color = GAME_2048_NUMBER_64_COLOR;      break;
        case 128:   color = GAME_2048_NUMBER_128_COLOR;     break;
        case 256:   color = GAME_2048_NUMBER_256_COLOR;     break;
        case 512:   color = GAME_2048_NUMBER_512_COLOR;     break;
        case 1024:  color = GAME_2048_NUMBER_1024_COLOR;    break;
        case 2048:  color = GAME_2048_NUMBER_2048_COLOR;    break;
        default:    color = GAME_2048_NUMBER_2048_COLOR;    break;
    }
    return color;
}