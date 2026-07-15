#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_adc.h>
#include <stdio.h>
#include <stm32f4xx_ll_usart.h>

void adc1_init(void);
uint32_t volatile sensor_value = 0;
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

int main(){
    adc1_init();
    uart_init();
    
    while(1) {
        //start adc conversion
        LL_ADC_REG_StartConversionSWStart (ADC1);

        //wait conversion to be complete
        while (!LL_ADC_IsActiveFlag_EOCS (ADC1)) {}

        //read converted value
        sensor_value =  LL_ADC_REG_ReadConversionData32 (ADC1);
        printf("The sensor value is: %d\n\r", (int)sensor_value);
    }

}

void adc1_init(void) {
    //enable clock access to adc module
    LL_APB2_GRP1_EnableClock (LL_APB2_GRP1_PERIPH_ADC1);

    //enable clock access to adc channel port
    LL_AHB1_GRP1_EnableClock (LL_AHB1_GRP1_PERIPH_GPIOA);

    //set adc channel pin mode to analog
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_1, LL_GPIO_MODE_ANALOG);

    //set adc trigger
    LL_ADC_REG_SetTriggerSource (ADC1, LL_ADC_REG_TRIG_SOFTWARE);

    //set sampling sequence
    LL_ADC_REG_SetSequencerRanks (ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_1);

    //set sequencer length
    LL_ADC_REG_SetSequencerLength (ADC1, LL_ADC_REG_SEQ_SCAN_DISABLE);
    
    //enable adc
    LL_ADC_Enable (ADC1);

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