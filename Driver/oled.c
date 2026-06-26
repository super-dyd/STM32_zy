#include "oled.h"

// 16x16数字/字母字库
static const unsigned char F16x16[] = {
0x00,0x00,0x7F,0xFC,0x03,0x80,0x03,0x80,0x03,0x80,0x03,0x80,0x03,0x80,0x7F,0xFC,
0x00,0x00,0x7F,0xFC,0xC3,0x06,0x03,0x00,0x03,0x00,0x03,0x00,0xC3,0x06,0x7F,0xFC,
0x00,0x00,0xFF,0xFE,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,
0x00,0x00,0x7F,0xFC,0xC3,0x06,0x03,0x00,0x03,0x00,0x03,0x00,0xC3,0x06,0x7F,0xFC,
0x00,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0xFF,0xFE,0x03,0x00,0x03,0x00,
0x00,0x00,0x7F,0xFC,0xC0,0x06,0xC0,0x00,0xC0,0x00,0xC0,0x00,0xC0,0x06,0x7F,0xFC,
0x00,0x00,0x7F,0xFC,0xC3,0x06,0xC3,0x00,0xC3,0x00,0xC3,0x00,0xC3,0x06,0x7C,0xFC,
0x00,0x00,0xFF,0xFE,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,
0x00,0x00,0x7F,0xFC,0xC3,0x06,0xC3,0x06,0xC3,0x06,0xC3,0x06,0xC3,0x06,0x7F,0xFC,
0x00,0x00,0x7F,0xFC,0xC3,0x06,0xC3,0x06,0xC3,0x06,0xC3,0x06,0xC3,0x06,0x7F,0xFC,
};

// OLED显存缓存
uint8_t OLED_GRAM[128][8];

// 底层打点函数
void OLED_DrawPoint(uint8_t x,uint8_t y,uint8_t t)
{
    uint8_t pos,temp;
    if(x>127||y>63) return;
    pos=7-y/8;
    temp=1<<(y%8);
    if(t) OLED_GRAM[x][pos] |= temp;
    else OLED_GRAM[x][pos] &= ~temp;
}

// 幂次计算函数（数字拆分用）
uint32_t OLED_Pow(uint8_t m,uint8_t n)
{
    uint32_t result=1;
    while(n--) result *= m;
    return result;
}

// 显示单个字符
void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t chr,uint8_t size)
{
    uint8_t c=0,i=0;
    uint8_t temp;
    uint8_t y0=y;
    if(chr>'z'||chr<' ') return;
    c=chr-' ';
    c*=16;
    for(i=0;i<16;i++)
    {
        temp=F16x16[c+i];
        OLED_DrawPoint(x,y,temp&0x80);
        OLED_DrawPoint(x,y+8,(temp<<1)&0x80);
        temp<<=1;
        x++;
        if(x==128)
        {
            x=0;
            y+=size;
            y0=y;
        }
        if(y-y0==size)
        {
            y=y0;
            x++;
        }
    }
}

// 初始化PB0 PB1模拟I2C引脚
void OLED_I2C_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = OLED_SCL_PIN | OLED_SDA_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(OLED_SCL_PORT, &GPIO_InitStruct);

    OLED_SCL_H;
    OLED_SDA_H;
}

// I2C起始信号
static void OLED_I2C_Start(void)
{
    OLED_SDA_H;
    OLED_SCL_H;
    HAL_Delay(1);
    OLED_SDA_L;
    HAL_Delay(1);
    OLED_SCL_L;
}

// I2C停止信号
static void OLED_I2C_Stop(void)
{
    OLED_SDA_L;
    OLED_SCL_H;
    HAL_Delay(1);
    OLED_SDA_H;
}

// I2C发送单字节
static void OLED_I2C_SendByte(uint8_t dat)
{
    uint8_t i;
    for(i = 0; i < 8; i++)
    {
        OLED_SCL_L;
        if(dat & 0x80)
            OLED_SDA_H;
        else
            OLED_SDA_L;
        dat <<= 1;
        HAL_Delay(1);
        OLED_SCL_H;
        HAL_Delay(1);
    }
    OLED_SCL_L;
    OLED_SDA_H;
    HAL_Delay(1);
    OLED_SCL_H;
}

// 写命令
void OLED_Write_Cmd(uint8_t cmd)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(OLED_ADDR << 1);
    OLED_I2C_SendByte(0x00);
    OLED_I2C_SendByte(cmd);
    OLED_I2C_Stop();
}

// 写显示数据
void OLED_Write_Data(uint8_t data)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(OLED_ADDR << 1);
    OLED_I2C_SendByte(0x40);
    OLED_I2C_SendByte(data);
    OLED_I2C_Stop();
}

// OLED屏幕初始化
void OLED_Init(void)
{
    OLED_I2C_GPIO_Init();
    HAL_Delay(100);
    OLED_Write_Cmd(0xAE);
    OLED_Write_Cmd(0xD5);
    OLED_Write_Cmd(0x80);
    OLED_Write_Cmd(0xA8);
    OLED_Write_Cmd(0x3F);
    OLED_Write_Cmd(0xD3);
    OLED_Write_Cmd(0x00);
    OLED_Write_Cmd(0x40);
    OLED_Write_Cmd(0xA1);
    OLED_Write_Cmd(0xC8);
    OLED_Write_Cmd(0xDA);
    OLED_Write_Cmd(0x12);
    OLED_Write_Cmd(0x81);
    OLED_Write_Cmd(0xCF);
    OLED_Write_Cmd(0xD9);
    OLED_Write_Cmd(0xF1);
    OLED_Write_Cmd(0xDB);
    OLED_Write_Cmd(0x30);
    OLED_Write_Cmd(0xA4);
    OLED_Write_Cmd(0xA6);
    OLED_Write_Cmd(0xAF);
    OLED_Clear();
}

// 清空显存
void OLED_Clear(void)
{
    uint8_t x,y;
    for(y = 0; y < 8; y++)
        for(x = 0; x < 128; x++)
            OLED_GRAM[x][y] = 0;
}

// 刷新显存到屏幕
void OLED_Refresh(void)
{
    uint8_t y,x;
    for(y = 0; y < 8; y++)
    {
        OLED_Write_Cmd(0xb0 + y);
        OLED_Write_Cmd(0x00);
        OLED_Write_Cmd(0x10);
        for(x = 0; x < 128; x++)
            OLED_Write_Data(OLED_GRAM[x][y]);
    }
}

// 显示数字
void OLED_ShowNum(uint8_t x,uint8_t y,uint32_t num,uint8_t len,uint8_t size)
{
    uint8_t t,temp;
    uint8_t enshow=0;
    for(t=0;t<len;t++)
    {
        temp=(num/OLED_Pow(10,len-t-1))%10;
        if(enshow==0&&t<len-1)
        {
            if(temp==0)
            {
                OLED_ShowChar(x+(size/2)*t,y,' ',size);
                continue;
            }else enshow=1;
        }
        OLED_ShowChar(x+(size/2)*t,y,temp+'0',size);
    }
}

// 显示字符串
void OLED_ShowString(uint8_t x,uint8_t y,char *str,uint8_t size)
{
    while(*str!='\0')
    {
        OLED_ShowChar(x,y,*str,size);
        x+=size/2;
        if(x>128)
        {
            x=0;
            y+=size;
        }
        str++;
    }
}