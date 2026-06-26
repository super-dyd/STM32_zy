#ifndef __BEEP_H
#define __BEEP_H

#include "SYSTEM/sys/sys.h"

// 蜂鸣器引脚定义
#define BEEP_GPIO_PORT                  GPIOF
#define BEEP_GPIO_PIN                   GPIO_PIN_8

// 使能 GPIOF 时钟
#define BEEP_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOF_CLK_ENABLE(); }while(0)

// 蜂鸣器控制
// BEEP(1) 响   BEEP(0) 不响
#define BEEP(x)         do{ \
    x ? HAL_GPIO_WritePin(BEEP_GPIO_PORT, BEEP_GPIO_PIN, GPIO_PIN_SET) : \
        HAL_GPIO_WritePin(BEEP_GPIO_PORT, BEEP_GPIO_PIN, GPIO_PIN_RESET); \
}while(0)

// 蜂鸣器电平翻转：响变不响、不响变响
#define BEEP_TOGGLE()   HAL_GPIO_TogglePin(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

// 蜂鸣器初始化函数声明
void beep_init(void);

#endif