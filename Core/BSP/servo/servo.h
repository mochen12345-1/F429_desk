/**
  ******************************************************************************
  * @file    servo.h
  * @brief   舵机 PWM 控制驱动头文件
  * @version V1.0
  * @date    2026-06-15
  ******************************************************************************
  */

#ifndef __SERVO_H
#define __SERVO_H

#ifdef __cplusplus
extern "C" {
#endif

/* 1. 包含需要的 HAL 头文件 */
#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdlib.h>

/* 2. 硬件引脚定义（需要根据 TIM 定时器和 PWM 通道分配修改原理图修改） */
#define SERVO1_TIM              TIM3
#define SERVO1_TIM_CLK_ENABLE   __HAL_RCC_TIM3_CLK_ENABLE
#define SERVO1_TIM_PORT         GPIOA
#define SERVO1_TIM_PIN          GPIO_PIN_6
#define SERVO1_TIM_AF           GPIO_AF2_TIM3

#define SERVO2_TIM              TIM3
#define SERVO2_TIM_CLK_ENABLE   __HAL_RCC_TIM3_CLK_ENABLE
#define SERVO2_TIM_PORT         GPIOA
#define SERVO2_TIM_PIN          GPIO_PIN_7
#define SERVO2_TIM_AF           GPIO_AF2_TIM3

#define SERVO3_TIM              TIM3
#define SERVO3_TIM_CLK_ENABLE   __HAL_RCC_TIM3_CLK_ENABLE
#define SERVO3_TIM_PORT         GPIOB
#define SERVO3_TIM_PIN          GPIO_PIN_0
#define SERVO3_TIM_AF           GPIO_AF2_TIM3

#define SERVO4_TIM              TIM3
#define SERVO4_TIM_CLK_ENABLE   __HAL_RCC_TIM3_CLK_ENABLE
#define SERVO4_TIM_PORT         GPIOB
#define SERVO4_TIM_PIN          GPIO_PIN_1
#define SERVO4_TIM_AF           GPIO_AF2_TIM3

/* 3. 宏定义 - PWM 定时器参数 */
#define SERVO_PWM_PERIOD        19999       /* 周期50Hz (20ms)，Period = (168MHz/168)/(50Hz) - 1 = 19999 */
#define SERVO_PWM_PRESCALER     167         /* 预分频168 = 168MHz/168 = 1MHz (1us per tick) */

/* PWM 脉冲宽度宏定义 0.5ms ~ 2.5ms 对应PWM计数值为 500 ~ 2500 */
#define SERVO_MIN_PULSE         500
#define SERVO_MAX_PULSE         2500
#define SERVO_MID_PULSE         1500

/* 4. 舵机转动时间 (ms) */
#define SERVO_MOVE_DELAY        20          /* 舵机之间的时间延迟(ms)，防止舵机抖动 */

/* 5. 舵机数量 */
#define SERVO_COUNT             4

/* 6. 枚举定义 */
typedef enum
{
    SERVO1 = 0,
    SERVO2,
    SERVO3,
    SERVO4,
    SERVO_NUM
} ServoID;

typedef enum
{
    SERVO_OK = 0,
    SERVO_ERROR
} ServoStatus;

/* 7. 外部调用接口 */
void Servo_Init(void);
void Servo_SetAngle(ServoID id, float angle);
void Servo_SetPulse(ServoID id, uint16_t pulse_us);
uint16_t Servo_GetPulse(ServoID id);
ServoStatus Servo_SetAngleSmooth(ServoID id, float target_angle, uint16_t move_time_ms);
void Servo_Stop(ServoID id);

/* 8. 舵机任务函数，需要在 main 循环中调用 */
void Servo_Run(void);

#ifdef __cplusplus
}
#endif

#endif /* __SERVO_H */
