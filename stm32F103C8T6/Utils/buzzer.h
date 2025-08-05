#ifndef __BUZZER_H__
#define __BUZZER_H__

#include "stm32f10x.h"

// 初始化蜂鸣器
void Buzzer_Init(void);

// 控制蜂鸣器（1=开启，0=关闭）
void Buzzer_Control(uint8_t state);

// 蜂鸣器报警（指定持续时间，单位：ms）
void Buzzer_Alarm(uint32_t duration_ms);

#endif // __BUZZER_H__
