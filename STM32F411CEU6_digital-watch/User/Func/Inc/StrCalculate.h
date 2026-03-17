#ifndef __STRCALCULATE_H
#define __STRCALCULATE_H

#include "stdint.h"

#define NUMBER_TYPE 0
#define SYMBOL_TYPE 1
#define POINT_TYPE  2
#define CAL_DEPTH   5

//临时存储拆分中的数字字符串
typedef struct 
{
    char strque[10];
    uint8_t Top_Point;
}StrStack_t;

//统一封装字符和数字
typedef struct 
{
    char datatype;
    float number;
    char symbol;
}caldata_t;

//数字栈
typedef struct 
{
    float data[CAL_DEPTH];
    uint8_t Top_Point;
}NumStack_t;

//符号栈
typedef struct 
{
    char data[CAL_DEPTH];
    uint8_t Top_Point;
}SymStack_t;

uint8_t strput(StrStack_t *st,char strin);
uint8_t strdel(StrStack_t *st);
uint8_t strstack_isEmpty(StrStack_t *st);
void strclear(StrStack_t *st);
uint8_t NumStackPut(NumStack_t *st,float in);
uint8_t NumStackDel(NumStack_t *st);
uint8_t NumStack_isEmpty(NumStack_t *st);
void NumStackClear(NumStack_t *st);
uint8_t SymStackPut(SymStack_t *st,char in);
uint8_t SymStackDel(SymStack_t *st);
uint8_t SymStack_isEmpty(SymStack_t *st);
void SymStackClear(SymStack_t *st);
uint8_t SymisHighPriority(char top , char present);
void CalculateOne(NumStack_t * numstack , SymStack_t * symstack);
uint8_t NumSymSeparate(char * str,uint8_t strlen,NumStack_t *NumStack,SymStack_t *SymStack);
uint8_t StrCalculate(char *str,NumStack_t *NumStack,SymStack_t *SymStack);
uint8_t isIntNumber(float number);


#endif
