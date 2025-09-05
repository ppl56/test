#ifndef TEST_H
#define TEST_H

#include "gd32f10x.h"
#include <stdio.h>

/* 样本数量 */
#define SAMPLE_COUNT            15

/* Modbus 参数 */
#define MODBUS_SLAVE_ID         1       /*!< 从机地址，根据面板切码而定 */
#define MODBUS_REG_ADDR         0x0000  /*!< 压力寄存器起始地址 */
#define MODBUS_REG_N            1       /*!< 读 1 个寄存器 */

/* 调试串口 → USART0（PA9=TX，PA10=RX） */
#define DEBUG_USART             USART0
#define DEBUG_USART_PORT        GPIOA
#define DEBUG_USART_TX_PIN      GPIO_PIN_9
#define DEBUG_USART_RX_PIN      GPIO_PIN_10

/* RS-485 → USART1（PA2=TXD，PA3=RXD）; DE → PC2 */
#define RS485_USART             UART4

#define RS485_TX_PORT           GPIOA
#define RS485_TX_PIN            GPIO_PIN_2

#define RS485_RX_PORT           GPIOA
#define RS485_RX_PIN            GPIO_PIN_3

#define RS485_DE_PORT           GPIOC
#define RS485_DE_PIN            GPIO_PIN_2

/* 状态灯 → PD7 */
#define LED_PORT                GPIOD
#define LED_PIN                 GPIO_PIN_7

/* 压力阈值 */
#define PRESSURE_LOW_THRESHOLD  100
#define PRESSURE_HIGH_THRESHOLD 2000

/* 全局变量（test.c 中定义） */
extern volatile uint8_t  timer_flag;
extern volatile uint8_t  sample_idx;
extern volatile uint32_t debug_sec_cnt;
extern volatile uint16_t samples[SAMPLE_COUNT];

/* 函数原型 */
void     debug_uart_init(void);
void     rs485_usart1_init(void);
void     timer2_config(void);
uint16_t rs485_read_once(void);
void     analyze_samples(void);

#endif /* TEST_H */
