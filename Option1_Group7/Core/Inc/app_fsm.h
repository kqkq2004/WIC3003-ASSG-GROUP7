#ifndef APP_FSM_H                 /* Include guard: stop this file being read twice */
#define APP_FSM_H

#include "app_common.h"           /* Needed for SystemState_t */

void          FSM_Init(void);     /* Call once before while(1): init all modules */
void          FSM_Update(void);   /* Call every loop: must never block */
SystemState_t FSM_GetState(void); /* Return the current state */
const char   *FSM_StateName(SystemState_t s);  /* Convert state to text, e.g. */
                                               /* STATE_WARNING -> "WARNING" */

#endif /* APP_FSM_H */            /* End of include guard */