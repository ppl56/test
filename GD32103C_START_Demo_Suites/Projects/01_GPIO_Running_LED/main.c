#include "gd32f10x.h"
#include "gd32f10x_rcu.h"
#include "gd32f10x_gpio.h"
#include "gd32f10x_usart.h"
#include "gd32f10x_timer.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "banzi.h"


int main(void) {
	//1.应该是先收到屏幕给板子发送指令才开始启动RS485
	//2.RS485读取值的函数
	//3.板子接收屏幕的各种函数进行判断，开始，暂停，阈值设置（两个不一样），采样时间设置
	//4.
//	  const char *msg = ">>> Scanner Bridge Ready <<<\r\n";
//    const char *p;
    UART3_Init();
	  USART0_Init();
    //Timer2_Init();
//		while(1){
////			Sendstring0("hello\n");
////			delay_1s();
//		}
		    // 先打个提示
    // 打印启动提示
//    for (p = msg; *p; ++p) {
//        usart_data_transmit(UART3, *p);
//        while (!usart_flag_get(UART3, USART_FLAG_TBE));
//    }


    while (1) {
        // 靠中断搬运数据
			
    }
	
}
