#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_tim.h>

void tim2_1hz_init(void);
static void led_init(void);

int main(){
    tim2_1hz_init();
    led_init();

    while(1) {
        while(!LL_TIM_IsActiveFlag_UPDATE (TIM2)) {}
        LL_TIM_ClearFlag_UPDATE (TIM2);
        LL_GPIO_TogglePin(GPIOB, LL_GPIO_PIN_12);
    }
}

void tim2_1hz_init(void){


    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
    
    LL_TIM_SetPrescaler (TIM2, 1600-1); // 16 000 000 / 1600 = 10 000

    LL_TIM_SetAutoReload (TIM2, 10000-1); // 10 000 / 10 000 = 1 Hz

    LL_TIM_EnableCounter (TIM2);

}

static void led_init(void) {
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};


    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);

    GPIO_InitStruct.Pin = LL_GPIO_PIN_12;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

    LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

