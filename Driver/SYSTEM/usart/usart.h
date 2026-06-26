#ifndef _USART_H
#define _USART_H

#include "stdio.h"
#include "./SYSTEM/sys/sys.h"

/************************����Ӳ����������************************
 * ��ǰ���ã�USART1
 * �޸��·�12����ɿ����л���USART1~UART7���⴮��
*****************************************************************/
/* TX������������ PA9 */
#define USART_TX_GPIO_PORT              GPIOA
#define USART_TX_GPIO_PIN               GPIO_PIN_9
#define USART_TX_GPIO_AF                GPIO_AF7_USART1
#define USART_TX_GPIO_CLK_ENABLE()      do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)

/* RX������������ PA10 */
#define USART_RX_GPIO_PORT              GPIOA
#define USART_RX_GPIO_PIN               GPIO_PIN_10
#define USART_RX_GPIO_AF                GPIO_AF7_USART1
#define USART_RX_GPIO_CLK_ENABLE()      do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)

/* USART�������ж�������� */
#define USART_UX                        USART1
#define USART_UX_IRQn                   USART1_IRQn
#define USART_UX_IRQHandler             USART1_IRQHandler
#define USART_UX_CLK_ENABLE()           do{ __HAL_RCC_USART1_CLK_ENABLE(); }while(0)
/*****************************************************************/

#define USART_REC_LEN   200                     /* ���ڽ��ջ��������洢�ֽ��� */
#define USART_EN_RX     1                       /* 1=���������жϽ��� 0=�����͹رս��� */
#define RXBUFFERSIZE    1                       /* HAL�ⵥ���жϽ��ջ��泤��(����1�ֽ�) */

extern UART_HandleTypeDef g_uart1_handle;       /* ����1ȫ�ֲ����������printf/�շ��ӿڵ��� */

extern uint8_t  g_usart_rx_buf[USART_REC_LEN];  /* �������ջ��棬�洢һ���ν������� */
extern uint16_t g_usart_rx_sta;                 /* ����״̬��ǣ�bit15��1����������� */
extern uint8_t g_rx_buffer[RXBUFFERSIZE];       /* HAL���жϵ��ν�����ʱ���� */

void usart_init(uint32_t baudrate);             /* ���ڳ�ʼ�����������ΪĿ�겨���� */

#endif


//����ģ��
//			if (g_usart_rx_sta & 0x8000) 
//				{
//						len = g_usart_rx_sta & 0x3fff;  /* �õ��˴ν��յ������ݳ��� */
//           printf("\r\n�����͵���ϢΪ:\r\n");
//
//          HAL_UART_Transmit(&g_uart1_handle,(uint8_t*)g_usart_rx_buf,len,1000);    /* ���ͽ��յ������� */
//            while(__HAL_UART_GET_FLAG(&g_uart1_handle,UART_FLAG_TC)!=SET);           /* �ȴ����ͽ��� */
//            printf("\r\n\r\n");             /* ���뻻�� */
//            g_usart_rx_sta = 0;
//				}else{
//						delay_ms(1000);
//						printf("fyc love dyd\n");
//				}