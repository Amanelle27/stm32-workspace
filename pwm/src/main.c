    #include <stm32f4xx.h>
    #include <stm32f4xx_ll_bus.h>
    #include <stm32f4xx_ll_gpio.h>
    #include <stm32f4xx_ll_tim.h>
    #include <stm32f4xx_ll_rcc.h>
    #include <stm32f4xx_ll_system.h>
    #include <stm32f4xx_ll_utils.h>

    void tim2_oc_init(void);
    static void led_init(void);

    int main(){
        tim2_oc_init();
        led_init();
        SysTick_Config(16000);

        uint32_t brightness = 0;
        int step = 5;

        while (1)
        {
            LL_TIM_OC_SetCompareCH1(TIM2, brightness);

            brightness += step;

            if (brightness >= 999)
            {
                brightness = 999;
                step = -5;
            }

            if (brightness == 0)
            {
                step = 5;
            }

            LL_mDelay(10);
        }
    }

    //output compare
    void tim2_oc_init(void){


        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
        
        LL_TIM_SetPrescaler (TIM2, 16-1); // 16 000 000 / 16 = 1 000 000

        //set output compare mode pwm
        LL_TIM_OC_SetMode (TIM2, LL_TIM_CHANNEL_CH1, LL_TIM_OCMODE_PWM1);

        LL_TIM_OC_SetCompareCH1 (TIM2, 100);

        //enable compare interrupt channel

        LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH1);

        LL_TIM_SetAutoReload (TIM2, 1000-1); // 1 000 000 / 1000 = 1000 Hz

        //reset the counter
        LL_TIM_SetCounter (TIM2, 0);

        LL_TIM_EnableCounter (TIM2);

    }

    static void led_init(void) {


        LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

        LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_5, LL_GPIO_MODE_ALTERNATE);

        //set alternate function type
        LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_5, LL_GPIO_AF_1);
    }

    void SysTick_Handler(void) {

    }
