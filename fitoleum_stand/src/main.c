#include <stdint.h>

#include <stm32f4xx.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32f4xx_ll_rcc.h>
#include <stm32f4xx_ll_tim.h>
#include <stm32f4xx_ll_usart.h>

//settings
//stm32f401 hsi 16 mhz
#define SYSTEM_CLOCK_HZ                   16000000U

//timer tick
#define TIMER_TICK_HZ                       100000U
#define TIMER_PRESCALER                        159U

//mass

//scale values
#define EMPTY_BOTTLE_MASS                    580
#define LIFT_START_MASS                      815
#define FILL_STOP_MASS                      1195
#define PUMP_RAMP_START_MASS    EMPTY_BOTTLE_MASS

//early pump stop
#define STOP_EARLY_RAW                         0

#define PUMP_STOP_MASS \
    (FILL_STOP_MASS - STOP_EARLY_RAW)

//lift

//pb0 step pb1 dir
#define LIFT_STEP_PORT                     GPIOB
#define LIFT_STEP_PIN              LL_GPIO_PIN_0

#define LIFT_DIR_PORT                      GPIOB
#define LIFT_DIR_PIN               LL_GPIO_PIN_1

//lift up direction
#define LIFT_UP_DIRECTION_LEVEL               1U

//lift motor settings
#define LIFT_STEPS_PER_REV                   200U
#define LIFT_MICROSTEPS                       16U

#define LIFT_PULSES_PER_REV \
    (LIFT_STEPS_PER_REV * LIFT_MICROSTEPS)

//lift down distance

#define BEFORE_SHAKE_RISE_ROTATIONS_X10 5U

#define BEFORE_SHAKE_RISE_STEPS \
    ((LIFT_PULSES_PER_REV * BEFORE_SHAKE_RISE_ROTATIONS_X10) / 10U)
#define DOWN_ROTATIONS_X10          43U  //опускание на 4 3 оборота
#define FILL_RISE_ROTATIONS_X10     30U  //подъём при наливе максимум на 3 0 оборота

#define LIFT_TOTAL_TRAVEL_STEPS \
    ((LIFT_PULSES_PER_REV * DOWN_ROTATIONS_X10) / 10U)

#define LIFT_FILL_RISE_STEPS \
    ((LIFT_PULSES_PER_REV * FILL_RISE_ROTATIONS_X10) / 10U)

//homing speed
//divide it to increase it

#define HOME_STEP_HALF_PERIOD_US 60U

//lift fill speed
#define LIFT_FAST_SPEED_HZ   3000U
#define LIFT_SLOW_SPEED_HZ   300U

#define LIFT_FINISH_SPEED_HZ  8000U

#define LIFT_SHAKE_UP_SPEED_HZ 4200U

//fc33

//fc33
#define SENSOR_PORT                        GPIOA
#define SENSOR_PIN                 LL_GPIO_PIN_3

//sensor active high
#define SENSOR_ACTIVE_LEVEL                  1U

//homing timeout
#define HOMING_TIMEOUT_MS                20000U

//sensor confirm time
#define SENSOR_CONFIRM_MS                   20U

//delay after sensor
#define AFTER_SENSOR_DELAY_MS              300U

//pump

//pa0 step pa1 dir
#define PUMP_STEP_PORT                     GPIOA
#define PUMP_STEP_PIN              LL_GPIO_PIN_0

#define PUMP_DIR_PORT                      GPIOA
#define PUMP_DIR_PIN               LL_GPIO_PIN_1

//pump direction
#define PUMP_FORWARD_LEVEL                   0U

//pump speed
#define PUMP_FAST_SPEED_HZ  2300U
#define PUMP_MIN_SPEED_HZ   1200U

//minimum pump speed change
#define PUMP_SPEED_CHANGE_MIN_HZ             5U

//shake

//shake cycles
#define SHAKE_CYCLES                          6U

//shake distance
#define SHAKE_ROTATIONS_X100                  8U

#define SHAKE_STEPS \
    ((LIFT_PULSES_PER_REV * SHAKE_ROTATIONS_X100) / 100U)

//divide it to increase
#define SHAKE_PAUSE_MS 13U

//modbus

//scale address
#define SCALE_ADDRESS                         3U

#define MODBUS_BAUD                        9600U

//read holding registers
#define SCALE_REGISTER_ADDRESS           0x0000U
#define SCALE_REGISTER_COUNT             0x0002U

//scale poll period
#define SCALE_POLL_PERIOD_MS                50U

//modbus response timeout
#define MODBUS_RESPONSE_TIMEOUT_MS           40U

//scale data timeout
#define SCALE_DATA_TIMEOUT_MS              1000U

//max485

//pa8 de re
#define RS485_DIR_PORT                     GPIOA
#define RS485_DIR_PIN              LL_GPIO_PIN_8

//max485
#define RS485_AUTO_DIRECTION                  0U

//states

typedef enum {
    MODBUS_IDLE = 0,
    MODBUS_WAIT_RESPONSE

} modbus_state_t;

typedef enum {
    MACHINE_FILLING = 0,

    //rise before shake
    MACHINE_RISE_BEFORE_SHAKE,

    //shake nozzle
    MACHINE_SHAKE,

    //final lift
    MACHINE_FINISH_LIFT,

    MACHINE_DONE,
    MACHINE_ERROR

} machine_state_t;

//variables

//system time

volatile uint32_t systick_counter = 0U;

//modbus

volatile modbus_state_t modbus_state =
    MODBUS_IDLE;

volatile uint8_t rx_buffer[16];
volatile uint8_t rx_index = 0U;
volatile uint8_t response_complete = 0U;

volatile int16_t mass_value = 0;
volatile uint8_t mass_valid = 0U;
volatile uint8_t new_mass_received = 0U;

volatile uint32_t last_valid_mass_time = 0U;

uint32_t last_poll_time = 0U;
uint32_t response_start_time = 0U;

//насос

volatile uint8_t pump_running = 0U;
volatile uint8_t pump_step_active = 0U;

volatile uint32_t pump_current_speed_hz = 0U;

//лифт

volatile uint8_t lift_running = 0U;
volatile uint8_t lift_step_active = 0U;

//позиция считается от нижней точки
volatile uint32_t lift_position_steps = 0U;
volatile uint32_t lift_target_steps = 0U;

volatile uint32_t shake_base_position_steps = 0U;

//main loop

volatile machine_state_t machine_state =
    MACHINE_FILLING;

//prototypes

void clock_init_16mhz(void);
void systick_init(void);
void dwt_init(void);

uint32_t get_time_ms(void);

void delay_us(uint32_t us);
void delay_ms(uint32_t ms);

void gpio_init(void);
void pump_timer_init(void);
void lift_timer_init(void);
void usart1_init(void);

uint8_t sensor_is_active(void);

void lift_set_direction_up(void);
void lift_set_direction_down(void);

void lift_make_step_blocking(void);
void lift_move_steps_blocking(uint32_t steps);
uint8_t lift_home_up(void);

void lift_set_target_up(uint32_t target_steps);
void lift_move_to_blocking(uint32_t target_steps);
void lift_stop(void);

void pump_set_direction_forward(void);
void pump_set_speed(uint32_t speed_hz);
void pump_start(uint32_t speed_hz);
void pump_stop(void);

uint16_t modbus_crc16(
    const uint8_t *data,
    uint16_t length
);

void rs485_set_transmit(void);
void rs485_set_receive(void);

void modbus_send_request(void);
void modbus_process(void);
uint8_t modbus_parse_response(void);

void process_mass(int16_t mass);
void shake_nozzle(void);

void system_error(void);
void lift_set_fill_speed_by_mass(int16_t mass);
void lift_set_speed(uint32_t speed_hz);

//main

int main(void) {
    clock_init_16mhz();

    systick_init();
    dwt_init();

    gpio_init();
    pump_timer_init();
    lift_timer_init();
    usart1_init();

    pump_stop();
    lift_stop();

    pump_set_direction_forward();

    //step idle high
    LL_GPIO_SetOutputPin(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN
    );

    LL_GPIO_SetOutputPin(
        PUMP_STEP_PORT,
        PUMP_STEP_PIN
    );

    //fc33

    if(!lift_home_up()) {
        system_error();
    }

    delay_ms(
        AFTER_SENSOR_DELAY_MS
    );

    //move lift down

    lift_set_direction_down();

    delay_ms(2U);

    lift_move_steps_blocking(
        LIFT_TOTAL_TRAVEL_STEPS
    );

    //set bottom as zero
    lift_position_steps = 0U;
    lift_target_steps = 0U;

    //set lift direction up
    lift_set_direction_up();

    delay_ms(2U);

    //wait scale

    last_poll_time =
        get_time_ms() -
        SCALE_POLL_PERIOD_MS;

    while(!mass_valid) {
        modbus_process();

        pump_stop();
        lift_stop();
    }

    //check start mass
    if(mass_value >=
        PUMP_STOP_MASS) {
        machine_state =
            MACHINE_FINISH_LIFT;
    } else {
        machine_state =
            MACHINE_FILLING;

        pump_start(
            PUMP_MIN_SPEED_HZ
        );

        process_mass(
            mass_value
        );
    }

    //4 основной цикл

    while(1) {
        uint8_t new_sample = 0U;

        //poll scale
        modbus_process();

        if(new_mass_received) {
            new_mass_received = 0U;
            new_sample = 1U;
        }

        switch(machine_state) {
            //наполнение
            case MACHINE_FILLING: {
                //scale timeout
                if((get_time_ms() -
                     last_valid_mass_time) >=
                    SCALE_DATA_TIMEOUT_MS) {
                    system_error();
                }

                //process new mass
                if(new_sample) {
                    process_mass(
                        mass_value
                    );
                }

                break;
            }

                        //насос остановлен
                        //rise before shake
            case MACHINE_RISE_BEFORE_SHAKE: {
                pump_stop();

                //update lift target
                lift_set_target_up(
                    shake_base_position_steps
                );

                if((!lift_running) &&
                    (lift_position_steps >=
                    shake_base_position_steps)) {
                    machine_state =
                        MACHINE_SHAKE;
                }

                break;
            }

            //shake nozzle
            case MACHINE_SHAKE: {
                shake_nozzle();

                //final lift
                lift_set_speed(
                    LIFT_FINISH_SPEED_HZ
                );

                lift_set_target_up(
                    LIFT_TOTAL_TRAVEL_STEPS
                );

                machine_state =
                    MACHINE_FINISH_LIFT;

                break;
            }

            //final lift
            case MACHINE_FINISH_LIFT: {
                pump_stop();

                lift_set_target_up(
                    LIFT_TOTAL_TRAVEL_STEPS
                );

                if((!lift_running) &&
                    (lift_position_steps >=
                    LIFT_TOTAL_TRAVEL_STEPS)) {
                    machine_state =
                        MACHINE_DONE;
                }

                break;
            }

            //done
            case MACHINE_DONE: {
                pump_stop();
                lift_stop();

                break;
            }

            //авария
            case MACHINE_ERROR:
            default: {
                pump_stop();
                lift_stop();

                break;
            }
        }
    }
}

//mass control

void process_mass(int16_t mass) {
    uint32_t mass_progress;
    uint32_t mass_range;

    uint32_t target_steps;
    uint32_t pump_speed;

    //stop mass reached
    if(mass >= PUMP_STOP_MASS) {
        pump_stop();

        //set shake position
        shake_base_position_steps =
            lift_position_steps +
            BEFORE_SHAKE_RISE_STEPS;

        //limit lift position
        if(shake_base_position_steps >
            LIFT_TOTAL_TRAVEL_STEPS) {
            shake_base_position_steps =
                LIFT_TOTAL_TRAVEL_STEPS;
        }

        //set lift speed
        lift_set_speed(
            LIFT_FINISH_SPEED_HZ
        );

        lift_set_target_up(
            shake_base_position_steps
        );

        machine_state =
            MACHINE_RISE_BEFORE_SHAKE;

        return;
    }

    if(mass < LIFT_START_MASS) {
        uint32_t start_progress;
        uint32_t start_range;
        uint32_t start_pump_speed;

        //minimum pump speed
        if(mass <= PUMP_RAMP_START_MASS) {
            start_pump_speed =
                PUMP_MIN_SPEED_HZ;
        } else {
            start_range =
                (uint32_t)(
                    LIFT_START_MASS -
                    PUMP_RAMP_START_MASS
                );

            start_progress =
                (uint32_t)(
                    mass -
                    PUMP_RAMP_START_MASS
                );

            //increase pump speed
            start_pump_speed =
                PUMP_MIN_SPEED_HZ +
                (uint32_t)(
                    ((uint64_t)(
                        PUMP_FAST_SPEED_HZ -
                        PUMP_MIN_SPEED_HZ
                    ) *
                    start_progress) /
                    start_range
                );
        }

        pump_set_speed(
            start_pump_speed
        );

        machine_state =
            MACHINE_FILLING;

        return;
    }

    //mass range
    mass_range =
        (uint32_t)(
            PUMP_STOP_MASS -
            LIFT_START_MASS
        );

    //mass progress
    mass_progress =
        (uint32_t)(
            mass -
            LIFT_START_MASS
        );

    if(mass_progress >
        mass_range) {
        mass_progress =
            mass_range;
    }

    //lift position
    target_steps =
    (uint32_t)(
        ((uint64_t)mass_progress *
         LIFT_FILL_RISE_STEPS) /
        mass_range
    );

    lift_set_fill_speed_by_mass(mass);

    lift_set_target_up(
        target_steps
    );

    //decrease pump speed
    pump_speed =
        PUMP_FAST_SPEED_HZ -
        (uint32_t)(
            ((uint64_t)(
                PUMP_FAST_SPEED_HZ -
                PUMP_MIN_SPEED_HZ
             ) *
             mass_progress) /
            mass_range
        );

    if(pump_speed <
        PUMP_MIN_SPEED_HZ) {
        pump_speed =
            PUMP_MIN_SPEED_HZ;
    }

    pump_set_speed(
        pump_speed
    );

    machine_state =
        MACHINE_FILLING;
}

//fc33

uint8_t lift_home_up(void) {
    uint32_t start_time;
    uint32_t timeout_cycles;

    lift_set_direction_up();

    delay_ms(2U);

    //check sensor
    if(sensor_is_active()) {
        delay_ms(
            SENSOR_CONFIRM_MS
        );

        if(sensor_is_active()) {
            return 1U;
        }
    }

    start_time =
        DWT->CYCCNT;

    timeout_cycles =
        (SystemCoreClock / 1000U) *
        HOMING_TIMEOUT_MS;

    while(1) {
        //check sensor
        if(sensor_is_active()) {
            delay_ms(
                SENSOR_CONFIRM_MS
            );

            if(sensor_is_active()) {
                LL_GPIO_SetOutputPin(
                    LIFT_STEP_PORT,
                    LIFT_STEP_PIN
                );

                return 1U;
            }
        }

        //one lift step
        lift_make_step_blocking();

        //homing timeout
        if((uint32_t)(
                DWT->CYCCNT -
                start_time
            ) >=
            timeout_cycles) {
            LL_GPIO_SetOutputPin(
                LIFT_STEP_PORT,
                LIFT_STEP_PIN
            );

            return 0U;
        }
    }
}

uint8_t sensor_is_active(void) {
    uint8_t level;

    level =
        LL_GPIO_IsInputPinSet(
            SENSOR_PORT,
            SENSOR_PIN
        ) ? 1U : 0U;

    return
        (level ==
         SENSOR_ACTIVE_LEVEL)
        ? 1U
        : 0U;
}

//blocking lift

void lift_make_step_blocking(void) {
    LL_GPIO_ResetOutputPin(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN
    );

    delay_us(
        HOME_STEP_HALF_PERIOD_US
    );

    LL_GPIO_SetOutputPin(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN
    );

    delay_us(
        HOME_STEP_HALF_PERIOD_US
    );
}

void lift_move_steps_blocking(
    uint32_t steps) {
    for(uint32_t index = 0U;
         index < steps;
         index++) {
        lift_make_step_blocking();
    }
}

//lift direction

void lift_set_direction_up(void) {
#if LIFT_UP_DIRECTION_LEVEL == 1U

    LL_GPIO_SetOutputPin(
        LIFT_DIR_PORT,
        LIFT_DIR_PIN
    );

#else

    LL_GPIO_ResetOutputPin(
        LIFT_DIR_PORT,
        LIFT_DIR_PIN
    );

#endif
}

void lift_set_direction_down(void) {
#if LIFT_UP_DIRECTION_LEVEL == 1U

    LL_GPIO_ResetOutputPin(
        LIFT_DIR_PORT,
        LIFT_DIR_PIN
    );

#else

    LL_GPIO_SetOutputPin(
        LIFT_DIR_PORT,
        LIFT_DIR_PIN
    );

#endif
}

//lift control

void lift_set_target_up(
    uint32_t target_steps) {
    if(target_steps >
        LIFT_TOTAL_TRAVEL_STEPS) {
        target_steps =
            LIFT_TOTAL_TRAVEL_STEPS;
    }

    //lift only moves up
    if(target_steps <=
        lift_target_steps) {
        return;
    }

    lift_target_steps =
        target_steps;

    //lift already running
    if(lift_running) {
        return;
    }

    if(lift_position_steps >=
        lift_target_steps) {
        return;
    }

    lift_set_direction_up();

    lift_step_active = 0U;
    lift_running = 1U;

    LL_GPIO_SetOutputPin(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN
    );

    LL_TIM_SetCounter(
        TIM3,
        0U
    );

    LL_TIM_ClearFlag_UPDATE(
        TIM3
    );

    LL_TIM_EnableCounter(
        TIM3
    );
}

void lift_move_to_blocking(
    uint32_t target_steps) {
    lift_set_target_up(
        target_steps
    );

    while(lift_running) {
    }
}

void lift_stop(void) {
    LL_TIM_DisableCounter(
        TIM3
    );

    lift_running = 0U;
    lift_step_active = 0U;

    LL_GPIO_SetOutputPin(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN
    );
}

//shake

void shake_nozzle(void) {
    uint32_t lower_position;
    uint32_t upper_position;

    //shake position
    upper_position =
        shake_base_position_steps;

    //limit position
    if(upper_position >
        LIFT_TOTAL_TRAVEL_STEPS) {
        upper_position =
            LIFT_TOTAL_TRAVEL_STEPS;
    }

    //shake lower position
    if(upper_position >
        SHAKE_STEPS) {
        lower_position =
            upper_position -
            SHAKE_STEPS;
    } else {
        lower_position = 0U;
    }

    //shake up speed
    lift_set_speed(
        LIFT_SHAKE_UP_SPEED_HZ
    );

    for(uint32_t cycle = 0U;
         cycle < SHAKE_CYCLES;
         cycle++) {
        //move down
        lift_stop();

        lift_set_direction_down();

        delay_ms(1U);

        while(lift_position_steps >
               lower_position) {
            lift_make_step_blocking();

            lift_position_steps--;
        }

        delay_ms(
            SHAKE_PAUSE_MS
        );

        //reset lift target
        lift_target_steps =
            lift_position_steps;

        lift_set_direction_up();

        delay_ms(1U);

        lift_move_to_blocking(
            upper_position
        );

        delay_ms(
            SHAKE_PAUSE_MS
        );
    }

    //final lift
    lift_position_steps =
        upper_position;

    lift_target_steps =
        upper_position;
}

//tim3 lift

void TIM3_IRQHandler(void) {
    if(LL_TIM_IsActiveFlag_UPDATE(
            TIM3)) {
        LL_TIM_ClearFlag_UPDATE(
            TIM3
        );

        if(!lift_running) {
            return;
        }

        if(!lift_step_active) {
            //step low
            LL_GPIO_ResetOutputPin(
                LIFT_STEP_PORT,
                LIFT_STEP_PIN
            );

            lift_step_active = 1U;
        } else {
            //step high
            LL_GPIO_SetOutputPin(
                LIFT_STEP_PORT,
                LIFT_STEP_PIN
            );

            lift_step_active = 0U;

            //one lift step
            if(lift_position_steps <
                LIFT_TOTAL_TRAVEL_STEPS) {
                lift_position_steps++;
            }

            if(lift_position_steps >=
                lift_target_steps) {
                lift_stop();
            }
        }
    }
}

//pump

void pump_set_direction_forward(void) {
#if PUMP_FORWARD_LEVEL == 1U

    LL_GPIO_SetOutputPin(
        PUMP_DIR_PORT,
        PUMP_DIR_PIN
    );

#else

    LL_GPIO_ResetOutputPin(
        PUMP_DIR_PORT,
        PUMP_DIR_PIN
    );

#endif
}

void pump_set_speed(
    uint32_t speed_hz) {
    uint32_t half_period_ticks;
    uint32_t difference;

    if(speed_hz <
        PUMP_MIN_SPEED_HZ) {
        speed_hz =
            PUMP_MIN_SPEED_HZ;
    }

    if(speed_hz >
        PUMP_FAST_SPEED_HZ) {
        speed_hz =
            PUMP_FAST_SPEED_HZ;
    }

    if(pump_current_speed_hz >
        speed_hz) {
        difference =
            pump_current_speed_hz -
            speed_hz;
    } else {
        difference =
            speed_hz -
            pump_current_speed_hz;
    }

    if(pump_running &&
        difference <
        PUMP_SPEED_CHANGE_MIN_HZ) {
        return;
    }

    half_period_ticks =
        TIMER_TICK_HZ /
        (speed_hz * 2U);

    if(half_period_ticks < 2U) {
        half_period_ticks = 2U;
    }

    LL_TIM_SetAutoReload(
        TIM2,
        half_period_ticks - 1U
    );

    pump_current_speed_hz =
        speed_hz;
}

void pump_start(
    uint32_t speed_hz) {
    pump_set_direction_forward();

    pump_set_speed(
        speed_hz
    );

    if(pump_running) {
        return;
    }

    pump_step_active = 0U;
    pump_running = 1U;

    LL_GPIO_SetOutputPin(
        PUMP_STEP_PORT,
        PUMP_STEP_PIN
    );

    LL_TIM_SetCounter(
        TIM2,
        0U
    );

    LL_TIM_ClearFlag_UPDATE(
        TIM2
    );

    LL_TIM_EnableCounter(
        TIM2
    );
}

void pump_stop(void) {
    LL_TIM_DisableCounter(
        TIM2
    );

    pump_running = 0U;
    pump_step_active = 0U;

    pump_current_speed_hz = 0U;

    LL_GPIO_SetOutputPin(
        PUMP_STEP_PORT,
        PUMP_STEP_PIN
    );
}

//pump

void TIM2_IRQHandler(void) {
    if(LL_TIM_IsActiveFlag_UPDATE(
            TIM2)) {
        LL_TIM_ClearFlag_UPDATE(
            TIM2
        );

        if(!pump_running) {
            return;
        }

        if(!pump_step_active) {
            LL_GPIO_ResetOutputPin(
                PUMP_STEP_PORT,
                PUMP_STEP_PIN
            );

            pump_step_active = 1U;
        } else {
            LL_GPIO_SetOutputPin(
                PUMP_STEP_PORT,
                PUMP_STEP_PIN
            );

            pump_step_active = 0U;
        }
    }
}

//modbus

uint16_t modbus_crc16(
    const uint8_t *data,
    uint16_t length) {
    uint16_t crc = 0xFFFFU;

    for(uint16_t index = 0U;
         index < length;
         index++) {
        crc ^= data[index];

        for(uint8_t bit = 0U;
             bit < 8U;
             bit++) {
            if(crc & 0x0001U) {
                crc >>= 1U;
                crc ^= 0xA001U;
            } else {
                crc >>= 1U;
            }
        }
    }

    return crc;
}

void rs485_set_transmit(void) {
#if RS485_AUTO_DIRECTION == 0U

    LL_GPIO_SetOutputPin(
        RS485_DIR_PORT,
        RS485_DIR_PIN
    );

    delay_us(20U);

#endif
}

void rs485_set_receive(void) {
#if RS485_AUTO_DIRECTION == 0U

    LL_GPIO_ResetOutputPin(
        RS485_DIR_PORT,
        RS485_DIR_PIN
    );

#endif
}

void modbus_send_request(void) {
    uint8_t request[8];
    uint16_t crc;

    //clear old usart data
    while(LL_USART_IsActiveFlag_RXNE(
               USART1)) {
        (void)LL_USART_ReceiveData8(
            USART1
        );
    }

    rx_index = 0U;
    response_complete = 0U;

    request[0] =
        SCALE_ADDRESS;

    request[1] =
        0x03U;

    request[2] =
        (uint8_t)(
            SCALE_REGISTER_ADDRESS >> 8U
        );

    request[3] =
        (uint8_t)(
            SCALE_REGISTER_ADDRESS & 0xFFU
        );

    request[4] =
        (uint8_t)(
            SCALE_REGISTER_COUNT >> 8U
        );

    request[5] =
        (uint8_t)(
            SCALE_REGISTER_COUNT & 0xFFU
        );

    crc =
        modbus_crc16(
            request,
            6U
        );

    request[6] =
        (uint8_t)(
            crc & 0xFFU
        );

    request[7] =
        (uint8_t)(
            crc >> 8U
        );

    modbus_state =
        MODBUS_WAIT_RESPONSE;

    rs485_set_transmit();

    for(uint8_t index = 0U;
         index < 8U;
         index++) {
        while(!LL_USART_IsActiveFlag_TXE(
                    USART1)) {
        }

        LL_USART_TransmitData8(
            USART1,
            request[index]
        );
    }

    while(!LL_USART_IsActiveFlag_TC(
                USART1)) {
    }

    rs485_set_receive();

    response_start_time =
        get_time_ms();
}

void modbus_process(void) {
    uint32_t current_time;

    current_time =
        get_time_ms();

    switch(modbus_state) {
        case MODBUS_IDLE: {
            if((current_time -
                 last_poll_time) >=
                SCALE_POLL_PERIOD_MS) {
                modbus_send_request();

                last_poll_time =
                    current_time;
            }

            break;
        }

        case MODBUS_WAIT_RESPONSE: {
            if(response_complete) {
                response_complete = 0U;

                if(modbus_parse_response()) {
                    mass_valid = 1U;
                    new_mass_received = 1U;

                    last_valid_mass_time =
                        current_time;
                }

                modbus_state =
                    MODBUS_IDLE;
            } else if((current_time -
                      response_start_time) >=
                     MODBUS_RESPONSE_TIMEOUT_MS) {
                rx_index = 0U;

                modbus_state =
                    MODBUS_IDLE;
            }

            break;
        }

        default: {
            modbus_state =
                MODBUS_IDLE;

            break;
        }
    }
}

uint8_t modbus_parse_response(void) {
    uint8_t response[9];

    uint16_t calculated_crc;
    uint16_t received_crc;

    int16_t first_register;
    int16_t second_register;

    for(uint8_t index = 0U;
         index < 9U;
         index++) {
        response[index] =
            rx_buffer[index];
    }

    if(response[0] !=
        SCALE_ADDRESS) {
        return 0U;
    }

    if(response[1] !=
        0x03U) {
        return 0U;
    }

    if(response[2] !=
        0x04U) {
        return 0U;
    }

    calculated_crc =
        modbus_crc16(
            response,
            7U
        );

    received_crc =
        (uint16_t)response[7] |
        ((uint16_t)response[8] << 8U);

    if(calculated_crc !=
        received_crc) {
        return 0U;
    }

    first_register =
        (int16_t)(
            ((uint16_t)response[3] << 8U) |
            response[4]
        );

    second_register =
        (int16_t)(
            ((uint16_t)response[5] << 8U) |
            response[6]
        );

    //get mass
    if((second_register == 0) &&
        (first_register != 0)) {
        mass_value =
            first_register;
    } else {
        mass_value =
            second_register;
    }

    return 1U;
}

//usart1 irq

void USART1_IRQHandler(void) {
    if(LL_USART_IsActiveFlag_RXNE(
            USART1)) {
        uint8_t received_byte;

        received_byte =
            LL_USART_ReceiveData8(
                USART1
            );

        if((modbus_state ==
             MODBUS_WAIT_RESPONSE) &&
            (!response_complete)) {
            if(rx_index < 9U) {
                rx_buffer[rx_index] =
                    received_byte;

                rx_index++;

                if(rx_index >= 9U) {
                    response_complete = 1U;
                }
            }
        }
    }

    if(LL_USART_IsActiveFlag_ORE(
            USART1)) {
        volatile uint32_t temporary;

        temporary =
            USART1->SR;

        temporary =
            USART1->DR;

        (void)temporary;
    }
}

//gpio

void gpio_init(void) {
    LL_AHB1_GRP1_EnableClock(
        LL_AHB1_GRP1_PERIPH_GPIOA |
        LL_AHB1_GRP1_PERIPH_GPIOB
    );

    //pa0 step насоса

    LL_GPIO_SetPinMode(
        PUMP_STEP_PORT,
        PUMP_STEP_PIN,
        LL_GPIO_MODE_OUTPUT
    );

    LL_GPIO_SetPinOutputType(
        PUMP_STEP_PORT,
        PUMP_STEP_PIN,
        LL_GPIO_OUTPUT_PUSHPULL
    );

    LL_GPIO_SetPinSpeed(
        PUMP_STEP_PORT,
        PUMP_STEP_PIN,
        LL_GPIO_SPEED_FREQ_HIGH
    );

    //pa1 dir насоса

    LL_GPIO_SetPinMode(
        PUMP_DIR_PORT,
        PUMP_DIR_PIN,
        LL_GPIO_MODE_OUTPUT
    );

    LL_GPIO_SetPinOutputType(
        PUMP_DIR_PORT,
        PUMP_DIR_PIN,
        LL_GPIO_OUTPUT_PUSHPULL
    );

    //pb0 step лифта

    LL_GPIO_SetPinMode(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN,
        LL_GPIO_MODE_OUTPUT
    );

    LL_GPIO_SetPinOutputType(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN,
        LL_GPIO_OUTPUT_PUSHPULL
    );

    LL_GPIO_SetPinSpeed(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN,
        LL_GPIO_SPEED_FREQ_HIGH
    );

    //pb1 dir лифта

    LL_GPIO_SetPinMode(
        LIFT_DIR_PORT,
        LIFT_DIR_PIN,
        LL_GPIO_MODE_OUTPUT
    );

    LL_GPIO_SetPinOutputType(
        LIFT_DIR_PORT,
        LIFT_DIR_PIN,
        LL_GPIO_OUTPUT_PUSHPULL
    );

    //fc33

    LL_GPIO_SetPinMode(
        SENSOR_PORT,
        SENSOR_PIN,
        LL_GPIO_MODE_INPUT
    );

    LL_GPIO_SetPinPull(
        SENSOR_PORT,
        SENSOR_PIN,
        LL_GPIO_PULL_UP
    );

    //max485

    LL_GPIO_SetPinMode(
        RS485_DIR_PORT,
        RS485_DIR_PIN,
        LL_GPIO_MODE_OUTPUT
    );

    LL_GPIO_SetPinOutputType(
        RS485_DIR_PORT,
        RS485_DIR_PIN,
        LL_GPIO_OUTPUT_PUSHPULL
    );

    //max485
    LL_GPIO_ResetOutputPin(
        RS485_DIR_PORT,
        RS485_DIR_PIN
    );

    //step idle high
    LL_GPIO_SetOutputPin(
        PUMP_STEP_PORT,
        PUMP_STEP_PIN
    );

    LL_GPIO_SetOutputPin(
        LIFT_STEP_PORT,
        LIFT_STEP_PIN
    );
}

//pump

void pump_timer_init(void) {
    LL_APB1_GRP1_EnableClock(
        LL_APB1_GRP1_PERIPH_TIM2
    );

    LL_TIM_DisableCounter(
        TIM2
    );

    LL_TIM_SetPrescaler(
        TIM2,
        TIMER_PRESCALER
    );

    LL_TIM_SetAutoReload(
        TIM2,
        49U
    );

    LL_TIM_SetCounter(
        TIM2,
        0U
    );

    LL_TIM_GenerateEvent_UPDATE(
        TIM2
    );

    LL_TIM_ClearFlag_UPDATE(
        TIM2
    );

    LL_TIM_EnableIT_UPDATE(
        TIM2
    );

    NVIC_SetPriority(
        TIM2_IRQn,
        2U
    );

    NVIC_EnableIRQ(
        TIM2_IRQn
    );
}

//tim3 lift

void lift_timer_init(void) {
    uint32_t half_period_ticks;

    LL_APB1_GRP1_EnableClock(
        LL_APB1_GRP1_PERIPH_TIM3
    );

    half_period_ticks =
    TIMER_TICK_HZ /
    (LIFT_FAST_SPEED_HZ * 2U);

    if(half_period_ticks < 2U) {
        half_period_ticks = 2U;
    }

    LL_TIM_DisableCounter(
        TIM3
    );

    LL_TIM_SetPrescaler(
        TIM3,
        TIMER_PRESCALER
    );

    LL_TIM_SetAutoReload(
        TIM3,
        half_period_ticks - 1U
    );

    LL_TIM_SetCounter(
        TIM3,
        0U
    );

    LL_TIM_GenerateEvent_UPDATE(
        TIM3
    );

    LL_TIM_ClearFlag_UPDATE(
        TIM3
    );

    LL_TIM_EnableIT_UPDATE(
        TIM3
    );

    NVIC_SetPriority(
        TIM3_IRQn,
        1U
    );

    NVIC_EnableIRQ(
        TIM3_IRQn
    );
}

//modbus

void usart1_init(void) {
    LL_AHB1_GRP1_EnableClock(
        LL_AHB1_GRP1_PERIPH_GPIOA
    );

    LL_APB2_GRP1_EnableClock(
        LL_APB2_GRP1_PERIPH_USART1
    );

    //max485

    LL_GPIO_SetPinMode(
        GPIOA,
        LL_GPIO_PIN_9,
        LL_GPIO_MODE_ALTERNATE
    );

    LL_GPIO_SetAFPin_8_15(
        GPIOA,
        LL_GPIO_PIN_9,
        LL_GPIO_AF_7
    );

    LL_GPIO_SetPinOutputType(
        GPIOA,
        LL_GPIO_PIN_9,
        LL_GPIO_OUTPUT_PUSHPULL
    );

    LL_GPIO_SetPinSpeed(
        GPIOA,
        LL_GPIO_PIN_9,
        LL_GPIO_SPEED_FREQ_HIGH
    );

    //max485

    LL_GPIO_SetPinMode(
        GPIOA,
        LL_GPIO_PIN_10,
        LL_GPIO_MODE_ALTERNATE
    );

    LL_GPIO_SetAFPin_8_15(
        GPIOA,
        LL_GPIO_PIN_10,
        LL_GPIO_AF_7
    );

    LL_GPIO_SetPinPull(
        GPIOA,
        LL_GPIO_PIN_10,
        LL_GPIO_PULL_UP
    );

    LL_USART_Disable(
        USART1
    );

    LL_USART_SetTransferDirection(
        USART1,
        LL_USART_DIRECTION_TX_RX
    );

    LL_USART_ConfigCharacter(
        USART1,
        LL_USART_DATAWIDTH_8B,
        LL_USART_PARITY_NONE,
        LL_USART_STOPBITS_1
    );

    LL_USART_SetHWFlowCtrl(
        USART1,
        LL_USART_HWCONTROL_NONE
    );

    LL_USART_SetBaudRate(
        USART1,
        SYSTEM_CLOCK_HZ,
        LL_USART_OVERSAMPLING_16,
        MODBUS_BAUD
    );

    LL_USART_EnableIT_RXNE(
        USART1
    );

    NVIC_SetPriority(
        USART1_IRQn,
        1U
    );

    NVIC_EnableIRQ(
        USART1_IRQn
    );

    LL_USART_Enable(
        USART1
    );
}

//system time

uint32_t get_time_ms(void) {
    return systick_counter;
}

void SysTick_Handler(void) {
    systick_counter++;
}

void systick_init(void) {
    SysTick_Config(
        SYSTEM_CLOCK_HZ /
        1000U
    );
}

//dwt delays

void dwt_init(void) {
    CoreDebug->DEMCR |=
        CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CYCCNT = 0U;

    DWT->CTRL |=
        DWT_CTRL_CYCCNTENA_Msk;
}

void delay_us(
    uint32_t us) {
    uint32_t start;
    uint32_t cycles;

    start =
        DWT->CYCCNT;

    cycles =
        (SystemCoreClock /
         1000000U) *
        us;

    while((uint32_t)(
               DWT->CYCCNT -
               start
           ) < cycles) {
    }
}

void delay_ms(
    uint32_t ms) {
    while(ms > 0U) {
        delay_us(1000U);
        ms--;
    }
}

//error

void system_error(void) {
    pump_stop();
    lift_stop();

    machine_state =
        MACHINE_ERROR;

    while(1) {
        pump_stop();
        lift_stop();
    }
}

//clock 16 mhz

void clock_init_16mhz(void) {
    LL_RCC_HSI_Enable();

    while(!LL_RCC_HSI_IsReady()) {
    }

    LL_RCC_SetAHBPrescaler(
        LL_RCC_SYSCLK_DIV_1
    );

    LL_RCC_SetAPB1Prescaler(
        LL_RCC_APB1_DIV_1
    );

    LL_RCC_SetAPB2Prescaler(
        LL_RCC_APB2_DIV_1
    );

    LL_RCC_SetSysClkSource(
        LL_RCC_SYS_CLKSOURCE_HSI
    );

    while(LL_RCC_GetSysClkSource() !=
           LL_RCC_SYS_CLKSOURCE_STATUS_HSI) {
    }

    SystemCoreClockUpdate();
}

void lift_set_fill_speed_by_mass(int16_t mass) {
    uint32_t mass_progress;
    uint32_t mass_range;
    uint32_t lift_speed;

    if(mass <= LIFT_START_MASS) {
        lift_speed = LIFT_FAST_SPEED_HZ;
    } else if(mass >= PUMP_STOP_MASS) {
        lift_speed = LIFT_SLOW_SPEED_HZ;
    } else {
        mass_range =
            (uint32_t)(PUMP_STOP_MASS - LIFT_START_MASS);

        mass_progress =
            (uint32_t)(mass - LIFT_START_MASS);

        //при 855 lift_fast_speed_hz
        lift_speed =
            LIFT_FAST_SPEED_HZ -
            (uint32_t)(
                ((uint64_t)(
                    LIFT_FAST_SPEED_HZ -
                    LIFT_SLOW_SPEED_HZ
                ) *
                mass_progress) /
                mass_range
            );
    }

    uint32_t half_period_ticks =
        TIMER_TICK_HZ /
        (lift_speed * 2U);

    if(half_period_ticks < 2U) {
        half_period_ticks = 2U;
    }

    LL_TIM_SetAutoReload(
        TIM3,
        half_period_ticks - 1U
    );
}

void lift_set_speed(uint32_t speed_hz) {
    uint32_t half_period_ticks;

    if(speed_hz == 0U) {
        speed_hz = 1U;
    }

    half_period_ticks =
        TIMER_TICK_HZ /
        (speed_hz * 2U);

    if(half_period_ticks < 2U) {
        half_period_ticks = 2U;
    }

    LL_TIM_SetAutoReload(
        TIM3,
        half_period_ticks - 1U
    );
}