#include "actuator.h"
#include "main.h"

extern TIM_HandleTypeDef htim3;

#define ESTOP_DEBOUNCE_MS  50U
#define FAN_MIN_US         1000U
#define FAN_MAX_US         2000U

static uint16_t        g_fan_us      = FAN_PULSE_NORMAL_US;
static BuzzerPattern_t g_buz_pattern = BUZ_OFF;
static uint8_t         g_buz_on      = 0U;
static uint32_t        g_buz_prev_ms = 0U;

volatile uint8_t          g_estop_flag    = 0U;  /* ISR writes, main reads -> volatile */
static volatile uint32_t  g_last_press_ms = 0U;

/* ---------------- Init / Update ---------------- */
void Actuator_Init(void)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, FAN_PULSE_NORMAL_US); /* 1.50 ms first */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);                          /* then start PWM */
    g_fan_us = FAN_PULSE_NORMAL_US;
    Buzzer_Set(0U);
}

void Actuator_Update(void)
{
    uint32_t now = HAL_GetTick();
    uint32_t on_ms, off_ms;

    switch (g_buz_pattern)
    {
        case BUZ_WARNING:   on_ms = 100U; off_ms = 1900U; break;  /* 1 chirp / 2 s */
        case BUZ_CRITICAL:  on_ms = 100U; off_ms = 100U;  break;  /* 5 Hz          */
        case BUZ_EMERGENCY: on_ms = 125U; off_ms = 125U;  break;  /* 4 Hz          */
        default:            return;                               /* BUZ_OFF       */
    }

    /* Non-blocking timing: (now - previous >= interval), no HAL_Delay */
    if (g_buz_on && (now - g_buz_prev_ms >= on_ms))
    {
        Buzzer_Set(0U);
        g_buz_prev_ms = now;
    }
    else if (!g_buz_on && (now - g_buz_prev_ms >= off_ms))
    {
        Buzzer_Set(1U);
        g_buz_prev_ms = now;
    }
}

/* ---------------- Fan ---------------- */
void Fan_SetPulse_us(uint16_t us)
{
    if (g_estop_flag)    us = FAN_PULSE_NORMAL_US;  /* Interlock: E-stop forces STOP */
    if (us < FAN_MIN_US) us = FAN_MIN_US;           /* Clamp to legal 1.0–2.0 ms     */
    if (us > FAN_MAX_US) us = FAN_MAX_US;

    g_fan_us = us;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, us); /* 1 tick = 1 us -> CCR = us */
}

uint16_t Fan_GetPulse_us(void)
{
    return g_fan_us;
}

uint8_t Fan_GetPct(void)
{
    uint16_t us = g_fan_us;
    if (us <= 1500U) return 0U;                                   /* stopped  */
    if (us <= 1650U) return (uint8_t)((us - 1500U) * 40U / 150U); /* 0–40 %   */
    return (uint8_t)(40U + (us - 1650U) * 60U / 350U);            /* 40–100 % */
}

/* ---------------- Buzzer ---------------- */
void Buzzer_Set(uint8_t on)
{
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    g_buz_on = on;
}

void Buzzer_SetPattern(BuzzerPattern_t p)
{
    if (p != g_buz_pattern)        /* Only restart timing when pattern changes */
    {
        g_buz_pattern = p;
        g_buz_prev_ms = HAL_GetTick();
        Buzzer_Set(0U);
    }
}

/* ---------------- E-stop ---------------- */
uint8_t EStop_IsTriggered(void)
{
    return g_estop_flag;
}

void EStop_Clear(void)
{
    __disable_irq();               /* Atomic: ISR can't interrupt this update */
    g_estop_flag = 0U;
    __enable_irq();
}

/* STM32L5 HAL uses separate Rising / Falling callbacks */
void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BTN_ESTOP_Pin)
    {
        uint32_t now = HAL_GetTick();
        if ((now - g_last_press_ms) < ESTOP_DEBOUNCE_MS) return;  /* Debounce */
        g_last_press_ms = now;

        TIM3->CCR1   = FAN_PULSE_NORMAL_US;  /* Stop fan immediately inside ISR */
        g_fan_us     = FAN_PULSE_NORMAL_US;
        g_estop_flag = 1U;                   /* Latched until RESET */
    }
}