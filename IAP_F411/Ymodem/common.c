/**
  ******************************************************************************
  * @file    STM32F4xx_IAP/src/common.c 
  * @author  MCD Application Team
  * @version V1.0.0
  * @date    10-October-2011
  * @brief   This file provides all the common functions.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */ 

/** @addtogroup STM32F4xx_IAP
  * @{
  */

/* Includes ------------------------------------------------------------------*/
#include "common.h"
#include "usart.h"
/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Convert an Integer to a string
  * @param  str: The string
  * @param  intnum: The integer to be converted
  * @retval None
  */
void Int2Str(uint8_t* str, int32_t intnum)
{
  //int32_t表示最大数值时，最高位为符号位0，其余位均为1，转化成10进制，2147483647，正好10位
  
  uint32_t i, Div = 1000000000, j = 0, Status = 0;

  for (i = 0; i < 10; i++)
  {
    //通过除法提取当前最高位数字（字符‘0’对应ASCII码为48）
    str[j++] = (intnum / Div) + 48;

    //去掉最高位
    intnum = intnum % Div;

    //除数缩小10倍，准备提取下一个数字
    Div /= 10;

    //如果当前写入的值为‘0’，且未找到有效数字
    if ((str[j-1] == '0') & (Status == 0))
    {
      //将索引重置，重新写入
      j = 0;
    }
    else
    {
      Status++;
    }
  }
}

/**
  * @brief  Convert a string to an integer
  * @param  inputstr: The string to be converted
  * @param  intnum: The integer value
  * @retval 1: Correct
  *         0: Error
  */
uint32_t Str2Int(uint8_t *inputstr, int32_t *intnum)
{
  uint32_t i = 0;

  //返回变量
  uint32_t res = 0;
  
  //缓存变量
  uint32_t val = 0;

  //判断字符串是否为0x开头
  if (inputstr[0] == '0' && (inputstr[1] == 'x' || inputstr[1] == 'X'))
  {
    if (inputstr[2] == '\0')
    {
      return 0;
    }

    //最多处理8位16进制数字
    for (i = 2; i < 11; i++)
    {
      //遇到字符串结束符，转换完成，有效
      if (inputstr[i] == '\0')
      {
        //将缓存变量赋值给对应变量
        *intnum = val;

        /* return 1; */
        res = 1;
        break;
      }

      //检查当前字符是否是有效的16进制数字
      if (ISVALIDHEX(inputstr[i]))
      {
        //"<<4"等价于"*2^4",16进制->10进制，当前位*权重+当前值
        val = (val << 4) + CONVERTHEX(inputstr[i]);
      }
      else
      {
        /* Return 0, Invalid input */
        res = 0;
        break;
      }
    }
    
    //循环自然结束，已处理了8位数字，但没遇到结束符，字符串超出8位16进制范围，错误
    /* Over 8 digit hex --invalid */
    if (i >= 11)
    {
      res = 0;
    }
  }
  else /* max 10-digit decimal input */
  {
    for (i = 0;i < 11;i++)
    {
      //遇到结束符，结束循环
      if (inputstr[i] == '\0')
      {
        //缓存变量赋值给对应变量
        *intnum = val;

        /* return 1 */
        res = 1;
        break;
      }
      
      //判断是否是以k结尾
      else if ((inputstr[i] == 'k' || inputstr[i] == 'K') && (i > 0))
      {
        //左移10位等效于*2^10
        val = val << 10;

        //赋值对应变量
        *intnum = val;

        res = 1;
        break;
      }

      //判断是否为m结尾
      else if ((inputstr[i] == 'm' || inputstr[i] == 'M') && (i > 0))
      {
        //左移20位等效于*2^20
        val = val << 20;

        //赋值给对应变量
        *intnum = val;

        res = 1;
        break;
      }

      //是否为合法十进制
      else if (ISVALIDDEC(inputstr[i]))
      {
        //对应权重+相应字符所对应数字
        val = val * 10 + CONVERTDEC(inputstr[i]);
      }
      else
      {
        /* return 0, Invalid input */
        res = 0;
        break;
      }
    }

    //循环自然结束，已处理了10位数字，但没遇到结束符，字符串超出10位10进制范围，错误
    /* Over 10 digit decimal --invalid */
    if (i >= 11)
    {
      res = 0;
    }
  }

  return res;
}

/**
  * @brief  Get an integer from the HyperTerminal
  * @param  num: The integer
  * @retval 1: Correct
  *         0: Error
  */
uint32_t GetIntegerInput(int32_t * num)
{
  uint8_t inputstr[16];

  while (1)
  {
    //读取串口输入的字符串到inputstr
    GetInputString(inputstr);
    
    //若只按下回车，跳过后续逻辑，重新进入循环，要求重新在串口中输入
    if (inputstr[0] == '\0') continue;

    //若只输入'a'或'A'，串口打印相关提示
    if ((inputstr[0] == 'a' || inputstr[0] == 'A') && inputstr[1] == '\0')
    {
      SerialPutString("User Cancelled \r\n");
      return 0;
    }

    //字符串->整数转换失败，串口打印相关提示
    if (Str2Int(inputstr, num) == 0)
    {
      SerialPutString("Error, Input again: \r\n");
    }

    //转换成功
    else
    {
      return 1;
    }
  }
}

/**
  * @brief  Test to see if a key has been pressed on the HyperTerminal
  * @param  key: The key pressed
  * @retval 1: Correct
  *         0: Error
  */
uint32_t SerialKeyPressed(uint8_t *key)
{
  //检查串口1是否接收到数据
  if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE) != RESET)
  {
    //读取数据寄存器DR中的值通过指针通过指针key返回
    *key = (uint16_t)((&huart1)->Instance->DR & (uint16_t)0x01FF);	
    
    //返回1正常
     return 1;
  }
  else
  {
    //返回0错误
    return 0;
  }
}


/**
  * @brief  Get a key from the HyperTerminal
  * @param  None
  * @retval The Key Pressed
  */
uint8_t GetKey(void)
{
  uint8_t key = 0;

  /* Waiting for user input */
  while (1)
  {
    if (SerialKeyPressed((uint8_t*)&key)) break;
  }
  return key;

}


/**
  * @brief  Print a character on the HyperTerminal
  * @param  c: The character to be printed
  * @retval None
  */
void SerialPutChar(uint8_t c)
{
  USART_SendData(USART1, c);
  while (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TXE) == RESET)
  {
  }
}


/**
  * @brief  Print a string on the HyperTerminal
  * @param  s: The string to be printed
  * @retval None
  */
void Serial_PutString(uint8_t *s)
{
  while (*s != '\0')
  {
    SerialPutChar(*s);
    s++;
  }
}

/**
  * @brief  Get Input string from the HyperTerminal
  * @param  buffP: The input string
  * @retval None
  */
void GetInputString (uint8_t * buffP)
{
  //记录已读取的有效字符数
  uint32_t bytes_read = 0;

  //临时存储每次读取的字符
  uint8_t c = 0;
  
  do
  {
    //获取串口接收到的字符
    c = GetKey();

    //读取到回车，退出
    if (c == '\r')
      break;
    
    //退格
    if (c == '\b') /* Backspace */
    {
      //有读取过字符数量
      if (bytes_read > 0)
      {
        //实现退格，并删除对应字符
        SerialPutString("\b \b");

        //数量-1
        bytes_read --;
      }

      //跳过后续逻辑，继续读取下一个字符
      continue;
    }

    //如果字符长度超出限制
    if (bytes_read >= CMD_STRING_SIZE )
    {
      //向串口发送对应字符串
      SerialPutString("Command string size overflow\r\n");

      //并将有效字符数清空
      bytes_read = 0;

      //跳过后续逻辑，重新开始输入
      continue;
    }

    //ASCII 范围0x20~0x7E对应所有可打印字符
    if (c >= 0x20 && c <= 0x7E)
    {
      //将字符存入缓存区
      buffP[bytes_read++] = c;

      //向串口发送对应字符
      SerialPutChar(c);
    }
  }
  while (1);
  
  //若按下回车键，串口助手光标换行
  SerialPutString(("\n\r"));

  //给缓存区加上结束符
  buffP[bytes_read] = '\0';
}

//Ìí¼Ó´úÂë
void USART_SendData(USART_TypeDef* USARTx, uint16_t Data)
{
  /* Check the parameters */
  //断言，用于参数检测，参数错误结束程序
  assert_param(IS_USART_ALL_PERIPH(USARTx));
  assert_param(IS_USART_DATA(Data)); 
    
  /* Transmit Data */
  //在串口的数据寄存器低9位写入相应数据
  USARTx->DR = (Data & (uint16_t)0x01FF);
}
/**
  * @}
  */

/*******************(C)COPYRIGHT 2011 STMicroelectronics *****END OF FILE******/
