#include "comms.h"                /* Our own header */
#include "main.h"                 /* HAL functions */

extern UART_HandleTypeDef hlpuart1;  /* LPUART1 handle created by CubeMX in main.c */

volatile uint8_t g_reset_flag = 0U;  /* 1 = "RESET" received. Set inside the UART */
                                     /* ISR, so it MUST be volatile. */
																		 
void Comms_Init(void)             /* Called once by FSM_Init() */
{
    /* TODO (D): start receiving 1 byte with interrupt */
}

void Telemetry_Update(SystemState_t state, uint32_t mv, uint16_t fan_us)
{
    (void)state;                  /* Avoid "unused parameter" warnings */
    (void)mv;                     /* while this function is still empty */
    (void)fan_us;
    /* TODO (D): if 500 ms passed -> build string -> HAL_UART_Transmit */
}

uint8_t Comms_ResetReceived(void) /* FSM checks this in EMERGENCY state */
{
    if (g_reset_flag)             /* Was "RESET" received? */
    {
        g_reset_flag = 0U;        /* Clear it, so it is only reported ONCE */
        return 1U;                /* Yes -> tell the FSM */
    }
    return 0U;                    /* No RESET yet */
}

/* HAL calls this automatically when a receive (started by Receive_IT) is done. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == LPUART1)  /* Make sure it is our UART */
    {
        /* TODO (D): store byte, check for "RESET\r\n", restart receive */
    }
}

