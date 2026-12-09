#include "actuator.h"             /* Our own header */
#include "main.h"                 /* HAL functions + BUZZER / BTN_ESTOP pin names */

extern TIM_HandleTypeDef htim3;   /* TIM3 handle created by CubeMX in main.c */

static uint16_t  g_fan_us     = FAN_PULSE_NORMAL_US;  /* Remember current pulse */
volatile uint8_t g_estop_flag = 0U;   /* 1 = E-stop pressed. Set inside an ISR, */
                                      /* so it MUST be volatile. */
																			
void Actuator_Init(void)          /* Called once by FSM_Init() */
{
    /* TODO (C): start PWM, set fan to NORMAL, buzzer off */
}

void Fan_SetPulse_us(uint16_t us) /* FSM calls this to change fan speed */
{
    g_fan_us = us;                /* Remember the value (used by telemetry) */
    /* TODO (C): write "us" into TIM3 CCR1 */
}

uint16_t Fan_GetPulse_us(void)    /* Telemetry calls this */
{
    return g_fan_us;              /* Return the last value that was set */
}

void Buzzer_Set(uint8_t on)       /* FSM calls this to turn buzzer on/off */
{
    (void)on;                     /* Avoid "unused parameter" warning for now */
    /* TODO (C): write BUZZER pin HIGH if on, LOW if off */
}

uint8_t EStop_IsTriggered(void)   /* FSM checks this every loop */
{
    return g_estop_flag;          /* 1 = pressed (latched), 0 = not pressed */
}

void EStop_Clear(void)            /* FSM calls this after "RESET" is received */
{
    g_estop_flag = 0U;            /* Unlock the E-stop */
}

/* HAL calls this automatically when a rising edge happens on an EXTI pin. */
/* STM32L5 HAL uses separate Rising / Falling callbacks. */
void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BTN_ESTOP_Pin)  /* Make sure it is the E-stop button (PC13) */
    {
        /* TODO (C): g_estop_flag = 1U; */
    }
}