#include "comms.h"                /* Our own header */
#include "main.h"                 /* HAL functions */
#include <stdio.h>                /* snprintf() */
#include <string.h>               /* strlen(), memcmp() */

extern UART_HandleTypeDef hlpuart1;  /* LPUART1 handle created by CubeMX in main.c */

/* ---------------- Settings ---------------- */
#define TX_BUF_SIZE     256U      /* Waiting room for text not sent yet (bytes)   */
#define LINE_MAX_LEN    80U       /* Longest single line we build                 */
#define RX_LINE_SIZE    8U        /* Longest command kept; "RESET" needs only 5   */
#define RESET_CMD       "RESET"   /* The only command we accept (capital letters) */
#define RESET_CMD_LEN   5U
#define UART_IRQ_PRIO   1U        /* Lower urgency than E-stop EXTI13 (= 0)       */

/* ---------------- Transmit (TX) data ---------------- */
/* Ring buffer: main loop writes at tx_head, UART interrupt sends from tx_tail.   */
static uint8_t           tx_buf[TX_BUF_SIZE];
static volatile uint16_t tx_head = 0U;   /* Next free place. Only main loop writes it  */
static volatile uint16_t tx_tail = 0U;   /* Next byte to send. Only the ISR moves it   */
static volatile uint16_t tx_len  = 0U;   /* Bytes being sent now, 0 = UART is idle     */

/* ---------------- Receive (RX) data ---------------- */
static uint8_t rx_byte;                  /* HAL puts each received byte here           */
static uint8_t rx_line[RX_LINE_SIZE];    /* Letters of the current line (ISR only)     */
static uint8_t rx_count = 0U;            /* How many letters so far (ISR only)         */

volatile uint8_t g_reset_flag = 0U;  /* 1 = "RESET" received. Set inside the UART */
                                     /* ISR, so it MUST be volatile. */

/* ---------------- Private helpers ---------------- */

/* State number -> text for the telemetry line */
static const char *StateText(SystemState_t state)
{
    switch (state)
    {
        case STATE_INIT:      return "INIT";
        case STATE_NORMAL:    return "NORMAL";
        case STATE_WARNING:   return "WARNING";
        case STATE_CRITICAL:  return "CRITICAL";
        case STATE_EMERGENCY: return "EMERGENCY_FAULT";
        default:              return "UNKNOWN";
    }
}

/* Give the next waiting block to the UART. Returns at once; the UART interrupt */
/* sends the bytes in the background. Only called when no sending is running.   */
static void TX_StartNext(void)
{
    uint16_t head = tx_head;      /* Take one copy, so it cannot change halfway */
    uint16_t tail = tx_tail;

    if (head == tail) return;     /* Buffer empty: nothing to send */

    /* HAL needs bytes in one straight block. If the text wraps around the end  */
    /* of the buffer, send up to the end now; the rest goes in the next round.  */
    tx_len = (head > tail) ? (uint16_t)(head - tail) : (uint16_t)(TX_BUF_SIZE - tail);

    if (HAL_UART_Transmit_IT(&hlpuart1, &tx_buf[tail], tx_len) != HAL_OK)
    {
        tx_len = 0U;              /* Did not start: the next queued line tries again */
    }
}

/* Copy text into the ring buffer. Never waits: if there is not enough space, */
/* the whole line is dropped (better to lose one line than to freeze the FSM). */
static void TX_Queue(const char *text)
{
    uint16_t len  = (uint16_t)strlen(text);
    uint16_t head = tx_head;
    uint16_t used = (uint16_t)((head + TX_BUF_SIZE - tx_tail) % TX_BUF_SIZE);
    uint16_t i;

    if (len > (TX_BUF_SIZE - 1U - used)) return;   /* 1 place stays empty, so   */
                                                   /* head == tail means "empty" */
    for (i = 0U; i < len; i++)
    {
        tx_buf[head] = (uint8_t)text[i];
        head = (uint16_t)((head + 1U) % TX_BUF_SIZE);
    }
    __DMB();                      /* Make sure the text is in RAM first...       */
    tx_head = head;               /* ...then show it to the ISR in one 16-bit write */

    if (tx_len == 0U) TX_StartNext();   /* UART idle: start it. If it is busy,   */
}                                       /* the TX-complete callback continues.   */

/* ---------------- Public functions ---------------- */

void Comms_Init(void)             /* Called once by FSM_Init() */
{
    /* E-stop must be able to interrupt the UART, so give UART a lower priority */
    HAL_NVIC_SetPriority(LPUART1_IRQn, UART_IRQ_PRIO, 0U);

    HAL_UART_Receive_IT(&hlpuart1, &rx_byte, 1U);  /* Interrupt after every 1 byte */
}

/* Line format: [TIME_MS, STATE, GAS_PPM, FAN_SPEED_PCT, FAULT_FLAG]\r\n */
void Telemetry_Update(SystemState_t state, uint16_t ppm, uint8_t fan_pct, uint8_t fault)
{
    static uint32_t prev_ms = 0U;         /* static: remembered between calls */
    static char     line[LINE_MAX_LEN];   /* static: keeps the 1 KB stack free */
    uint32_t        now = HAL_GetTick();

    if (now - prev_ms < TELEMETRY_PERIOD_MS) return;  /* Not 500 ms yet: leave */
    prev_ms = now;

    snprintf(line, sizeof(line), "[%lu, %s, %u, %u, %u]\r\n",
             (unsigned long)now, StateText(state),
             (unsigned int)ppm, (unsigned int)fan_pct, (unsigned int)fault);
    TX_Queue(line);

    if (state == STATE_CRITICAL)          /* Spec: stream urgent warning packets */
    {
        snprintf(line, sizeof(line), "!!! URGENT: GAS LEVEL CRITICAL, %u ppm !!!\r\n",
                 (unsigned int)ppm);
        TX_Queue(line);
    }
}

void Comms_SendAlert(const char *msg) /* FSM calls this when the state changes */
{
    static char line[LINE_MAX_LEN];

    /* %.77s: at most 77 letters, so "\r\n" and the ending 0 always fit in 80 */
    snprintf(line, sizeof(line), "%.77s\r\n", msg);
    TX_Queue(line);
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

/* ---------------- HAL callbacks (run inside the LPUART1 interrupt) ---------------- */

/* HAL calls this automatically when a receive (started by Receive_IT) is done. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == LPUART1)  /* Make sure it is our UART */
    {
        if ((rx_byte == '\r') || (rx_byte == '\n'))   /* End of line: check it.     */
        {                                             /* PuTTY's Enter sends only \r */
            if ((rx_count == RESET_CMD_LEN) &&
                (memcmp(rx_line, RESET_CMD, RESET_CMD_LEN) == 0))
            {
                g_reset_flag = 1U;                    /* Exactly "RESET": tell the FSM */
            }
            rx_count = 0U;                            /* Start a new line */
        }
        else if (rx_count < RX_LINE_SIZE)
        {
            rx_line[rx_count] = rx_byte;              /* Normal letter: store it */
            rx_count++;
        }
        /* else: line is too long, ignore letters until Enter (cannot match RESET) */

        HAL_UART_Receive_IT(&hlpuart1, &rx_byte, 1U); /* Listen for the next byte */
    }
}

/* HAL calls this when the block given to Transmit_IT is completely sent. */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == LPUART1)
    {
        tx_tail = (uint16_t)((tx_tail + tx_len) % TX_BUF_SIZE);  /* Free those bytes */
        tx_len  = 0U;
        TX_StartNext();                               /* More waiting? Send it now */
    }
}

/* HAL calls this on a receive error (noise, overrun). After an overrun, HAL STOPS  */
/* receiving, so we must restart it, or RESET would never work again.               */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == LPUART1)
    {
        rx_count = 0U;                                /* Throw away the damaged line */
        HAL_UART_Receive_IT(&hlpuart1, &rx_byte, 1U); /* If still running: harmless BUSY */
    }
}
