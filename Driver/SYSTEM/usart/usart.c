#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"

/* ����ϵͳ֧������ */
#if SYS_SUPPORT_OS
#include "os.h"
#endif

/************************printf�ض���ײ�ʵ��(������MicroLIB������ģʽ)************************/
#if 1
#if (__ARMCC_VERSION >= 6010050)
/* AC6���������رհ���������ģʽ������printfռ�÷�����ͨ�� */
__asm(".global __use_no_semihosting\n\t");
__asm(".global __ARM_use_no_argv \n\t");
#else
/* AC5���������رհ�����ģʽ������FILE�ṹ�� */
#pragma import(__use_no_semihosting)
struct __FILE
{
    int handle;
};
#endif

/* ������ģʽ����ʵ�ֵĻ������ݺ�������ʵ��ҵ���߼�����ռλ */
int _ttywrch(int ch)
{
    (void)ch;
    return ch;
}

void _sys_exit(int x)
{
    (void)x;
}

char *_sys_command_string(char *cmd, int len)
{
    return NULL;
}

/* ��׼��������Զ��崮�� */
FILE __stdout;

/**
 * @brief  printf�ײ��ַ�����ض�����
 * @param  ch: ��Ҫ���͵ĵ����ַ�
 * @param  f: �ļ���ָ�룬�˴��̶�Ϊstdout�������
 * @retval ������ɵ��ַ�
 * @note   �Ĵ���ֱ�Ӳ������ͣ������ȴ�TX������ɱ�־λ
 */
int fputc(int ch, FILE *f)
{
    /* SR��6λTXE���������ݼĴ����ձ�־���ȴ�ǰһ�ֽڷ������ */
    while ((USART1->SR & 0X40) == 0);
    /* DR���ݼĴ���д��������ַ���Ӳ���Զ���λ��� */
    USART1->DR = (uint8_t)ch;
    return ch;
}
#endif
/****************************************printfģ�����****************************************/

#if USART_EN_RX
/* ȫ�ֽ��ջ��������洢һ���������������ݣ���󻺴泤��USART_REC_LEN */
uint8_t g_usart_rx_buf[USART_REC_LEN];

/**
 * g_usart_rx_sta ����״̬��Ǳ���
 * bit15(0x8000)��1=�������ݽ�����ɣ�0=���ս�����
 * bit14(0x4000)��1=�ѽ��յ��س���\r(0x0D)��0=δ�յ�\r
 * bit13~bit0(0x3FFF)����ǰ�ѽ�����Ч�ֽڼ���
 */
uint16_t g_usart_rx_sta = 0;

/* HAL�жϵ��ν�����ʱ���棬ÿ���жϽ�����1�ֽ� */
uint8_t g_rx_buffer[RXBUFFERSIZE];

/* ��������ȫ�־����ͳһ�����������á��շ����ж� */
UART_HandleTypeDef g_uart1_handle;

/**
 * @brief  ���ڳ�ʼ��������
 * @param  baudrate: ͨ�Ų�����(9600/115200��)
 * @retval ��
 * @note   ������ͨ��Э�����������/ʱ��/�ж���HAL_UART_MspInit�ײ��ʼ��
 */
void usart_init(uint32_t baudrate)
{
    g_uart1_handle.Instance = USART_UX;
    g_uart1_handle.Init.BaudRate = baudrate;
    g_uart1_handle.Init.WordLength = UART_WORDLENGTH_8B;    /* 8λ����λ */
    g_uart1_handle.Init.StopBits = UART_STOPBITS_1;         /* 1λֹͣλ */
    g_uart1_handle.Init.Parity = UART_PARITY_NONE;          /* ��У��λ */
    g_uart1_handle.Init.HwFlowCtl = UART_HWCONTROL_NONE;    /* �ر�CTS/RTSӲ������ */
    g_uart1_handle.Init.Mode = UART_MODE_TX_RX;             /* ͬʱ��������+���� */
    HAL_UART_Init(&g_uart1_handle);

    /* �����жϽ��գ����ν���RXBUFFERSIZE(1)�ֽڣ�������ɴ����ص� */
    HAL_UART_Receive_IT(&g_uart1_handle, (uint8_t *)g_rx_buffer, RXBUFFERSIZE);
}

/**
 * @brief  HAL�⴮�ڵײ�Ӳ����ʼ���ص�(Msp=MCU Support Package)
 * @param  huart: ���ھ��ָ��
 * @retval ��
 * @note   HAL_UART_Init�Զ����ô˺���������ʱ�ӡ�GPIO���ж����ȼ�����
 */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef gpio_init_struct;
    if(huart->Instance == USART_UX)
    {
        /* ������������ʱ�ӡ�TX/RX����GPIOʱ�� */
        USART_UX_CLK_ENABLE();
        USART_TX_GPIO_CLK_ENABLE();
        USART_RX_GPIO_CLK_ENABLE();

        /* TX�������ã������������+����+���٣��󶨴��ڸ��ù���AF */
        gpio_init_struct.Pin = USART_TX_GPIO_PIN;
        gpio_init_struct.Mode = GPIO_MODE_AF_PP;
        gpio_init_struct.Pull = GPIO_PULLUP;
        gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
        gpio_init_struct.Alternate = USART_TX_GPIO_AF;
        HAL_GPIO_Init(USART_TX_GPIO_PORT, &gpio_init_struct);

        /* RX���Ÿ������ã����ù�����TX����һ�� */
        gpio_init_struct.Pin = USART_RX_GPIO_PIN;
        gpio_init_struct.Alternate = USART_RX_GPIO_AF;
        HAL_GPIO_Init(USART_RX_GPIO_PORT, &gpio_init_struct);

#if USART_EN_RX
        /* ���ô����ж����ȼ���ʹ���ж�ͨ�� */
        HAL_NVIC_SetPriority(USART_UX_IRQn, 3, 3);
        HAL_NVIC_EnableIRQ(USART_UX_IRQn);
#endif
    }
}

/**
 * @brief  ���ڽ�������жϻص�����
 * @param  huart: �����жϵĴ��ھ��
 * @retval ��
 * @note   �����յ�1�ֽ��Զ����룬ʵ�ְ�\r\n���зְ������߼�
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART_UX)
    {
        /* �ж��Ƿ�δ����һ�������� */
        if((g_usart_rx_sta & 0x8000) == 0)
        {
            /* �Ѿ��յ��س���\r(0x0D) */
            if(g_usart_rx_sta & 0x4000)
            {
                /* ��һ�ֽ��ǻ���\n(0x0A)������һ���н������ */
                if(g_rx_buffer[0] == 0x0a)
                {
                    g_usart_rx_sta |= 0x8000;
                }
                /* ���յ�\r����һ�ֽڲ���\n���ж�Ϊ������ջ������½��� */
                else
                {
                    g_usart_rx_sta = 0;
                }
            }
            /* ��δ�յ��س���\r������������ջ��� */
            else
            {
                /* ��ǰ�ֽ���\r�����bit14�ȴ�����\n */
                if(g_rx_buffer[0] == 0x0d)
                {
                    g_usart_rx_sta |= 0x4000;
                }
                /* ��ͨ�����ֽڴ��뻺�棬�������� */
                else
                {
                    g_usart_rx_buf[g_usart_rx_sta & 0X3FFF] = g_rx_buffer[0];
                    g_usart_rx_sta++;
                    /* ������󻺴泤�ȣ���ջ������� */
                    if(g_usart_rx_sta > (USART_REC_LEN - 1))
                    {
                        g_usart_rx_sta = 0;
                    }
                }
            }
        }
        /* ���¿����жϽ��գ��ȴ���һ�ֽ� */
        HAL_UART_Receive_IT(&g_uart1_handle, (uint8_t *)g_rx_buffer, RXBUFFERSIZE);
    }
}

/**
 * @brief  ����ȫ���жϷ�����
 * @retval ��
 * @note   Ӳ���ж���ڣ�����HAL��ͳһ�жϴ����ӿڣ���OSʱ����ϵͳ�жϱ��
 */
void USART_UX_IRQHandler(void)
{
#if SYS_SUPPORT_OS
    OSIntEnter();
#endif

    HAL_UART_IRQHandler(&g_uart1_handle);

#if SYS_SUPPORT_OS
    OSIntExit();
#endif
}

#endif