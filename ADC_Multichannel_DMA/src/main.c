#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_adc.h>
#include <stm32f4xx_ll_dma.h>
#include <stm32f4xx_ll_usart.h>


#define NUM_OF_SENSORS  ((uint8_t)3)  //явное приведение типа (type cast) то есть 3 будет uint8_t

uint32_t volatile sensor_value = 0;
volatile uint16_t raw_sensor_data[NUM_OF_SENSORS];


void adc1_init(void);
void dma_init(void);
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
    while(1) {
        //start adc conversion
        LL_ADC_REG_StartConversionSWStart (ADC1);

        //wait conversion to be complete
        while (!LL_ADC_IsActiveFlag_EOCS (ADC1)) {}

        //read converted value
        sensor_value =  LL_ADC_REG_ReadConversionData32 (ADC1);
    }

}

void adc1_init(void) {
    //enable clock access to adc module
    LL_APB2_GRP1_EnableClock (LL_APB2_GRP1_PERIPH_ADC1);

    //enable clock access to adc channel port
    LL_AHB1_GRP1_EnableClock (LL_AHB1_GRP1_PERIPH_GPIOA);

    //set adc channel pin mode to analog
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_4, LL_GPIO_MODE_ANALOG);

    NVIC_SetPriority(ADC_IRQn, 0);
    NVIC_EnableIRQ(ADC_IRQn);


    //set adc clock
    LL_ADC_SetCommonClock ( __LL_ADC_COMMON_INSTANCE(ADC1) , LL_ADC_CLOCK_SYNC_PCLK_DIV2);

    //select adc internal channels - temp sensor and vref
    LL_ADC_SetCommonPathInternalCh (__LL_ADC_COMMON_INSTANCE(ADC1), LL_ADC_PATH_INTERNAL_VREFINT | LL_ADC_PATH_INTERNAL_TEMPSENSOR);

    //set the sequencer mode
    LL_ADC_SetSequencersScanMode (ADC1, LL_ADC_SEQ_SCAN_ENABLE);

    //set trigger source
    LL_ADC_REG_SetTriggerSource(ADC1, LL_ADC_REG_TRIG_SOFTWARE);

    //enable continuous mode
    LL_ADC_REG_SetContinuousMode (ADC1, LL_ADC_REG_CONV_SINGLE);

    //enable dma transfer
    LL_ADC_REG_SetDMATransfer (ADC1, LL_ADC_REG_DMA_TRANSFER_UNLIMITED);

    //set sequencer length
    LL_ADC_REG_SetSequencerLength (ADC1, LL_ADC_REG_SEQ_SCAN_ENABLE_3RANKS);

    //set sequence ranks
    LL_ADC_REG_SetSequencerRanks (ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_4);
    LL_ADC_REG_SetSequencerRanks (ADC1, LL_ADC_REG_RANK_2, LL_ADC_CHANNEL_VREFINT);
    LL_ADC_REG_SetSequencerRanks (ADC1, LL_ADC_REG_RANK_3, LL_ADC_CHANNEL_TEMPSENSOR);

    //set sampling time for each channel
    //enable eocs (end of conversion)interrupt
    LL_ADC_EnableIT_EOCS (ADC1);

    //enable adc ovr interrupt
    LL_ADC_EnableIT_OVR (ADC1);

    //enable adc module 
    LL_ADC_Enable(ADC1);
}


void dma_init(void) {
    //set dma priority
    NVIC_SetPriority(DMA2_Stream0_IRQn, 1);

    //enable dma interrupt
    NVIC_EnableIRQ(DMA2_Stream0_IRQn);

    //enable clock access to the dma
    LL_AHB1_GRP1_EnableClock (LL_AHB1_GRP1_PERIPH_DMA2);
     
    //select the dma channel
    LL_DMA_SetChannelSelection (DMA2, LL_DMA_STREAM_0, LL_DMA_CHANNEL_0);

    //configure dma transfer
    LL_DMA_ConfigTransfer (DMA2, LL_DMA_STREAM_0, 
                            LL_DMA_DIRECTION_PERIPH_TO_MEMORY | 
                            LL_DMA_MODE_CIRCULAR |
                            LL_DMA_PERIPH_NOINCREMENT |
                            LL_DMA_MEMORY_INCREMENT |
                            LL_DMA_PDATAALIGN_HALFWORD |
                            LL_DMA_MDATAALIGN_HALFWORD |
                            LL_DMA_PRIORITY_HIGH);

    //configure dma src and dst adresses
    LL_DMA_ConfigAddresses (DMA2, LL_DMA_STREAM_0, 
                            LL_ADC_DMA_GetRegAddr (ADC1, LL_ADC_DMA_REG_REGULAR_DATA), 
                            (uint32_t)&raw_sensor_data, 
                            LL_DMA_DIRECTION_PERIPH_TO_MEMORY);

    //set dma transfer length       
    LL_DMA_SetDataLength (DMA2, LL_DMA_STREAM_0, NUM_OF_SENSORS);

    //enable dma transfer complete interrupt
    LL_DMA_EnableIT_TC (DMA2, LL_DMA_STREAM_0);

    //enable the transfer error interrupt
    LL_DMA_EnableIT_TE (DMA2, LL_DMA_STREAM_0);
    
    //enable the dma stream
    LL_DMA_EnableStream (DMA2, LL_DMA_STREAM_0);
}


void ADC_IRQHandler(void) {
    if(LL_ADC_IsActiveFlag_OVR(ADC1) != 0) {
        printf("ADC: overrun \n\r");
    }
    else{
        //clear flag
        LL_ADC_ClearFlags_EOCS(ADC1);

        //do smth
        printf("ADC: end of conversion \n\r");
    }
}

void DMA2_Stream0_IRQHandler(void) {
    if(LL_DMA_IsActiveFlag_TC0(DMA2) != 0) {
        LL_DMA_ClearFlag_TC0(DMA2);

        //do smth
        printf("DMA: tranfer complete \n\r");
    }
    if(LL_DMA_IsActiveFlag_TE0(DMA2) != 0) {
        LL_DMA_ClearFlag_TE0(DMA2);

        //do smth
        printf("DMA: transfer error \n\r");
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
