#include "banzi.h"
#include "gd32f10x_rcu.h"
#include "gd32f10x_gpio.h"
#include "gd32f10x_usart.h"
#include "gd32f10x_timer.h"
#include <string.h>
#include <stdint.h>

#define RX_BUF_SIZE 256

char   rx_buffer[RX_BUF_SIZE];
uint16_t rx_index = 0;

// 串口3 (PC10=TX, PC11=RX) @115200, 配置 & 中断接收
void UART3_Init(void) {
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_UART3);
    gpio_init(GPIOC, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
    gpio_init(GPIOC, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
    usart_deinit(UART3);
    usart_baudrate_set(UART3, 115200U);
    usart_word_length_set(UART3, USART_WL_8BIT);
    usart_stop_bit_set(UART3, USART_STB_1BIT);
    usart_parity_config(UART3, USART_PM_NONE);
    usart_receive_config(UART3, USART_RECEIVE_ENABLE);
    usart_transmit_config(UART3, USART_TRANSMIT_ENABLE);
    usart_enable(UART3);
	  usart_interrupt_enable(UART3, USART_INT_RBNE);
    nvic_irq_enable(UART3_IRQn, 1, 0);
}


// 串口0 (PA9=TX, PA10=RX) @115200 ，用于转发
void USART0_Init(void) {
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART0);
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);

    usart_deinit(USART0);
    usart_baudrate_set(USART0, 115200U);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_enable(USART0);
}

// TIM2 简单延时
void Timer2_Init(void) {
    rcu_periph_clock_enable(RCU_TIMER2);
    timer_deinit(TIMER2);
    timer_prescaler_config(TIMER2, 8000 - 1, TIMER_PSC_RELOAD_UPDATE);
    timer_autoreload_value_config(TIMER2, 1000 - 1);
    timer_update_event_enable(TIMER2);
    timer_interrupt_disable(TIMER2, TIMER_INT_UP);
    timer_enable(TIMER2);
}

void delay_1s(void) {
    timer_counter_value_config(TIMER2, 0);
    timer_flag_clear(TIMER2, TIMER_FLAG_UP);
    while (!timer_flag_get(TIMER2, TIMER_FLAG_UP));
}

// 串口0 发字符串
void Sendstring0(const char* s) {
    while (*s) {
        usart_data_transmit(USART0, *s++);
        while (usart_flag_get(USART0, USART_FLAG_TBE) == RESET);
        while (usart_flag_get(USART0, USART_FLAG_TC ) == RESET);
    }
}

// 通过 UART3 发一帧二进制命令
void Sendstring3(const char* s) {
    while (*s) {
        usart_data_transmit(UART3, *s++);
        while (usart_flag_get(UART3, USART_FLAG_TBE) == RESET);
        while (usart_flag_get(UART3, USART_FLAG_TC ) == RESET);
    }
}

void UART3_IRQHandler(void) {
    if (usart_flag_get(UART3, USART_FLAG_RBNE)) {
        char c = usart_data_receive(UART3);
        // 直接逐字发到 PC
        usart_data_transmit(USART0, c);
        while (!usart_flag_get(USART0, USART_FLAG_TBE));
    }
}

// USART3 中断：收到一行（遇 \r 或 \n）就整行发给 PC
//void UART3_IRQHandler(void) {
//    if (usart_interrupt_flag_get(UART3, USART_INT_FLAG_RBNE) != RESET) {
//        char c = usart_data_receive(UART3);
//        if (c == '\r' || c == '\n') {
//            rx_buffer[rx_index] = '\0';
//            Sendstring0(rx_buffer);
//            Sendstring0("\r\n");
//            rx_index = 0;
//        } else if (rx_index < RX_BUF_SIZE - 1) {
//            rx_buffer[rx_index++] = c;
//        }
//    }
//}
