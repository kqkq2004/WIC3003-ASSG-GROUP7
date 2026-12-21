#ifndef APP_COMMON_H				// if app_common_h is not defined yet
#define APP_COMMON_H				// define it now, so this file is read once

#include <stdint.h>					// gives fixed-size types: uint8_t, uint16_t, uint32_t 

/* System states; used by FSM, LED, comms*/
typedef enum				// enum = a list of named numbers
{
	STATE_INIT = 0,			// 0: power-on, initialize everything
	STATE_NORMAL,				// 1: voltage is safe
	STATE_WARNING,			// 2: voltage is getting high
	STATE_CRITICAL,			// 3: voltage is dangerous
	STATE_EMERGENCY			// 4: E-stop pressed, locked until RESET
} SystemState_t;


/* Sensor danger level -- 3 LEVELS -- output of sensor module */
typedef enum
{
	LEVEL_NORMAL = 0,			// 0: below warning threshold
	LEVEL_WARNING,				// 1: between warning and critical threshold
	LEVEL_CRITICAL				// 2: above critical threshold
} SensorLevel_t;				// sensor only reports level; FSM decides state


/* Voltage thresholds (mV) */
#define THRESH_WARNING_MV      1000U   /* >= 1000 mV (1.0 V) -> WARNING  */
#define THRESH_CRITICAL_MV     2300U   /* >  2300 mV (2.3 V) -> CRITICAL */

/* Fan (servo) pulse widths (us) */
/* TIM3: 4 MHz / (PSC 3 + 1) = 1 MHz -> 1 tick = 1 us; ARR 19999 -> 20 ms (50 Hz) */
#define FAN_PULSE_NORMAL_US    1500U		/* 1.50 ms pulse in NORMAL */
#define FAN_PULSE_WARNING_US   1650U		/* 1.65 ms pulse in WARNING */
#define FAN_PULSE_CRITICAL_US  2000U		/* 2.00 ms pulse in CRITICAL */

/* Timing */
#define TELEMETRY_PERIOD_MS    500U			// send one UART line every 500 ms

/* Gas level in ppm (spec: 150 ppm = 1.0 V, 350 ppm = 2.3 V) */
#define PPM_WARNING            150U    /* 150 ppm or more -> WARNING */
#define PPM_CRITICAL           350U    /* more than 350 ppm -> CRITICAL */
#define PPM_BACK_TO_NORMAL     120U    /* WARNING goes back to NORMAL only below 120 ppm */

/* Power-on self-test in INIT state */
#define INIT_SPIN_PULSE_US     1550U   /* 1.55 ms = slow crawl speed */
#define INIT_SPIN_TIME_MS      1000U   /* spin the fan for 1 second */

#endif /* APP_COMMON_H */