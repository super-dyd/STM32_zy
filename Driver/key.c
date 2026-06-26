#include "key.h"
#include "SYSTEM/delay/delay.h"

/***********************************************************************
 * 函 数 名：key_init
 * 功能描述：按键初始化，配置4个按键为输入模式
 * 说    明：KEY0/1/2 上拉输入（按下=0）
 *           WKUP    下拉输入（按下=1）
 ***********************************************************************/
void key_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;  // GPIO配置结构体

    /* 开启所有按键的时钟 */
    KEY0_GPIO_CLK_ENABLE();
    KEY1_GPIO_CLK_ENABLE();
    KEY2_GPIO_CLK_ENABLE();
    WKUP_GPIO_CLK_ENABLE();

    /* -------- KEY0 配置：上拉输入模式 -------- */
    gpio_init_struct.Pin = KEY0_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_INPUT;
    gpio_init_struct.Pull = GPIO_PULLUP;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(KEY0_GPIO_PORT, &gpio_init_struct);

    /* -------- KEY1 配置：上拉输入模式 -------- */
    gpio_init_struct.Pin = KEY1_GPIO_PIN;
    HAL_GPIO_Init(KEY1_GPIO_PORT, &gpio_init_struct);

    /* -------- KEY2 配置：上拉输入模式 -------- */
    gpio_init_struct.Pin = KEY2_GPIO_PIN;
    HAL_GPIO_Init(KEY2_GPIO_PORT, &gpio_init_struct);

    /* -------- WKUP 配置：下拉输入模式 -------- */
    gpio_init_struct.Pin = WKUP_GPIO_PIN;
    gpio_init_struct.Pull = GPIO_PULLDOWN;  // 只有这个按键是下拉
    HAL_GPIO_Init(WKUP_GPIO_PORT, &gpio_init_struct);
}

/***********************************************************************
 * 函 数 名：key_scan
 * 功能描述：按键扫描函数，读取哪个按键被按下
 * 输入参数：mode=0 不支持连按 mode=1 支持连按
 * 返 回 值：按键编号  KEY0_PRES / KEY1_PRES / KEY2_PRES / WKUP_PRES
 ***********************************************************************/
uint8_t key_scan(uint8_t mode)
{
    static uint8_t key_up = 1;  // 按键状态标志，1=松开
    uint8_t keyval = 0;         // 保存按键值

    if (mode == 1)
    {
        key_up = 1;  // 支持连续按
    }

    /* 判断是否有按键按下 */
    if (key_up == 1 && (KEY0 == 0 || KEY1 == 0 || KEY2 == 0 || WK_UP == 1))
    {
        delay_ms(10);  // 消抖：延时10ms，避开按键机械抖动
        key_up = 0;    // 标志为已经按下

        /* 判断具体是哪个按键 */
        if (KEY0 == 0)  keyval = KEY0_PRES;
        if (KEY1 == 0)  keyval = KEY1_PRES;
        if (KEY2 == 0)  keyval = KEY2_PRES;
        if (WK_UP == 1) keyval = WKUP_PRES;
    }
    /* 所有按键都松开了 */
    else if (KEY0 == 1 && KEY1 == 1 && KEY2 == 1 && WK_UP == 0)
    {
        key_up = 1;
    }

    return keyval;  // 返回按键值
}