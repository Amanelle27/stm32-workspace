#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_usart.h>

void usart_init(void);
static void led_init(void);
char usart_read();

int main() {
    usart_init();
    led_init();
    char ch;
    while(1) {
        ch = usart_read();
        if (ch == '1'){ 
            LL_GPIO_SetOutputPin (GPIOB, LL_GPIO_PIN_12);
        }
        else {
            LL_GPIO_ResetOutputPin (GPIOB, LL_GPIO_PIN_12);
        }
    }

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

char usart_read(void) {
    //wait for flag (we check if read data register is empty or not)
    while (!LL_USART_IsActiveFlag_RXNE (USART2)){
    }
    //read the data
    return LL_USART_ReceiveData8 (USART2);
}


