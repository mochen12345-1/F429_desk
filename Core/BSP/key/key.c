/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   key 外设驱动源文件
  * @note    使用定时器消抖方案：
  *          EXTI触发 → 启动消抖定时器 → 10ms后定时器中断中再次确认电平
  *          确认为低电平才置位KEYx_State，主循环中消费后清零
  ******************************************************************************
  */

#include "key.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_tim.h"
#include "delay.h"
#include "LED.h"
#include "BUZZER.h"
#include "stdio.h"
/*============================ 全局变量 ======================================*/

/* 按键确认状态标志：1=确认按下，主循环消费后清零 */
uint8_t KEY1_State = 0;   /* KEY1 (PA0)  按键状态 */
uint8_t KEY2_State = 0;   /* KEY2 (PC13) 按键状态 */
float temperature =25.0f;

/* 按键消抖等待标志：1=正在消抖中，防止重复触发 */
volatile uint8_t KEY1_Pending = 0;
volatile uint8_t KEY2_Pending = 0;

/* 消抖定时器句柄（使用TIM2） */
TIM_HandleTypeDef htim2;

/*============================ 旧版轮询代码（已弃用） =========================*/

// static GPIO_InitTypeDef GPIO_InitStruct = {0};
// void KEY_Init(void)
// {
//     __HAL_RCC_GPIOA_CLK_ENABLE();
//     __HAL_RCC_GPIOC_CLK_ENABLE();
//     ...
// }

/*============================ 轮询扫描函数 ==================================*/

/**
  * @brief  按键扫描函数（轮询方式，带软件消抖）
  * @param  GPIOx:  GPIO端口 (如 GPIOA, GPIOC)
  * @param  GPIO_Pin: 引脚号 (如 GPIO_PIN_0)
  * @retval 1: 按键按下；0: 按键未按下
  * @note   两次读取之间延时10ms实现软件消抖
  */
uint8_t KEY_Scan(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    /* 第一次读取，检测引脚是否为低电平（按键按下） */
    if (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET)
    {
        delay_ms(10);  /* 延时10ms消抖 */

        /* 第二次读取，确认按键确实按下，非抖动 */
        if (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET)
        {
            return 1;  /* 按键确认按下 */
        }
    }

    return 0;  /* 按键未按下 */
}

/*============================ 消抖定时器初始化 ==============================*/

/**
  * @brief  初始化消抖定时器（TIM2）
  * @note   定时器配置为单次模式，10ms超时
  *         TIM2挂载在APB1总线上，默认时钟90MHz
  *         预分频 PSC = 9000-1 → 计数频率 = 90MHz/9000 = 10kHz
  *         自动重装 ARR = 100-1 → 超时时间 = 100/10kHz = 10ms
  */
void KEY_DebounceTIM_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();  /* 使能TIM2时钟 */

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 9000 - 1;        /* 预分频：90MHz/9000=10kHz */
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 100 - 1;            /* 自动重装：100/10kHz=10ms */
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&htim2);

    /* 使能TIM2更新中断 */
    HAL_NVIC_SetPriority(TIM2_IRQn, 2, 0);  /* 优先级低于EXTI，避免影响按键响应 */
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
}

/*============================ 按键初始化 ====================================*/

/**
  * @brief  按键初始化函数（中断方式 + 定时器消抖）
  * @note   KEY1 -> PA0  下降沿触发 -> EXTI0
  *         KEY2 -> PC13 下降沿触发 -> EXTI15_10
  *         STM32F4系列需使能SYSCFG时钟以使用EXTI
  */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* 初始化消抖定时器 */
    KEY_DebounceTIM_Init();

    /*----------- KEY1 (PA0) 中断配置 -----------*/
    __HAL_RCC_GPIOA_CLK_ENABLE();       /* 使能GPIOA时钟 */
    __HAL_RCC_SYSCFG_CLK_ENABLE();      /* 使能SYSCFG时钟（F4系列EXTI依赖SYSCFG） */

    GPIO_InitStruct.Pin = GPIO_PIN_0;            /* PA0引脚 */
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING; /* 下降沿触发中断 */
    GPIO_InitStruct.Pull = GPIO_PULLUP;          /* 上拉电阻，默认高电平 */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);      /* 初始化GPIOA Pin0 */

    HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0);  /* 设置EXTI0中断优先级：抢占1，子优先级0 */
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);          /* 使能EXTI0中断 */

    /*----------- KEY2 (PC13) 中断配置 -----------*/
    __HAL_RCC_GPIOC_CLK_ENABLE();       /* 使能GPIOC时钟 */
    // __HAL_RCC_SYSCFG_CLK_ENABLE();  /* SYSCFG已在上方使能，无需重复 */

    GPIO_InitStruct.Pin = GPIO_PIN_13;           /* PC13引脚 */
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING; /* 下降沿触发中断 */
    GPIO_InitStruct.Pull = GPIO_PULLUP;          /* 上拉电阻，默认高电平 */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);     /* 初始化GPIOC Pin13 */

    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 1, 0);  /* 设置EXTI15_10中断优先级 */
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);          /* 使能EXTI15_10中断 */
}

/*============================ EXTI中断服务函数 ==============================*/

/**
  * @brief  EXTI0 中断服务函数（KEY1 -> PA0）
  * @note   HAL内部会清除中断挂起标志，并调用回调函数
  */
void EXTI0_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}

/**
  * @brief  EXTI15_10 中断服务函数（KEY2 -> PC13）
  * @note   PC13属于EXTI13，中断线10~15共享此入口
  */
void EXTI15_10_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13);
}

/*============================ 消抖定时器中断服务 ============================*/

/**
  * @brief  TIM2 中断服务函数（消抖定时器）
  * @note   10ms超时后进入，再次确认按键电平
  */
void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
}

/*============================ EXTI回调函数 ==================================*/

/**
  * @brief  GPIO外部中断回调函数（由HAL_GPIO_EXTI_IRQHandler调用）
  * @param  GPIO_Pin: 触发中断的引脚号
  * @note   中断中只做两件事：置Pending标志 + 启动消抖定时器
  *         10ms后定时器回调中再次确认电平，有效才置KEYx_State
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    /* KEY1 (PA0) 中断回调 */
    if (GPIO_Pin == GPIO_PIN_0 && KEY1_Pending == 0)
    {
        KEY1_Pending = 1;  /* 置位消抖等待标志，防止10ms内重复触发 */
        __HAL_TIM_SET_COUNTER(&htim2, 0);   /* 重置计数器 */
        HAL_TIM_Base_Start_IT(&htim2);       /* 启动消抖定时器 */
    }

    /* KEY2 (PC13) 中断回调 */
    if (GPIO_Pin == GPIO_PIN_13 && KEY2_Pending == 0)
    {
        KEY2_Pending = 1;  /* 置位消抖等待标志，防止10ms内重复触发 */
        __HAL_TIM_SET_COUNTER(&htim2, 0);   /* 重置计数器 */
        HAL_TIM_Base_Start_IT(&htim2);       /* 启动消抖定时器 */
    }
}

/**
  * @brief  按键处理函数（在主循环中周期性调用）
  * @retval 当前温度设定值
  * @note   KEY1 (上调键): 每次按下温度+0.1度，上限45.0度
  *         KEY2 (下调键): 每次按下温度-0.1度，下限10.0度
  *         按键状态由消抖定时器回调置位，此处消费后清零
  */
float KEY_run(void)
{
    /* KEY1 按下：温度上调 */
    if (KEY1_State == 1)
    {
        if (temperature > 45.0f)
        {
            temperature = 45.0f;                    /* 达到上限，钳位在45.0度 */
            printf("temperature too high,please reset to 25.0 C\r\n");
        }
        else
        {
            temperature += 0.1f;                    /* 每次按下增加0.1度 */
            printf("KEY1 down!  temperature: %.1f C\r\n", temperature);
        }
        KEY1_State = 0;                             /* 消费按键标志，等待下次按键事件 */
    }

    /* KEY2 按下：温度下调 */
    if (KEY2_State == 1)
    {
        if (temperature < 10.0f)
        {
            temperature = 10.0f;                    /* 达到下限，钳位在10.0度 */
            printf("temperature too low,please reset to 25.0 C\r\n");
        }
        else
        {
            temperature -= 0.1f;                    /* 每次按下减少0.1度 */
            printf("KEY2 down!  temperature: %.1f C\r\n", temperature);
        }
        KEY2_State = 0;                             /* 消费按键标志，等待下次按键事件 */
    }

    return temperature;                             /* 返回当前温度设定值 */
}
