#include "test.h"

/*—— 全局变量 ——*/
volatile uint8_t  timer_flag    = 0;
volatile uint8_t  sample_idx    = 0;
volatile uint32_t debug_sec_cnt = 0;
volatile uint16_t samples[SAMPLE_COUNT];

/*—— printf 重定向到 USART0 ——*/
void debug_uart_init(void)
{
    /* 1. 使能 GPIOA、USART0 时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART0);

    /* 2. GPIO：PA9(TX) 推挽；PA10(RX) 漂浮 */
    gpio_init(DEBUG_USART_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, DEBUG_USART_TX_PIN);
    gpio_init(DEBUG_USART_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, DEBUG_USART_RX_PIN);

    /* 3. USART0 参数 */
    usart_deinit(DEBUG_USART);
    usart_baudrate_set(DEBUG_USART, 115200U);
    usart_word_length_set(DEBUG_USART, USART_WL_8BIT);
    usart_stop_bit_set(DEBUG_USART, USART_STB_1BIT);
    usart_parity_config(DEBUG_USART, USART_PM_NONE);
    usart_hardware_flow_rts_config(DEBUG_USART, USART_RTS_DISABLE);
    usart_receive_config(DEBUG_USART, USART_RECEIVE_DISABLE);
    usart_transmit_config(DEBUG_USART, USART_TRANSMIT_ENABLE);
    usart_enable(DEBUG_USART);
}

/* 重定向库 printf */
int fputc(int ch, FILE *f)
{
    usart_data_transmit(DEBUG_USART, (uint8_t)ch);
    while (!usart_flag_get(DEBUG_USART, USART_FLAG_TBE));
    return ch;
}

/*—— RS-485 + DE 初始化 ——*/
void rs485_usart1_init(void)
{
    /* 1. 使能 GPIOA、GPIOC、USART1 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_USART1);

    /* 2. PA2=TX, PA3=RX */
    gpio_init(RS485_TX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, RS485_TX_PIN);
    gpio_init(RS485_RX_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, RS485_RX_PIN);

    /* 3. DE=PC2 */
    gpio_init(RS485_DE_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, RS485_DE_PIN);
    gpio_bit_reset(RS485_DE_PORT, RS485_DE_PIN);

    /* 4. USART1 参数 */
    usart_deinit(RS485_USART);
    usart_baudrate_set(RS485_USART, 9600U);
    usart_word_length_set(RS485_USART, USART_WL_8BIT);
    usart_stop_bit_set(RS485_USART, USART_STB_1BIT);
    usart_parity_config(RS485_USART, USART_PM_NONE);
    usart_hardware_flow_rts_config(RS485_USART, USART_RTS_DISABLE);
    usart_receive_config(RS485_USART, USART_RECEIVE_ENABLE);
    usart_transmit_config(RS485_USART, USART_TRANSMIT_ENABLE);
    usart_enable(RS485_USART);
}

/*—— TIMER2 配置为 1 Hz ——*/
void timer2_config(void)
{
    rcu_periph_clock_enable(RCU_TIMER2);
    timer_deinit(TIMER2);
    timer_prescaler_config(TIMER2, 7199, TIMER_PSC_RELOAD_UPDATE);
    timer_autoreload_value_config(TIMER2, 9999);
    timer_interrupt_enable(TIMER2, TIMER_INT_UP);
    nvic_irq_enable(TIMER2_IRQn, 1, 1);
    timer_enable(TIMER2);
}

/*—— TIMER2 中断 ——*/
void TIMER2_IRQHandler(void)
{
    if (timer_interrupt_flag_get(TIMER2, TIMER_INT_FLAG_UP)) {
        timer_interrupt_flag_clear(TIMER2, TIMER_INT_FLAG_UP);
        timer_flag = 1;
    }
}

/*—— 计算 Modbus-RTU CRC16 ——*/
static uint16_t modbus_crc16(const uint8_t *buf, uint8_t len)
{
    uint16_t crc = 0xFFFF;
    uint8_t  i, j;
    for (i = 0; i < len; i++) {
        crc ^= buf[i];
        for (j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc >>= 1;
                crc ^= 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

/*—— 发 Modbus-RTU 读寄存器请求并接收 2 字节压力值 ——*/
uint16_t rs485_read_once(void)
{
    uint8_t  req[8];
    uint16_t crc;
    uint8_t  i;
    uint8_t  rsp[7];
    uint16_t val = 0;

    /* 1) 构造请求帧 */
    req[0] = MODBUS_SLAVE_ID;
    req[1] = 0x03;                           /* 读保持寄存器 */
    req[2] = (uint8_t)(MODBUS_REG_ADDR >> 8);
    req[3] = (uint8_t)(MODBUS_REG_ADDR & 0xFF);
    req[4] = (uint8_t)(MODBUS_REG_N >> 8);
    req[5] = (uint8_t)(MODBUS_REG_N & 0xFF);
    crc     = modbus_crc16(req, 6);
    req[6] = (uint8_t)(crc & 0xFF);
    req[7] = (uint8_t)(crc >> 8);

    /* 2) DE=1, 发送请求 */
    gpio_bit_set(RS485_DE_PORT, RS485_DE_PIN);
    for (i = 0; i < 8; i++) {
        usart_data_transmit(RS485_USART, req[i]);
        while (!usart_flag_get(RS485_USART, USART_FLAG_TC));
    }

    /* 3) DE=0, 切换接收 */
    gpio_bit_reset(RS485_DE_PORT, RS485_DE_PIN);

    /* 4) 接收应答 7 字节：ID FN LEN HI LO CRCL CRCH */
    for (i = 0; i < 7; i++) {
        while (!usart_flag_get(RS485_USART, USART_FLAG_RBNE));
        rsp[i] = usart_data_receive(RS485_USART);
    }

    /* 5) 验证 CRC */
    crc = modbus_crc16(rsp, 5);
    if (((uint16_t)rsp[5] | ((uint16_t)rsp[6] << 8)) == crc) {
        /* 6) 解析压力值 */
        val = ((uint16_t)rsp[3] << 8) | rsp[4];
    } else {
        /* CRC 错误时返回 0xFFFF */
        val = 0xFFFF;
    }
    return val;
}

/*—— 15 秒样本统计 ——*/
void analyze_samples(void)
{
    uint16_t mn, mx, v;
    uint32_t sum = 0;
    uint8_t  i;

    mn = mx = samples[0];
    for (i = 0; i < SAMPLE_COUNT; i++) {
        v = samples[i];
        if (v < mn) mn = v;
        if (v > mx) mx = v;
        sum += v;
    }

    /* 在这一小块里可以声明新变量 */
    {
        uint16_t avg   = (uint16_t)(sum / SAMPLE_COUNT);
        uint16_t delta = mx - mn;
        printf("15s 内: min=%u  max=%u  avg=%u  Δ=%u\r\n",
               mn, mx, avg, delta);
    }
}
