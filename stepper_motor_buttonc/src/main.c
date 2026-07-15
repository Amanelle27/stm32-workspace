#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_exti.h>
#include <stm32f4xx_ll_system.h>
#include <stm32f4xx_ll_tim.h>
#include <stm32f4xx_hal.h>

void gpio_interrupt_init(void);
void tim2_oc_init(void);
void output_init(void);

volatile int autoRel = 100;

volatile uint32_t msTicks = 0;
volatile uint32_t last_btn0 = 0;
volatile uint32_t last_btn1 = 0;
volatile uint32_t last_btn2 = 0;

int main(void)
{
    tim2_oc_init();
    gpio_interrupt_init();
    output_init();
    

    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_1);

    SysTick_Config(16000);

    while (1)
    {
    }
}

void tim2_oc_init(void)
{
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);

    // 16 000 000 / 1600 = 10 000 Hz
    LL_TIM_SetPrescaler(TIM2, 160 - 1);

    // Output Compare Toggle mode
    LL_TIM_OC_SetMode(TIM2, LL_TIM_CHANNEL_CH1, LL_TIM_OCMODE_TOGGLE);

    LL_TIM_OC_SetCompareCH1(TIM2, 0);

    // Enable channel 1
    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH1);

    // 10 000 / 100 = 100 Hz toggle
    LL_TIM_SetAutoReload(TIM2, 100 - 1);

    LL_TIM_SetCounter(TIM2, 0);

    LL_TIM_EnableCounter(TIM2);
}

void gpio_interrupt_init(void)
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_3, LL_GPIO_MODE_INPUT);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_2, LL_GPIO_MODE_INPUT);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_4, LL_GPIO_MODE_INPUT);

    LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_3, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_2, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_4, LL_GPIO_PULL_UP);

    // Enable clock access to EXTI/SYSCFG module
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);

    // Set EXTI source as PB0, PB1, PB2
    LL_SYSCFG_SetEXTISource(LL_SYSCFG_EXTI_PORTA, LL_SYSCFG_EXTI_LINE3);
    LL_SYSCFG_SetEXTISource(LL_SYSCFG_EXTI_PORTA, LL_SYSCFG_EXTI_LINE2);
    LL_SYSCFG_SetEXTISource(LL_SYSCFG_EXTI_PORTA, LL_SYSCFG_EXTI_LINE4);

    // Enable EXTI lines
    LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_3);
    LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_2);
    LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_4);

    // Rising edge trigger
    LL_EXTI_EnableFallingTrig_0_31(LL_EXTI_LINE_3);
    LL_EXTI_EnableFallingTrig_0_31(LL_EXTI_LINE_2);
    LL_EXTI_EnableFallingTrig_0_31(LL_EXTI_LINE_4);

    LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_3);
    LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_2);
    LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_4);

    NVIC_ClearPendingIRQ(EXTI3_IRQn);
    NVIC_ClearPendingIRQ(EXTI2_IRQn);
    NVIC_ClearPendingIRQ(EXTI4_IRQn);

    


    NVIC_EnableIRQ(EXTI3_IRQn);
    NVIC_EnableIRQ(EXTI2_IRQn);
    NVIC_EnableIRQ(EXTI4_IRQn);
}

void EXTI3_IRQHandler(void)   // PA3 – Направление
{
    if (LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_3) != RESET)
    {
        LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_3);

        // 1. Ждём 10 мкс и проверяем, что кнопка ещё нажата
        for (volatile uint32_t i = 0; i < 160; i++) __NOP();
        if (LL_GPIO_ReadInputPort(GPIOA) & LL_GPIO_PIN_3) return;

        // 2. Антидребезг 200 мс
        if ((msTicks - last_btn0) > 200) {
            last_btn0 = msTicks;

            // 3. Останавливаем таймер, переключаем DIR, запускаем снова
            LL_TIM_DisableCounter(TIM2);
            LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_1);
            for (volatile uint32_t i = 0; i < 320; i++) __NOP(); // 20 мкс пауза
            LL_TIM_EnableCounter(TIM2);
        }
    }
}

void EXTI2_IRQHandler(void)
{
    if (LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_2) != RESET)
    {
        if ((autoRel >= 120) && (msTicks - last_btn1 > 150))
        {
            last_btn1 = msTicks;

            autoRel -= 100;

            LL_TIM_SetAutoReload(TIM2, autoRel - 1);
            LL_TIM_SetCounter(TIM2, 0);
        }

        LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_2);
    }
}

void EXTI4_IRQHandler(void)
{
    if (LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_4) != RESET)
    {
        if ((autoRel <= 65400) && (msTicks - last_btn2 > 150))
        {
            last_btn2 = msTicks;

            autoRel += 100;

            LL_TIM_SetAutoReload(TIM2, autoRel - 1);
            LL_TIM_SetCounter(TIM2, 0);
        }

        LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_4);
    }
}

void output_init(void)
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

    // PA0 = TIM2_CH1
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_0, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_0, LL_GPIO_AF_1);

    // PA1 = DIR
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_1, LL_GPIO_MODE_OUTPUT);
}

void SysTick_Handler(void)
{
    msTicks++;
}