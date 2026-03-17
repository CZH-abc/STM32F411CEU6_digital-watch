#include "HrAlgorythm.h"

//数据队列，时间队列，心率队列
Queue datas;
Queue times;
Queue HR_List;

//队列初始化
void HR_AlgoInit(void)
{
	initQueue(&datas);
	initQueue(&times);
	initQueue(&HR_List);
}

//计算平均值
uint8_t Hr_Ave_Filter(uint32_t *Hrlist,uint8_t lenth)		//计算均值
{
	uint32_t ave=0;
	uint8_t i;
	for(i=0;i<lenth;i++)
	{
		ave+=Hrlist[i];
	}
	ave=ave/lenth;
	return ave;
}

//计算最终心率
uint16_t HR_Calculate(uint16_t present_dat,uint32_t present_time)
{
	static uint16_t peak_time[]={0,0};    //[0]储存上次的时间,[1]储存上上次时间
	
	//心率
	uint16_t HR;

	//判断队列是否为满，若满则出队一个元素
	if(isQueueFull(&datas)){dequeue(&datas);}
	if(isQueueFull(&times)){dequeue(&times);}
	if(isQueueFull(&HR_List)){dequeue(&HR_List);}
	
	//将当前数据与时间戳入队
	enqueue(&datas,present_dat);
	enqueue(&times,present_time);
	
	//峰值检测，若在数据队列中间的数据最大，则找到所需要的数据
	if((datas.data[3]>=datas.data[2]) && (datas.data[3]>=datas.data[1]) && (datas.data[3]>datas.data[0]) 
		&& (datas.data[3]>=datas.data[4]) && (datas.data[3]>=datas.data[5]) && (datas.data[3]>datas.data[6]))   
	{
		//限定范围
		if((times.data[3] - peak_time[0])>425)
		{
			//更新时间
			peak_time[1] = peak_time[0];
			peak_time[0] = times.data[3];

			//计算心率，并将其入队
			enqueue(&HR_List,60000/(peak_time[0]-peak_time[1]));

			//如果心率队列最后一位有数据，则计算均值并返回
			if(HR_List.data[6]!=0){HR=Hr_Ave_Filter(HR_List.data,7);}
			
			
			return HR;
		}
	}
}

