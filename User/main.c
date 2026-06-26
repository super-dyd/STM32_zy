#include "SYSTEM/sys/sys.h"
#include "SYSTEM/delay/delay.h"
#include "SYSTEM/usart/usart.h"
#include "oled.h"
#include "adc.h"

#include "exti.h"
#include "led.h"
#include "beep.h"
#include "key.h"
#include "tim.h"

// 2.新增OLED刷新全局变量
uint32_t oled_refresh_tick = 0;

uint8_t g_mode = 3;

uint8_t g_key_pressed = 0;
uint8_t g_key_value = 0;

uint8_t g_adjust_sel = 0;

uint8_t g_countdown_running = 0;
uint32_t g_countdown_sec = 0;
uint8_t g_countdown_exit = 0;

uint32_t led_flash_tick = 0;

// 3.OLED同步显示函数（未接屏幕时屏蔽OLED绘图，只保留串口打印）
static void print_time_oled(void)
{
    printf("\r\n当前时间: %02d:%02d:%02d\r\n", g_hour, g_minute, g_second);
    /*
    if(HAL_GetTick() - oled_refresh_tick >= 1000)
    {
        oled_refresh_tick = HAL_GetTick();
        OLED_Clear();
        OLED_ShowString(20, 10, "TIME", 16);
        OLED_ShowNum(10, 30, g_hour, 2, 16);
        OLED_ShowString(45, 30, ":", 16);
        OLED_ShowNum(60, 30, g_minute, 2, 16);
        OLED_ShowString(90, 30, ":", 16);
        OLED_ShowNum(105, 30, g_second, 2, 16);
        OLED_Refresh();
    }
    */
}

static void print_menu(void)
{
    printf("\r\n========== 菜单 ==========\r\n");
    printf("KEY0: 显示时间\r\n");
    printf("KEY1: 调整时间\r\n");
    printf("KEY2: 计时模式\r\n");
    printf("==========================\r\n");
    // 5.替换原print_time()
    print_time_oled();
}

static void mode_show_time(void)
{
    // 5.替换原print_time()
    print_time_oled();
    delay_ms(1000);
    g_mode = 3;
    print_menu();
}

static void mode_adjust_time(void)
{
    g_adjust_sel = 0;
    g_key_pressed = 0;
    
    printf("\r\n===== 调整时间 =====\r\n");
    printf("KEY0: 减   KEY1: 切换时/分   KEY2: 加\r\n");
    printf("WKUP: 保存并退出\r\n");
    // 5.替换原print_time()
    print_time_oled();
    
    while (1)
    {
        if (g_key_pressed)
        {
            g_key_pressed = 0;
            
            switch (g_key_value)
            {
                case KEY0_PRES:
                    if (g_adjust_sel == 0)
                    {
                        if (g_hour == 0)
                            g_hour = 23;
                        else
                            g_hour--;
                    }
                    else
                    {
                        if (g_minute == 0)
                            g_minute = 59;
                        else
                            g_minute--;
                    }
                    // 5.替换原print_time()
                    print_time_oled();
                    break;
                    
                case KEY1_PRES:
                    g_adjust_sel = !g_adjust_sel;
                    if (g_adjust_sel == 0)
                        printf("\r\n当前调整: 时\r\n");
                    else
                        printf("\r\n当前调整: 分\r\n");
                    break;
                    
                case KEY2_PRES:
                    if (g_adjust_sel == 0)
                    {
                        g_hour++;
                        if (g_hour >= 24)
                            g_hour = 0;
                    }
                    else
                    {
                        g_minute++;
                        if (g_minute >= 60)
                            g_minute = 0;
                    }
                    // 5.替换原print_time()
                    print_time_oled();
                    break;
                    
                case WKUP_PRES:
                    printf("\r\n调整完成，返回菜单\r\n");
                    g_mode = 3;
                    print_menu();
                    return;
                    
                default:
                    break;
            }
        }
    }
}

static uint32_t parse_number_from_uart(void)
{
    uint16_t len;
    uint32_t num = 0;
    uint8_t i;
    
    if (g_usart_rx_sta & 0x8000)
    {
        len = g_usart_rx_sta & 0x3fff;
        
        for (i = 0; i < len; i++)
        {
            if (g_usart_rx_buf[i] >= '0' && g_usart_rx_buf[i] <= '9')
            {
                num = num * 10 + (g_usart_rx_buf[i] - '0');
            }
        }
        
        g_usart_rx_sta = 0;
        return num;
    }
    
    return 0xFFFFFFFF;
}

static void mode_countdown(void)
{
    uint32_t input_num;
    uint32_t countdown_tick;
    
    g_key_pressed = 0;
    g_countdown_exit = 0;
    
    printf("\r\n===== 计时模式 =====\r\n");
    printf("请在串口输入倒计时秒数，按回车确认\r\n");
    printf("WKUP: 退出返回菜单\r\n");
    
    g_usart_rx_sta = 0;
    
    while (1)
    {
        if (g_key_pressed)
        {
            g_key_pressed = 0;
            if (g_key_value == WKUP_PRES)
            {
                printf("\r\n退出计时模式，返回菜单\r\n");
                g_mode = 3;
                print_menu();
                return;
            }
        }
        
        input_num = parse_number_from_uart();
        if (input_num != 0xFFFFFFFF)
        {
            g_countdown_sec = input_num;
            printf("\r\n倒计时 %d 秒，开始!\r\n", (int)g_countdown_sec);
            break;
        }
    }
    
    g_countdown_running = 1;
    countdown_tick = HAL_GetTick();
    
    while (g_countdown_sec > 0)
    {
        if (g_key_pressed)
        {
            g_key_pressed = 0;
            if (g_key_value == WKUP_PRES)
            {
                printf("\r\n倒计时已取消，返回菜单\r\n");
                g_countdown_running = 0;
                g_mode = 3;
                print_menu();
                return;
            }
        }
        
        if (HAL_GetTick() - countdown_tick >= 1000)
        {
            countdown_tick = HAL_GetTick();
            g_countdown_sec--;
            printf("剩余: %d 秒\r\n", (int)g_countdown_sec);
        }
				
						 // ========== 新增LED频闪代码 ==========
				if(HAL_GetTick() - led_flash_tick >= 500) // 500ms翻转一次，1秒闪一次
				{
						led_flash_tick = HAL_GetTick();
						LED0_TOGGLE(); // 翻转LED0，自己换成你的LED宏
				}
    }
    
    g_countdown_running = 0;
		LED0(0); 
    printf("\r\n时间到！蜂鸣器响3秒\r\n");
    
    {
        uint32_t beep_tick = HAL_GetTick();
        BEEP(1);
        while (HAL_GetTick() - beep_tick < 3000)
        {
            if (g_key_pressed)
            {
                g_key_pressed = 0;
                if (g_key_value == WKUP_PRES)
                {
                    BEEP(0);
                    printf("\r\n蜂鸣器已关闭\r\n");
                    break;
                }
            }
        }
        BEEP(0);
    }
    
    printf("\r\n计时结束，返回菜单\r\n");
		LED0(1);
    g_mode = 3;
    print_menu();
}

// 光敏ADC相关
extern uint16_t light_adc_val;
extern uint16_t last_light_state;
// 暗区滞回阈值
#define LIGHT_DARK_LOW     300
#define LIGHT_DARK_HIGH    1000
// 亮区滞回阈值
#define LIGHT_BRIGHT_LOW   2500
#define LIGHT_BRIGHT_HIGH  3000


int main(void)
{    
    HAL_Init();
    sys_stm32_clock_init(336, 8, 2, 7);
    delay_init(168);
    usart_init(115200);
    led_init();
    beep_init();
    extix_init();
    tim2_int_init(8399,99);
    adc_light_init();
    // OLED硬件初始化（未接屏幕时注释，避免I2C卡死）
    // OLED_Init();
    // OLED_Clear();
    
    LED0(0);
    LED1(1);
    
    delay_ms(3000);
    
    printf("\r\n\r\n===== 时钟系统启动 =====\r\n");
    print_menu();
    
    while(1)  
    {
						// ============ 新增光敏亮度检测逻辑 ============
				// 静态变量，只初始化一次
					static uint32_t adc_tick = 0;
					static uint8_t last_level = 1; // 0暗 1正常 2亮
					uint8_t now_level;

					// 1秒采样一次
					if(HAL_GetTick() - adc_tick >= 1000)
					{
							adc_tick = HAL_GetTick();
							light_adc_val = get_light_adc();

							// 纯根据当前亮度判断，不看上次状态
							if(light_adc_val < 800)
							{
									now_level = 0;
							}
							else if(light_adc_val > 2000)
							{
									now_level = 2;
							}
							else
							{
									now_level = 1;
							}

							// 档位变化才打印
							if(now_level != last_level)
							{
									last_level = now_level;
									switch(now_level)
									{
											case 0: printf("天空好暗\r\n"); break;
											case 1: printf("光线正常\r\n"); break;
											case 2: printf("好亮\r\n"); break;
									}
							}
					}
				// ==============================================
				
        switch (g_mode)
        {
            case 0:
                mode_show_time();
                break;
                
            case 1:
                mode_adjust_time();
                break;
                
            case 2:
                mode_countdown();
                break;
                
            case 3:
            default:
                break;
        }
    }
}