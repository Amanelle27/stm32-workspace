#include <stm32f4xx_hal.h>

static void MX_GPIO_Init(void);

void LED12_blink(int tim) {
  static uint32_t tmr;
  
  if (HAL_GetTick() - tmr >= tim) {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_12);
    tmr = HAL_GetTick();
  }
}

void LED8_blink(int tim) {
  static uint32_t tmr;
  
  if (HAL_GetTick() - tmr >= tim) {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
    tmr = HAL_GetTick();
  }
}


int main(void) {
    HAL_Init();
    MX_GPIO_Init();


    while(1) {
        LED12_blink(50);
        LED8_blink(120);
    }

}

static void MX_GPIO_Init(void){
    GPIO_InitTypeDef GPIO_InitStruct = {0};
     __HAL_RCC_GPIOB_CLK_ENABLE();

     GPIO_InitStruct.Pin = GPIO_PIN_12;
     GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
     GPIO_InitStruct.Pull = GPIO_NOPULL;
     GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

     HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

     GPIO_InitStruct.Pin = GPIO_PIN_8;
     GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
     GPIO_InitStruct.Pull = GPIO_NOPULL;
     GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

     HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

}


void SysTick_Handler(void) {
    HAL_IncTick();
}