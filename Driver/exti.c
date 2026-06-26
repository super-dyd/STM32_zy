#include "exti.h"
#include "SYSTEM/sys/sys.h"
#include "SYSTEM/delay/delay.h"
#include "led.h"
#include "beep.h"
#include "key.h"

extern uint8_t g_mode;
extern uint8_t g_key_pressed;
extern uint8_t g_key_value;

void KEY0_INT_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(KEY0_INT_GPIO_PIN);
    __HAL_GPIO_EXTI_CLEAR_IT(KEY0_INT_GPIO_PIN);
}

void KEY1_INT_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(KEY1_INT_GPIO_PIN);
    __HAL_GPIO_EXTI_CLEAR_IT(KEY1_INT_GPIO_PIN);
}

void KEY2_INT_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(KEY2_INT_GPIO_PIN);
    __HAL_GPIO_EXTI_CLEAR_IT(KEY2_INT_GPIO_PIN);
}

void WKUP_INT_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(WKUP_INT_GPIO_PIN);
    __HAL_GPIO_EXTI_CLEAR_IT(WKUP_INT_GPIO_PIN);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    delay_ms(20);
    
    switch(GPIO_Pin)
    {
        case KEY0_INT_GPIO_PIN:
            if (KEY0 == 0)
            {
                if (g_mode == 3)
                {
                    g_mode = 0;
                }
                else if (g_mode == 1)
                {
                    g_key_value = KEY0_PRES;
                    g_key_pressed = 1;
                }
            }
            break;
            
        case KEY1_INT_GPIO_PIN:
            if (KEY1 == 0)
            {
                if (g_mode == 3)
                {
                    g_mode = 1;
                }
                else if (g_mode == 1)
                {
                    g_key_value = KEY1_PRES;
                    g_key_pressed = 1;
                }
            }
            break;
            
        case KEY2_INT_GPIO_PIN:
            if (KEY2 == 0)
            {
                if (g_mode == 3)
                {
                    g_mode = 2;
                }
                else if (g_mode == 1)
                {
                    g_key_value = KEY2_PRES;
                    g_key_pressed = 1;
                }
            }
            break;
            
        case WKUP_INT_GPIO_PIN:
            if (WK_UP == 1)
            {
                if (g_mode == 1 || g_mode == 2)
                {
                    g_key_value = WKUP_PRES;
                    g_key_pressed = 1;
                }
            }
            break;
            
        default : break;
    }
}

// 外部中断初始化：配置GPIO中断模式 + NVIC中断优先级与使能
void extix_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;
    key_init(); // 初始化按键底层GPIO

    // 配置KEY0：下降沿触发、内部上拉
    gpio_init_struct.Pin = KEY0_INT_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_IT_FALLING;
    gpio_init_struct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY0_INT_GPIO_PORT, &gpio_init_struct);

    // 配置KEY1：下降沿触发、内部上拉
    gpio_init_struct.Pin = KEY1_INT_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_IT_FALLING;
    gpio_init_struct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY1_INT_GPIO_PORT, &gpio_init_struct);
    
    // 配置KEY2：下降沿触发、内部上拉
    gpio_init_struct.Pin = KEY2_INT_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_IT_FALLING;
    gpio_init_struct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY2_INT_GPIO_PORT, &gpio_init_struct);
    
    // 配置WKUP按键：上升沿触发、内部下拉
    gpio_init_struct.Pin = WKUP_INT_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_IT_RISING;
    gpio_init_struct.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(WKUP_INT_GPIO_PORT, &gpio_init_struct);

    // NVIC配置：设置抢占优先级、子优先级，使能中断通道
    HAL_NVIC_SetPriority(KEY0_INT_IRQn, 0, 2);
    HAL_NVIC_EnableIRQ(KEY0_INT_IRQn);

    HAL_NVIC_SetPriority(KEY1_INT_IRQn, 1, 2);
    HAL_NVIC_EnableIRQ(KEY1_INT_IRQn);
    
    HAL_NVIC_SetPriority(KEY2_INT_IRQn, 2, 2);
    HAL_NVIC_EnableIRQ(KEY2_INT_IRQn);

    HAL_NVIC_SetPriority(WKUP_INT_IRQn, 3, 2);
    HAL_NVIC_EnableIRQ(WKUP_INT_IRQn);
}