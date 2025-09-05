/************************************版权申明********************************************
**                             广州大彩光电科技有限公司
**                             http://www.gz-dc.com
**-----------------------------------文件信息--------------------------------------------
** 文件名称:   hmi_user_uart.c
** 修改时间:   2025-07-21
** 文件说明:   GD32F10x 平台串口驱动库（非 HAL）
*****************************************************************************************/

#include "hmi_user_uart.h"
#include "gd32f10x_rcu.h"
#include "gd32f10x_gpio.h"
#include "gd32f10x_usart.h"

/**
  * @brief  初始化 USART1，用于 HMI 通信
  * @param  BaudRate: 波特率
  */
void UartInit(uint32 Baudrate)
{
    /* 1) 打开 GPIOA、USART1 时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART1);

    /* 2) PA9 TX : 复用推挽输出 */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
    /* 3) PA10 RX: 浮空输入 */
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);

    /* 4) USART1 参数配置 */
    usart_deinit(USART1);
    usart_baudrate_set(USART1, Baudrate);
    usart_word_length_set(USART1, USART_WL_8BIT);
    usart_stop_bit_set(USART1, USART_STB_1BIT);
    usart_parity_config(USART1, USART_PM_NONE);
    /* 不使用硬件流控 */
    usart_hardware_flow_rts_config(USART1, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART1, USART_CTS_DISABLE);
    /* 使能收发 */
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
    usart_enable(USART1);

    /* 5) 接收中断：RBNE */
    usart_interrupt_enable(USART1, USART_INT_RBNE);
}

/**
  * @brief  向 HMI 串口发送 1 字节
  */
void SendChar(uint8_t t)
{
    usart_data_transmit(USART1, t);
    /* 等待发送缓冲区空 */
    while(RESET == usart_flag_get(USART1, USART_FLAG_TBE));
    /* 等待发送完成 */
    while(RESET == usart_flag_get(USART1, USART_FLAG_TC));
}

/**
  * @brief  向 HMI 串口发送 N 字节字符串（以 0 结尾）
  */
void SendStrings(uint8_t *str)
{
    while (*str) {
        SendChar(*str++);
    }
}
