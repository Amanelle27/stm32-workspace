#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_exti.h>
#include <stm32f4xx_ll_system.h>

void gpio_interrupt_init();
void led_init();

int main() {
    gpio_interrupt_init();
    led_init();
    while(1) {
        
    }
}

void gpio_interrupt_init(void){

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);

    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_13, LL_GPIO_MODE_INPUT);

    LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_13, LL_GPIO_PULL_DOWN);

    //enable clock access to exti (external interrupt) module 
    LL_APB2_GRP1_EnableClock (LL_APB2_GRP1_PERIPH_SYSCFG);

    //set exti source as pc13
    LL_SYSCFG_SetEXTISource (LL_SYSCFG_EXTI_PORTC, LL_SYSCFG_EXTI_LINE13);
    
    //enable exti line 
    LL_EXTI_EnableIT_0_31 (LL_EXTI_LINE_13);

    //set the trigger
    LL_EXTI_EnableFallingTrig_0_31 (LL_EXTI_LINE_13);

    //enable nvic interrupt
    NVIC_EnableIRQ(EXTI15_10_IRQn);

    //set the interrupt priority 
    NVIC_SetPriority(EXTI15_10_IRQn, 0);
}

void user_button_callback(void){
    LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_5);
}

void EXTI15_10_IRQHandler(void) {
    if (LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_13) != RESET){
        user_button_callback();
        LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_13);
    }
    
}

void led_init(void){

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_5, LL_GPIO_MODE_OUTPUT);

}