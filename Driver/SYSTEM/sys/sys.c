#include "./SYSTEM/sys/sys.h"

// ����NVIC�ж�������ƫ�Ƶ�ַ��IAP������תAPPʱʹ��
// baseaddr������������ַ
// offset��������ƫ����
void sys_nvic_set_vector_table(uint32_t baseaddr, uint32_t offset)
{
    // VTOR�Ĵ�����9λӲ����������0xFFFFFE00�������������9λ
    SCB->VTOR = baseaddr | (offset & (uint32_t)0xFFFFFE00);
}

// ִ��WFIָ�CPU����˯�ߵ͹��ģ��жϵ����Զ�����
void sys_wfi_set(void)
{
    __ASM volatile("wfi");
}

// �ر�ȫ�ֿ������ж�
// �����ж�HardFault��NMI���ᱻ�ر�
void sys_intx_disable(void)
{
    __ASM volatile("cpsid i");
}

// ��ȫ�ֿ������ж�
void sys_intx_enable(void)
{
    __ASM volatile("cpsie i");
}

// �޸�����ջMSPջ����ַ
// IAP��ת��APPǰ������ã�����APP��ջ�쳣����
void sys_msr_msp(uint32_t addr)
{
    __set_MSP(addr);
}

// ��������͹���ģʽ���������
// ���Ѻ�ϵͳ��λ���ڴ�����ȫ����ʧ
void sys_standby(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();        // ������Դ�Ĵ���ǰ���뿪����Դʱ��
    SET_BIT(PWR->CR, PWR_CR_PDDS);      // ���õ͹���ģʽΪ����ģʽ
}

// ������λ������Ƭ����Ч����ͬ��Ӳ����λ
void sys_soft_reset(void)
{
    NVIC_SystemReset();
}

// STM32F4ϵͳʱ�ӳ�ʼ����ʹ���ⲿ���پ���HSE����PLL
// plln��PLL��Ƶֵ����Χ64~432
// pllm��HSE����Ԥ��Ƶ����Χ2~63
// pllp��PLLϵͳʱ�ӷ�Ƶ����֧��2/4/6/8
// pllq��USBר�÷�Ƶ���������Ϊ48MHz��������ʹ��USB
// ����0�������óɹ���1��������ʧ��
// ��׼168MHz���ò�����plln=336, pllm=8, pllp=2, pllq=7
uint8_t sys_stm32_clock_init(uint32_t plln, uint32_t pllm, uint32_t pllp, uint32_t pllq)
{
    HAL_StatusTypeDef ret = HAL_OK;
    RCC_OscInitTypeDef rcc_osc_init = {0};
    RCC_ClkInitTypeDef rcc_clk_init = {0};

    __HAL_RCC_PWR_CLK_ENABLE();                                 // ������Դ����ʱ��
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1); // �����Ƶ��ѹ��λ

    // �����ⲿ����HSE����PLL����
    rcc_osc_init.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    rcc_osc_init.HSEState = RCC_HSE_ON;
    rcc_osc_init.PLL.PLLState = RCC_PLL_ON;
    rcc_osc_init.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    rcc_osc_init.PLL.PLLN = plln;
    rcc_osc_init.PLL.PLLM = pllm;
    rcc_osc_init.PLL.PLLP = pllp;
    rcc_osc_init.PLL.PLLQ = pllq;
    ret = HAL_RCC_OscConfig(&rcc_osc_init);
    if(ret != HAL_OK)
    {
        return 1;
    }

    // ����ϵͳʱ�ӡ�AHB���ߡ�APB���߷�Ƶ
    rcc_clk_init.ClockType = ( RCC_CLOCKTYPE_SYSCLK \
                                    | RCC_CLOCKTYPE_HCLK \
                                    | RCC_CLOCKTYPE_PCLK1 \
                                    | RCC_CLOCKTYPE_PCLK2);
    rcc_clk_init.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;    // ϵͳʱ����ԴPLL���
    rcc_clk_init.AHBCLKDivider = RCC_SYSCLK_DIV1;           // AHB����Ƶ����Ƶ168M
    rcc_clk_init.APB1CLKDivider = RCC_HCLK_DIV4;            // APB1�ķ�Ƶ�����42M
    rcc_clk_init.APB2CLKDivider = RCC_HCLK_DIV2;            // APB2����Ƶ�����84M
    ret = HAL_RCC_ClockConfig(&rcc_clk_init, FLASH_LATENCY_5); // 168M��Ƶ����5��Flash�ȴ�����
    if(ret != HAL_OK)
    {
        return 1;
    }
    
    // оƬ�汾Ϊ0x1001��F407 Z�汾������FlashԤȡ�����������ȡ�ٶ�
    if (HAL_GetREVID() == 0x1001)
    {
        __HAL_FLASH_PREFETCH_BUFFER_ENABLE();
    }
    return 0;
}

#ifdef  USE_FULL_ASSERT
// HAL�����������Իص������������Ƿ�ʱ������ѭ���������
// file�������ļ�����ָ��
// line�����������к�
void assert_failed(uint8_t* file, uint32_t line)
{ 
    while (1)
    {
    }
}
#endif