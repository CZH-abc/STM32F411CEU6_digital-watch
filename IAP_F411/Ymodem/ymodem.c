/**
  ******************************************************************************
  * @file    STM32F4xx_IAP/src/ymodem.c 
  * @author  MCD Application Team
  * @version V1.0.0
  * @date    10-October-2011
  * @brief   This file provides all the software functions related to the ymodem 
  *          protocol.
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
#include "flash_if.h"
#include "common.h"
#include "ymodem.h"
#include "string.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
extern uint8_t FileName[];

/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Receive byte from sender
  * @param  c: Character
  * @param  timeout: Timeout
  * @retval 0: Byte received
  *        -1: Timeout
  */
static  int32_t Receive_Byte (uint8_t *c, uint32_t timeout)
{
  while (timeout-- > 0)
  {
    //串口成功接收到数据
    if (SerialKeyPressed(c) == 1)
    {
      return 0;
    }
  }

  //串口为接收到数据
  return -1;
}

/**
  * @brief  Send a byte
  * @param  c: Character
  * @retval 0: Byte sent
  */
static uint32_t Send_Byte (uint8_t c)
{
  SerialPutChar(c);
  return 0;
}

/**
  * @brief  Receive a packet from sender
  * @param  data
  * @param  length
  * @param  timeout
  *     0: end of transmission
  *    -1: abort by sender
  *    >0: packet length
  * @retval 0: normally return
  *        -1: timeout or packet error
  *         1: abort by user
  */
static int32_t Receive_Packet (uint8_t *data, int32_t *length, uint32_t timeout)
{
  // packet_size：根据协议头确定的数据包数据长度
  // i：循环变量
  // c：临时存储接收的单个字节

  uint16_t i, packet_size;
  uint8_t c;

  //初始化接收长度为0
  *length = 0;

  //串口未接收到数据，错误。若接收到数据则将数据放进c中
  if (Receive_Byte(&c, timeout) != 0)
  {
    return -1;
  }

  //判断接收到的数据是什么
  switch (c)
  {
    //如果是SOH,数据包长度为128
    case SOH:
      packet_size = PACKET_SIZE;
      break;

    //如果是STX,数据包长度为1024
    case STX:
      packet_size = PACKET_1K_SIZE;
      break;

    //如果是EOT,传输结束
    case EOT:
      return 0;

    //连续接收到两次CA则取消传输
    case CA:
      if ((Receive_Byte(&c, timeout) == 0) && (c == CA))
      {
        //取消传输标记
        *length = -1;

        //返回0,表示正常终止
        return 0;
      }
      else
      {
        //接收到单次CA无效,错误
        return -1;
      }
    
    //中断传输（'A'）（'a'）
    case ABORT1:
    case ABORT2:

      //返回1表示主动中断
      return 1;
    default:
      
      //未知协议头,错误
      return -1;
  }

  //将协议头保存到数据包缓冲区
  *data = c;

  // 总接收长度 = 数据包数据长度 + 开销字节数（协议头+序号+反序+CRC高8+CRC低8）
  for (i = 1; i < (packet_size + PACKET_OVERHEAD); i ++)
  {
    // 逐个接收字节到data缓冲区的第i位
    if (Receive_Byte(data + i, timeout) != 0)
    {
      //接受途中报错
      return -1;
    }
  }

  //校验数据包序号的合法性（序号字节 == 反序字节 ^ 0xFF（确保序号和反序匹配））
  if (data[PACKET_SEQNO_INDEX] != ((data[PACKET_SEQNO_COMP_INDEX] ^ 0xff) & 0xff))
  {
    //验证失败报错
    return -1;
  }

  //接收成功，设置有效数据长度并返回
  *length = packet_size;
  return 0;
}

/**
  * @brief  Receive a file using the ymodem protocol.
  * @param  buf: Address of the first byte.
  * @retval The size of the file.
  */
int32_t Ymodem_Receive (uint8_t *buf)
{
  //packet_data[PACKET_1K_SIZE + PACKET_OVERHEAD]：存放从串口接收的完整 Ymodem 数据包（包含协议头 + 数据 + 校验位），长度可兼容数据头为SOH/STX
  //file_size[FILE_SIZE_LENGTH]：临时存储文件名包中解析出的“文件大小字符串”
  //*file_ptr：遍历数据包中“文件名/文件大小”字段的指针
  //*buf_ptr：指向传入的临时缓存区buf，用于暂存待写入Flash的数据包数据指针
  //i：循环计数器（解析字符串、遍历数据时用）
  //packet_length：接收的数据包有效数据长度（由Receive_Packet填充）
  //session_done：整个 Ymodem 会话结束标志（0 = 未结束，1 = 结束）
  //file_done：单个文件接收完成标志（0 = 未完成，1 = 完成）
  //packets_received：已接收的数据包序号（从 0 开始，用于校验包序号合法性）
  //errors：接收超时 / 失败的错误计数（用于判断是否终止会话）
  //session_begin：会话是否已开始标志（0 = 未开始，1 = 已开始，避免初始阶段累计错误）
  //size：解析出的文件总大小（最终作为返回值）
  //flashdestination：Flash 写入的当前地址（初始化为APPLICATION_ADDRESS，即固件起始地址）
  //ramsource：临时缓冲区buf的地址（用于传给 Flash 写入函数）

  uint8_t packet_data[PACKET_1K_SIZE + PACKET_OVERHEAD], file_size[FILE_SIZE_LENGTH], *file_ptr, *buf_ptr;
  int32_t i, packet_length, session_done, file_done, packets_received, errors, session_begin, size = 0;
  uint32_t flashdestination, ramsource;

  /* Initialize flashdestination variable */
  flashdestination = APPLICATION_ADDRESS;

  //当内层循环处理完一个文件后（file_done=1），会回到外层循环
  //如果 session_done 仍为 0，说明还有下一个文件要传，内层循环会再次启动，接收下一个文件。
  //只有当接收到一个空的 0 号包（表示没有更多文件），才会设置 session_done = 1，从而跳出外层循环，结束整个传输会话。
  for (session_done = 0, errors = 0, session_begin = 0; ;)
  {
    
    //packets_received = 0：重置当前文件的包序号计数器，从 0 号包（文件名包）开始接收。
    //file_done = 0：当前文件还未接收完成。
    //buf_ptr = buf：重置 RAM 缓存指针，准备接收新文件的数据。
    for (packets_received = 0, file_done = 0, buf_ptr = buf; ;)
    {
      //接收并处理数据包
      switch (Receive_Packet(packet_data, &packet_length, NAK_TIMEOUT))
      {
        //接收数据包成功
        case 0:

          //错误计数清零
          errors = 0;

          //判断包长度
          switch (packet_length)
          {
            /* 发送方主动终止 */
            case - 1:

              //回复ACK确认
              Send_Byte(ACK);
              return 0;

            /* 收到EOT，传输结束 */
            case 0:

              //回复ACK确认
              Send_Byte(ACK);

              //标记当前文件接收完成
              file_done = 1;
              break;

            /* 正常数据包 */
            default:

              //验证包句号
              if ((packet_data[PACKET_SEQNO_INDEX] & 0xff) != (packets_received & 0xff))
              {
                //序号不相等，重传
                Send_Byte(NAK);
              }
              else
              {
                //第一个包（文件名/大小 包）
                if (packets_received == 0)
                {
                  /* 有数据，包非空 */
                  if (packet_data[PACKET_HEADER] != 0)
                  {
                    /* 解析文件名：从数据包头部后读取，直到遇到0 */
                    for (i = 0, file_ptr = packet_data + PACKET_HEADER; (*file_ptr != 0) && (i < FILE_NAME_LENGTH);)
                    {
                      //将包名字传给FileName
                      FileName[i++] = *file_ptr++;    //循环结束后file_ptr指向文件名的\0处
                    }

                    //文件名加结束符
                    FileName[i++] = '\0';

                    //解析文件大小：跳过\0，读取数字字符串
                    for (i = 0, file_ptr ++; (*file_ptr != ' ') && (i < FILE_SIZE_LENGTH);)
                    {
                      file_size[i++] = *file_ptr++;
                    }

                    //结束符
                    file_size[i++] = '\0';

                    //将字符串转数字
                    Str2Int(file_size, &size);

                    /* Test the size of the image to be sent */
                    /* Image size is greater than Flash size */
                    if (size > (USER_FLASH_SIZE + 1))
                    {
                      /* End session */
                      Send_Byte(CA);
                      Send_Byte(CA);
                      return -1;
                    }
                    /* erase user application area */
                    //包头正确，擦除FLASH准备写入
                    FLASH_If_Erase(APPLICATION_ADDRESS);

                    Send_Byte(ACK);
                    Send_Byte(CRC16);
                  }
                  /* Filename packet is empty, end session */
                  else
                  {
                    Send_Byte(ACK);
                    file_done = 1;

                    //标记会话结束
                    session_done = 1;
                    break;
                  }
                }
                /* Data packet */
                else
                {
                  //将数据包有效数据拷贝到RAM缓存区。buf_ptr和buf所指向的地址是一样的，在这地址所存的内容为数据包数据
                  memcpy(buf_ptr, packet_data + PACKET_HEADER, packet_length);

                  //缓存首地址（用于写Flash）
                  ramsource = (uint32_t)buf;

                  /* Write received data in Flash */
                  if (FLASH_If_Write(&flashdestination, (uint32_t*) ramsource, (uint16_t) packet_length/4)  == 0)
                  {
                    Send_Byte(ACK);
                  }
                  else /* An error occurred while writing to Flash memory */
                  {
                    /* End session */
                    Send_Byte(CA);
                    Send_Byte(CA);
                    return -2;
                  }
                }

                //包序号+1，并标记会话已开始
                packets_received ++;
                session_begin = 1;
              }
          }
          break;

        //用户主动终止
        case 1:
          Send_Byte(CA);
          Send_Byte(CA);
          return -3;
        
        //超时/数据包错误
        default:

          //会话已开始才计算错误
          if (session_begin > 0)
          {
            errors ++;
          }

          //错误超过上限，终止传输
          if (errors > MAX_ERRORS)
          {
            Send_Byte(CA);
            Send_Byte(CA);
            return 0;
          }

          //未超上线，发送CRC16要求重传
          Send_Byte(CRC16);
          break;
      }

      //当前文件接收完成，退出内层循环
      if (file_done != 0)
      {
        break;
      }
    }

    //整个会话结束，退出外层循环
    if (session_done != 0)
    {
      break;
    }
  }

  //返回固件大小，接收成功
  return (int32_t)size;
}

/**
  * @brief  check response using the ymodem protocol
  * @param  buf: Address of the first byte
  * @retval The size of the file
  */
int32_t Ymodem_CheckResponse(uint8_t c)
{
  return 0;
}

/**
  * @brief  Prepare the first block
  * @param  timeout
  *     0: end of transmission
  * @retval None
  */
void Ymodem_PrepareIntialPacket(uint8_t *data, const uint8_t* fileName, uint32_t *length)
{
  uint16_t i, j;
  uint8_t file_ptr[10];
  
  /* Make first three packet */
  //帧头，包号，反包号，文件名+大小无需大空间
  data[0] = SOH;
  data[1] = 0x00;
  data[2] = 0xff;
  
  /* Filename packet has valid data */
  //解析文件名
  for (i = 0; (fileName[i] != '\0') && (i < FILE_NAME_LENGTH);i++)
  {
     data[i + PACKET_HEADER] = fileName[i];     //循环结束时i是文件名长度
  }

  //文件名末尾+结束符
  data[i + PACKET_HEADER] = 0x00;
  
  //将文件大小转换成字符串
  Int2Str (file_ptr, *length);

  //跳过结束符
  for (j =0, i = i + PACKET_HEADER + 1; file_ptr[j] != '\0' ; )
  {
    //将文件大小存到data数组中
     data[i++] = file_ptr[j++];
  }
  
  //协议要求要未满131字节数据填充0
  for (j = i; j < PACKET_SIZE + PACKET_HEADER; j++)
  {
    data[j] = 0;
  }
}

/**
  * @brief  Prepare the data packet
  * @param  timeout
  *     0: end of transmission
  * @retval None
  */
//SourceBuf:数据指针
//data:数据包指针
//pktNo:包序号
//sizeBlk:当前待发送的数据块长度

void Ymodem_PreparePacket(uint8_t *SourceBuf, uint8_t *data, uint8_t pktNo, uint32_t sizeBlk)
{
  //size:实际填充的有效数据长度
  //packetSize:本次构建的数据包长度(128或1024字节)
  uint16_t i, size, packetSize;
  uint8_t* file_ptr;
  
  /* Make first three packet */
  //ymodem协议是分块传输，大于1024字节时，分好几次传输，不足1024时用128字节分块传输效率更高
  packetSize = sizeBlk >= PACKET_1K_SIZE ? PACKET_1K_SIZE : PACKET_SIZE;
  size = sizeBlk < packetSize ? sizeBlk :packetSize;

  //添加帧头
  if (packetSize == PACKET_1K_SIZE)
  {
     data[0] = STX;
  }
  else
  {
     data[0] = SOH;
  }

  //包序号
  data[1] = pktNo;

  //反包号
  data[2] = (~pktNo);

  //将数据指针赋值给缓存变量
  file_ptr = SourceBuf;
  
  /* Filename packet has valid data */

  //在数据包中填入对应的数据
  for (i = PACKET_HEADER; i < size + PACKET_HEADER;i++)
  {
     data[i] = *file_ptr++;
  }

  //若实际有效数据长度小于构建的数据包大小
  if ( size  <= packetSize)
  {
    //在填完有效数据后填入0x1A
    for (i = size + PACKET_HEADER; i < packetSize + PACKET_HEADER; i++)
    {
      data[i] = 0x1A; /* EOF (0x1A) or 0x00 */
    }
  }
}

/**
  * @brief  Update CRC16 for input byte
  * @param  CRC input value 
  * @param  input byte
  * @retval None
  */

uint16_t UpdateCRC16(uint16_t crcIn, uint8_t byte)
{
  uint32_t crc = crcIn;
  uint32_t in = byte | 0x100;

  do
  {
    crc <<= 1;
    in <<= 1;
    if(in & 0x100)
      ++crc;
    if(crc & 0x10000)
      crc ^= 0x1021;
  }
  
  while(!(in & 0x10000));

  return crc & 0xffffu;
}


/**
  * @brief  Cal CRC16 for YModem Packet
  * @param  data
  * @param  length
  * @retval None
  */
uint16_t Cal_CRC16(const uint8_t* data, uint32_t size)
{
  //CRC初始值，对应UpdateCRC16中的初始值0
  uint32_t crc = 0;

  //计算数据结束地址
  const uint8_t* dataEnd = data+size;

  //遍历所有数据字节，逐字节更新CRC
  while(data < dataEnd)
    crc = UpdateCRC16(crc, *data++);
 
  //额外对两个0x00字节计算CRC（协议定制要求）
  crc = UpdateCRC16(crc, 0);
  crc = UpdateCRC16(crc, 0);

  //返回CRC校验结果
  return crc&0xffffu;
}

/**
  * @brief  Cal Check sum for YModem Packet
  * @param  data
  * @param  length
  * @retval None
  */

//累加和校验
uint8_t CalChecksum(const uint8_t* data, uint32_t size)
{
  uint32_t sum = 0;
  const uint8_t* dataEnd = data+size;

  while(data < dataEnd )
    sum += *data++;

  return (sum & 0xffu);
}

/**
  * @brief  Transmit a data packet using the ymodem protocol
  * @param  data
  * @param  length
  * @retval None
  */
void Ymodem_SendPacket(uint8_t *data, uint16_t length)
{
  uint16_t i;
  i = 0;
  while (i < length)
  {
    Send_Byte(data[i]);
    i++;
  }
}

/**
  * @brief  Transmit a file using the ymodem protocol
  * @param  buf: Address of the first byte
  * @retval The size of the file
  */
uint8_t Ymodem_Transmit (uint8_t *buf, const uint8_t* sendFileName, uint32_t sizeFile)
{
  
  uint8_t packet_data[PACKET_1K_SIZE + PACKET_OVERHEAD];
  uint8_t filename[FILE_NAME_LENGTH];
  uint8_t *buf_ptr, tempCheckSum;
  uint16_t tempCRC;
  uint16_t blkNumber;
  uint8_t receivedC[2], CRC16_F = 0, i;
  uint32_t errors, ackReceived, size = 0, pktSize;

  //初始化错误计数值与应答标志位
  errors = 0;
  ackReceived = 0;

  //文件名拷贝
  for (i = 0; i < (FILE_NAME_LENGTH - 1); i++)
  {
    filename[i] = sendFileName[i];
  }

  //开启CRC校验
  CRC16_F = 1;
    
  /* Prepare first block */
  //处理起始帧
  Ymodem_PrepareIntialPacket(&packet_data[0], filename, &sizeFile);
  
  do 
  {
    /* Send Packet */
    //发送起始帧
    Ymodem_SendPacket(packet_data, PACKET_SIZE + PACKET_HEADER);

    /* Send CRC or Check Sum based on CRC16_F */
    if (CRC16_F)
    {
      //CRC校验
       tempCRC = Cal_CRC16(&packet_data[3], PACKET_SIZE);

       //先发送高八位
       Send_Byte(tempCRC >> 8);

       //在发送低八位
       Send_Byte(tempCRC & 0xFF);
    }

    //使用校验和
    else
    {
       tempCheckSum = CalChecksum (&packet_data[3], PACKET_SIZE);
       Send_Byte(tempCheckSum);
    }
  
    /* Wait for Ack and 'C' */
    if (Receive_Byte(&receivedC[0], 10000) == 0)  
    {
      if (receivedC[0] == ACK)
      { 
        /* Packet transferred correctly */
        ackReceived = 1;
      }
    }
    else
    {
      //超时/无应答，错误计数+1
      errors++;
    }
  }while (!ackReceived && (errors < 0x0A));       //没接收到应答，错误计数>=10
  
  //错误计数超出上线，直接返回错误次数
  if (errors >=  0x0A)
  {
    return errors;
  }

  //指向待发送数据起始地址
  buf_ptr = buf;

  //剩余待发送文件大小
  size = sizeFile;

  //数据块编号从1开始
  blkNumber = 0x01;

  /* Here 1024 bytes package is used to send the packets */
  
  
  /* Resend packet if NAK  for a count of 10 else end of communication */
  while (size)
  {
    /* Prepare next packet */
    Ymodem_PreparePacket(buf_ptr, &packet_data[0], blkNumber, size);
    ackReceived = 0;
    receivedC[0]= 0;
    errors = 0;
    do
    {
      /* Send next packet */
      if (size >= PACKET_1K_SIZE)
      {
        pktSize = PACKET_1K_SIZE;
       
      }
      else
      {
        pktSize = PACKET_SIZE;
      }

      //发送数据包
      Ymodem_SendPacket(packet_data, pktSize + PACKET_HEADER);
      /* Send CRC or Check Sum based on CRC16_F */
      /* Send CRC or Check Sum based on CRC16_F */
      if (CRC16_F)
      {
         tempCRC = Cal_CRC16(&packet_data[3], pktSize);
         Send_Byte(tempCRC >> 8);
         Send_Byte(tempCRC & 0xFF);
      }
      else
      {
        tempCheckSum = CalChecksum (&packet_data[3], pktSize);
        Send_Byte(tempCheckSum);
      }
      
      /* Wait for Ack */
      if ((Receive_Byte(&receivedC[0], 100000) == 0)  && (receivedC[0] == ACK))
      {
        ackReceived = 1;
        
        //还有剩余数据：更新发送进度
        if (size > pktSize)
        {
           //指针后移，指向下一包数据
           buf_ptr += pktSize;
           
           //剩余数据减少
           size -= pktSize;

           //数据块编号不能超过Flash最大块数，超过则报错
           if (blkNumber == (USER_FLASH_SIZE/1024))
           {
             return 0xFF; /*  error */
           }

           //没超过则令块数++
           else
           {
              blkNumber++;
           }
        }

        //没有剩余数据，说明此时是最后一包数据
        else
        {
          //指针后移
          buf_ptr += pktSize;

          //没有剩余数据
          size = 0;
        }
      }
      else
      {
        errors++;
      }
    }while(!ackReceived && (errors < 0x0A));
    /* Resend packet if NAK  for a count of 10 else end of communication */
    
    if (errors >=  0x0A)
    {
      return errors;
    }
    
  }
  ackReceived = 0;
  receivedC[0] = 0x00;
  errors = 0;
  do 
  {
    Send_Byte(EOT);
    /* Send (EOT); */
    /* Wait for Ack */
    if ((Receive_Byte(&receivedC[0], 10000) == 0)  && receivedC[0] == ACK)
    {
      ackReceived = 1;  
    }
    else
    {
      errors++;
    }
  }while (!ackReceived && (errors < 0x0A));
    
  if (errors >=  0x0A)
  {
    return errors;
  }
  
  /* Last packet preparation */
  ackReceived = 0;
  receivedC[0] = 0x00;
  errors = 0;

  packet_data[0] = SOH;
  packet_data[1] = 0;
  packet_data [2] = 0xFF;

  for (i = PACKET_HEADER; i < (PACKET_SIZE + PACKET_HEADER); i++)
  {
     packet_data [i] = 0x00;
  }
  
  do 
  {
    /* Send Packet */
    Ymodem_SendPacket(packet_data, PACKET_SIZE + PACKET_HEADER);

    /* Send CRC or Check Sum based on CRC16_F */
    tempCRC = Cal_CRC16(&packet_data[3], PACKET_SIZE);
    Send_Byte(tempCRC >> 8);
    Send_Byte(tempCRC & 0xFF);
  
    /* Wait for Ack and 'C' */
    if (Receive_Byte(&receivedC[0], 10000) == 0)  
    {
      if (receivedC[0] == ACK)
      { 
        /* Packet transferred correctly */
        ackReceived = 1;
      }
    }
    else
    {
        errors++;
    }
  }while (!ackReceived && (errors < 0x0A));

  /* Resend packet if NAK  for a count of 10  else end of communication */
  if (errors >=  0x0A)
  {
    return errors;
  }  
  
  do 
  {
    Send_Byte(EOT);
    /* Send (EOT); */
    /* Wait for Ack */
    if ((Receive_Byte(&receivedC[0], 10000) == 0)  && receivedC[0] == ACK)
    {
      ackReceived = 1;  
    }
    else
    {
      errors++;
    }
  }while (!ackReceived && (errors < 0x0A));

  if (errors >=  0x0A)
  {
    return errors;
  }
  return 0; /* file transmitted successfully */
}

/**
  * @}
  */

/*******************(C)COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
