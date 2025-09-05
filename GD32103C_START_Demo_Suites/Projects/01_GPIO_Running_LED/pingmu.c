#include "pingmu.h"
#include "banzi.h"            // SLAVE_ID, DEC_REG, RAW_REG, readRegister()
#include "gd32f10x_usart.h"
#include "gd32f10x_timer.h"
#include <math.h>
#include <stdint.h>
#include "yalibiao.h"

/*———— DCBUS 协议宏 ————*/
#define DCBUS_HDR1       0xAA     	/* 帧头高字节 */
#define DCBUS_HDR2       0x55     	/* 帧头低字节 */
#define DCBUS_STATION    0x00     	/* 站号（屏幕里设置的站号） */
#define DCBUS_LEN_WRITE  0x07    	  /* MCU写屏幕寄存器值指令长度 */
#define DCBUS_LEN_READ   0x08    		/* MCU读屏幕寄存器值指令长度 */
#define DCBUS_CMD_WRITE  0xF1    		/* 功能码：写单寄存器 */
#define DCBUG_CMD_READ   0xF2    		/* 功能码：读单寄存器 */
#define REG_VAL          0x1007U 		/* 屏幕 LW1007：实际压力 */
#define REG1_VAL         0x1032U 		/* 屏幕 LW1032：实际压力 */

#define REG_ALM          0x1012U    /* 报警 LW1012：气阀控制 */

/*————串口接收 宏 ————*/
#define RX_FRAME_SIZE 12U

/*————串口接收 标志位 ————*/
int screen_flag = 0; 
static volatile uint8_t  rx_frame[RX_FRAME_SIZE];
static volatile uint8_t  rx_idx    = 0;
static volatile uint8_t  rx_ready  = 0;

void UART3_IRQHandler(void)
{
    if (usart_flag_get(UART3, USART_FLAG_RBNE)) {
        uint8_t data = usart_data_receive(UART3);
        rx_frame[rx_idx++] = data;
        if (rx_idx >= RX_FRAME_SIZE) {
            rx_idx = 0;
            rx_ready = 1;
        }
    }
}

/**
 * @brief  计算 DCBUS（Modbus RTU）CRC16（多项式 0xA001）
 * @param  buf: 指向要校验的区域（从“站号”开始）
 * @param  len: 字节数
 * @retval 16 位校验值
 */

static uint16_t Dcbus_CRC16(const uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF;
	  uint16_t i;
	  uint8_t j;
    for ( i = 0; i < len; i++) {
        crc ^= buf[i];
        for ( j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc = (crc >> 1);
            }
        }
    }
    return crc;
}

/**
 * @brief  读：通过 UART3 接收一帧屏幕“寄存器”命令到MCU
 *         格式：AA 55 SS LL F2 AA BB CC DD EE CRC_L CRC_H
 * @param  CC=rx_frame[7]没用上
 * @param  
 */
void Dcbus_ParseRxFrame(void)
{
    uint16_t crc_cal;
    uint16_t crc_rx;
    uint8_t  cmd1;
    uint8_t  cmd2;
    uint16_t data_val;

    if (!rx_ready) {
        return;
    }
    rx_ready = 0;

    if (rx_frame[0] == DCBUS_HDR1 && rx_frame[1] == DCBUS_HDR2 &&
        rx_frame[2] == DCBUS_STATION && rx_frame[3] == DCBUS_LEN_READ &&
        rx_frame[4] == DCBUG_CMD_READ) {

        /* CRC 校验 */
        crc_cal = Dcbus_CRC16((uint8_t *)&rx_frame[2], 8);
        crc_rx  = ((uint16_t)rx_frame[11] << 8) | rx_frame[10];
        if (crc_cal != crc_rx) {
            return;   // CRC 不一致
        }

        cmd1 = rx_frame[5];
        cmd2 = rx_frame[6];        
        data_val = ((uint16_t)rx_frame[8] << 8) | rx_frame[9];

         if (cmd1 == 0x10 && cmd2 == 0x11 && data_val == 0x0001) {
            screen_flag = 1;  // 表示 10 11 命令
        }else if (cmd1 == 0x10 && cmd2 == 0x33 && data_val == 0x0001) {
            screen_flag = 2;  // 表示 10 33 命令
        } 
				else if (cmd1 == 0x10 && cmd2 == 0x12 && data_val ==0x0001)
				{
					 screen_flag = 3;
				}
				else if (cmd1 == 0x10 && cmd2 == 0x12 && data_val ==0x0000)
				{
					 screen_flag = 4;
				}
				
    }
}

/**
 * @brief  通过 UART3 发送一帧“写寄存器”命令到屏幕
 *         格式：AA 55 SS LL F1 AA BB DD EE CRC_L CRC_H
 * @param  addr: 寄存器地址（0x1007）
 * @param  val : 写入值
 */
void Dcbus_SendReg(uint16_t addr, uint16_t val)
{
    uint8_t  frame[11], i;
    uint16_t crc;

    /* 1. 构造帧头 + 站号 + 长度 */
    frame[0] = DCBUS_HDR1;
    frame[1] = DCBUS_HDR2;
    frame[2] = DCBUS_STATION;
    frame[3] = DCBUS_LEN_WRITE;

    /* 2. 功能码 + 地址 + 数据 */
    frame[4] = DCBUS_CMD_WRITE;
    frame[5] = (uint8_t)(addr >> 8);
    frame[6] = (uint8_t)(addr & 0xFF);
    frame[7] = (uint8_t)(val >> 8);
    frame[8] = (uint8_t)(val & 0xFF);

    /* 3. CRC16（对 frame[2] 开始的 7 字节进行校验） */
    crc = Dcbus_CRC16(&frame[2], DCBUS_LEN_WRITE);
    frame[9]  = (uint8_t)(crc & 0xFF);
    frame[10] = (uint8_t)(crc >> 8);

    /* 4. 串口逐字节发送 */
    for (i = 0; i < sizeof(frame); i++) {
        usart_data_transmit(UART3, frame[i]);
        while (!usart_flag_get(UART3, USART_FLAG_TC));
    }
}

/**
 * @brief  主循环调用：每秒读一次 RS?485 压力传感器，算压力，写到屏 LW1007
 */
void Pingmu_Loop(void)
{
    uint16_t dec, raw;
    float pressure;

	  /* 先解析串口接收到的帧，更新 screen_flag */
		Relay_Init();
    Dcbus_ParseRxFrame();

    /* 如果还没收到屏幕的启动命令，就直接返回，可根据需要调整 */
    if (screen_flag == 0) {
        return;
    }
		
    /* 每秒采样一次 */
    //delay_1s();

    /* 1) 通过 RS?485 读 DEC/RAW */
    dec = readRegister(SLAVE_ID, DEC_REG);
    raw = readRegister(SLAVE_ID, RAW_REG);

    /* 2) 计算物理压力值（保留两位小数） */
    if (dec == 0xFFFF || raw == 0xFFFF) {
        /* 读取失败，写 0 */
        pressure = 0;
    } else {
        pressure = raw / powf(10.0f, (float)dec);
        /* 乘 100 转成整数 */
       // pval = (uint16_t)(pressure * 100.0f + 0.5f);
			    /* 3) 发给屏幕 LW1007 */
    }
			if(screen_flag == 1) Dcbus_SendReg(REG_VAL, pressure);
			if(screen_flag == 2) Dcbus_SendReg(REG1_VAL, pressure);
		  if(screen_flag == 3) gpio_bit_set(RELAY_PORT, RELAY_PIN);
			if(screen_flag == 4) gpio_bit_reset(RELAY_PORT, RELAY_PIN);

}
