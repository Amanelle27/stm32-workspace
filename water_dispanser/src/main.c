#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_tim.h>

#define PUMP_IN1 LL_GPIO_PIN_0   // PA0 -> IN1 L298N
#define PUMP_IN2 LL_GPIO_PIN_1   // PA1 -> IN2 L298N

#define TRIG     LL_GPIO_PIN_5   // PA5 -> Trig HC-SR04
#define ECHO     LL_GPIO_PIN_6   // PA6 -> Echo HC-SR04

volatile uint32_t msTicks = 0;

void SysTick_Handler(void)
{
    msTicks++;
}

void delay_ms(uint32_t ms)
{
    uint32_t start = msTicks;
    while ((msTicks - start) < ms) {}
}

void tim2_init_us(void)
{
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);

    // если STM32 работает на 16 MHz: 1 tick = 1 us
    LL_TIM_SetPrescaler(TIM2, 16 - 1);
    LL_TIM_SetAutoReload(TIM2, 0xFFFFFFFF);
    LL_TIM_SetCounter(TIM2, 0);
    LL_TIM_EnableCounter(TIM2);
}

void delay_us(uint32_t us)
{
    uint32_t start = LL_TIM_GetCounter(TIM2);
    while ((LL_TIM_GetCounter(TIM2) - start) < us) {}
}

void gpio_init(void)
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

    // PA0 насос IN1
    LL_GPIO_SetPinMode(GPIOA, PUMP_IN1, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOA, PUMP_IN1, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(GPIOA, PUMP_IN1, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_SetPinPull(GPIOA, PUMP_IN1, LL_GPIO_PULL_NO);

    // PA1 насос IN2
    LL_GPIO_SetPinMode(GPIOA, PUMP_IN2, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOA, PUMP_IN2, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(GPIOA, PUMP_IN2, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_SetPinPull(GPIOA, PUMP_IN2, LL_GPIO_PULL_NO);

    // PA5 Trig
    LL_GPIO_SetPinMode(GPIOA, TRIG, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOA, TRIG, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(GPIOA, TRIG, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_SetPinPull(GPIOA, TRIG, LL_GPIO_PULL_NO);

    // PA6 Echo
    LL_GPIO_SetPinMode(GPIOA, ECHO, LL_GPIO_MODE_INPUT);
    LL_GPIO_SetPinPull(GPIOA, ECHO, LL_GPIO_PULL_DOWN);

    // всё выключено на старте
    LL_GPIO_ResetOutputPin(GPIOA, PUMP_IN1);
    LL_GPIO_ResetOutputPin(GPIOA, PUMP_IN2);
    LL_GPIO_ResetOutputPin(GPIOA, TRIG);
}

void pump_on(void)
{
    // как у тебя заработало: PA0 HIGH, PA1 LOW
    LL_GPIO_SetOutputPin(GPIOA, PUMP_IN1);
    LL_GPIO_ResetOutputPin(GPIOA, PUMP_IN2);
}

void pump_off(void)
{
    LL_GPIO_ResetOutputPin(GPIOA, PUMP_IN1);
    LL_GPIO_ResetOutputPin(GPIOA, PUMP_IN2);
}

int object_detected(void)
{
    uint32_t timeout;

    // короткий импульс на Trig
    LL_GPIO_ResetOutputPin(GPIOA, TRIG);
    delay_us(2);

    LL_GPIO_SetOutputPin(GPIOA, TRIG);
    delay_us(10);
    LL_GPIO_ResetOutputPin(GPIOA, TRIG);

    // ждем, появится ли Echo HIGH
    timeout = 30000;

    while (!LL_GPIO_IsInputPinSet(GPIOA, ECHO))
    {
        if (timeout-- == 0)
        {
            return 0; // объект не увидел
        }

        delay_us(1);
    }

    return 1; // Echo пришел, объект увидел
}

int main(void)
{
    SystemCoreClockUpdate();

    gpio_init();
    tim2_init_us();

    SysTick_Config(SystemCoreClock / 1000);

    while (1)
    {
        if (object_detected())
        {
            // льет ровно 3 секунды
            pump_on();
            delay_ms(5000);
            pump_off();

            // пауза, чтобы не включался сразу по кругу
            delay_ms(3000);

            // ждем, пока объект уберут
            while (object_detected())
            {
                delay_ms(200);
            }
        }

        delay_ms(100);
    }
}