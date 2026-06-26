#include "beep.h"

void beep_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;   /* 定义一个GPIO配置变量 */
    
    BEEP_GPIO_CLK_ENABLE();              /* 打开 PF 口的时钟！必须开！ */

    gpio_init_struct.Pin = BEEP_GPIO_PIN;       /* 配置引脚：PF8 */
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;/* 模式：推挽输出 */
    gpio_init_struct.Pull = GPIO_PULLUP;        /* 上拉（不影响蜂鸣器） */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH; /* 速度：高速 */
    
    HAL_GPIO_Init(BEEP_GPIO_PORT, &gpio_init_struct); /* 把配置写入硬件 */

    BEEP(0); /* 初始化完成后，关闭蜂鸣器 */
}