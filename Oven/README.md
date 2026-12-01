# Oven

This Arduino UNO project controls a kiln for a given temperature profile
with a K-type thermocouple connected to a MAX31855 and a zero-cross solid
state relay driving the heating circuit.  A PID controller is used to match
the temperature profile.  A serial command sequence controls the settings.

# Commands

* `help`  -- print some help
* `print=num[h/m/s]` -- set print status interval
* `reset` -- reset to factory (but you must explicitly save to eprom)
* `save`  -- save config to eprom.
* `load`  -- load from eprom (version must match)
* `fahrenheit`  -- use fahrenheit
* `celcius`  -- use celcius
* `tuning[?/=true/=false]` -- print/set/clear auto tune (not very effective)
* `kX[?/=num]` -- print or set PID parameter (X = p,i, or d)
* `t[?=num[h/m/s]]` -- print or set time (ex: `t=3h15m` or `t=33.33s`)
* `profile[?/=..]` -- print or set temp profile (ex: `profile=0s 100f 1h45m 1000f 1h30m 1000f 1.25h 500f`).  The example would start target temperature at 100 fahrenheit, then take 1 hour and 45 minutes warm the kiln to 1000 fahrenheit, then for 1 hour and 30 minutes it would leave it at 1000 fahrenheit, then finally take 1.25 hours (1 hour and 15 minutes) to cool to 500 fahrenheit before shutting off.  Valid time units are h, m, and s.  Valid temp units are k, c, and f.

A command must be less than 80 characters and the temperature profile must have less than 16 time/temp set points.

# Libraries

Install from the Arduino Library Manager:

* **ACZCPWM** (1.1.0 or later): full-cycle, sigma-delta control of the zero-cross SSR (`setSigmaDelta()`), with a zero-cross fail-safe.  No TimerOne needed.
* **PID** by Brett Beauregard, and **PID_AutoTune_v0** from <https://github.com/br3ttb/Arduino-PID-AutoTune-Library>.
* **Adafruit MAX31855 library** (and its dependency Adafruit BusIO).

The sketch relies on `readCelsius()` applying the NIST ITS-90 type K correction.  Without it the MAX31855's linear conversion reads about 7 °C (13 °F) high near 1400 °F.  That correction is proposed upstream in [adafruit/Adafruit-MAX31855-library#48](https://github.com/adafruit/Adafruit-MAX31855-library/pull/48).  Until it is merged and released, install the library from the PR branch:

```bash
arduino-cli config set library.enable_unsafe_install true
arduino-cli lib install --git-url https://github.com/wmacevoy/Adafruit-MAX31855-library.git#nist-type-k-linearization
```

(or download that branch as a ZIP and use Sketch → Include Library → Add .ZIP Library).

# Wiring

* **Zero cross:** an H11AA1 optocoupler detector on pin 2, isolated from mains.  See the [ACZCPWM wiring section](https://github.com/wmacevoy/ACZCPWM#wiring) for the schematic and part values.  Never connect an Arduino pin to mains through resistors alone.
* **SSR:** pin 13 to SSR control +, pin 12 (driven LOW) to SSR control −.
* **MAX31855 breakout:** Vin pin 7, GND pin 8, DO pin 9, CS pin 10, CLK pin 11 (same order as the Adafruit breakout's header).

# Safety

* If the zero-cross signal stops for about 30 ms, ACZCPWM turns the SSR off.
* If the thermocouple faults (open or shorted), the heater is turned off, any auto-tune is cancelled, and the PID restarts cleanly when readings return.
* Outside the profile's time range the heater is off.

Mains wiring can kill.  Build in a proper enclosure and get qualified help.
