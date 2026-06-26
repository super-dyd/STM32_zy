#ifndef __OLED_H
#define __OLED_H
#include "stm32f4xx_hal.h"
#include "stdio.h"

// 软件模拟I2C引脚，对应你的接线：SDA=PB0 SCL=PB1
#define OLED_SCL_PIN       GPIO_PIN_1
#define OLED_SCL_PORT      GPIOB
#define OLED_SDA_PIN       GPIO_PIN_0
#define OLED_SDA_PORT      GPIOB

// OLED屏幕I2C地址，你的模块背面印0X78
#define OLED_ADDR          0x78

// 引脚高低电平控制宏
#define OLED_SCL_H    HAL_GPIO_WritePin(OLED_SCL_PORT,OLED_SCL_PIN,GPIO_PIN_SET)
#define OLED_SCL_L    HAL_GPIO_WritePin(OLED_SCL_PORT,OLED_SCL_PIN,GPIO_PIN_RESET)
#define OLED_SDA_H    HAL_GPIO_WritePin(OLED_SDA_PORT,OLED_SDA_PIN,GPIO_PIN_SET)
#define OLED_SDA_L    HAL_GPIO_WritePin(OLED_SDA_PORT,OLED_SDA_PIN,GPIO_PIN_RESET)

// 函数声明
void OLED_I2C_GPIO_Init(void);
void OLED_Write_Cmd(uint8_t cmd);
void OLED_Write_Data(uint8_t data);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_ShowString(uint8_t x,uint8_t y,char *str,uint8_t size);
void OLED_ShowNum(uint8_t x,uint8_t y,uint32_t num,uint8_t len,uint8_t size);

uint32_t OLED_Pow(uint8_t m,uint8_t n);
void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t chr,uint8_t size);

extern uint8_t OLED_GRAM[128][8];
#endif