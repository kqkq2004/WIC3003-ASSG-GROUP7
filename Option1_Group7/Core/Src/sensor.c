#include "sensor.h"               /* Our own header: compiler checks .c matches .h */
#include "main.h"                 /* HAL functions + pin names from CubeMX         */

extern ADC_HandleTypeDef hadc1;   /* ADC handle created by CubeMX in main.c;       */
                                  /* "extern" = borrow it, do not create a new one */
																	
volatile uint32_t g_sensor_mv_stub = 500U;  /* Fake voltage (mV) for testing.     */
                                            /* volatile: always re-read from RAM, */

void Sensor_Init(void)
{
    /* TODO (B) */
}

void Sensor_Update(void)
{
    /* TODO (B) */
}

uint32_t Sensor_GetVoltage_mV(void)
{
    return g_sensor_mv_stub;      /* TODO (B): return real filtered value */
																	/* Return fake value for now */
}

SensorLevel_t Sensor_GetLevel(void)   /* FSM calls this to get danger level */
{
    uint32_t mv = Sensor_GetVoltage_mV();  /* Get the current voltage in mV */

    if (mv > THRESH_CRITICAL_MV)       /* Check the HIGHEST threshold first, */
    {                                  /* otherwise 2500 mV would match WARNING */
        return LEVEL_CRITICAL;         /* > 2.3 V -> CRITICAL */
    }
    if (mv >= THRESH_WARNING_MV)       /* Not critical, but >= 1.0 V? */
    {
        return LEVEL_WARNING;          /* 1.0 V to 2.3 V -> WARNING */
    }
    return LEVEL_NORMAL;               /* Anything below 1.0 V -> NORMAL */

    /* TODO (B): add hysteresis so the level does not jump back and forth
                 when the voltage sits near a threshold */
}

uint16_t Sensor_GetPPM(void)          /* Telemetry calls this to get ppm */
{
    return 0U;                        /* Stub: no real value yet */
                                      /* TODO (B): convert filtered voltage to ppm */
}

uint8_t Sensor_IsBaselineOK(void)     /* FSM calls this during INIT */
{
    return 1U;                        /* Stub: always say OK for now */
                                      /* TODO (B): return 1 only when the filter has */
                                      /* 4 samples and the reading is not stuck */
}