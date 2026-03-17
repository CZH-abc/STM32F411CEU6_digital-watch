#include "user_Queue.h"

void initQueue(Queue *queue)		//队列初始化
{
	queue->front=0;
	queue->rear=-1;
	queue->size=0;
}

bool isQueueEmpty(Queue *queue)		//判空
{
	return queue->size == 0;
}

bool isQueueFull(Queue *queue)		//判满
{
	return queue->size == QUEUE_SIZE;
}

void enqueue(Queue *queue,unsigned long item)		//入队
{
	if(isQueueFull(queue))
	{
		printf("队列已满，无法入队！\n");
		return;
	}
	queue->rear = (queue->rear + 1) % QUEUE_SIZE;
	queue->data[queue->rear] = item;
	queue->size ++;
}

uint32_t dequeue(Queue *queue)						//出队	
{
	if(isQueueEmpty(queue))
	{
		printf("队列为空，无法出队！\n");
		return 0;
	}
	unsigned long item = queue->data[queue->front];
	queue->front = (queue->front + 1) % QUEUE_SIZE;
	queue->size--;
	return item;
}
