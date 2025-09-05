/************************************版权申明********************************************
**                             广州大彩光电科技有限公司
**                             http://www.gz-dc.com
**-----------------------------------文件信息--------------------------------------------
** 文件名称:   hw_config.c
** 修改时间:   2025-07-21
** 文件说明:   GD32F10x 平台硬件初始化（替代 STM32 StdPeriph 版本）
*****************************************************************************************/

#include "hw_config.h"
#include "gd32f10x_rcu.h"
#include "gd32f10x_misc.h"

/**
  * @brief  配置系统时钟为 48MHz:
  *         - HSI (8MHz) / 2 -> 4MHz
  *         - PLL ×12        -> 48MHz
  *         AHB = SYSCLK, APB2 = AHB, APB1 = AHB/2
  */
void Set_System(void)
{
    /* 1) 复位 RCU 到出厂状态 */
    rcu_deinit();

    /* 2) 配置 AHB/APB 分频 */
    rcu_ahb_clock_config(RCU_AHB_CKSYS_DIV1);
    rcu_apb2_clock_config(RCU_APB2_CKAHB_DIV1);
    rcu_apb1_clock_config(RCU_APB1_CKAHB_DIV2);

    /* 3) 配置并使能 PLL = HSI/2 * 12 = 48MHz */
    rcu_pll_config(RCU_PLLSRC_HSI_DIV2, RCU_PLL_MUL12);
    rcu_osci_on(RCU_PLL);
    rcu_osci_stab_wait(RCU_PLL);

    /* 4) 切换系统时钟到 PLL */
    rcu_system_clock_source_set(RCU_CKSYSSRC_PLL);
    while(rcu_system_clock_source_get() != RCU_SCSS_PLL) {
        /* 等待切换完成 */
    }
}

/**
  * @brief  配置 NVIC，使能 USART1 中断
  */
void Interrupts_Config(void)
{
    /* 抢占优先级 2-bit，子优先级 2-bit */
    nvic_priority_group_set(NVIC_PRIGROUP_PRE2_SUB2);

    /* 使能 USART1 中断，抢占优先级 1，子优先级 0 */
    nvic_irq_enable(USART1_IRQn, 1U, 0U);
}
