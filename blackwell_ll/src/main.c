#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>

static void LED_Init(void);
static void SysTick_Init(void);
static uint32_t GetTick(void);

static volatile uint32_t time = 0;

void LED12_blink(int tim) {
  static uint32_t tmr;
  
  if (GetTick() - tmr >= tim) {
    LL_GPIO_TogglePin(GPIOB, GPIO_PIN_12);
    tmr = GetTick();
  }
}

void LED8_blink(int tim) {
  static uint32_t tmr;
  
  if (GetTick() - tmr >= tim) {
    LL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
    tmr = GetTick();
  }
}


int main(void) {
    LED_Init();
    SysTick_Init();
    while(1) {
        LED12_blink(200);
        LED8_blink(700);
    }
}

static void LED_Init(void) {
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};


    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);

    GPIO_InitStruct.Pin = LL_GPIO_PIN_12;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

    LL_GPIO_Init(GPIOB, &GPIO_InitStruct);


    GPIO_InitStruct.Pin = LL_GPIO_PIN_8;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

    LL_GPIO_Init(GPIOB, &GPIO_InitStruct);

}

static void SysTick_Init(void){
    SystemCoreClockUpdate();
    SysTick_Config(SystemCoreClock/1000);
}

static uint32_t GetTick(void){
    return time;
}

void SysTick_Handler(void) {
    time++;
}
