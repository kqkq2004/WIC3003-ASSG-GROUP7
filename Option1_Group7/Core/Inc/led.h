#ifndef LED_H                     /* Include guard: stop this file being read twice */
#define LED_H

#include "app_common.h"           /* Needed for SystemState_t */

void LED_Init(void);              /* Run once at start-up: turn all LEDs off */
void LED_Show(SystemState_t state);  /* Turn on the LED(s) that match this state */

void LED_Update(void);            /* Call every loop: handles blinking with HAL_GetTick */
#endif /* LED_H */                /* End of include guard */