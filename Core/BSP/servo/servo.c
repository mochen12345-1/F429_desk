
/**
  ******************************************************************************
  * @file    servo.c
  * @brief   ��Ź��� PWM ������Դ�ļ�
  *          ʹ�� STM32 HAL��PWM ���ƹ�ͨ��ҵ��ֱ����Ź�
  ******************************************************************************
  */

#include "servo.h"
#include "delay.h"
#include <math.h>

/* ������������ -----------------------------------------------------------*/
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

/* PWM ʱ��������ʵ�� */
static ServoTimObj servo_tim = {0};

/* ��Ź������ӳ�䱣 */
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

/* ��Ź��� PWM ��ʼ�� -----------------------------------------------*/
static void Servo_TIM_PWM_Init(void)
{
    uint32_t pwm_freq = 50;
    uint32_t psc = SERVO_PWM_PRESCALER;
    uint32_t period = (SystemCoreClock / 1000000) / psc / pwm_freq - 1;

    /* ʹ�� TIM ������ʱ�� */
    servo_tim.htim.Instance = SERVO1_TIM;
    servo_tim.htim.Init.Prescaler = psc - 1;
    servo_tim.htim.Init.Period = period;
    servo_tim.htim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    servo_tim.htim.Init.CounterMode = TIM_COUNTERMODE_UP;

    if (HAL_TIM_PWM_Init(&servo_tim.htim) != HAL_OK)
    {
        while (1);
    }

    /* ���� PWM ģʽ */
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

    /* ���� PWM ���� */
    HAL_TIM_PWM_Start(&servo_tim.htim, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&servo_tim.htim, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&servo_tim.htim, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&servo_tim.htim, TIM_CHANNEL_4);

    /* ������ʼλ�� - 90����дУλ */
    HAL_TIM_PWM_SetPeriod(&servo_tim.htim, period);

    __HAL_TIM_SET_COMPARE(&servo_tim.htim, TIM_CHANNEL_1, SERVO_MID_PULSE);
    __HAL_TIM_SET_COMPARE(&servo_tim.htim, TIM_CHANNEL_2, SERVO_MID_PULSE);
    __HAL_TIM_SET_COMPARE(&servo_tim.htim, TIM_CHANNEL_3, SERVO_MID_PULSE);
    __HAL_TIM_SET_COMPARE(&servo_tim.htim, TIM_CHANNEL_4, SERVO_MID_PULSE);

    /* ��ʼ������ */
    for (int i = 0; i < SERVO_COUNT; i++)
    {
        servo_tim.pulses[i] = SERVO_MID_PULSE;
        servo_tim.is_moving = 0;
    }
}

/* GPIO ��ʼ�� -------------------------------------------------------*/
static void Servo_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* ʹ�� GPIO ʱ�� */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* TIM3 PWM GPIO ���� */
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

/* ��Ź����ʼ�� -----------------------------------------------------------*/
void Servo_Init(void)
{
    /* ʹ�� TIM ������ʱ�� */
    SERVO1_TIM_CLK_ENABLE();

    /* ��ʼ�� GPIO �� PWM */
    Servo_GPIO_Init();
    Servo_TIM_PWM_Init();
}

/* PWM ֵ��д -------------------------------------------------------------*/
static void Servo_WritePulse(uint8_t idx, uint16_t pulse)
{
    if (idx >= SERVO_COUNT)
        return;

    /* ��ֵ������Χ */
    if (pulse < SERVO_MIN_PULSE) pulse = SERVO_MIN_PULSE;
    if (pulse > SERVO_MAX_PULSE) pulse = SERVO_MAX_PULSE;

    /* д�� PWM ������ֵ */
    __HAL_TIM_SET_COMPARE(&servo_tim.htim, servo_pins[idx].channel, pulse);

    /* �����洢 */
    servo_tim.pulses[idx] = pulse;
}

/* PWM ֵ��ȡ -------------------------------------------------------------*/
uint16_t Servo_GetPulse(ServoID id)
{
    if (id >= SERVO_NUM)
        return SERVO_MID_PULSE;
    return servo_tim.pulses[id];
}

/* ��Ȧת��Ϊ PWM ֵ (0~180�� -> 500~2500us) -----------------------------------*/
static uint16_t AngleToPulse(float angle)
{
    if (angle < 0.0f) angle = 0.0f;
    if (angle > 180.0f) angle = 180.0f;

    /* ӡ�߻����� */
    return (uint16_t)(SERVO_MIN_PULSE + (angle / 180.0f) * (SERVO_MAX_PULSE - SERVO_MIN_PULSE));
}

/* ��PWMֵת��Ϊ��Ȧ (500~2500us -> 0~180��) -----------------------------------*/
static float PulseToAngle(uint16_t pulse)
{
    if (pulse < SERVO_MIN_PULSE) pulse = SERVO_MIN_PULSE;
    if (pulse > SERVO_MAX_PULSE) pulse = SERVO_MAX_PULSE;

    return ((float)(pulse - SERVO_MIN_PULSE) / (SERVO_MAX_PULSE - SERVO_MIN_PULSE)) * 180.0f;
}

/* ���� PWM ֵ ---------------------------------------------------------*/
void Servo_SetPulse(ServoID id, uint16_t pulse_us)
{
    if (id >= SERVO_NUM)
        return;

    Servo_WritePulse(id, pulse_us);
    servo_tim.is_moving = 0;
}

/* ������Ȧ -----------------------------------------------------------*/
void Servo_SetAngle(ServoID id, float angle)
{
    if (id >= SERVO_NUM)
        return;

    uint16_t pulse = AngleToPulse(angle);
    Servo_SetPulse(id, pulse);
}

/* ƽ���ƶ���Ź� -----------------------------------------------------------*/
ServoStatus Servo_SetAngleSmooth(ServoID id, float target_angle, uint16_t move_time_ms)
{
    if (id >= SERVO_NUM)
        return SERVO_ERROR;

    if (move_time_ms == 0)
        return SERVO_ERROR;

    /* ��ȡ��ǰ PWM ֵ�� */
    uint16_t current_pulse = servo_tim.pulses[id];
    uint16_t target_pulse = AngleToPulse(target_angle);

    /* �����ƶ���� */
    servo_tim.move_start_pulse = current_pulse;
    servo_tim.move_target_pulse = target_pulse;
    servo_tim.move_duration_ms = move_time_ms;
    servo_tim.move_start_time = HAL_GetTick();
    servo_tim.is_moving = 1;

    return SERVO_OK;
}

/* ֹͣ��Ź� -----------------------------------------------------------*/
void Servo_Stop(ServoID id)
{
    if (id >= SERVO_NUM)
        return;

    servo_tim.is_moving = 0;
}

/* ��Ź������ - ���Ҫ�� main ѭ���е��� ---------------------------------*/
void Servo_Run(void)
{
    uint32_t elapsed = HAL_GetTick() - servo_tim.move_start_time;

    if (servo_tim.is_moving && elapsed < servo_tim.move_duration_ms)
    {
        /* ����ʱ����� */
        float ratio = (float)elapsed / (float)servo_tim.move_duration_ms;

        /* ���Լ��� */
        if (ratio > 1.0f) ratio = 1.0f;

        /* ������ PWM ֵ */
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
        /* �ƶ���ɣ���Ϊ������ֵ */
        Servo_WritePulse(SERVO1, servo_tim.move_target_pulse);
        servo_tim.pulses[SERVO1] = servo_tim.move_target_pulse;
        servo_tim.is_moving = 0;
    }
}
