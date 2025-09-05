#include "yalibiao.h"
#include "gd32f10x_usart.h"
#include "gd32f10x_gpio.h"
#include "gd32f10x_timer.h"
#include "banzi.h"
#include <stdio.h>
#include <stdint.h>
//#include <stdbool.h>
#include <math.h>


#define THRESHOLD      100.0f      // 压力阈值(要改)
// CRC16 (标准 Modbus RTU)
uint16_t Modbus_CRC16(uint8_t *buf, uint16_t len) {
    uint16_t crc = 0xFFFF, i, j;
    for (i = 0; i < len; i++) {
        crc ^= buf[i];
        for (j = 0; j < 8; j++) {
            if (crc & 1) crc = (crc >> 1) ^ 0xA001;
            else         crc >>= 1;
        }
    }
    return crc;
}

// 发请求、收 7 字节响应
uint16_t readRegister(uint8_t slave, uint16_t reg) {
    uint8_t  req[8], resp[7];
    uint16_t crc, i;
    uint32_t cnt;

    req[0] = slave;     req[1] = 0x03;
    req[2] = reg >> 8;  req[3] = reg & 0xFF;
    req[4] = 0x00;      req[5] = 0x01;
    crc    = Modbus_CRC16(req, 6);
    req[6] = crc & 0xFF; req[7] = crc >> 8;

    // 使能 RS?485 发送
    gpio_bit_set(RS485_DE_PORT, RS485_DE_PIN);
    for (i = 0; i < 8; i++) {
        usart_data_transmit(UART4, req[i]);
        while (!usart_flag_get(UART4, USART_FLAG_TBE));
    }
    while (!usart_flag_get(UART4, USART_FLAG_TC));

    // 切回接收
    gpio_bit_reset(RS485_DE_PORT, RS485_DE_PIN);

    // 接收 7 字节
    for (i = 0; i < 7; i++) {
        cnt = 0;
        while (!usart_flag_get(UART4, USART_FLAG_RBNE)) {
            if (++cnt > 1000000) return 0xFFFF;
        }
        resp[i] = usart_data_receive(UART4);
    }
    return (uint16_t)((resp[3] << 8) | resp[4]);
}

// UART4 (RS-485) @9600
void UART4_Init(void) {
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_UART4);
    gpio_init(GPIOC, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_12);
    gpio_init(GPIOD, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
    usart_deinit(UART4);
    usart_baudrate_set(UART4, 9600U);
    usart_word_length_set(UART4, USART_WL_8BIT);
    usart_stop_bit_set(UART4, USART_STB_1BIT);
    usart_parity_config(UART4, USART_PM_NONE);
    usart_receive_config(UART4, USART_RECEIVE_ENABLE);
    usart_transmit_config(UART4, USART_TRANSMIT_ENABLE);
    usart_enable(UART4);
}

// RS-485 DE 脚 (PC2)
void RS485_DE_Init(void) {
    rcu_periph_clock_enable(RCU_GPIOC);
    gpio_init(RS485_DE_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, RS485_DE_PIN);
    gpio_bit_reset(RS485_DE_PORT, RS485_DE_PIN);
}


//void readyalibiaoval(void)
//{
//    uint16_t dec, raw;
//    float pressure;
//    char buf[32];
//    int i;

//    do {
//        delay_1s();  // 延迟1秒
//        dec = readRegister(SLAVE_ID, DEC_REG);  // 读取DEC寄存器
//        raw = readRegister(SLAVE_ID, RAW_REG);  // 读取RAW寄存器
//        
//        if (dec == 0xFFFF || raw == 0xFFFF) {
//            sprintf(buf, "ERR\r\n");  // 如果读取出错，打印错误信息
//        } else {
//            pressure = raw / powf(10.0f, (float)dec);  // 计算压力
//            sprintf(buf, "pressure=%.4f\r\n", pressure);  // 格式化压力值
//        }

//        // 打印输出结果
//        for (i = 0; buf[i]; i++) {
//            usart_data_transmit(UART3, (uint8_t)buf[i]);  // 逐字符发送
//            while (!usart_flag_get(UART3, USART_FLAG_TBE));  // 等待发送完成
//        }
//        
//    } while (pressure <= THRESHOLD);  // 如果压力小于阈值则继续循环
//}
