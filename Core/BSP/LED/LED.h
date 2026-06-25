/**
  ******************************************************************************
  * @file    bsp_led.h
  * @brief   LED 外设驱动头文件
  * @version V1.0
  * @date    2026-05-28
  ******************************************************************************
  */

#ifndef __LED_H
#define __LED_H

#ifdef __cplusplus
extern "C" {
#endif

/* 1. 包含必要的 HAL 头文件 */
#include "stm32f4xx_hal.h"

/* 2. 硬件引脚定义（根据原理图修改） */
#define LED_RED_PIN        GPIO_PIN_10
#define LED_RED_PORT       GPIOH
#define LED_GREEN_PIN      GPIO_PIN_11
#define LED_GREEN_PORT     GPIOH
#define LED_YELLOW_PIN     GPIO_PIN_12
#define LED_YELLOW_PORT    GPIOH

/* 3. 宏定义（增强可读性） */
#define LED_ON(GPIOx, PIN)     HAL_GPIO_WritePin(GPIOx, PIN, GPIO_PIN_RESET)
#define LED_OFF(GPIOx, PIN)    HAL_GPIO_WritePin(GPIOx, PIN, GPIO_PIN_SET)
#define LED_TOGGLE(GPIOx, PIN) HAL_GPIO_TogglePin(GPIOx, PIN)

/* 4. 枚举定义 */
typedef enum
{
    LED_RED = 0,
    LED_GREEN,
    LED_YELLOW
} LED_TypeDef;

/* 5. 外部函数声明（供 App 层调用） */
void LED_Init(void);
void LED_Control(LED_TypeDef led, GPIO_PinState state);
void LED_Toggle(LED_TypeDef led);

#ifdef __cplusplus
}
#endif

#endif /* __LED_H */

