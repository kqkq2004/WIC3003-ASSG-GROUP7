#ifndef COMMS_H                   /* Include guard */
#define COMMS_H

#include "app_common.h"           /* Needed for SystemState_t and uint types */

void    Comms_Init(void);         /* Run once: start interrupt-based receive */

/* Called every loop. Sends one line every TELEMETRY_PERIOD_MS (500 ms). */
/* Must not block (no HAL_Delay). */
void    Telemetry_Update(SystemState_t state, uint16_t ppm, uint8_t fan_pct, uint8_t fault);

/* Returns 1 ONCE after "RESET\r\n" is received, then clears itself. */
uint8_t Comms_ResetReceived(void);

/* Send one text line right away, e.g. a state change alert. */
void    Comms_SendAlert(const char *msg);

#endif /* COMMS_H */              /* End of include guard */

