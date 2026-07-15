#include "stm32f4xx_hal.h"
#include <stdbool.h>

// Глобальная структура для управления таймером 2
TIM_HandleTypeDef htim2;

// ---------------- Параметры скорости ------------------
#define FREQ_START      500
#define FREQ_MIN        100
#define FREQ_MAX        10000
#define FREQ_STEP       100

#define TIM2_CLK        84000000UL

// ---------------- Глобальные переменные ---------------
volatile uint32_t step_frequency = FREQ_START;
volatile bool direction = false;

// ---------------- Прототипы ----------------------------
void SystemClock_Config(void);
void MX_GPIO_Init(void);
void MX_TIM2_Init(void);
void update_timer_frequency(void);

// ---------------- Расчёт регистра периода -------------
static uint32_t freq_to_arr(uint32_t freq_hz) {
    if (freq_hz == 0) return 0xFFFF;
    return (TIM2_CLK / (2 * freq_hz)) - 1;
}

// ---------------- Обновление частоты таймера ----------
void update_timer_frequency(void) {
    if (step_frequency < FREQ_MIN) step_frequency = FREQ_MIN;
    if (step_frequency > FREQ_MAX) step_frequency = FREQ_MAX;
    uint32_t arr = freq_to_arr(step_frequency);
    __HAL_TIM_SET_AUTORELOAD(&htim2, arr);
    __HAL_TIM_SET_COUNTER(&htim2, 0);
}

// ---------------- Антидребезг --------------------------
static uint32_t last_debounce_tick = 0;
bool debounce(void) {
    uint32_t now = HAL_GetTick();
    if ((now - last_debounce_tick) >= 200) {
        last_debounce_tick = now;
        return true;
    }
    return false;
}

// ---------------- Обработчики прерываний кнопок --------
void EXTI0_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}
void EXTI1_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1);
}
void EXTI2_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (!debounce()) return;

    switch (GPIO_Pin) {
        case GPIO_PIN_0:   // PB0 – Speed +
            step_frequency += FREQ_STEP;
            update_timer_frequency();
            break;
        case GPIO_PIN_1:   // PB1 – Speed -
            step_frequency -= FREQ_STEP;
            update_timer_frequency();
            break;
        case GPIO_PIN_2:   // PB2 – Direction toggle
            direction = !direction;
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, direction ? GPIO_PIN_SET : GPIO_PIN_RESET);
            break;
        default:
            break;
    }
}

// ---------------- Инициализация GPIO ------------------
void MX_GPIO_Init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    // PA0 – TIM2_CH1 (шаговые импульсы)
    gpio.Pin = GPIO_PIN_0;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF1_TIM2;
    HAL_GPIO_Init(GPIOA, &gpio);

    // PA1 – DIR (направление)
    gpio.Pin = GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = 0;
    HAL_GPIO_Init(GPIOA, &gpio);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET); // DIR = 0 изначально

    // PB10 – ENA (разрешение, активный низкий)
    gpio.Pin = GPIO_PIN_10;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &gpio);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); // ENA = 0 (драйвер активен)

    // PB0, PB1, PB2 – кнопки (внешние прерывания по спаду)
    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2;
    gpio.Mode = GPIO_MODE_IT_FALLING;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &gpio);

    // Приоритеты и включение прерываний
    HAL_NVIC_SetPriority(EXTI0_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
    HAL_NVIC_SetPriority(EXTI1_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
    HAL_NVIC_SetPriority(EXTI2_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI2_IRQn);
}

// ---------------- TIM2 в режиме Toggle ----------------
void MX_TIM2_Init(void) {
    __HAL_RCC_TIM2_CLK_ENABLE();

    TIM_OC_InitTypeDef oc = {0};
    TIM_MasterConfigTypeDef master = {0};

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 0;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = freq_to_arr(FREQ_START);
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_OC_Init(&htim2);

    oc.OCMode = TIM_OCMODE_TOGGLE;
    oc.Pulse = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_OC_ConfigChannel(&htim2, &oc, TIM_CHANNEL_1);

    master.MasterOutputTrigger = TIM_TRGO_RESET;
    master.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    HAL_TIMEx_MasterConfigSynchronization(&htim2, &master);

    HAL_TIM_OC_Start(&htim2, TIM_CHANNEL_1);
}

// ---------------- Тактирование 84 МГц -----------------
void SystemClock_Config(void) {
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM = 16;
    osc.PLL.PLLN = 336;
    osc.PLL.PLLP = RCC_PLLP_DIV4;
    osc.PLL.PLLQ = 7;
    HAL_RCC_OscConfig(&osc);

    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_FLASH_SET_LATENCY(FLASH_LATENCY_2);

    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                  | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2);
}

// ---------------- main ---------------------------------
int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_TIM2_Init();

    while (1) {
        HAL_Delay(100);
    }
}

void SysTick_Handler(void) {
    HAL_IncTick();
}