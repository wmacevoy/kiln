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
* `load`  -- load from eprom (version must match)
* `tuning[?/=true/=false]` -- print/set/clear auto tune (not very effective)
* `kX[?/=num]` -- print or set PID parameter (X = p,i, or d)
* `t[?=num[h/m/s]]` -- print or set time (ex: `t=3h15m` or `t=33.33s`)
* `profile[?/=..]` -- print or set temp profile (ex: `profile=0s 100f 1h45m 1000f 1h30m 1000f 1.25h 500f`).  The example would start target temperature at 100 fahrenheit, then take 1 hour and 45 minutes warm the kiln to 1000 fahrenheit, then for 1 hour and 30 minutes it would leave it at 1000 fahrenheit, then finally take 1.25 hours (1 hour and 15 minutes) to cool to 500 fahrenheit before shutting off.  Valid time units are h, m, and s.  Valid temp units are k, c, and f.

A command must be less than 80 characters and the temperature profile must have less than 16 time/temp set points.
