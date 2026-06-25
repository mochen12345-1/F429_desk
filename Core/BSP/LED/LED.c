
/**
  ******************************************************************************
  * @file    bsp_led.c
  * @brief   LED 外设驱动源文件
  ******************************************************************************
  */

#include "LED.h"
#include"stm32f4xx_hal.h"

/* 私有变量 ---------------------------------------------------------*/
static GPIO_InitTypeDef GPIO_InitStruct = {0};

/* 公有函数 ---------------------------------------------------------*/

/**
  * @brief  初始化 LED 对应的 GPIO 引脚
  * @retval None
  */
void LED_Init(void)
{
    /* 1. 使能 GPIO 时钟 */
    __HAL_RCC_GPIOH_CLK_ENABLE();

    /* 2. 配置 GPIO 参数 */
    GPIO_InitStruct.Pin   = LED_RED_PIN | LED_GREEN_PIN | LED_YELLOW_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    /* 3. 初始化 GPIO */
    HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);

    /* 4. 默认关闭 LED（假设低电平点亮） */
    LED_OFF(LED_RED_PORT, LED_RED_PIN);
    LED_OFF(LED_GREEN_PORT, LED_GREEN_PIN);
    LED_OFF(LED_YELLOW_PORT, LED_YELLOW_PIN);
}

/**
  * @brief  控制单个 LED 开关
  * @param  led: LED 编号
  * @param  state: GPIO_PIN_SET / GPIO_PIN_RESET
  * @retval None
  */
void LED_Control(LED_TypeDef led, GPIO_PinState state)
{
    switch (led)
    {
        case LED_RED:
            HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, state);
            break;
        case LED_GREEN:
            HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, state);
            break;
        case LED_YELLOW:
            HAL_GPIO_WritePin(LED_YELLOW_PORT, LED_YELLOW_PIN, state);
            break;
        default:
            break;
    }
}

/**
  * @brief  翻转 LED 状态
  * @param  led: LED 编号
  * @retval None
  */
void LED_Toggle(LED_TypeDef led)
{
    switch (led)
    {
        case LED_RED:
            HAL_GPIO_TogglePin(LED_RED_PORT, LED_RED_PIN);
            break;
        case LED_GREEN:
            HAL_GPIO_TogglePin(LED_GREEN_PORT, LED_GREEN_PIN);
            break;
        case LED_YELLOW:
            HAL_GPIO_TogglePin(LED_YELLOW_PORT, LED_YELLOW_PIN);
            break;
        default:
            break;
    }
}

