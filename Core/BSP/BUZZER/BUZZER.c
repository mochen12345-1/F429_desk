
/**
  ******************************************************************************
  * @file    bsp_BUZZER.c
  * @brief   LED 外设驱动源文件
  ******************************************************************************
  */

#include "BUZZER.h"
#include"stm32f4xx_hal.h"

static GPIO_InitTypeDef GPIO_InitStruct = {0};
void BUZZER_Init(void)

{
__HAL_RCC_GPIOI_CLK_ENABLE();
GPIO_InitStruct.Pin = BUZZER_PIN;
GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
GPIO_InitStruct.Pull = GPIO_PULLDOWN;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
HAL_GPIO_Init(BUZZER_PORT, &GPIO_InitStruct);
HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    
}
void BUZZER_Control(GPIO_PinState state)
{
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, state);
}

void BUZZER_Toggle(void)
{
    HAL_GPIO_TogglePin(BUZZER_PORT, BUZZER_PIN);
}


