#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_tim.h>

void gpio_init(void);
void tim2_1hz_init(void);

int main(){
    gpio_init();
    tim2_1hz_init();

    LL_GPIO_ResetOutputPin (GPIOA, LL_GPIO_PIN_1);

    while(1) {
        while(!LL_TIM_IsActiveFlag_UPDATE (TIM2)) {}
        LL_TIM_ClearFlag_UPDATE (TIM2);
        LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_0);
    }
    

}

void tim2_1hz_init(void){


    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
    
    LL_TIM_SetPrescaler (TIM2, 1600-1); // 16 000 000 / 1600 = 10 000

    LL_TIM_SetAutoReload (TIM2, 100-1); // 10 000 / 10 0 = 1 Hz

    LL_TIM_EnableCounter (TIM2);
}

void gpio_init(void) {
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_GPIO_SetPinMode (GPIOA, LL_GPIO_PIN_1, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode (GPIOA, LL_GPIO_PIN_0, LL_GPIO_MODE_OUTPUT);

}