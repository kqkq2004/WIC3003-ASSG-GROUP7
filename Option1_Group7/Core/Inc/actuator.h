#ifndef ACTUATOR_H
#define ACTUATOR_H

#include "app_common.h"

/* Buzzer patterns (one per alarm level) */
typedef enum
{
    BUZ_OFF = 0,     /* silent                         */
    BUZ_WARNING,     /* short chirp every 2 s          */
    BUZ_CRITICAL,    /* 5 Hz siren                     */
    BUZ_EMERGENCY    /* 4 Hz alarm (matches LED blink) */
} BuzzerPattern_t;

void     Actuator_Init(void);            /* Run once: start PWM, buzzer off   */
void     Actuator_Update(void);          /* Call every superloop (non-blocking) */

/* Fan (servo) */
void     Fan_SetPulse_us(uint16_t us);   /* 1500 / 1650 / 2000 us             */
uint16_t Fan_GetPulse_us(void);          /* Current pulse (for UART)          */
uint8_t  Fan_GetPct(void);               /* 0 / 40 / 100 % (for UART)         */

/* Buzzer */
void     Buzzer_Set(uint8_t on);                 /* Direct on/off             */
void     Buzzer_SetPattern(BuzzerPattern_t p);   /* FSM sets pattern by state */

/* Emergency stop button */
uint8_t  EStop_IsTriggered(void);        /* 1 = latched                       */
void     EStop_Clear(void);              /* Called by FSM after "RESET"       */

#endif /* ACTUATOR_H */