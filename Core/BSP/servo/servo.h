/**
  ******************************************************************************
  * @file    servo.h
  * @brief   舵�机 PWM ��������ͷļ�
  * @version V1.0
  * @date    2026-06-15
  ******************************************************************************
  */

#ifndef __SERVO_H
#define __SERVO_H

#ifdef __cplusplus
extern "C" {
#endif

/* 1. ������Ҫ�� HAL ͷ�ļ� */
#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdlib.h>

/* 2. Ӳ�����Ŷ��壨��Ҫ���� TIM ������ PWM ͨ��������ԭ��ͼ�޸ģ� */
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

/* 3. �궨�� - PWM ��ʱ������ */
#define SERVO_PWM_PERIOD        19999       /* ������50Hz (20ms)��Period = (168MHz/168)/(50Hz) - 1 = 19999 */
#define SERVO_PWM_PRESCALER     167         /* Ԥ��Ƶ��168 = 168MHz/168 = 1MHz (1us per tick) */

/* PWM ֵ�궨�� 0.5ms ~ 2.5ms ������PWM����Ϊ 500 ~ 2500 */
#define SERVO_MIN_PULSE         500
#define SERVO_MAX_PULSE         2500
#define SERVO_MID_PULSE         1500

/* 4. ��Ź��ʱ�� (ms) */
#define SERVO_MOVE_DELAY        20          /* ��֮��֮���ʱ��(ms)����ֹ����̧���� */

/* 5. �������� */
#define SERVO_COUNT             4

/* 6. ö�ٶ��� */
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

/* 7. �ⲿ������ӿ� */
void Servo_Init(void);
void Servo_SetAngle(ServoID id, float angle);
void Servo_SetPulse(ServoID id, uint16_t pulse_us);
uint16_t Servo_GetPulse(ServoID id);
ServoStatus Servo_SetAngleSmooth(ServoID id, float target_angle, uint16_t move_time_ms);
void Servo_Stop(ServoID id);

/* 8. ����������Ҫ�� main ѭ���У� */
void Servo_Run(void);

#ifdef __cplusplus
}
#endif

#endif /* __SERVO_H */
