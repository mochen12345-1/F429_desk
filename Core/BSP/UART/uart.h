/**
  ******************************************************************************
  * @file    bsp_uart.h
  * @brief   UART 外设驱动头文件
  * @note    声明 USART6 初始化函数及 printf/scanf 重定向所需的 fputc/fgetc。
  *          依赖 STM32F4xx HAL 库，使用前请确保已启用 MicroLIB 或关闭 semihosting。
  ******************************************************************************
  */

#ifndef __uart_H
#define __uart_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含必要的 HAL 头文件 */
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_uart.h"
#include "stdio.h"


/* UART 句柄定义（当前仅 USART6 被初始化，其余保留以备扩展） */
extern UART_HandleTypeDef huart1;   /* USART1 句柄（未初始化） */
extern UART_HandleTypeDef huart2;   /* USART2 句柄（未初始化） */
extern UART_HandleTypeDef huart3;   /* USART3 句柄（未初始化） */
extern UART_HandleTypeDef huart4;   /* UART4  句柄（未初始化） */
extern UART_HandleTypeDef huart5;   /* UART5  句柄（未初始化） */
extern UART_HandleTypeDef huart6;   /* USART6 句柄（已初始化） */
/* ---- 函数声明 ---- */

void UART_Init(void);                        /* 初始化 USART6（PC6=TX, PC7=RX, 115200-8-N-1） */
void UART_SetPrintfPort(UART_HandleTypeDef *huart); /* 指定 printf/scanf 重定向的目标串口 */

int  fputc(int ch, FILE *f);                 /* printf 重定向：通过 g_printf_huart 发送一个字符 */
int  fgetc(FILE *f);                         /* scanf 重定向：通过 g_printf_huart 接收一个字符 */
void timeprintf(uint32_t time);

#ifdef __cplusplus
}
#endif

#endif /* __uart_H */
