#include "buzzer.h"
#include "Delay.h"
// 0表示开启 1表示关闭
// 硬件定义（根据实际连接修改）
#define BUZZER_PIN    GPIO_Pin_8
#define BUZZER_PORT   GPIOB

// 初始化蜂鸣器GPIO
void Buzzer_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能GPIO时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    // 配置GPIO为推挽输出
    GPIO_InitStructure.GPIO_Pin = BUZZER_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BUZZER_PORT, &GPIO_InitStructure);
    
    // 默认关闭蜂鸣器
    GPIO_ResetBits(BUZZER_PORT, BUZZER_PIN);
}

// 控制蜂鸣器状态
void Buzzer_Control(uint8_t state) {
    if (state) {
        GPIO_SetBits(BUZZER_PORT, BUZZER_PIN); // 开启
    } else {
        GPIO_ResetBits(BUZZER_PORT, BUZZER_PIN); // 关闭
    }
}

// 蜂鸣器报警（阻塞式，指定持续时间）
void Buzzer_Alarm(uint32_t duration_ms) {
    Buzzer_Control(0); // 开启蜂鸣器
    Delay_ms(duration_ms); // 延时
    Buzzer_Control(1); // 关闭蜂鸣器
}
