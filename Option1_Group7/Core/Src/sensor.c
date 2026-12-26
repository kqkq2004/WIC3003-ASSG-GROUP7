#include "sensor.h"
#include "main.h"

extern ADC_HandleTypeDef hadc1;

#define SAMPLE_PERIOD_MS   100U   /* 10 Hz sampling */
#define FILTER_SIZE        4U     /* 4 samples */
#define FILTER_SHIFT       2U     /* divide by 4 using >> 2 */

static uint16_t samples[FILTER_SIZE];   /* last 4 raw readings */
static uint32_t sum        = 0U;        /* running total of the 4 */
static uint8_t  write_idx  = 0U;        /* which slot to overwrite next */
static uint8_t  count      = 0U;        /* how many slots are filled (max 4) */
static uint8_t  converting = 0U;        /* 1 = a reading has been started */
static uint32_t last_start = 0U;        /* time of the last start */

void Sensor_Init(void)
{
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);  /* improves accuracy */
}

void Sensor_Update(void)
{
    if (!converting)
    {
        /* time to start a new reading? */
        if ((HAL_GetTick() - last_start) >= SAMPLE_PERIOD_MS)
        {
            last_start = HAL_GetTick();
            HAL_ADC_Start(&hadc1);
            converting = 1U;
        }
    }
    else
    {
        /* has the ADC finished? if not, come back next loop */
        if (__HAL_ADC_GET_FLAG(&hadc1, ADC_FLAG_EOC))
        {
            uint16_t raw = (uint16_t)HAL_ADC_GetValue(&hadc1);
            HAL_ADC_Stop(&hadc1);
            converting = 0U;

            sum -= samples[write_idx];       /* remove the oldest */
            samples[write_idx] = raw;        /* store the newest */
            sum += raw;
            write_idx = (uint8_t)((write_idx + 1U) % FILTER_SIZE);
            if (count < FILTER_SIZE) { count++; }
        }
    }
}

uint32_t Sensor_GetVoltage_mV(void)
{
    uint32_t avg_raw = sum >> FILTER_SHIFT;   /* average of 4 */
    return (avg_raw * 3300U) / 4095U;         /* 0..4095 -> 0..3300 mV */
}

#define PPM_CRITICAL_EXIT  330U   /* CRITICAL drops back only below this (our choice) */

static SensorLevel_t level = LEVEL_NORMAL;   /* remembers the last level */

uint16_t Sensor_GetPPM(void)
{
    uint32_t mv = Sensor_GetVoltage_mV();

    if (mv < THRESH_WARNING_MV)   /* 0 to 1.0 V maps to 0 to 150 ppm */
    {
        return (uint16_t)((mv * PPM_WARNING) / THRESH_WARNING_MV);
    }
    /* 1.0 V and above: 150 ppm at 1.0 V, rising to 350 ppm at 2.3 V */
    return (uint16_t)(PPM_WARNING +
           ((mv - THRESH_WARNING_MV) * (PPM_CRITICAL - PPM_WARNING)) /
           (THRESH_CRITICAL_MV - THRESH_WARNING_MV));
}

SensorLevel_t Sensor_GetLevel(void)
{
    uint16_t ppm = Sensor_GetPPM();

    switch (level)
    {
    case LEVEL_NORMAL:
        if (ppm > PPM_CRITICAL)       { level = LEVEL_CRITICAL; }
        else if (ppm >= PPM_WARNING)  { level = LEVEL_WARNING; }
        break;

    case LEVEL_WARNING:
        if (ppm > PPM_CRITICAL)            { level = LEVEL_CRITICAL; }
        else if (ppm < PPM_BACK_TO_NORMAL) { level = LEVEL_NORMAL; }
        break;

    case LEVEL_CRITICAL:
        if (ppm < PPM_CRITICAL_EXIT)
        {
            level = (ppm < PPM_BACK_TO_NORMAL) ? LEVEL_NORMAL : LEVEL_WARNING;
        }
        break;

    default:
        level = LEVEL_NORMAL;
        break;
    }
    return level;
}

uint8_t Sensor_IsBaselineOK(void)     /* FSM calls this during INIT */
{
    return 1U;                        /* Stub: always say OK for now */
                                      /* TODO (B): return 1 only when the filter has */
                                      /* 4 samples and the reading is not stuck */
}