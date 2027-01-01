/*
 * The FYSETC Spider, V2.3 for version 2 and V3.0 for version 3: its pins, clocks,
 * and timers. Everything that decides anything is in the files one folder up,
 * which are tested on a computer.
 *
 * Pins are from FYSETC's V2.x table, and match Klipper's configuration for this
 * board and FYSETC's V3.0 circuit diagram. None of this has run on a real board yet.
 */

#include "emboss_bench.h"
#include "emboss_machine.h"
#include "emboss_wire.h"
#include "stm32f446.h"

#include <string.h>

#define BIT(n) (1u << (n))
#define SPINS 200000 /* how long to wait for a clock before giving up on it */

typedef struct pin {
    gpio_regs *port;
    uint8_t number;
} pin;

typedef struct motor_pins {
    pin step;
    pin direction;
    pin off; /* the driver is off while this is high */
    pin serial;
    timer_regs *timer;
    uint8_t channel;
} motor_pins;

static const motor_pins motors[EMBOSS_SOCKETS] = {
    [3] = {{GPIOD, 14}, {GPIOD, 13}, {GPIOD, 15}, {GPIOD, 10}, TIM2, 0}, /* carriage */
    [4] = {{GPIOD, 5}, {GPIOD, 6}, {GPIOD, 4}, {GPIOD, 7}, TIM5, 0},     /* paper */
    [5] = {{GPIOE, 6}, {GPIOC, 13}, {GPIOE, 5}, {GPIOC, 14}, TIM2, 1},   /* wheel A */
    [6] = {{GPIOE, 2}, {GPIOE, 4}, {GPIOE, 3}, {GPIOC, 15}, TIM2, 2},    /* wheel B */
    [7] = {{GPIOD, 12}, {GPIOC, 4}, {GPIOE, 8}, {GPIOA, 15}, TIM2, 3},   /* press */
};

/*
 * Every sensor pulls its pin to ground, against the chip's own pull-up, so an
 * unplugged one reads high. The slotted sensors pull it down when they see
 * light, the paper sensor when it sees paper, and the carriage switch while it
 * is NOT pressed (its normally closed contact). None may put 5 V on its pin,
 * because the chip cannot take that while the pull-up is on.
 */
static const struct {
    pin pin;
    int high_means;
} inputs[EMBOSS_INPUTS] = {
    [EMBOSS_INPUT_WHEEL_A] = {{GPIOB, 14}, 0},     /* X_MIN. Both wheels on version 3 */
#if EMBOSSER_VERSION == 2
    [EMBOSS_INPUT_WHEEL_B] = {{GPIOB, 13}, 0},     /* Y_MIN */
#endif
    [EMBOSS_INPUT_PINS_CLEAR] = {{GPIOA, 0}, 0},   /* Z_MIN */
    [EMBOSS_INPUT_HOME_SWITCH] = {{GPIOA, 3}, 1},  /* Z_MAX */
    [EMBOSS_INPUT_PAPER] = {{GPIOA, 2}, 0},        /* Y_MAX */
};
/* X_MAX is A1. It measures the motor supply through 75 k and 10 k. */
#define SUPPLY_CHANNEL 1u
#define DIVIDER_TOP 75u
#define DIVIDER_BOTTOM 10u

static const pin unused_drivers_off[] = {{GPIOE, 9}, {GPIOD, 9}, {GPIOC, 5}}; /* M1, M2, M8 */
static const pin unused_heaters[] = {{GPIOB, 15}, {GPIOC, 8}, {GPIOB, 3}, {GPIOB, 4}};

/* -------------------------------------------------------------------- pins */

enum { PIN_INPUT = 0, PIN_OUTPUT = 1, PIN_ALTERNATE = 2, PIN_ANALOG = 3 };

static void pin_mode(pin p, uint32_t mode)
{
    p.port->MODER = (p.port->MODER & ~(3u << (p.number * 2))) | (mode << (p.number * 2));
}

static void pin_pull_up(pin p)
{
    p.port->PUPDR = (p.port->PUPDR & ~(3u << (p.number * 2))) | (1u << (p.number * 2));
}

#if EMBOSSER_VERSION >= 3
static void pin_pull_down(pin p)
{
    p.port->PUPDR = (p.port->PUPDR & ~(3u << (p.number * 2))) | (2u << (p.number * 2));
}
#endif

static void pin_no_pull(pin p)
{
    p.port->PUPDR &= ~(3u << (p.number * 2));
}

static inline void pin_write(pin p, int high)
{
    p.port->BSRR = high ? BIT(p.number) : BIT(p.number + 16);
}

static inline int pin_read(pin p)
{
    return (p.port->IDR & BIT(p.number)) != 0;
}

/* The level is set before the pin starts to drive, so there is no glitch. */
static void pin_output(pin p, int high)
{
    pin_write(p, high);
    pin_no_pull(p);
    pin_mode(p, PIN_OUTPUT);
}

static void all_drivers_off(void)
{
    uint8_t socket;

    for (socket = EMBOSS_STEPS_SOCKET_X; socket <= EMBOSS_STEPS_SOCKET_PRESS; socket++) {
        pin_write(motors[socket].off, 1);
    }
}

/* ------------------------------------------------------------ step clock */

static emboss_machine_config config;
#ifdef EMBOSS_BENCH
static emboss_bench board;
#define BOARD_MOTION (&board.machine.motion)
#else
static emboss_machine board;
#define BOARD_MOTION (&board.motion)
#endif

static uint32_t hal_ticks(void *user)
{
    (void)user;
    return TIM2->CNT;
}

/* Called far more often than the clock wraps, which is every 7 minutes. */
static uint64_t hal_now_us(void *user)
{
    static uint64_t total;
    static uint32_t last;
    uint32_t now = TIM2->CNT;

    (void)user;
    total += now - last;
    last = now;
    return total / EMBOSS_TICKS_PER_US;
}

static void hal_set_alarm(void *user, uint8_t socket, uint32_t tick)
{
    timer_regs *timer = motors[socket].timer;
    uint32_t flag = BIT(motors[socket].channel + 1);

    (void)user;
    timer->CCR[motors[socket].channel] = tick;
    timer->SR = ~flag;
    timer->DIER |= flag;
    if ((int32_t)(tick - timer->CNT) <= 0) {
        timer->EGR = flag; /* that moment has gone, so do it now */
    }
}

static void hal_clear_alarm(void *user, uint8_t socket)
{
    timer_regs *timer = motors[socket].timer;
    uint32_t flag = BIT(motors[socket].channel + 1);

    (void)user;
    timer->DIER &= ~flag;
    timer->SR = ~flag;
}

static void run_alarms(timer_regs *timer)
{
    uint8_t socket;

    for (socket = EMBOSS_STEPS_SOCKET_X; socket <= EMBOSS_STEPS_SOCKET_PRESS; socket++) {
        uint32_t flag = BIT(motors[socket].channel + 1);

        if (motors[socket].timer == timer && (timer->SR & timer->DIER & flag) != 0) {
            timer->DIER &= ~flag;
            timer->SR = ~flag;
            emboss_motion_alarm(BOARD_MOTION, socket);
        }
    }
}

void TIM2_handler(void)
{
    run_alarms(TIM2);
}

void TIM5_handler(void)
{
    run_alarms(TIM5);
}

static int lock_depth;

static void hal_lock(void *user)
{
    (void)user;
    __asm volatile("cpsid i" ::: "memory");
    lock_depth++;
}

static void hal_unlock(void *user)
{
    (void)user;
    if (--lock_depth == 0) {
        __asm volatile("cpsie i" ::: "memory");
    }
}

/* ------------------------------------------------------- motors and sensors */

static void hal_step(void *user, uint8_t socket, int level)
{
    (void)user;
    pin_write(motors[socket].step, level);
}

static void hal_direction(void *user, uint8_t socket, int forward)
{
    (void)user;
    pin_write(motors[socket].direction, forward);
}

static void hal_enable(void *user, int on)
{
    uint8_t socket;

    (void)user;
    for (socket = EMBOSS_STEPS_SOCKET_X; socket <= EMBOSS_STEPS_SOCKET_PRESS; socket++) {
        pin_write(motors[socket].off, !on);
    }
}

static int hal_input(void *user, emboss_input which)
{
    (void)user;
    return pin_read(inputs[which].pin) == inputs[which].high_means;
}

static void wait_until(uint32_t tick);

static uint32_t hal_supply(void *user)
{
    (void)user;
#if EMBOSSER_VERSION >= 3
    /*
     * With its plug out, this pin floats and could read as anything. Pull it down
     * for a moment first. The real signal has a capacitor that this cannot move.
     * The pull-down only works while the pin is not analog.
     */
    pin supply = {GPIOA, 1};

    pin_pull_down(supply);
    pin_mode(supply, PIN_INPUT);
    wait_until(TIM2->CNT + 5u * EMBOSS_TICKS_PER_US);
    pin_no_pull(supply);
    pin_mode(supply, PIN_ANALOG);
    ADC1->SR = 0;
    ADC1->CR2 |= BIT(30);
    while ((ADC1->SR & BIT(1)) == 0) { /* 25 us. If it hangs, the watchdog restarts the board */
    }
#endif
    return (ADC1->DR & 0xFFFu) * 3300u / 4095u * (DIVIDER_TOP + DIVIDER_BOTTOM) / DIVIDER_BOTTOM;
}

/* ------------------------------------------------------------- the link */

#define RX_SIZE 4096u
#define TX_SIZE 512u

static volatile uint8_t rx[RX_SIZE];
static volatile uint32_t rx_in;
static uint32_t rx_out;
static uint8_t tx[TX_SIZE];
static uint32_t tx_in;
static uint32_t tx_out;

void USART1_handler(void)
{
    uint32_t status = USART1->SR;
    uint8_t byte = (uint8_t)USART1->DR; /* reading both also clears an overrun */

    if ((status & BIT(5)) != 0) {
        rx[rx_in % RX_SIZE] = byte;
        rx_in++;
    }
}

static size_t hal_link_read(void *user, uint8_t *data, size_t len)
{
    size_t n = 0;

    (void)user;
    if (rx_in - rx_out > RX_SIZE) {
        rx_out = rx_in; /* too much came at once. The checksums find the gap. */
    }
    while (n < len && rx_out != rx_in) {
        data[n++] = rx[rx_out % RX_SIZE];
        rx_out++;
    }
    return n;
}

static void hal_idle(void *user)
{
    (void)user;
    IWDG->KR = 0xAAAAu;
    if (tx_in != tx_out && (USART1->SR & BIT(7)) != 0) {
        USART1->DR = tx[tx_out % TX_SIZE];
        tx_out++;
    }
}

static void hal_link_write(void *user, const uint8_t *data, size_t len)
{
    size_t i;

    for (i = 0; i < len; i++) {
        while (tx_in - tx_out >= TX_SIZE) {
            hal_idle(user);
        }
        tx[tx_in % TX_SIZE] = data[i];
        tx_in++;
    }
}

/* ------------------------------------------- the drivers' one-wire serial */

static void wait_until(uint32_t tick)
{
    while ((int32_t)(tick - TIM2->CNT) > 0) {
    }
}

#if EMBOSSER_VERSION >= 3
/* The Spider V3.0 runs the drivers' logic at 5 V. emboss_wire.h says why that matters. */
static void wire_drive(void *user, int high)
{
    pin wire = *(const pin *)user;

    pin_write(wire, high);
    pin_mode(wire, PIN_OUTPUT);
}

static void wire_listen(void *user)
{
    pin_mode(*(const pin *)user, PIN_INPUT); /* start_pins turned its pull-up off */
}

static int wire_read(void *user)
{
    return pin_read(*(const pin *)user);
}

static int hal_driver(void *user, uint8_t socket, const uint8_t *data, size_t len, uint8_t *reply,
                      size_t want)
{
    pin serial = motors[socket].serial;
    emboss_wire wire = {&serial, hal_ticks, wire_drive, wire_listen, wire_read};

    (void)user;
    return emboss_wire_exchange(&wire, data, len, reply, want);
}
#else
#define DRIVER_BIT (25u * EMBOSS_TICKS_PER_US) /* 40000 baud, as Klipper uses */

static int driver_receive(pin wire, uint8_t *byte)
{
    uint32_t start = TIM2->CNT;
    uint32_t at;
    uint32_t bits = 0;
    int i;

    while (pin_read(wire)) {
        if (TIM2->CNT - start > 200u * DRIVER_BIT) {
            return 0;
        }
    }
    at = TIM2->CNT + DRIVER_BIT / 2;
    for (i = 0; i < 10; i++) { /* start, 8 bits, stop */
        wait_until(at);
        bits |= (uint32_t)pin_read(wire) << i;
        at += DRIVER_BIT;
    }
    *byte = (uint8_t)(bits >> 1);
    return (bits & 0x201u) == 0x200u;
}

static int hal_driver(void *user, uint8_t socket, const uint8_t *data, size_t len, uint8_t *reply,
                      size_t want)
{
    pin wire = motors[socket].serial;
    uint32_t at;
    size_t i;
    int bit;

    (void)user;
    pin_write(wire, 1);
    pin_mode(wire, PIN_OUTPUT);
    at = TIM2->CNT + 4 * DRIVER_BIT;
    for (i = 0; i < len; i++) {
        uint32_t bits = ((uint32_t)data[i] << 1) | 0x200u;

        for (bit = 0; bit < 10; bit++) {
            wait_until(at);
            pin_write(wire, (int)((bits >> bit) & 1u));
            at += DRIVER_BIT;
        }
    }
    wait_until(at);
    pin_mode(wire, PIN_INPUT); /* it has a pull-up */
    for (i = 0; i < want; i++) {
        if (!driver_receive(wire, &reply[i])) {
            return 0;
        }
    }
    wait_until(TIM2->CNT + 2 * DRIVER_BIT);
    return 1;
}
#endif

/* ---------------------------------------------------------------- start-up */

/*
 * 160 MHz from the 12 MHz crystal, or from the chip's own 16 MHz clock if the
 * crystal does not start. The bootloader may have left other clocks running.
 */
static void start_clocks(void)
{
    uint32_t source = 0;
    uint32_t divide = 8; /* 16 MHz / 8 = 2 MHz */
    int i;

    RCC->CR |= BIT(0);
    while ((RCC->CR & BIT(1)) == 0) {
    }
    RCC->CFGR = 0;
    while ((RCC->CFGR & (3u << 2)) != 0) {
    }
    RCC->CR &= ~BIT(24);
    while ((RCC->CR & BIT(25)) != 0) {
    }
    RCC->CR |= BIT(16);
    for (i = 0; i < SPINS; i++) {
        if ((RCC->CR & BIT(17)) != 0) {
            source = BIT(22);
            divide = 6; /* 12 MHz / 6 = 2 MHz */
            break;
        }
    }
    RCC->APB1ENR |= BIT(28);
    PWR_CR |= 3u << 14; /* full core voltage */
    RCC->PLLCFGR = divide | (160u << 6) | source | (4u << 24) | (2u << 28);
    RCC->CR |= BIT(24);
    while ((RCC->CR & BIT(25)) == 0) {
    }
    FLASH_ACR = 5u | BIT(8) | BIT(9) | BIT(10); /* 5 wait states, caches on */
    while ((FLASH_ACR & 0xFu) != 5u) {
    }
    RCC->CFGR = (5u << 10) | (4u << 13); /* APB1 40 MHz, APB2 80 MHz */
    RCC->CFGR |= 2u;
    while ((RCC->CFGR & (3u << 2)) != (2u << 2)) {
    }
}

static void start_pins(void)
{
    uint8_t socket;
    size_t i;
    pin supply = {GPIOA, 1};
    pin link_tx = {GPIOA, 9};
    pin link_rx = {GPIOA, 10};

    RCC->AHB1ENR |= 0x1Fu; /* ports A to E */
    (void)RCC->AHB1ENR;
    for (socket = EMBOSS_STEPS_SOCKET_X; socket <= EMBOSS_STEPS_SOCKET_PRESS; socket++) {
        pin_output(motors[socket].off, 1);
        pin_output(motors[socket].step, 0);
        pin_output(motors[socket].direction, 0);
#if EMBOSSER_VERSION >= 3
        pin_output(motors[socket].serial, 1); /* never with a pull-up: see emboss_wire.h */
#else
        pin_mode(motors[socket].serial, PIN_INPUT);
        pin_pull_up(motors[socket].serial);
#endif
    }
    for (i = 0; i < sizeof unused_drivers_off / sizeof unused_drivers_off[0]; i++) {
        pin_output(unused_drivers_off[i], 1);
    }
    for (i = 0; i < sizeof unused_heaters / sizeof unused_heaters[0]; i++) {
        pin_output(unused_heaters[i], 0);
    }
    for (i = 0; i < EMBOSS_INPUTS; i++) {
        pin_mode(inputs[i].pin, PIN_INPUT);
        pin_pull_up(inputs[i].pin);
    }
    pin_no_pull(supply);
    pin_mode(supply, PIN_ANALOG);
    GPIOA->AFR[1] = (GPIOA->AFR[1] & ~0xFF0u) | 0x770u;
    pin_pull_up(link_rx);
    pin_mode(link_tx, PIN_ALTERNATE);
    pin_mode(link_rx, PIN_ALTERNATE);
}

static void interrupt_on(int number, uint8_t priority)
{
    NVIC_IPR[number] = priority;
    NVIC_ISER[number / 32] = BIT(number % 32);
}

static void start_timer(timer_regs *timer)
{
    timer->PSC = 7; /* 80 MHz / 8 */
    timer->ARR = 0xFFFFFFFFu;
    timer->EGR = 1;
    timer->SR = 0;
    timer->CR1 = 1;
}

static void start_devices(void)
{
    RCC->APB1ENR |= BIT(0) | BIT(3);
    RCC->APB2ENR |= BIT(4) | BIT(8);
    (void)RCC->APB2ENR;

    start_timer(TIM2);
    start_timer(TIM5);
    TIM5->CNT = TIM2->CNT;

    USART1->BRR = 694; /* 80 MHz / 115200 */
    USART1->CR1 = BIT(13) | BIT(5) | BIT(3) | BIT(2);

    ADC_CCR = 1u << 16;     /* 20 MHz */
    ADC1->SMPR2 = 7u << (3 * SUPPLY_CHANNEL);
    ADC1->SQR3 = SUPPLY_CHANNEL;
#if EMBOSSER_VERSION == 2
    ADC1->CR2 = BIT(1) | BIT(0);
#else
    ADC1->CR2 = BIT(0); /* one reading at a time. See hal_supply */
#endif
    wait_until(TIM2->CNT + 10u * EMBOSS_TICKS_PER_US);
    ADC1->CR2 |= BIT(30);
    wait_until(TIM2->CNT + 100u * EMBOSS_TICKS_PER_US);

    interrupt_on(TIM2_IRQ, 0x00);
    interrupt_on(TIM5_IRQ, 0x00);
    interrupt_on(USART1_IRQ, 0x40);

    IWDG->KR = 0x5555u;
    IWDG->PR = 3; /* about 1 ms a count */
    IWDG->RLR = 500;
    IWDG->KR = 0xCCCCu; /* a program that hangs is restarted within a second */
}

int main(void)
{
    static const emboss_hal hal = {.ticks = hal_ticks,
                                   .now_us = hal_now_us,
                                   .set_alarm = hal_set_alarm,
                                   .clear_alarm = hal_clear_alarm,
                                   .step = hal_step,
                                   .direction = hal_direction,
                                   .enable = hal_enable,
                                   .input = hal_input,
                                   .supply_mv = hal_supply,
                                   .link_read = hal_link_read,
                                   .link_write = hal_link_write,
                                   .driver = hal_driver,
                                   .lock = hal_lock,
                                   .unlock = hal_unlock,
                                   .idle = hal_idle};

    start_pins(); /* first, so the drivers are off whatever happens next */
    start_clocks();
    start_devices();
    __asm volatile("cpsie i");
#ifdef EMBOSS_FULL_SPEED
    emboss_machine_design(&config);
#else
    emboss_machine_slow(&config);
#endif
#ifdef EMBOSS_BENCH
    emboss_bench_init(&board, &config, &hal);
    for (;;) {
        emboss_bench_run(&board);
    }
#else
    emboss_machine_init(&board, &config, &hal);
    for (;;) {
        emboss_machine_run(&board);
    }
#endif
}

/* A crash turns the drivers off. The watchdog then restarts the board. */
void crash_handler(void)
{
    all_drivers_off();
    for (;;) {
    }
}

extern uint32_t data_from[], data_start[], data_end[], bss_start[], bss_end[], stack_top[];
extern void (*const vectors[])(void);

__attribute__((naked, noreturn)) void reset_handler(void)
{
    __asm volatile("cpsid i\n"
                   "ldr r0, =stack_top\n"
                   "msr msp, r0\n"
                   "b start_c\n");
}

__attribute__((noreturn, used)) void start_c(void)
{
    uint32_t *from = data_from;
    uint32_t *to;
    int i;

    SCB_CPACR |= 0xFu << 20; /* the maths unit */
    __asm volatile("dsb\nisb");
    SYSTICK_CTRL = 0; /* whatever the bootloader was using */
    for (i = 0; i < 4; i++) {
        NVIC_ICER[i] = 0xFFFFFFFFu;
        NVIC_ICPR[i] = 0xFFFFFFFFu;
    }
    SCB_VTOR = (uint32_t)vectors;
    for (to = data_start; to < data_end; to++) {
        *to = *from++;
    }
    for (to = bss_start; to < bss_end; to++) {
        *to = 0;
    }
    (void)main();
    crash_handler();
    for (;;) {
    }
}

/* The named entries replace the crash handler. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init"
__attribute__((section(".vectors"), used)) void (*const vectors[16 + 97])(void) = {
    (void (*)(void))stack_top,
    reset_handler,
    [2 ... 6] = crash_handler,
    [11 ... 12] = crash_handler,
    [14 ... 15] = crash_handler,
    [16 ... 16 + 96] = crash_handler,
    [16 + TIM2_IRQ] = TIM2_handler,
    [16 + USART1_IRQ] = USART1_handler,
    [16 + TIM5_IRQ] = TIM5_handler,
};
#pragma GCC diagnostic pop
