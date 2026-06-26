#include "tim.h"
#include "led.h"
#include "beep.h"
#include "key.h"

TIM_HandleTypeDef htim2;

uint32_t tim_tick = 0;

uint8_t g_hour = 12;
uint8_t g_minute = 0;
uint8_t g_second = 0;

void tim2_int_init(uint16_t psc, uint16_t arr)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = psc;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = arr;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;

    HAL_TIM_Base_Init(&htim2);

    HAL_TIM_Base_Start_IT(&htim2);

    HAL_NVIC_SetPriority(TIM2_IRQn, 1, 3);

    HAL_NVIC_EnableIRQ(TIM2_IRQn);
}

void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM2)
    {
        tim_tick++;
        
        if(tim_tick >= 100)
        {
            tim_tick = 0;
            
            g_second++;
            if(g_second >= 60)
            {
                g_second = 0;
                g_minute++;
                if(g_minute >= 60)
                {
                    g_minute = 0;
                    g_hour++;
                    if(g_hour >= 24)
                    {
                        g_hour = 0;
                    }
                }
            }
        }
    }
}
