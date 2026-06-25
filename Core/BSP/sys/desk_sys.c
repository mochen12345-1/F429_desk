/**
  ******************************************************************************
  * @file    desk_sys.c
  * @brief   用户运行代码——系统主循环与初始化
  * @note    本文件负责系统初始化(Desk_Init)和主循环(Desk_Run)
  *          包含ADC滑动均值滤波、LCD温度显示、LED/蜂鸣器控制等功能
  ******************************************************************************
  */

#include "desk_sys.h"
#include "stm32f4xx_hal.h"
#include "LED.h"
#include "delay.h"
#include "lcd.h"
#include "gui.h"
#include "key.h"
#include "ADC.h"
#include "BUZZER.h"
#include "uart.h"
#include "stdio.h"
#include "stm32f4xx_it.h"

/* ADC滑动均值滤波参数定义 --------------------------------------------*/
#define ADC_FILTER_LEN  16          /* 滤波窗口长度（采样点数），越大越平滑但响应越慢 */

/* ADC滤波缓冲区（循环队列）---------------------------------------------*/
static uint32_t adc_buf[ADC_FILTER_LEN] = {0};  /* 存放最近16次ADC原始值 */
static uint8_t  adc_idx = 0;                     /* 当前写入位置（循环队列索引） */
static uint32_t adc_sum = 0;                     /* 缓冲区内所有值的累加和（O(1)维护，无需每次遍历求和） */
static uint8_t  adc_count = 0;                   /* 已填充的样本数（用于缓冲区填满前的均值计算） */

/**
  * @brief  获取ADC滤波后的值（滑动平均滤波）
  * @param  hadc: ADC句柄指针
  * @retval 滤波后的ADC值（0~4095）
  * @note   算法原理：
  *         1. 维护一个长度为ADC_FILTER_LEN的循环缓冲区
  *         2. 每次采样新值时，减去最旧值，加上新值，维护累加和
  *         3. 返回累加和 / 窗口长度的平均值
  *         4. 时间复杂度O(1)，适合在定时中断中高频调用
  */
static uint32_t ADC_GetFilteredValue(ADC_HandleTypeDef *hadc)
{
    uint32_t new_val = 0;

    /* 检查ADC是否就绪 */
    if (HAL_ADC_Start(hadc) == HAL_OK)
    {
        /* 等待转换完成 */
        if (HAL_ADC_PollForConversion(hadc, 100) == HAL_OK)
        {
            /* 读取当前ADC原始值 */
            new_val = HAL_ADC_GetValue(hadc);
        }
        HAL_ADC_Stop(hadc);
    }

    /* 从累加和中减去即将被覆盖的旧值 */
    adc_sum -= adc_buf[adc_idx];

    /* 将新值存入缓冲区 */
    adc_buf[adc_idx] = new_val;

    /* 将新值加入累加和 */
    adc_sum += new_val;

    /* 更新已填充样本数 */
    if (adc_count < ADC_FILTER_LEN)
    {
        adc_count++;
    }

    /* 移动循环队列写入指针 */
    adc_idx++;
    if (adc_idx >= ADC_FILTER_LEN)
    {
        adc_idx = 0;    /* 循环回队列头部 */
    }

    /* 返回当前滑动窗口内的平均值 */
    return adc_sum / adc_count;
}

/**
  * @brief  系统外设初始化
  * @note   初始化顺序：LED -> 延时 -> 蜂鸣器 -> 按键 -> 串口 -> LCD
  *         上电后只执行一次
  */
void Desk_Init(void)
{
    /* LED指示灯初始化（红、绿LED） */
    LED_Init();

    /* 延时函数初始化（SysTick） */
    delay_init();

    /* 蜂鸣器初始化 */
    BUZZER_Init();

    /* 按键初始化（KEY0、KEY1等） */
    KEY_Init();

    /* 串口初始化（UART6用于printf调试输出） */
    UART_Init();
    UART_SetPrintfPort(&huart6);    /* 将printf重定向到UART6 */
    /* 定时器初始化（TIM3用于控制蜂鸣器） */
    TIM3_Init(1000);

    /* LCD液晶屏初始化 */
    LCD_GPIOInit();                 /* 配置LCD控制引脚 */
    LCD_Init();                     /* LCD驱动初始化 */
    LCD_Clear(WHITE);              /* 清屏为白色背景 */
}

/**
  * @brief  系统主循环（由定时器或主循环周期性调用）
  * @note   每100ms执行一次（由TIM3定时器触发）
  *         功能：LED闪烁、蜂鸣器鸣响、LCD温度显示
  */
void Desk_Run(void)
{
    char temp_str[16];              /* 温度字符串缓冲区 */
    char adc_str[16];               /* ADC字符串缓冲区 */

    /* 检查TIM3定时器是否触发（每100ms一个周期） */
    if (TIM3_State == 1)
    {
        TIM3_State = 0;             /* 清除定时器标志位 */

        /* LED红灯闪烁（指示系统运行状态） */
        LED_ON(LED_RED_PORT, LED_RED_PIN);

        /* 蜂鸣器翻转（每周期切换一次，产生滴答声） */
        // BUZZER_Toggle();
         /* 打印当前温度到串口（调试用） */
        printf("Current Temperature: %.1f C\n", temperature);
    }

    /* 格式化温度字符串（保留1位小数，单位：摄氏度） */
    sprintf(temp_str, "%.1f C", temperature);

    /* 在LCD上显示温度标签（第1行） */
    LCD_ShowString(10, 10, 16, (uint8_t *)"ste temp:", 0);
    /* 在LCD上显示温度数值（第1行，X=80） */
    LCD_ShowString(80, 10, 16, (uint8_t *)temp_str, 0);
    /* 格式化ADC字符串 */
    sprintf(adc_str, "%u", ADC_GetFilteredValue(&hadc1));
    /* 在LCD上显示ADC数值（第2行，X=10） */ 
    LCD_ShowString(10, 30, 16, (uint8_t *)"adc:", 0);
    LCD_ShowString(60, 30, 16, (uint8_t *)adc_str, 0);
  

}
