#ifndef SENSOR_H					/* Include guard: stop this file being read twice */
#define SENSOR_H

#include "app_common.h"

void          Sensor_Init(void);           /* Run once at start-up (e.g. ADC calibration) */
void          Sensor_Update(void);         /* Call every loop; reads ADC using HAL_GetTick */
uint32_t      Sensor_GetVoltage_mV(void);  /* fReturns the filtered voltage in mV */
SensorLevel_t Sensor_GetLevel(void);       /* Returns NORMAL / WARNING / CRITICAL */
                                           /*  hysteresis included */

uint16_t      Sensor_GetPPM(void);        /* Gas level in ppm, for UART telemetry */
uint8_t       Sensor_IsBaselineOK(void);  /* 1 = sensor gives sane readings (INIT self-test) */
#endif /* SENSOR_H */