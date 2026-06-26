#include "led.h"  /* 包含自己的头文件（必须写） */

/*
 * 函数功能：LED初始化（配置引脚模式、上下拉、速度）
 * 入口参数：无
 * 返回值：无
 */
void led_init(void)
{
    /* 定义一个GPIO初始化结构体变量
     * 用来存放：引脚号、模式、上下拉、速度等配置
     */
    GPIO_InitTypeDef gpio_init_struct;

    /* 开启LED对应GPIO的时钟
     * 时钟不开启 → 引脚无法工作
     */
    LED0_GPIO_CLK_ENABLE();  /* 使能LED0的GPIO时钟 */
    LED1_GPIO_CLK_ENABLE();  /* 使能LED1的GPIO时钟 */

    /* ------------------- 配置LED0引脚 ------------------- */
    gpio_init_struct.Pin = LED0_GPIO_PIN;                   /* 选择要配置的引脚：LED0_PIN */
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;            /* 模式：推挽输出（标准输出模式） */
    gpio_init_struct.Pull = GPIO_PULLUP;                    /* 上拉（默认高电平） */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;          /* 速度：高速 */

    /* 把上面的配置真正写入寄存器，完成LED0初始化 */
    HAL_GPIO_Init(LED0_GPIO_PORT, &gpio_init_struct);

    /* ------------------- 配置LED1引脚 ------------------- */
    /* 模式、上下拉、速度和LED0一样，不用重新赋值
     * 只需要改引脚号，再初始化一次即可
     */
    gpio_init_struct.Pin = LED1_GPIO_PIN;                  /* 选择LED1引脚 */

    /* 初始化LED1 */
    HAL_GPIO_Init(LED1_GPIO_PORT, &gpio_init_struct);

    /* 初始化完成后，默认关闭LED
     * 根据硬件接法，写1灭灯 / 写1亮灯
     */
    LED0(1);  /* 关闭LED0 */
    LED1(1);  /* 关闭LED1 */
}