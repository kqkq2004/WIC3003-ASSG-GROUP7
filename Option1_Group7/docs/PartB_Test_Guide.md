# Part B Test Guide (Sensor + LEDs)

WIC3003 Group 7 · Option 1 · NUCLEO-L552ZE-Q
Files covered: `sensor.c/.h`, `led.c/.h`

This guide says how to test Part B, what you should see, and where to record the results for the report. Sections marked **(to be added)** will be filled in as each piece is finished.

---

## What you need

- NUCLEO-L552ZE-Q board + USB cable
- 10k potentiometer (Item 15)
- 3 jumper wires
- Keil µVision (use the debugger and the Watch window; no multimeter needed)

---

## Wiring (potentiometer only)

| Pot pin | Board pin |
|---|---|
| One outer leg | **GND** |
| Other outer leg | **3V3** |
| **Middle leg** | **A0 (PA3)** |

> ⚠ Use **3V3 only**, never 5V. 5V on the ADC input can damage the board.
> Unplug USB before changing wires.

The 3 LEDs (PC7 green, PB7 blue, PA9 red) are already on the board. No wiring is needed for them.

---

## Temporary test code (testing only, do not commit)

`main.c` belongs to Part A. These lines are only so Part B can be tested before the state machine calls the sensor functions. If the state machine already calls them, skip this section.

```c
/* USER CODE BEGIN Includes */
#include "sensor.h"
#include "led.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
volatile uint16_t test_ppm;
volatile SensorLevel_t test_level;
volatile SystemState_t test_state = STATE_NORMAL;   /* type 0..4 in Watch to test LEDs */
volatile uint8_t test_baseline;
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
Sensor_Init();
LED_Init();
/* USER CODE END 2 */

/* inside while(1) */
/* USER CODE BEGIN 3 */
Sensor_Update();
test_ppm   = Sensor_GetPPM();
test_level = Sensor_GetLevel();
LED_Show(test_state);
LED_Update();
test_baseline = Sensor_IsBaselineOK();
/* USER CODE END 3 */
```

To undo before committing: `git checkout Option1_Group7/Core/Src/main.c`

---

## How to run a test in Keil

1. Build with **F7** (expect 0 errors).
2. Start the debugger with **Ctrl+F5**, then run with **F5**.
3. Turn on **View → Periodic Window Update** so the Watch window refreshes while running.
4. Add these to **Watch 1**: `sum`, `count`, `test_ppm`, `test_level`.
   (Right-click a variable in the code → Add to → Watch 1.)

---

## Test 1: ADC reading and moving average (DONE)

The ADC is read at 10 Hz. The last 4 readings are added up (`sum`), and `sum >> 2` gives the average.

| Pot position | Expected `sum` | Expected `count` | Actual |
|---|---|---|---|
| GND end | about 0 | 4 | `0` / 4 (pass) |
| 3V3 end | about 16380 (4 × 4095) | 4 | `16372` / 4 (pass) |
| Halfway | about 8000 | 4 | _fill in_ |

Pass if `count` reaches 4 and stays there, and `sum` moves smoothly with the pot.

---

## Test 2: Voltage to ppm and level hysteresis (DONE)

ppm is two straight lines so the thresholds land exactly:
0 to 1.0 V maps to 0 to 150 ppm, and 1.0 to 2.3 V maps to 150 to 350 ppm.

| Approx. voltage | Expected `test_ppm` |
|---|---|
| 0.5 V | about 75 |
| 1.0 V | about 150 |
| 1.65 V | about 225 |
| 2.3 V | about 350 |
| 3.3 V | about 503 |

**Level rules**

| `test_level` | Meaning |
|---|---|
| 0 | NORMAL |
| 1 | WARNING |
| 2 | CRITICAL |

**Turn the pot slowly UP:**

| Event | Expected | Actual |
|---|---|---|
| 141 ppm (below 150) | level stays 0 | 141 ppm: 0 NORMAL (pass) |
| ppm reaches 150 | level 0 → 1 | 156 ppm: 1 WARNING (pass) |
| 342 ppm (up to 350) | level stays 1 | 342 ppm: 1 WARNING (pass) |
| ppm goes above 350 | level 1 → 2 | 360 ppm: 2 CRITICAL (pass) |

**Then turn the pot slowly DOWN (hysteresis):**

| Event | Expected | Actual |
|---|---|---|
| ppm falls, still above 330 | level stays 2 | 341 ppm: 2 CRITICAL (pass) |
| ppm falls below 330 | level 2 → 1 | 328 ppm: 1 WARNING (pass) |
| ppm falls, still above 120 | level stays 1 | 144 ppm: 1 WARNING (pass) |
| ppm falls below 120 | level 1 → 0 | 117 ppm: 0 NORMAL (pass) |

Pass if the level does not flicker near 150 or 350, and only drops back at 330 and 120.

**Result: PASS.** The same zone gives a different level depending on direction: 141 ppm gave NORMAL going up, but 144 ppm gave WARNING coming down. This is hysteresis working as designed.

> The 330 ppm exit from CRITICAL is a group design choice. The brief only specifies the 120 ppm rule.

---

## Test 3: LEDs (DONE)

`LED_Show(state)` sets the starting LEDs when the state changes. `LED_Update()` runs every loop and flips the blinking LED using `HAL_GetTick()` (no `HAL_Delay()`).

**How to test without the pot:** in the Watch window, click the value of `test_state` and type a number.

| Type | State | Expected | Actual |
|---|---|---|---|
| 0 | INIT | All LEDs off (design choice; the brief does not specify) | Pass (checked by eye) |
| 1 | NORMAL | Green PC7 solid on | Pass (checked by eye) |
| 2 | WARNING | Blue PB7 blinks at 2 Hz (toggle every 250 ms) | Pass (checked by eye) |
| 3 | CRITICAL | Red PA9 blinks at 5 Hz (toggle every 100 ms) | Pass (checked by eye) |
| 4 | EMERGENCY | Red and Blue alternate at 4 Hz (swap every 125 ms) | Pass (checked by eye) |

**Optional, for stronger evidence in the report:** count the blinks over 10 seconds (about 20 for WARNING, 50 for CRITICAL, 40 swaps for EMERGENCY) or record a short video of each state.

Pass if each state shows the right LED(s) at the right speed.

---

## Test 4: Baseline check for INIT (DONE)

`Sensor_IsBaselineOK()` returns 1 only when the filter has collected all 4 readings (`count` has reached 4). Before that it returns 0. Readings arrive every 100 ms, so it takes about 0.4 s after power-on.

Design choice: a reading of 0 V is treated as OK, so the demo can start with the pot at the bottom. The check only confirms that the filter is full.

**How to test**

1. Add `test_baseline` to the Watch window.
2. Set a breakpoint (click the grey bar) on the line `test_baseline = Sensor_IsBaselineOK();`.
3. Press **Reset**, then **F5**.
4. At the first stop, read `test_baseline`.
5. Remove the breakpoint and press **F5** again.

| Moment | Expected | Actual |
|---|---|---|
| First stop after reset | 0 (filter not full yet) | `0x00` (pass) |
| After running on | 1, and stays 1 | `0x01` (pass) |

Pass if it starts at 0 and changes to 1 once and stays there.

---

## Test 5: Integration with the state machine **(to be added)**

Run after Part A merges everything. Record the full-system results here.

---

## Troubleshooting

| Problem | Fix |
|---|---|
| `sum` always 0 | Check the middle leg is on A0, and that `Sensor_Update()` is being called |
| `sum` always about 16380 | Middle leg may be on 3V3, or A0 is not connected |
| `count` stays below 4 | `Sensor_Update()` is not called every loop |
| Values jump around | Check for loose wires; the 4-sample filter smooths small noise only |
| Watch window does not update | Turn on View → Periodic Window Update |
| Keil says a file changed outside the editor | Click **Yes to All** after a `git pull` |
