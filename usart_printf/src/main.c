#include <stdio.h>
#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_usart.h>
#include <stm32f4xx_ll_gpio.h>


void uart_init(void);
void uart_write(char ch);

int __io_putchar(int ch) {
    uart_write((char)ch);
    return ch;
}

int _write(int file, char *ptr, int len) {
    for (int i = 0; i < len; i++) {
        __io_putchar(ptr[i]);
    }
    return len;
}

int main() {
    uart_init();
    while(1) {
        printf("Teormech quiz2 full points pls pls\r\n");
        for (volatile uint32_t i = 0; i < 500000; i++) {}
    }
}

void uart_init(void) {
    //clocking gpioa
    LL_AHB1_GRP1_EnableClock (LL_AHB1_GRP1_PERIPH_GPIOA);

    //clocking apb1 usart2
    LL_APB1_GRP1_EnableClock (LL_APB1_GRP1_PERIPH_USART2);

    //setting alternate mode, usart2
    LL_GPIO_SetPinMode (GPIOA, LL_GPIO_PIN_2, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_0_7 (GPIOA, LL_GPIO_PIN_2, LL_GPIO_AF_7);

    //configuring usart2 port
    LL_USART_Disable (USART2);
    //direction
    LL_USART_SetTransferDirection (USART2, LL_USART_DIRECTION_TX);
    //Configure Character frame format (Datawidth, Parity control, Stop Bits)
    LL_USART_ConfigCharacter (USART2, LL_USART_DATAWIDTH_8B, LL_USART_PARITY_NONE, LL_USART_STOPBITS_1);
    //Baud rate
    LL_USART_SetBaudRate (USART2, 16000000, LL_USART_OVERSAMPLING_16, 115200);  

    LL_USART_Enable (USART2);


}


void uart_write(char ch) {
    //wait for flag (we check if the transmit data is empty to send new)
    while (!LL_USART_IsActiveFlag_TXE (USART2)){
    }
    //write the data
        LL_USART_TransmitData8 (USART2, ch);
}
