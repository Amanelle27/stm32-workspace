#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_rcc.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_system.h>
#include <stm32f4xx_ll_utils.h>


int main(void) {
    SysTick_Config(16000);

    //Enable clock for gpioc
    LL_AHB1_GRP1_EnableClock (LL_AHB1_GRP1_PERIPH_GPIOC);
    LL_GPIO_SetPinMode (GPIOC, LL_GPIO_PIN_13, LL_GPIO_MODE_OUTPUT);

    while(1) {
        LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_5);

        //LL_mDelay depends on systick congiguration
        LL_mDelay(1000); //delay for 1 second
    }

}

void SysTick_Handler(void) {
    
}