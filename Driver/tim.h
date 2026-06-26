#ifndef __TIM_H
#define __TIM_H

#include "stm32f4xx_hal.h"

extern uint8_t g_hour;
extern uint8_t g_minute;
extern uint8_t g_second;

void tim2_int_init(uint16_t psc, uint16_t arr);

#endif