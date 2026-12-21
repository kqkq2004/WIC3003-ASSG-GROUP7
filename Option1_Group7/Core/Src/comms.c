#include "comms.h"                /* Our own header */
#include "main.h"                 /* HAL functions */

extern UART_HandleTypeDef hlpuart1;  /* LPUART1 handle created by CubeMX in main.c */

volatile uint8_t g_reset_flag = 0U;  /* 1 = "RESET" received. Set inside the UART */
                                     /* ISR, so it MUST be volatile. */
																		 
void Comms_Init(void)             /* Called once by FSM_Init() */
{
    /* TODO (D): start receiving 1 byte with interrupt */
}

void Telemetry_Update(SystemState_t state, uint16_t ppm, uint8_t fan_pct, uint8_t fault)
{
    (void)state;                  /* Avoid "unused parameter" warnings */
    (void)ppm;                    /* while this function is still empty */
    (void)fan_pct;
    (void)fault;
    /* TODO (D): every 500 ms send: [TIME_MS, STATE, GAS_PPM, FAN_SPEED_PCT, FAULT_FLAG]\r\n */
    /* TIME_MS = HAL_GetTick(). In CRITICAL also send an urgent warning line. */
}

void Comms_SendAlert(const char *msg) /* FSM calls this when the state changes */
{
    (void)msg;                    /* Avoid "unused parameter" warning for now */
    /* TODO (D): send msg + "\r\n" over LPUART1 */
}

uint8_t Comms_ResetReceived(void) /* FSM checks this every loop */
{
    uint8_t got_reset;            /* Local copy of the flag */

    __disable_irq();              /* Stop interrupts: UART ISR cannot change the flag now */
    got_reset    = g_reset_flag;  /* Read the flag */
    g_reset_flag = 0U;            /* Clear it, so it is only reported ONCE */
    __enable_irq();               /* Turn interrupts back on */

    return got_reset;             /* 1 = RESET was received, 0 = not */
}

/* HAL calls this automatically when a receive (started by Receive_IT) is done. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == LPUART1)  /* Make sure it is our UART */
    {
        /* TODO (D): store byte, check for "RESET\r\n", restart receive */
    }
}

