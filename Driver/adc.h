#ifndef __ADC_H
#define __ADC_H
#include "stm32f4xx_hal.h"

// 对外声明全局变量
extern uint16_t light_adc_val;
extern uint16_t last_light_state;

extern ADC_HandleTypeDef hadc1;

void adc_light_init(void);
uint16_t get_light_adc(void);

#endif