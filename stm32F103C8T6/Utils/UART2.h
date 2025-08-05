// UART2.h	蓝牙
#ifndef __UART2_H__
#define __UART2_H__

#include "stm32f10x.h"
#include "freertos.h"
#include "queue.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

extern QueueHandle_t queue_hc05;

void USART2_Init(void);
void USART2_SendByte(uint8_t Byte);
void printf2(char *format, ...);

#endif
