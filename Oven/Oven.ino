#include <PID_v1.h>
#include <PID_AutoTune_v0.h>
// Adafruit MAX31855 library with NIST type K linearization in readCelsius()
// (adafruit/Adafruit-MAX31855-library PR #48; see README.md)
#include <Adafruit_MAX31855.h>
#include <SPI.h>
#include <EEPROM.h>

// https://github.com/wmacevoy/ACZCPWM (Library Manager: ACZCPWM)
#include <ACZCPWM.h>

#include "Config.h"

const uint8_t zeroCrossDetectPin = 2;
// Arduino Pin 2 --- isolated zero-cross detector output (H11AA1 + 47kΩ
// pull-up).  See the ACZCPWM README "Wiring" section.  Never wire an
// Arduino pin to mains through resistors alone.


bool tuning = false;

const uint8_t heaterRelayPin = 13;
const uint8_t heaterGroundPin = 12;
// Full AC cycles (ACZCPWM default) in sigma-delta mode: the PID changes
// the duty every second, and sigma-delta carries each setting's rounding
// error into the next instead of dropping it, so the energy delivered
// stays within half a cycle of the energy requested.  period and dither
// are unused in this mode; without setSigmaDelta() they give dithered PWM
// over 4 * 2^5 = 128 cycles (about 2.1 s at 60 Hz).
const uint8_t heaterPeriod = 4;
const uint8_t heaterDither = 5;

ACZCPWM heater;

void heaterSetup() {
  digitalWrite(heaterGroundPin,LOW);
  pinMode(heaterGroundPin,OUTPUT);
  heater.setup(zeroCrossDetectPin, heaterRelayPin, heaterPeriod, heaterDither);
  heater.setSigmaDelta();
  heater.setDuty(0);
}

// Same order as Adafruit breakout board
const uint8_t thermocoupleVccPin = 7;
const uint8_t thermocoupleGndPin = 8;
const uint8_t thermocoupleDOPin = 9;
const uint8_t thermocoupleCSPin = 10;
const uint8_t thermocoupleCLKPin = 11;

// K-type thermocouple amplifier (software SPI)
Adafruit_MAX31855 thermocouple(thermocoupleCLKPin,thermocoupleCSPin,thermocoupleDOPin);

void thermocoupleSetup() {
  digitalWrite(thermocoupleGndPin,LOW);
  digitalWrite(thermocoupleVccPin,HIGH);
  pinMode(thermocoupleGndPin,OUTPUT);
  pinMode(thermocoupleVccPin,OUTPUT);
  delay(500); // let the MAX31855 power up and finish a conversion
  thermocouple.begin();
}

// Kelvin, or NAN on a thermocouple fault (open, shorted).
double readKelvin() {
  double c = thermocouple.readCelsius();
  return isnan(c) ? NAN : C2K(c);
}

bool sensorFault = true; // until the first good reading

const uint8_t pidMode=AUTOMATIC;

double temperatureMeasured = 0;
double temperatureGoal = 0;
double powerOutput = 0;

PID pid(&temperatureMeasured,
        &powerOutput,
        &temperatureGoal,
        config.Kp,config.Ki,config.Kd, DIRECT);

// PID Auto tune library; this needs some tuning :o)

PID_ATune pidATune(&temperatureMeasured,&powerOutput);

void pidSetup()
{
  temperatureMeasured = readKelvin();
  temperatureGoal = temperatureMeasured;
  powerOutput = 0;
  pid.SetMode(MANUAL); // re-initialize from the current reading
  pid.SetMode(pidMode);
  pid.SetTunings(config.Kp,config.Ki,config.Kd);
  sensorFault = isnan(temperatureMeasured);
}

double t=0;
double t0=0;
double pidTimeout=0;
double serialTimeout=0;

void setup()
{
  if (!config.load()) config.save();

  heaterSetup();
  thermocoupleSetup();
  pidSetup();
  Serial.begin(115200);
  Serial.println("setup.");
}

char cmdStr[101];
int cmdLen=0;

bool num(char *&str, double &val, char &unit)
{
  bool neg=false;
  bool digits=false;

  val=0;
  unit=' ';
  if (*str == '-') { neg=true; ++str; }
  while ((*str >= '0' && *str <= '9') || *str == '_') {
    if (*str != '_') { val=val*10+(*str-'0'); digits=true; }
    ++str;
  }
  if (*str == '.') {
    double p=0.1;
    ++str;
    while ((*str >= '0' && *str <= '9') || *str == '_') {
      if (*str != '_') { val += p*(*str-'0'); p=p*0.1; digits=true; }
      ++str;
    }
  }
  if (neg) val=-val;
  if (digits && *str != 0) {
    unit=*str;
    ++str;
  }
  return digits;
}

void time(double sec)
{
  if (sec < 0) { Serial.print("-"); sec=-sec; }
  uint32_t isec=sec+0.5;
  uint32_t min=isec/uint32_t(60);
  isec -= uint64_t(60)*min;
  uint32_t hrs=min/uint32_t(60);
  min -= uint32_t(60)*hrs;

  if (hrs>0) { Serial.print(hrs); Serial.print('h'); }
  if (min>0) { Serial.print(min); Serial.print('m'); }
  if (isec>0 || (hrs == 0 && min == 0)) {
    Serial.print(isec); Serial.print('s');
  }
}

bool time(char *&str, double &sec)
{
  bool set=false;
  while (*str == ' ') ++str;
  if (*str == 0) return false;
  sec=0;
  double val; char unit;
  while (num(str,val,unit)) {
    if (unit == 'h') { sec += H2S(val); set=true; }
    else if (unit == 'm') { sec += M2S(val); set=true; }
    else if (unit == 's') { sec += S2S(val); set=true; }
    else { return false; }
  }
  return set;
}

void temp(double kel)
{
  double cel=kel-273.15;
  double fah=(9.0/5.0)*cel+32.0;
  if (config.tempUnit == 'c') {
    Serial.print(cel,1); Serial.print("c");
  }
  if (config.tempUnit == 'f') {
    Serial.print(fah,1); Serial.print("f");
  }
}

bool temp(char *&str, double &kel)
{
  bool set=false;
  while (*str == ' ') ++str;
  if (*str == 0) return false;
  kel=0;
  double val; char unit;
  while (num(str,val,unit)) {
    if (unit == 'k') { kel += K2K(val); set=true; }
    else if (unit == 'c') { kel += C2K(val); set=true; }
    else if (unit == 'f') { kel += F2K(val); set=true; }
    else { return false; }
  }
  return set;
}

bool cmd_help(char *& str) {
  Serial.println(F("help  -- print some help"));
  Serial.println(F("print=num[h/m/s] -- set print status interval"));
  Serial.println(F("reset -- reset to factory (but you must explicitly save to eprom)"));
  Serial.println(F("save  -- save config to eprom"));
  Serial.println(F("load  -- load from eprom (version must match)"));
  Serial.println(F("fahrenheit -- use fahrenheit"));
  Serial.println(F("celcius -- use celcius"));
  Serial.println(F("tuning[?/=true/=false] -- print/set/clear auto tune (not very effective)"));
  Serial.println(F("kX[?/=num] -- print or set PID parameter (X = p,i, or d)"));
  Serial.println(F("t[?/=num[h/m/s]] -- print or set time (ex: 't=3h15m' or 't=33.33s')"));
  Serial.println(F("profile[?/=/+=..] -- print/set(=)/append(+=) temp profile.  "));
  Serial.println(F("  'profile=1m 25c 0.5h 1000f 1h30m 25c' would be off for 1 minutes, "));
  Serial.println(F("  then start at 1m at 25c increasing to 1000f at 31m then decreasing"));
  Serial.println(F("  to 25c at 2h1m when it turns off.  Valid time units are h, m, and s."));
  Serial.println(F("  Valid temp units are k, c, and f."));
  Serial.println(F(""));
  Serial.print(F("A command must be less than "));
  Serial.print(sizeof(cmdStr)-1);
  Serial.println(F(" characters and the temperature profile must"));
  Serial.print(F("have less than "));
  Serial.print(Profile::maxTimeVsTemps);
  Serial.println(F(" time/temp set points."));

  return true;
}

bool cmd_reset(char *& str) {
  config.reset();
  pidSetup();
  return true;
}

bool cmd_save(char *& str) {
  config.save();
  return true;
}

bool cmd_load(char *& str) {
  if (config.load()) {
    pidSetup();
    return true;
  }
  return false;
}

bool cmd_fahrenheit(char *& str) {
  config.tempUnit='f';
  return true;
}

bool cmd_celcius(char *& str) {
  config.tempUnit='c';
  return true;
}

bool cmd_print(char *& str) {
  if (strncmp(str,"=",1)==0) {
    str += 1;
    time(str,config.serialInterval);
    serialTimeout=t;
    return true;
  }
  if (strncmp(str,"?",1)==0) {
    str += 1;
    Serial.print("print"); Serial.print('=');
    Serial.println(config.serialInterval,1);
    return true;
  }
  return false;
}

bool cmd_tuning(char *& str) {
  if (strncmp(str,"=true",5)==0) { str += 5; tuning=true; return true; }
  if (strncmp(str,"=false",6)==0)  { str += 6; tuning=false; return true; }
  if (strncmp(str,"?",1)==0) { 
    str += 1; 
    Serial.print("tuning");
    Serial.print('=');
    Serial.println(tuning?"true":"false"); 
    return true; 
  }
  return false;
}

bool kx(char *& str, char c, double *p) {
  if (strncmp(str,"=",1)==0) {
    str += 1;
    char u;
    num(str,*p,u);
    pidSetup();
    return true;
  }
  if (strncmp(str,"?",1)==0) {
    str += 1;
    Serial.print('k'); Serial.print(c); Serial.print('='); Serial.println(*p,6);
    return true;
  }
  return false;
}

bool cmd_kp(char *& str) { return kx(str,'p',&config.Kp); }
bool cmd_ki(char *& str) { return kx(str,'i',&config.Ki); }
bool cmd_kd(char *& str) { return kx(str,'d',&config.Kd); }

bool cmd_t(char *& str) {
  if (strncmp(str,"=",1)==0) { 
    str += 1; 
    double t1; 
    if (time(str,t1)) {
      t0=millis()/1000.0-t1;
      pidTimeout=serialTimeout=t1;
      pidSetup();
      return true;
    }
    return false;
  }
  if (strncmp(str,"?",1)==0) {
    str += 1;
    Serial.print("t=");
    Serial.println(t,6);
    return true;
  }
  return false;
}

bool cmd_profile(char *& str) {
  bool append=false;
  bool ok=true;
  if (*str == '+') { append=true; ++str; }
  if (strncmp(str,"=",1)==0) {
    str += 1;
    double sec,kel;
    if (!append) config.profile.reset();
    while (time(str,sec) && temp(str,kel)) {
      ok=config.profile.nTimeVsTemps < Profile::maxTimeVsTemps;
      config.profile.add(sec,kel);
    }
    config.profile.print();
    if (!ok) {
      Serial.print(F("Too many set points (maximum of "));
      Serial.print(Profile::maxTimeVsTemps);
      Serial.println(")");
    }
    return ok;
  }
  if (strncmp(str,"?",1)==0) {
    str += 1;
    config.profile.print();
    Serial.print("profile"); Serial.print('=');
    for (int i=0; i<config.profile.nTimeVsTemps; ++i) {
      double sec=config.profile.timeVsTemps[i].time-(i>0?config.profile.timeVsTemps[i-1].time:0.0);
      if (i > 0) Serial.print(' ');
      time(sec);
      Serial.print(' ');
      temp(config.profile.timeVsTemps[i].temp);
    }
    Serial.println();
    return true;
  }
  return false;
}


#define CMD(head)                                         \
  if (strncmp(str,#head,strlen(#head))==0) {              \
    str += strlen(#head);                                 \
    if (cmd_ ## head(str)) {                                      \
      Serial.print(F(#head));                             \
      Serial.println(F(" ok"));                            \
    } else {                                              \
      Serial.print(F(#head));                             \
      Serial.println(F(" failed"));                        \
    }                                                     \
    return;                                               \
  }

  
void cmd(char *&str) {
  while (*str == ' ') ++str;
  CMD(help);
  CMD(reset);
  CMD(save);
  CMD(load);
  CMD(fahrenheit);
  CMD(celcius);
  CMD(print);
  CMD(tuning);
  CMD(kp);
  CMD(ki);
  CMD(kd);
  CMD(t);
  CMD(profile);
  Serial.print('?');
  while (*str != 0 && *str != ' ') {
    Serial.print(*str);
    ++str;
  }
  Serial.println();
}

void serialLoop()
{
  if(Serial.available()) {
    char b = Serial.read();
    if (b == '\r' || b == '\n') {
      if (cmdLen >= sizeof(cmdStr)-1) {
        Serial.println("too long.");
      }  else {
        for (char *str=cmdStr; *str != 0; ) cmd(str);
      }
      cmdLen=0; 
    } else if (cmdLen < sizeof(cmdStr)-1) {
      cmdStr[cmdLen]=b;
      ++cmdLen;
      cmdStr[cmdLen]=0;
    }
  }
  if (t >= serialTimeout) {
    serialTimeout += config.serialInterval;
    Serial.print(F(" t=")); time(t);
    Serial.print(F(" goal=")); temp(temperatureGoal);
    Serial.print(F(" measured=")); temp(temperatureMeasured);
    Serial.print(F(" rel_err="));
    double rel_err=(temperatureMeasured-temperatureGoal)/temperatureGoal;
    Serial.print(rel_err,6);
    Serial.print(F(" duty=")); Serial.print(powerOutput/255.0,3);
    Serial.println();
  }
}

void pidLoop()
{
  if (t >= pidTimeout) {
    pidTimeout += 1;

    temperatureGoal = config.profile(t);
    temperatureMeasured = readKelvin();
    if (isnan(temperatureMeasured)) {
      // thermocouple fault: never heat blind
      sensorFault = true;
      tuning = false; // abort any auto-tune
      powerOutput = 0;
    } else {
      if (sensorFault) {
        // (re)start the PID from this reading, discarding any NaN state
        sensorFault = false;
        powerOutput = 0;
        pid.SetMode(MANUAL);
        pid.SetMode(pidMode);
      }
      pid.Compute();
    }
    if (isnan(temperatureGoal) || temperatureGoal <= 0) {
      powerOutput = 0;
    }
  }
}

void heaterLoop() {
  // Final guard, after tuneLoop() which can overwrite powerOutput.
  if (sensorFault || isnan(temperatureGoal) || temperatureGoal <= 0) {
    heater.setDuty(0);
  } else {
    heater.setDuty(powerOutput/255.0);
  }
}

void tuneLoop()
{
  static bool last = false;
  
  if (last == false && tuning == true) {
    pidATune.SetNoiseBand(0.5);
    pidATune.SetOutputStep(20);
    pidATune.SetLookbackSec(10);
    pidATune.SetControlType(1);
    Serial.println(F("started tune."));
  }

  if (last == true && tuning == false) {
    pidATune.Cancel();
    pid.SetMode(pidMode);
    Serial.println(F("stopped tune."));
  }

  if (tuning) {
    if (pidATune.Runtime() != 0) {
      tuning = false;

      config.Kp = pidATune.GetKp();
      config.Ki = pidATune.GetKi();
      config.Kd = pidATune.GetKd();
      Serial.print(F("Auto Tune"));
      Serial.print(F(" kp=")); Serial.print(config.Kp,4);
      Serial.print(F(" ki=")); Serial.print(config.Ki,4);
      Serial.print(F(" kd=")); Serial.print(config.Kd,4);
      Serial.println();
      pid.SetMode(pidMode);
      pid.SetTunings(config.Kp,config.Ki,config.Kd);
    }
  }

  last = tuning;
}

void loop()
{
  t=millis()/1000.0-t0;
  serialLoop();
  pidLoop();
  tuneLoop();
  heaterLoop();
}
