#include "led.h"
#include "main.h"

#define BLINK_WARNING_MS    250U   /* 2 Hz: toggle every 250 ms */
#define BLINK_CRITICAL_MS   100U   /* 5 Hz: toggle every 100 ms */
#define BLINK_EMERGENCY_MS  125U   /* 4 Hz: swap every 125 ms */

static SystemState_t current_state = STATE_INIT;
static uint8_t  shown       = 0U;   /* 1 = LED_Show has been called */
static uint8_t  phase       = 0U;   /* 1 = blinking LED on, 0 = off */
static uint32_t last_toggle = 0U;   /* time of the last flip */

/* write all three LEDs at once */
static void leds_set(GPIO_PinState green, GPIO_PinState blue, GPIO_PinState red)
{
    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, green);
    HAL_GPIO_WritePin(LED_BLUE_GPIO_Port,  LED_BLUE_Pin,  blue);
    HAL_GPIO_WritePin(LED_RED_GPIO_Port,   LED_RED_Pin,   red);
}

void LED_Init(void)
{
    leds_set(GPIO_PIN_RESET, GPIO_PIN_RESET, GPIO_PIN_RESET);   /* all off */
    current_state = STATE_INIT;
    shown = 0U;
    phase = 0U;
}

void LED_Show(SystemState_t state)
{
    if (shown && (state == current_state))
    {
        return;   /* same state: do nothing, so blinking is not restarted */
    }
    shown = 1U;
    current_state = state;
    phase = 1U;                       /* blinking states start with LED on */
    last_toggle = HAL_GetTick();

    switch (state)
    {
    case STATE_NORMAL:
        leds_set(GPIO_PIN_SET,   GPIO_PIN_RESET, GPIO_PIN_RESET);   /* green on */
        break;
    case STATE_WARNING:
        leds_set(GPIO_PIN_RESET, GPIO_PIN_SET,   GPIO_PIN_RESET);   /* blue on */
        break;
    case STATE_CRITICAL:
        leds_set(GPIO_PIN_RESET, GPIO_PIN_RESET, GPIO_PIN_SET);     /* red on */
        break;
    case STATE_EMERGENCY:
        leds_set(GPIO_PIN_RESET, GPIO_PIN_RESET, GPIO_PIN_SET);     /* red on, blue off */
        break;
    case STATE_INIT:
    default:
        leds_set(GPIO_PIN_RESET, GPIO_PIN_RESET, GPIO_PIN_RESET);   /* all off */
        break;
    }
}

void LED_Update(void)
{
    uint32_t interval;

    switch (current_state)
    {
    case STATE_WARNING:   interval = BLINK_WARNING_MS;   break;
    case STATE_CRITICAL:  interval = BLINK_CRITICAL_MS;  break;
    case STATE_EMERGENCY: interval = BLINK_EMERGENCY_MS; break;
    default:              return;   /* INIT and NORMAL do not blink */
    }

    if ((HAL_GetTick() - last_toggle) >= interval)
    {
        last_toggle = HAL_GetTick();
        phase ^= 1U;                          /* flip 0 <-> 1 */

        if (current_state == STATE_WARNING)
        {
            leds_set(GPIO_PIN_RESET, (GPIO_PinState)phase, GPIO_PIN_RESET);
        }
        else if (current_state == STATE_CRITICAL)
        {
            leds_set(GPIO_PIN_RESET, GPIO_PIN_RESET, (GPIO_PinState)phase);
        }
        else   /* EMERGENCY: red and blue take turns */
        {
            leds_set(GPIO_PIN_RESET, (GPIO_PinState)(phase ^ 1U), (GPIO_PinState)phase);
        }
    }
}