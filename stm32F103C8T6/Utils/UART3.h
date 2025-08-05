// UART3.h	WIFI
#ifndef __UART3_H__
#define __UART3_H__

#include "stm32f10x.h"
#include "freertos.h"
#include "queue.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

extern QueueHandle_t queue_esp01s;

void USART3_Init(void);
void USART3_SendByte(uint8_t Byte);
void printf3(char *format, ...);

#endif
