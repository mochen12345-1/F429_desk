/**
  ******************************************************************************
  * @file    bsp_BUZZER.h
  * @brief   BUZZER 外设驱动头文件
  * @version V1.0
  * @date    2026-05-28
  ******************************************************************************
  */

#ifndef __BUZZER_H
#define __BUZZER_H

#ifdef __cplusplus
extern "C" {
#endif

/* 1. 包含必要的 HAL 头文件 */
#include "stm32f4xx_hal.h"

/* 2. 硬件引脚定义（根据原理图修改） */
#define BUZZER_PIN        GPIO_PIN_11
#define BUZZER_PORT       GPIOI

/* 3. 宏定义（增强可读性） */
#define BUZZER_ON(GPIOx, PIN)     HAL_GPIO_WritePin(GPIOx, PIN, GPIO_PIN_SET)
#define BUZZER_OFF(GPIOx, PIN)    HAL_GPIO_WritePin(GPIOx, PIN, GPIO_PIN_RESET)
#define BUZZER_TOGGLE(GPIOx, PIN) HAL_GPIO_TogglePin(GPIOx, PIN)

/* 4. 枚举定义 */
typedef enum
{
    BUZZER_OFF = 0,
    BUZZER_ON = 1,
} BUZZER_State;


/* 5. 外部函数声明（供 App 层调用） */
void BUZZER_Init(void);
void BUZZER_Control(GPIO_PinState state);
void BUZZER_Toggle(void);


#ifdef __cplusplus
}
#endif

#endif /* __BUZZER_H */

