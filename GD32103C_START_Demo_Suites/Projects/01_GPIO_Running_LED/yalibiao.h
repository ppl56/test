#ifndef YALIBIAO_H
#define YALIBIAO_H

#include <stdint.h>
//#include <stdbool.h>

#define SLAVE_ID   3U
#define DEC_REG    0x0003U  // Modbus 40004
#define RAW_REG    0x0004U  // Modbus 40005

#define RS485_DE_PORT  GPIOC
#define RS485_DE_PIN   GPIO_PIN_2
// ¼ÆËã Modbus RTU CRC16
uint16_t Modbus_CRC16(uint8_t *buf, uint16_t len);

// ¶ÁÈ¡µ¥¼Ä´æÆ÷£¬Ê§°Ü·µ»Ø 0xFFFF
uint16_t readRegister(uint8_t slave, uint16_t reg);
void UART4_Init(void);
void RS485_DE_Init(void);

//void readyalibiaoval(void);
#endif // YALIBIAO_H

