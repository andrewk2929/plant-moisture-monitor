# Plant Moisture Monitor

A self-calibrating soil moisture monitor built on an Arduino Mega 2560. Instead of
reporting a raw, meaningless analog reading, it learns your specific plant's "fully
watered" and "bone dry" points over time and reports moisture as a percentage between
them. Status is shown live on an RGB LED — no computer or app required after the
initial upload.

Built as a birthday gift, designed to run standalone off a 9V wall adapter.

## How it works

Capacitive soil moisture probes don't have a universal "0-100%" scale — the raw
reading depends on the specific probe, soil type, and pot. This project solves that
by calibrating itself against your actual plant instead of relying on fixed
thresholds:

1. **You teach it the wet end.** Water the plant thoroughly, let it drain for about
   an hour, then hold the button for 2 seconds. This records the current sensor
   reading as *field capacity* (100% — the wettest the soil should reasonably get).
2. **It learns the dry end on its own.** As the soil dries out over the following
   days, the sketch continuously tracks the driest reading it has ever seen and
   stores that as 0%. No action needed from you.
3. **Everything after that is a real percentage**, calculated as where the current
   reading falls between the learned wet and dry points.
4. **Calibration survives power loss** because both points are saved to the Mega's
   onboard EEPROM.

If you ever move the sensor to a different pot or plant, just re-water and hold the
button again — the wet point resets and the dry point relearns from there.

## LED status colors

The RGB LED communicates status at a glance:

| Color | Meaning |
|---|---|
| Slow blue pulse | Not calibrated yet — hold the button for 2s after watering |
| Blue-green | Wet point is set; still learning the dry end |
| Green | Well watered |
| Amber | Getting dry, check on it soon |
| Red, blinking | Needs water now |

## Hardware

- Arduino Mega 2560 (an ELEGOO kit board was used, any Mega 2560 works)
- Capacitive soil moisture sensor (analog output)
- RGB LED, common cathode
- 3x 220Ω resistors (for the LED legs)
- 1x momentary pushbutton
- 9V wall adapter (for standalone operation after upload)
- Breadboard and jumper wires

## Wiring / pinout

| Component | Pin | Notes |
|---|---|---|
| Moisture probe — signal (AOUT) | A0 | Analog input |
| Moisture probe — VCC | 5V | |
| Moisture probe — GND | GND | |
| RGB LED — Red | D9 | Through a 220Ω resistor |
| RGB LED — Green | D10 | Through a 220Ω resistor |
| RGB LED — Blue | D11 | Through a 220Ω resistor |
| RGB LED — common cathode (long leg) | GND | |
| Pushbutton — one leg | D2 | Uses `INPUT_PULLUP`, no external resistor needed |
| Pushbutton — other leg | GND | |

Power the Mega from a 9V wall adapter through its barrel jack for untethered,
standalone operation once the sketch has been uploaded.

## Setup instructions

1. **Wire it up** according to the pinout table above.
2. **Install the Arduino IDE** (1.8.x or 2.x) if you don't already have it.
3. **Open the sketch**: `plant_monitor/plant_monitor.ino`.
4. **Select your board**: Tools → Board → Arduino Mega or Mega 2560, and pick the
   correct port under Tools → Port.
5. **Upload the sketch.**
6. **Calibrate it**: water the plant, wait about an hour for it to drain, then hold
   the button for 2 seconds. The LED will flash blue twice to confirm.
7. **Unplug from USB and switch to a 9V wall adapter** for standalone operation. The
   calibration is stored in EEPROM and survives power cycles.
8. (Optional) Open the Serial Monitor at 9600 baud while connected over USB to see
   raw readings, calibration values, and moisture percentage logged every reading
   cycle.

## Tuning

A few constants near the top of the sketch can be adjusted if needed:

- `READ_INTERVAL_MS` — how often the probe is read (default: 60 seconds)
- `MIN_SPREAD` — minimum raw-value gap between wet and dry before percentages are
  trusted, used to reject bad calibrations
- `AMBER_BELOW` / `RED_BELOW` — the percentage thresholds for the amber and red LED
  states

## License

MIT — see [LICENSE](LICENSE).
