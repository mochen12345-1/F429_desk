/**
  ******************************************************************************
  * @file    bsp_uart.c
  * @brief   UART 外设驱动源文件
  * @note    本文件实现了 USART6 的初始化配置及 printf/scanf 串口重定向。
  *          重定向方案依赖 Keil MDK 的 MicroLIB 库（或 ARM Compiler 的 semihosting 关闭），
  *          通过重写 fputc/fgetc 将标准 I/O 映射到 USART6（PC6=TX, PC7=RX, 115200-8-N-1）。
  ******************************************************************************
  */

#include "uart.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_tim.h"
#include "stm32f4xx_hal_uart.h"
#include <stdio.h>           /* 标准 I/O 头文件，用于 printf/scanf 重定向 */
#include "stm32f4xx_it.h"
#include "key.h"


/*============================ 全局变量 ======================================*/

 UART_HandleTypeDef huart1;   /* USART1 句柄（未初始化） */
 UART_HandleTypeDef huart2;   /* USART2 句柄（未初始化） */
 UART_HandleTypeDef huart3;   /* USART3 句柄（未初始化） */
 UART_HandleTypeDef huart4;   /* UART4  句柄（未初始化） */
 UART_HandleTypeDef huart5;   /* UART5  句柄（未初始化） */
 UART_HandleTypeDef huart6;   /* USART6 句柄（已初始化） */

/**
  * @brief  printf 重定向目标串口指针
  * @note   由 UART_SetPrintfPort() 在 main 中指定，fputc/fgetc 通过此指针发送/接收数据。
  *         若未设置（为 NULL），printf 将不会输出任何内容。
  */
static UART_HandleTypeDef *g_printf_huart = NULL;


/**
  * @brief  初始化 USART6 及所有 UART 外设时钟
  * @note   使能 USART1~6 时钟，配置 PC6(USART6_TX)、PC7(USART6_RX)
  *         为复用推挽输出，参数：115200-8-N-1，无流控，16 倍过采样。
  *         如需使用其他串口，请参照 USART6 配置自行补充。
  * @retval 无
  */
void UART_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* ---- 使能所有 UART 外设时钟 ---- */
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_USART3_CLK_ENABLE();
    __HAL_RCC_UART4_CLK_ENABLE();
    __HAL_RCC_UART5_CLK_ENABLE();
    __HAL_RCC_USART6_CLK_ENABLE();

    /* ---- 配置 PC6：USART6_TX ---- */
    GPIO_InitStruct.Pin       = GPIO_PIN_6;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;           /* 复用推挽输出 */
    GPIO_InitStruct.Pull      = GPIO_NOPULL;               /* 无上下拉 */
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH; /* 高速 */
    GPIO_InitStruct.Alternate = GPIO_AF8_USART6;           /* 复用功能选择 USART6 */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* ---- 配置 PC7：USART6_RX ---- */
    GPIO_InitStruct.Pin       = GPIO_PIN_7;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF8_USART6;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* ---- 配置 USART6 参数 ---- */
    huart6.Instance          = USART6;
    huart6.Init.BaudRate     = 921600;                    /* 波特率：921600 */
    huart6.Init.WordLength   = UART_WORDLENGTH_8B;       /* 数据位：8 位 */
    huart6.Init.StopBits     = UART_STOPBITS_1;          /* 停止位：1 位 */
    huart6.Init.Parity       = UART_PARITY_NONE;         /* 校验位：无 */
    huart6.Init.Mode         = UART_MODE_TX_RX;          /* 模式：收发双工 */
    huart6.Init.HwFlowCtl    = UART_HWCONTROL_NONE;      /* 硬件流控：关闭 */
    huart6.Init.OverSampling = UART_OVERSAMPLING_16;     /* 过采样：16 倍 */

    /* ---- 初始化 USART6 ---- */
    HAL_UART_Init(&huart6);
}


/**
  * @brief  设置 printf/scanf 重定向的目标串口
  * @note   在 main 函数中调用，例如：UART_SetPrintfPort(&huart6);
  *         之后所有 printf 输出将通过指定串口发送，scanf 通过该串口接收。
  * @param  huart : 目标 UART 句柄指针（如 &huart6）
  * @retval 无
  */
void UART_SetPrintfPort(UART_HandleTypeDef *huart)
{
    g_printf_huart = huart;
}


/**
  * @brief  重定向 fputc，将 printf 输出映射到 g_printf_huart 指向的串口
  * @note   依赖 Keil MDK 的 MicroLIB（需在工程选项中勾选 "Use MicroLIB"）。
  *         若使用 GCC/CLion，请改为重写 _write() 系统调用。
  *         调用前必须通过 UART_SetPrintfPort() 设置目标串口，否则无输出。
  * @param  ch : 待发送的字符
  * @param  f  : 文件指针（未使用）
  * @retval 发送的字符
  */
int fputc(int ch, FILE *f)
{
    if (g_printf_huart != NULL)
    {
        HAL_UART_Transmit(g_printf_huart, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    }
    return ch;
}


/**
  * @brief  重定向 fgetc，将 scanf/getchar 输入映射到 g_printf_huart 指向的串口
  * @note   阻塞等待接收一个字节，调用 scanf 前请确保对端有数据发送。
  *         调用前必须通过 UART_SetPrintfPort() 设置目标串口，否则无法接收。
  * @param  f  : 文件指针（未使用）
  * @retval 接收到的字符
  */
int fgetc(FILE *f)
{
    uint8_t ch = 0;
    if (g_printf_huart != NULL)
    {
        HAL_UART_Receive(g_printf_huart, &ch, 1, HAL_MAX_DELAY);
    }
    return ch;
}
uint32_t ms_counter = 0;               /* TIM3 中断累计计数 */

/**
  * @brief  定时打印函数（需在主循环中轮询调用）
  * @param  time : 定时器中断周期（毫秒），调用 TIM3_Init 配置
  * @note   每次 TIM3 中断触发时，TIM3_State 被置 1，本函数检测到后打印并清零
  *         ms_counter 达到 1000 后归零，避免溢出
  * @retval None
  */
 static uint32_t last_time  =  0;
void timeprintf(uint32_t time)
{           
  if (time != last_time)  /* 按指定毫秒配置 TIM3 中断周期 */
  {
    TIM3_Init(time);
    last_time = time;
  }

  if (TIM3_State == 1)                /* 等待 TIM3 中断触发 */
    {
        ms_counter++;                   /* 中断计数 +1 */
        printf("temperature: %.1f\r\n", temperature);

        if (ms_counter == 1000)         /* 计数到 1000 归零，防止无限增长 */
        {
            ms_counter = 0;
        }

        TIM3_State = 0;                 /* 清除中断标志，等待下一次触发 */
    }
}
