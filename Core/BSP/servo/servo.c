/**
  ******************************************************************************
  * @file    servo.c
  * @brief   舵机 PWM 控制驱动源文件
  *          基于 STM32 HAL库的PWM 输出配置实现舵机控制
  ******************************************************************************
  */

#include "servo.h"
#include "delay.h"
#include <math.h>

/* 舵机定时器对象结构体 -----------------------------------------------*/
typedef struct
{
    TIM_HandleTypeDef   htim;
    TIM_OC_InitTypeDef  sConfigOC;
    uint16_t            pulses[SERVO_COUNT];
    uint32_t            move_start_time;
    uint16_t            move_start_pulse;
    uint16_t            move_target_pulse;
    uint16_t            move_duration_ms;
    uint8_t             is_moving;
} ServoTimObj;

/* PWM 舵机对象实例 */
static ServoTimObj servo_tim = {0};

/* 舵机引脚映射表 */
static const struct
{
    GPIO_TypeDef   *port;
    uint32_t        pin;
    uint32_t        channel;
} servo_pins[SERVO_COUNT] =
{
    { SERVO1_TIM_PORT, SERVO1_TIM_PIN,  TIM_CHANNEL_1 },
    { SERVO2_TIM_PORT, SERVO2_TIM_PIN,  TIM_CHANNEL_2 },
    { SERVO3_TIM_PORT, SERVO3_TIM_PIN,  TIM_CHANNEL_3 },
    { SERVO4_TIM_PORT, SERVO4_TIM_PIN,  TIM_CHANNEL_4 },
};

/* 初始化 TIM 定时器和 PWM 输出 -----------------------------------------------*/
static void Servo_TIM_PWM_Init(void)
{
    uint32_t pwm_freq = 50;
    uint32_t psc = SERVO_PWM_PRESCALER;
    uint32_t period = (SystemCoreClock / 1000000) / psc / pwm_freq - 1;

    /* 配置 TIM 定时器基础参数 */
    servo_tim.htim.Instance = SERVO1_TIM;
    servo_tim.htim.Init.Prescaler = psc - 1;
    servo_tim.htim.Init.Period = period;
    servo_tim.htim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    servo_tim.htim.Init.CounterMode = TIM_COUNTERMODE_UP;

    if (HAL_TIM_PWM_Init(&servo_tim.htim) != HAL_OK)
    {
        while (1);
    }

    /* 配置 PWM 模式 */
    servo_tim.sConfigOC.OCMode = TIM_OCMODE_PWM1;
    servo_tim.sConfigOC.Pulse = SERVO_MID_PULSE;
    servo_tim.sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    servo_tim.sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;

    if (HAL_TIM_PWM_ConfigChannel(&servo_tim.htim, &servo_tim.sConfigOC, TIM_CHANNEL_1) != HAL_OK)
    {
        while (1);
    }
    if (HAL_TIM_PWM_ConfigChannel(&servo_tim.htim, &servo_tim.sConfigOC, TIM_CHANNEL_2) != HAL_OK)
    {
        while (1);
    }
    if (HAL_TIM_PWM_ConfigChannel(&servo_tim.htim, &servo_tim.sConfigOC, TIM_CHANNEL_3) != HAL_OK)
    {
        while (1);
    }
    if (HAL_TIM_PWM_ConfigChannel(&servo_tim.htim, &servo_tim.sConfigOC, TIM_CHANNEL_4) != HAL_OK)
    {
        while (1);
    }

    /* 启动 PWM 输出通道 */
    HAL_TIM_PWM_Start(&servo_tim.htim, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&servo_tim.htim, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&servo_tim.htim, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&servo_tim.htim, TIM_CHANNEL_4);

    /* 设置初始位置 - 90度（中立位置）写入校正 */
    __HAL_TIM_SET_AUTORELOAD(&servo_tim.htim, period);

    __HAL_TIM_SET_COMPARE(&servo_tim.htim, TIM_CHANNEL_1, SERVO_MID_PULSE);
    __HAL_TIM_SET_COMPARE(&servo_tim.htim, TIM_CHANNEL_2, SERVO_MID_PULSE);
    __HAL_TIM_SET_COMPARE(&servo_tim.htim, TIM_CHANNEL_3, SERVO_MID_PULSE);
    __HAL_TIM_SET_COMPARE(&servo_tim.htim, TIM_CHANNEL_4, SERVO_MID_PULSE);

    /* 初始化脉冲存储 */
    for (int i = 0; i < SERVO_COUNT; i++)
    {
        servo_tim.pulses[i] = SERVO_MID_PULSE;
        servo_tim.is_moving = 0;
    }
}

/* GPIO 引脚初始化 -------------------------------------------------------*/
static void Servo_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* 使能 GPIO 时钟 */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* TIM3 PWM GPIO 引脚配置 */
    GPIO_InitStruct.Pin = SERVO1_TIM_PIN | SERVO2_TIM_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = SERVO1_TIM_AF;
    HAL_GPIO_Init(SERVO1_TIM_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SERVO3_TIM_PIN | SERVO4_TIM_PIN;
    GPIO_InitStruct.Alternate = SERVO3_TIM_AF;
    HAL_GPIO_Init(SERVO3_TIM_PORT, &GPIO_InitStruct);
}

/* 舵机系统初始化 -----------------------------------------------------------*/
void Servo_Init(void)
{
    /* 使能 TIM 定时器时钟 */
    SERVO1_TIM_CLK_ENABLE();

    /* 初始化 GPIO 和 PWM */
    Servo_GPIO_Init();
    Servo_TIM_PWM_Init();
}

/* PWM 脉冲写入 -------------------------------------------------------------*/
static void Servo_WritePulse(uint8_t idx, uint16_t pulse)
{
    if (idx >= SERVO_COUNT)
        return;

    /* 限制脉冲范围 */
    if (pulse < SERVO_MIN_PULSE) pulse = SERVO_MIN_PULSE;
    if (pulse > SERVO_MAX_PULSE) pulse = SERVO_MAX_PULSE;

    /* 写入 PWM 比较寄存器 */
    __HAL_TIM_SET_COMPARE(&servo_tim.htim, servo_pins[idx].channel, pulse);

    /* 更新脉冲存储 */
    servo_tim.pulses[idx] = pulse;
}

/* PWM 脉冲读取 -------------------------------------------------------------*/
uint16_t Servo_GetPulse(ServoID id)
{
    if (id >= SERVO_NUM)
        return SERVO_MID_PULSE;
    return servo_tim.pulses[id];
}

/* 角度转换为 PWM 脉冲 (0~180度 -> 500~2500us) -----------------------------------*/
static uint16_t AngleToPulse(float angle)
{
    if (angle < 0.0f) angle = 0.0f;
    if (angle > 180.0f) angle = 180.0f;

    /* 线性映射计算 */
    return (uint16_t)(SERVO_MIN_PULSE + (angle / 180.0f) * (SERVO_MAX_PULSE - SERVO_MIN_PULSE));
}

/* 脉冲转换为角度PWM (500~2500us -> 0~180度) -----------------------------------*/
static float PulseToAngle(uint16_t pulse)
{
    if (pulse < SERVO_MIN_PULSE) pulse = SERVO_MIN_PULSE;
    if (pulse > SERVO_MAX_PULSE) pulse = SERVO_MAX_PULSE;

    return ((float)(pulse - SERVO_MIN_PULSE) / (SERVO_MAX_PULSE - SERVO_MIN_PULSE)) * 180.0f;
}

/* 设置 PWM 脉冲 ---------------------------------------------------------*/
void Servo_SetPulse(ServoID id, uint16_t pulse_us)
{
    if (id >= SERVO_NUM)
        return;

    Servo_WritePulse(id, pulse_us);
    servo_tim.is_moving = 0;
}

/* 设置舵机角度 -----------------------------------------------------------*/
void Servo_SetAngle(ServoID id, float angle)
{
    if (id >= SERVO_NUM)
        return;

    uint16_t pulse = AngleToPulse(angle);
    Servo_SetPulse(id, pulse);
}

/* 平滑设置舵机角度 -----------------------------------------------------------*/
ServoStatus Servo_SetAngleSmooth(ServoID id, float target_angle, uint16_t move_time_ms)
{
    if (id >= SERVO_NUM)
        return SERVO_ERROR;

    if (move_time_ms == 0)
        return SERVO_ERROR;

    /* 获取当前 PWM 脉冲值 */
    uint16_t current_pulse = servo_tim.pulses[id];
    uint16_t target_pulse = AngleToPulse(target_angle);

    /* 记录运动参数 */
    servo_tim.move_start_pulse = current_pulse;
    servo_tim.move_target_pulse = target_pulse;
    servo_tim.move_duration_ms = move_time_ms;
    servo_tim.move_start_time = HAL_GetTick();
    servo_tim.is_moving = 1;

    return SERVO_OK;
}

/* 停止舵机 -----------------------------------------------------------*/
void Servo_Stop(ServoID id)
{
    if (id >= SERVO_NUM)
        return;

    servo_tim.is_moving = 0;
}

/* 舵机任务函数 - 需要在 main 主循环中调用 ---------------------------------*/
void Servo_Run(void)
{
    uint32_t elapsed = HAL_GetTick() - servo_tim.move_start_time;

    if (servo_tim.is_moving && elapsed < servo_tim.move_duration_ms)
    {
        /* 计算运动比例 */
        float ratio = (float)elapsed / (float)servo_tim.move_duration_ms;

        /* 限制比例范围 */
        if (ratio > 1.0f) ratio = 1.0f;

        /* 线性插值计算 PWM 脉冲 */
        int32_t current = servo_tim.move_start_pulse;
        int32_t target = servo_tim.move_target_pulse;
        int32_t delta = target - current;

        int32_t interpolated = current + (int32_t)(delta * ratio);

        if (interpolated < SERVO_MIN_PULSE) interpolated = SERVO_MIN_PULSE;
        if (interpolated > SERVO_MAX_PULSE) interpolated = SERVO_MAX_PULSE;

        Servo_WritePulse(SERVO1, (uint16_t)interpolated);
        servo_tim.pulses[SERVO1] = (uint16_t)interpolated;
    }
    else if (servo_tim.is_moving && elapsed >= servo_tim.move_duration_ms)
    {
        /* 运动完成，设置目标位置 */
        Servo_WritePulse(SERVO1, servo_tim.move_target_pulse);
        servo_tim.pulses[SERVO1] = servo_tim.move_target_pulse;
        servo_tim.is_moving = 0;
    }
}
