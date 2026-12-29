/**
 * @file    app_fsm.c
 * @brief   Main state machine for the safety node. Owner: A
 *
 * INIT -> NORMAL <-> WARNING <-> CRITICAL
 * Any state -> EMERGENCY when the E-stop is pressed
 * EMERGENCY -> INIT only when "RESET" comes from the PC
 */

#include <stdio.h>                /* snprintf, to build the alert text */
#include "app_fsm.h"              /* Our own header */
#include "sensor.h"               /* Sensor_Update, Sensor_GetLevel, Sensor_GetPPM, ... */
#include "led.h"                  /* LED_Init, LED_Show, LED_Update */
#include "actuator.h"             /* Fan, buzzer patterns, E-stop */
#include "comms.h"                /* Telemetry, alerts, RESET command */
#include "main.h"                 /* HAL_GetTick */

volatile SystemState_t g_state = STATE_INIT;  /* Current state. Not static, so Watch can see it */
static uint32_t g_state_enter_ms = 0U;        /* Time (ms) when we entered the current state */

static void FSM_EnterState(SystemState_t new_state);  /* Helper, written further below */

void FSM_Init(void)               /* Called once from main() before while(1) */
{
    Sensor_Init();                /* B: ADC calibration */
    LED_Init();                   /* B: all LEDs off */
    Actuator_Init();              /* C: start PWM with fan stopped, buzzer off */
    Comms_Init();                 /* D: start UART receive interrupt */

    Comms_SendAlert("BOOT: power-on self-test");  /* Tell the PC we are starting */
    FSM_EnterState(STATE_INIT);   /* Start the self-test */
}

void FSM_Update(void)             /* Called every loop from main() */
{
    SensorLevel_t level;          /* Danger level from the sensor */
    uint8_t       reset_cmd;      /* 1 if "RESET" just arrived */

    Sensor_Update();                       /* Let the sensor read the ADC if it is time */
    level     = Sensor_GetLevel();         /* NORMAL / WARNING / CRITICAL (with hysteresis) */
    reset_cmd = Comms_ResetReceived();     /* Read it every loop, so an old RESET is not kept */

    if ((g_state != STATE_EMERGENCY) && (EStop_IsTriggered() == 1U))  /* E-stop has top priority */
    {
        FSM_EnterState(STATE_EMERGENCY);   /* Lock the system */
    }
		
    switch (g_state)              /* Decide the next state */
    {
        case STATE_INIT:          /* Self-test: fan spins slowly for 1 s */
            if ((HAL_GetTick() - g_state_enter_ms) >= INIT_SPIN_TIME_MS)  /* 1 s passed? */
            {
                Fan_SetPulse_us(FAN_PULSE_NORMAL_US);  /* Stop the fan */
                if (Sensor_IsBaselineOK() == 1U)       /* Sensor gives sane readings? */
                {
                    FSM_EnterState(STATE_NORMAL);      /* Self-test passed */
                }
            }
            break;                /* Otherwise keep waiting in INIT */
						
						        case STATE_NORMAL:
            if (level == LEVEL_CRITICAL)       /* Jumped straight to critical */
            {
                FSM_EnterState(STATE_CRITICAL);
            }
            else if (level == LEVEL_WARNING)   /* Rising into warning */
            {
                FSM_EnterState(STATE_WARNING);
            }
            break;                             /* Otherwise stay NORMAL */

        case STATE_WARNING:
            if (level == LEVEL_CRITICAL)       /* Getting worse */
            {
                FSM_EnterState(STATE_CRITICAL);
            }
            else if (level == LEVEL_NORMAL)    /* Below 120 ppm (hysteresis in sensor) */
            {
                FSM_EnterState(STATE_NORMAL);
            }
            break;                             /* Otherwise stay WARNING */

        case STATE_CRITICAL:
            if (level == LEVEL_WARNING)        /* Improving */
            {
                FSM_EnterState(STATE_WARNING);
            }
            else if (level == LEVEL_NORMAL)    /* Dropped fast to safe */
            {
                FSM_EnterState(STATE_NORMAL);
            }
            break;                             /* Otherwise stay CRITICAL */
						
						        case STATE_EMERGENCY:                  /* Locked: the sensor is ignored here */
            if (reset_cmd == 1U)               /* Only "RESET" from the PC can unlock */
            {
                EStop_Clear();                 /* Clear the latched E-stop flag */
                FSM_EnterState(STATE_INIT);    /* Restart with a fresh self-test */
            }
            break;

        default:                               /* State value is broken */
            FSM_EnterState(STATE_INIT);        /* Safe recovery: start again */
            break;
    }

		LED_Update();                 /* B: blink LEDs (non-blocking) */
    Actuator_Update();            /* C: buzzer pattern timing (non-blocking) */
    Telemetry_Update(g_state, Sensor_GetPPM(), Fan_GetPct(), EStop_IsTriggered());
                                  /* D: sends one line every 500 ms */
}

static void FSM_EnterState(SystemState_t new_state)  /* Change state and set its outputs */
{
    SystemState_t old_state = g_state;     /* Remember where we came from */
    char          msg[48];                 /* Text buffer for the alert */

    g_state          = new_state;          /* Save the new state */
    g_state_enter_ms = HAL_GetTick();      /* Start the timer for this state */

    switch (new_state)            /* Set the outputs that belong to this state */
    {
        case STATE_INIT:
            Fan_SetPulse_us(INIT_SPIN_PULSE_US);     /* Fan crawls slowly for the self-test */
            Buzzer_SetPattern(BUZ_OFF);              /* Silent */
            break;

        case STATE_NORMAL:
            Fan_SetPulse_us(FAN_PULSE_NORMAL_US);    /* Fan stopped (1.50 ms) */
            Buzzer_SetPattern(BUZ_OFF);              /* Silent */
            break;

        case STATE_WARNING:
            Fan_SetPulse_us(FAN_PULSE_WARNING_US);   /* Fan 40% (1.65 ms) */
            Buzzer_SetPattern(BUZ_WARNING);          /* Short chirp every 2 s */
            break;

        case STATE_CRITICAL:
            Fan_SetPulse_us(FAN_PULSE_CRITICAL_US);  /* Fan 100% (2.00 ms) */
            Buzzer_SetPattern(BUZ_CRITICAL);         /* 5 Hz siren */
            break;

        case STATE_EMERGENCY:
            Fan_SetPulse_us(FAN_PULSE_NORMAL_US);    /* Fan halted (ISR already did this) */
            Buzzer_SetPattern(BUZ_EMERGENCY);        /* 4 Hz alarm */
            break;

        default:                  /* Should never happen */
            break;
    }
		
    LED_Show(new_state);          /* B: choose the LED pattern for this state */

    if (old_state != new_state)   /* Only report real changes */
    {
        snprintf(msg, sizeof(msg), "ALERT: %s -> %s",
                 FSM_StateName(old_state), FSM_StateName(new_state));  /* e.g. "ALERT: NORMAL -> WARNING" */
        Comms_SendAlert(msg);     /* D: send it to the PC right away */
    }
}

SystemState_t FSM_GetState(void)  /* Other modules can ask for the current state */
{
    return g_state;               /* Return the current state */
}

const char *FSM_StateName(SystemState_t s)  /* Turn a state into text for UART */
{
    switch (s)                    /* Pick the text for each state */
    {
        case STATE_INIT:      return "INIT";
        case STATE_NORMAL:    return "NORMAL";
        case STATE_WARNING:   return "WARNING";
        case STATE_CRITICAL:  return "CRITICAL";
        case STATE_EMERGENCY: return "EMERGENCY_FAULT";  /* Same name as the spec */
        default:              return "UNKNOWN";          /* Safety for bad values */
    }
}

