#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_rcc.h>
#include <stm32f4xx_ll_system.h>
#include <stm32f4xx_ll_utils.h>
#include <stm32f4xx_ll_gpio.h>

int main(void) {
    SysTick_Config(16000); //16k is a number of ticks between two periods, it'll be 1ms

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_5, LL_GPIO_MODE_OUTPUT);

    while(1) {
        LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_5);

        //LL_mDelay depends on systick congiguration
        LL_mDelay(1000); //delay for 1 second
    }
}


//there has to be a handler for interruption
void SysTick_Handler(void) {

}