#include <stm32f4xx.h>
#include <stm32f4xx_ll_rcc.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_tim.h>
#include <stdio.h>

void tim2_oc_init(void); //output compare
void tim3_ic_init(void); //input capture

uint32_t volatile timestamp = 0;


int main(){
    tim2_oc_init();
    tim3_ic_init();

    while(1) {
        while(!LL_TIM_IsActiveFlag_CC1(TIM3)) {}   // ждём захват

        timestamp = LL_TIM_IC_GetCaptureCH1(TIM3); // читаем значение
        LL_TIM_ClearFlag_CC1(TIM3);                // сбрасываем флаг
    }
}

    //output compare
void tim2_oc_init(void){
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_5, LL_GPIO_MODE_ALTERNATE);

    //set alternate function type
    LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_5, LL_GPIO_AF_1);



    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
    
    LL_TIM_SetPrescaler (TIM2, 1600-1); // 16 000 000 / 1600 = 10 000

    //set output compare mode toggle
    LL_TIM_OC_SetMode (TIM2, LL_TIM_CHANNEL_CH1, LL_TIM_OCMODE_TOGGLE);

    //enable compare interrupt channel

    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH1);

    LL_TIM_SetAutoReload (TIM2, 10000-1); // 10 000 / 10 000 = 1 Hz

    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH1);


    //нужен короче потому что без этого на 0 одновременно еще переполняется поэтому этот сигнал компейр ваще мизерный
    LL_TIM_OC_SetCompareCH1(TIM2, 5000);


    //reset the counter
    LL_TIM_SetCounter (TIM2, 0);

    LL_TIM_EnableCounter (TIM2);

}


void tim3_ic_init(void) {
    //enable clock for tim3
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);

    //enable clock for gpio a6
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    //set pin6 as output
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_6, LL_GPIO_MODE_ALTERNATE);
    //set pin6 as alternate output or idk for tim3
    LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_6, LL_GPIO_AF_2);


    //prescale the timer 3 to 1kHz frequency
    LL_TIM_SetPrescaler(TIM3, 16000-1);

    //enable active input
    LL_TIM_IC_SetActiveInput(TIM3, LL_TIM_CHANNEL_CH1, LL_TIM_ACTIVEINPUT_DIRECTTI);

    //set polarity rising falling or both
    LL_TIM_IC_SetPolarity (TIM3, LL_TIM_CHANNEL_CH1, LL_TIM_IC_POLARITY_RISING);

    //enable channel compare mode
    LL_TIM_CC_EnableChannel (TIM3, LL_TIM_CHANNEL_CH1);

    //enable the counter
    LL_TIM_EnableCounter (TIM3);
}

