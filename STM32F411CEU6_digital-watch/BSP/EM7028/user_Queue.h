#ifndef __user_Queue_H
#define __user_Queue_H

#define QUEUE_SIZE  7

#include "main.h"
#include "stdbool.h"
#include "stdio.h"


typedef struct {
	int8_t front;
	int8_t rear;
	int8_t size;
	uint32_t data[QUEUE_SIZE];
}Queue;				//队列结构体

void initQueue(Queue *queue);
bool isQueueEmpty(Queue *queue);
bool isQueueFull(Queue *queue);
void enqueue(Queue *queue,unsigned long item);
uint32_t dequeue(Queue *queue);

#endif
