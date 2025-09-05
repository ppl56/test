#ifndef BANZI_H
#define BANZI_H

#include "gd32f10x.h"
#include <stdint.h>

// 硬件引脚定义

#define BUZ_PIN        GPIO_PIN_7
#define BUZ_PORT       GPIOB

#define RELAY_PIN      GPIO_PIN_8
#define RELAY_PORT     GPIOA

// 外设初始化
void UART3_Init(void);
void USART0_Init(void);

void Timer2_Init(void);

// 延时：等待 TIM2 更新标志→1 秒
void delay_1s(void);

//void SendChar(char t);

void Sendstring3(const char* str);
void Sendstring0(const char* str);
void ConfigScanner(void);

//void Dcbus_SendTest(void);
#endif // BANZI_H
