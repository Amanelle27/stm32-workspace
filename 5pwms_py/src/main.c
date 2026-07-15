#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_tim.h>
#include <stm32f4xx_ll_rcc.h>
#include <stm32f4xx_ll_system.h>
#include <stm32f4xx_ll_utils.h>
#include <stm32f4xx_ll_usart.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


void usart_init(void);
static void led_init(void);
void usart_read();
void tim_oc_init(void);
int buffer[5];

int main() {
    led_init();
    usart_init();
    tim_oc_init();
    SysTick_Config(16000);

    while (1)
    {
        usart_read();
        LL_TIM_OC_SetCompareCH1(TIM2, buffer[0]);  
        LL_TIM_OC_SetCompareCH2(TIM2, buffer[1]);  
        LL_TIM_OC_SetCompareCH3(TIM2, buffer[2]);  
        LL_TIM_OC_SetCompareCH1(TIM3, buffer[3]);  
        LL_TIM_OC_SetCompareCH2(TIM3, buffer[4]);  
        LL_mDelay(10);
    }
}

//output compare
void tim_oc_init(void){


    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
    
    LL_TIM_SetPrescaler (TIM2, 16-1); // 16 000 000 / 16 = 1 000 000

    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);
    
    LL_TIM_SetPrescaler (TIM3, 16-1); 

    //set output compare mode pwm
    LL_TIM_OC_SetMode (TIM2, LL_TIM_CHANNEL_CH1, LL_TIM_OCMODE_PWM1);
    LL_TIM_OC_SetCompareCH1 (TIM2, 100);

    LL_TIM_OC_SetMode (TIM2, LL_TIM_CHANNEL_CH2, LL_TIM_OCMODE_PWM1);
    LL_TIM_OC_SetCompareCH2 (TIM2, 100);

    LL_TIM_OC_SetMode (TIM2, LL_TIM_CHANNEL_CH3, LL_TIM_OCMODE_PWM1);
    LL_TIM_OC_SetCompareCH3 (TIM2, 100);

    LL_TIM_OC_SetMode (TIM3, LL_TIM_CHANNEL_CH1, LL_TIM_OCMODE_PWM1);
    LL_TIM_OC_SetCompareCH1 (TIM3, 100);

    LL_TIM_OC_SetMode (TIM3, LL_TIM_CHANNEL_CH2, LL_TIM_OCMODE_PWM1);
    LL_TIM_OC_SetCompareCH2 (TIM3, 100);

    //enable compare interrupt channel

    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH2);
    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH3);
    LL_TIM_CC_EnableChannel(TIM3, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_EnableChannel(TIM3, LL_TIM_CHANNEL_CH2);

    LL_TIM_SetAutoReload (TIM2, 1000-1); // 1 000 000 / 1000 = 1000 Hz
    LL_TIM_SetAutoReload (TIM3, 1000-1);

    //reset the counter
    LL_TIM_SetCounter (TIM2, 0);
    LL_TIM_EnableCounter (TIM2);

    LL_TIM_SetCounter (TIM3, 0);
    LL_TIM_EnableCounter (TIM3);

}

static void led_init(void) {

        LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
        LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_5, LL_GPIO_MODE_ALTERNATE);
        //set alternate function type
        LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_5, LL_GPIO_AF_1);

        LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_1, LL_GPIO_MODE_ALTERNATE);
        //set alternate function type
        LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_1, LL_GPIO_AF_1);

        LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_2, LL_GPIO_MODE_ALTERNATE);
        //set alternate function type
        LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_2, LL_GPIO_AF_1);

        LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_6, LL_GPIO_MODE_ALTERNATE);
        //set alternate function type
        LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_6, LL_GPIO_AF_2);

        LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_7, LL_GPIO_MODE_ALTERNATE);
        //set alternate function type
        LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_7, LL_GPIO_AF_2);
    }

void SysTick_Handler(void) {

}


void usart_init(void) {
    //clocking gpioa
    LL_AHB1_GRP1_EnableClock (LL_AHB1_GRP1_PERIPH_GPIOA);

    //clocking apb1 usart2
    LL_APB1_GRP1_EnableClock (LL_APB1_GRP1_PERIPH_USART2);

    //setting alternate mode, usart2
    LL_GPIO_SetPinMode (GPIOA, LL_GPIO_PIN_3, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_3, LL_GPIO_AF_7);

    //configuring usart2 port
    LL_USART_Disable (USART2);
    //direction
    LL_USART_SetTransferDirection (USART2, LL_USART_DIRECTION_RX);
    //Configure Character frame format (Datawidth, Parity control, Stop Bits)
    LL_USART_ConfigCharacter (USART2, LL_USART_DATAWIDTH_8B, LL_USART_PARITY_NONE, LL_USART_STOPBITS_1);
    //Baud rate
    LL_USART_SetBaudRate (USART2, 16000000, LL_USART_OVERSAMPLING_16, 115200);  

    LL_USART_Enable (USART2);
}


void usart_read(void) {
    char rx_buffer[50];
    int idx = 0;
    char c;

    while (1) {
        while (!LL_USART_IsActiveFlag_RXNE(USART2)) {
        }

        c = LL_USART_ReceiveData8(USART2);
        if (c == '\n') {
            break;
        }
        rx_buffer[idx] = c;
        idx++;
    }
    rx_buffer[idx] = '\0';


    char* start = rx_buffer;
    char* stop;
    for (int i = 0; i < 5; i++) {
        stop = strchr(start, ',');

        if(stop != NULL) {
            char saved = *stop;
            *stop = '\0';

            buffer[i] = atoi(start);
            *stop = saved;
            start = stop + 1;
        }
        else{
            buffer[i] = atoi(start);
            break;
        }
    }

    

}   