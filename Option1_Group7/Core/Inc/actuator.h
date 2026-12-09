#ifndef ACTUATOR_H                /* Include guard */
#define ACTUATOR_H

#include "app_common.h"           /* Needed for uint8_t / uint16_t */

void     Actuator_Init(void);     /* Run once: start PWM, buzzer off */

/* Fan (servo) */
void     Fan_SetPulse_us(uint16_t us);   /* Set pulse width: 1500 / 1650 / 2000 us */
uint16_t Fan_GetPulse_us(void);          /* Read back current pulse (for UART) */

/* Buzzer */
void     Buzzer_Set(uint8_t on);         /* 1 = on, 0 = off */

/* Emergency stop button */
uint8_t  EStop_IsTriggered(void);        /* 1 = pressed (stays 1 = latched) */
void     EStop_Clear(void);              /* Called by FSM after RESET is received */

#endif /* ACTUATOR_H */           /* End of include guard */

