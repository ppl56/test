#ifndef PINGMU_H
#define PINGMU_H
#include <stdint.h>
/* 初始化 HMI TTL 串口中断和 1 Hz 定时器 */
//void Pingmu_Init(void);
/* 主循环调用：更新传感器值缓存，并每秒阻塞一次 */
void Pingmu_Loop(void);
void Dcbus_SendReg(uint16_t addr, uint16_t val);
void Dcbus_ParseRxFrame(void);
#endif /* PINGMU_H */
