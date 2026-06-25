/**
  ******************************************************************************
  * @file    bsp_key.h
  * @brief   key 外设驱动头文件
  * @version V2.0
  * @date    2026-06-03
  ******************************************************************************
  */

#ifndef __key_H
#define __key_H

#ifdef __cplusplus
extern "C" {
#endif

/* 1. 包含必要的 HAL 头文件 */
#include "stm32f4xx_hal.h"

/* 2. 硬件引脚定义（根据原理图修改） */
#define KEY1_PIN           GPIO_PIN_0
#define KEY1_PORT          GPIOA
#define KEY2_PIN           GPIO_PIN_13
#define KEY2_PORT          GPIOC

/* 3. 消抖定时器配置 */
#define KEY_DEBOUNCE_MS    10    /* 消抖延时，单位ms */
extern float temperature;

/* 4. 函数声明 */
void KEY_Init(void);             /* 按键初始化（GPIO+EXTI+消抖定时器） */
void KEY_DebounceTIM_Init(void); /* 消抖定时器初始化（在KEY_Init内部调用） */
void KEY_TIM_IRQHandler(void);   /* 消抖定时器中断处理函数 */
float KEY_run(void);

extern uint8_t KEY1_State;       /* KEY1按键确认按下标志，主循环消费后清零 */
extern uint8_t KEY2_State;       /* KEY2按键确认按下标志，主循环消费后清零 */

uint8_t KEY_Scan(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);

#ifdef __cplusplus
}
#endif

#endif /* __key_H */
