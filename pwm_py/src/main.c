#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_tim.h>
#include <stm32f4xx_ll_rcc.h>
#include <stm32f4xx_ll_system.h>
#include <stm32f4xx_ll_utils.h>
#include <stm32f4xx_ll_usart.h>

void usart_init(void);
static void led_init(void);
int usart_read();
void tim2_oc_init(void);

int main() {
    led_init();
    usart_init();
    tim2_oc_init();
    SysTick_Config(16000);


    int brightness = 0;

    while (1)
    {
        brightness = usart_read();
        LL_TIM_OC_SetCompareCH1(TIM2, brightness);  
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



int usart_read(void) {
    int value = 0;
    char c;

    while (1) {
        while (!LL_USART_IsActiveFlag_RXNE(USART2)) {
        }

        c = LL_USART_ReceiveData8(USART2);

        if (c == '\n' || c == '\r') {
            break;
        }

        if (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
        }
    }

    if (value < 0) {
        value = 0;
    }

    if (value > 999) {
        value = 999;
    }

    return value;
}