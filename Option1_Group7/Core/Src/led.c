#include "led.h"                  /* Our own header */
#include "main.h"                 /* HAL functions + LED pin names from CubeMX */

void LED_Init(void)               /* Called once by FSM_Init() */
{
    /* TODO (B): turn all 3 LEDs off */
}

void LED_Show(SystemState_t state)   /* Called by FSM when state changes */
{
    (void)state;                  /* Mark "state" as used, to avoid a compiler */
                                  /* warning while this function is still empty */
    /* TODO (B): switch (state) { ... } and write the LED pins */
}

void LED_Update(void)             /* Called every loop by FSM_Update() */
{
    /* TODO (B): blink LEDs for the current state using HAL_GetTick() */
    /* WARNING: blue 2 Hz, CRITICAL: red 5 Hz, EMERGENCY: red/blue swap at 4 Hz */
}