#include "StrCalculate.h"
#include "stdio.h"
#include "string.h"
//入栈，正常返回0
uint8_t strput(StrStack_t *st,char strin)
{
    if(st->Top_Point >= 10)
    {return -1;}

    st->strque[st->Top_Point++] = strin;
    return 0;
}
//出栈，正常返回0
uint8_t strdel(StrStack_t *st)
{
    if(st->Top_Point == 0)
    {return -1;}

    st->strque[--st->Top_Point] = NULL;
    return 0;
}
//判空，正常返回0
uint8_t strstack_isEmpty(StrStack_t *st)
{
    if(st->Top_Point == 0)
        return 1;

    return 0;
}
//清空栈
void strclear(StrStack_t *st)
{
    while(!strstack_isEmpty(st))
    {
        strdel(st);
    }
}
//入栈
uint8_t NumStackPut(NumStack_t *st,float in)
{
    if(st->Top_Point == CAL_DEPTH)
        return -1;

    st->data[st->Top_Point++] =in;
    return 0;
}
//出栈
uint8_t NumStackDel(NumStack_t *st)
{
    if(st->Top_Point == 0)
        return -1;
    
    st->data[--st->Top_Point] = 0;
    return 0;
}
//判空
uint8_t NumStack_isEmpty(NumStack_t *st)
{
    if(st->Top_Point == 0)
        return 1;
    
    return 0;
}
//清空栈
void NumStackClear(NumStack_t *st)
{
    while (!NumStack_isEmpty(st))
    {
        NumStackDel(st);
    }
}

uint8_t SymStackPut(SymStack_t *st,char in)
{
    if(st->Top_Point == CAL_DEPTH)
        return -1;

    st->data[st->Top_Point++] =in;
    return 0;
}

uint8_t SymStackDel(SymStack_t *st)
{
    if(st->Top_Point == 0)
        return -1;
    
    st->data[--st->Top_Point] = 0;
    return 0;
}

uint8_t SymStack_isEmpty(SymStack_t *st)
{
    if(st->Top_Point == 0)
        return 1;
    
    return 0;
}

void SymStackClear(SymStack_t *st)
{
    while (!SymStack_isEmpty(st))
    {
        SymStackDel(st);
    }
}

//判断栈顶和当前的符号优先级，栈顶高则返回1
uint8_t SymisHighPriority(char top , char present)
{
    if(top == '*' || top =='/')
        return 1;
    else if(top =='+' || top == '-')
    {
        if(present == '-' || present == '+')
            return 1;
        else if(present == '*' || present =='/')
            return 0;
    }  
}
//单次运算
void CalculateOne(NumStack_t * numstack , SymStack_t * symstack)
{
    //临时变量，存储计算结果
    caldata_t temp;

    //变量类型为数字
    temp.datatype = NUMBER_TYPE;
    temp.symbol = NULL;

    if(symstack->data[symstack->Top_Point -1] == '+')
        temp.number = numstack->data[numstack->Top_Point -2] + numstack->data[numstack->Top_Point -1];
    else if(symstack->data[symstack->Top_Point -1] == '-')
        temp.number = numstack->data[numstack->Top_Point -2] - numstack->data[numstack->Top_Point -1];
    else if(symstack->data[symstack->Top_Point -1] == '*')
        temp.number = (numstack->data[numstack->Top_Point -2]) * (numstack->data[numstack->Top_Point -1]);
    else if(symstack->data[symstack->Top_Point -1] == '/')
        temp.number = (numstack->data[numstack->Top_Point -2]) / (numstack->data[numstack->Top_Point -1]);

    //栈顶两数字和符号出栈，同时把计算结果入数字栈
    NumStackDel(numstack);
    NumStackDel(numstack);
    NumStackPut(numstack,temp.number);
    SymStackDel(symstack);
}
//将数字和符号分别放入数字栈和符号栈，返回非零值则说明出错
uint8_t NumSymSeparate(char * str,uint8_t strlen,NumStack_t *NumStack,SymStack_t *SymStack)
{
    //清空数字栈和符号栈
    NumStackClear(NumStack);
    SymStackClear(SymStack);

    //定义当前的变量和上次变量
    caldata_t temp,temp_pre;

    //记录当前是小数点后几位
    char NumbehindPoint_Flag = 0;

    //当前默认为数字
    temp.datatype=NUMBER_TYPE;
    temp.number=0;
    temp.symbol=NULL;

    //上一次默认为符号
    temp_pre=temp;
    temp_pre.datatype=SYMBOL_TYPE;

    //如果字符串第一个字符不是有效数字，错误
    if(str[0]>'9' || str[0]<'0')
        {return 1;}

    //遍历字符串
    for(int i=0;i<strlen;i++)
    {
        //若检测到小数点
        if(str[i] == '.')
        {
            //将当前的变量类型改为小数点类型
            temp.datatype=POINT_TYPE;

            //如果上次变量是数字，则有效，继续运行，若上次不是数字，错误
            if(temp_pre.datatype == NUMBER_TYPE)
            {}
            else
            {return 2;}
            
            //更新上次变量为此次变量值，为下次循环做准备
            temp_pre = temp;
        }

        //若当前变量是有效数字
        if(str[i]>='0' && str[i]<='9')
        {
            //判断栈是否满，若栈满，错误
            if(NumStack->Top_Point>CAL_DEPTH || SymStack->Top_Point>CAL_DEPTH)
            {return 3;}

            //更改当前变量为数字类型，并将此次变量更新为字符对应数字
            temp.datatype = NUMBER_TYPE;
            temp.number = str[i] - '0';
            temp.symbol = NULL;

            //若上次变量类型也是数字
            if(temp_pre.datatype == NUMBER_TYPE)
            {
                //非小数点后的数字
                if(!NumbehindPoint_Flag)
                {
                    //不是小数点后的值，则将栈顶元素*10在＋当前元素（12=2+1*10）
                    temp.number += NumStack->data[NumStack->Top_Point - 1] * 10;
                }
                //是小数点后的数字
                else
                {
                    //3.14 = （3.1+4/10/10）
                    NumbehindPoint_Flag += 1;
                    char i =NumbehindPoint_Flag;
                    while (i--)
                    {
                        temp.number /=10;
                    }
                    temp.number +=NumStack->data[NumStack->Top_Point - 1];
                }
                //旧数字出栈，新数字入栈
                NumStackDel(NumStack);
                NumStackPut(NumStack,temp.number);
            }
            //当前正好是小数点后第一位数字
            else if(temp_pre.datatype == POINT_TYPE)
            {
                //将小数点标志位置1
                NumbehindPoint_Flag = 1;
                //将当前的变量/10 +栈顶元素（1.1=1+1/10）
                temp.number /= 10;
                temp.number +=NumStack->data[NumStack->Top_Point - 1];

                //将旧数字出栈，新数字入栈
                NumStackDel(NumStack);
                NumStackPut(NumStack,temp.number);
            }
            else
            {
                //若是第一个数字，直接入栈
                NumStackPut(NumStack,temp.number);
            }
            //更新变量
            temp_pre = temp;
        }
        //运算符
        else if(str[i] == '+' || str[i] == '-' || str[i] =='*' || str[i] == '/')
        {
            //超过栈深度，错误
            if(NumStack->Top_Point>CAL_DEPTH || SymStack->Top_Point>CAL_DEPTH)
            {return 4;}

            //将当前变量类型改为符号
            temp.datatype = SYMBOL_TYPE;
            temp.number = 0;
            temp.symbol = str[i];

            //小数点标志位清零，小数已结束
            NumbehindPoint_Flag = 0;

            //如果是连续符号，错误
            if(temp_pre.datatype == SYMBOL_TYPE)
            {return 5;}

            else
            {
                //符号栈栈非空且符号栈栈顶符号优先级大
                if(!SymStack_isEmpty(SymStack) && SymisHighPriority(SymStack->data[SymStack->Top_Point-1],temp.symbol))
                {
                    //直接计算，计算完成后再将当前符号入栈
                    CalculateOne(NumStack,SymStack);
                    SymStackPut(SymStack,temp.symbol);
                }
                else
                {
                    //若符号栈为空或者栈顶优先级小，则直接入栈，不做处理
                    SymStackPut(SymStack,temp.symbol);
                }
                //更新变量
                temp_pre = temp;
            }
        }
    }
    return 0;
}
//计算最终结果，出错则返回-1（255）
uint8_t StrCalculate(char *str,NumStack_t *NumStack,SymStack_t *SymStack)
{
    //若该函数返回值非零，则清空符号栈和数字栈，错误
    if(NumSymSeparate(str,strlen(str),NumStack,SymStack))
    {
        NumStackClear(NumStack);
        SymStackClear(SymStack);
        return -1;
    }
    else
    {
        //若符号栈非空，则不断计算，直至栈空
        while (!SymStack_isEmpty(SymStack))
        {
            CalculateOne(NumStack,SymStack);
        }
    }
    return 0;
}
//判断是否为整数，整数则返回1
uint8_t isIntNumber(float number)
{
    if(number == (int)number)
        return 1;
    return 0;
}