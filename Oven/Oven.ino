#include <PID_v1.h>
#include <PID_AutoTune_v0.h>
#include <Adafruit_MAX31855.h>
#include <SPI.h>
#include <EEPROM.h>

// needed for K-Type thermocouple
// https://github.com/wmacevoy/Adafruit-MAX31855-library
#include <Adafruit_KHighResMAX31855.h>

// https://github.com/wmacevoy/ACZCPWM
#include <ACZCPWM.h>

// needed for ACZCPWM
// https://github.com/PaulStoffregen/TimerOne
#include <TimerOne.h>

#include "Config.h"

const uint8_t zeroCrossDetectPin = 2;
// Arduino Pin 2  --- 500kΩ resistor to AC phase/hot (black US/brown UK)
// Arduino GND    --- 500kΩ resistor to AC neutral (white US/blue UK)


bool tuning = false;

const uint8_t heaterRelayPin = 13;
const uint8_t heaterGroundPin = 12;
const uint8_t heaterPeriod = 4;
const uint8_t heaterDither = 5;

ACZCPWM heater;

void heaterSetup() {
  digitalWrite(heaterGroundPin,LOW);
  pinMode(heaterGroundPin,OUTPUT);
  heater.setup(zeroCrossDetectPin, heaterRelayPin, heaterPeriod, heaterDither);
  heater.setDuty(0);
}

// Same order as Adafruit breakout board
const uint8_t thermocoupleVccPin = 7;
const uint8_t thermocoupleGndPin = 8;
const uint8_t thermocoupleDOPin = 9;
const uint8_t thermocoupleCSPin = 10;
const uint8_t thermocoupleCLKPin = 11;

// Modifed for Type K thermocouple with high resolution (slow) corrections
Adafruit_KHighResMAX31855 thermocouple(thermocoupleCLKPin,thermocoupleCSPin,thermocoupleDOPin);

void thermocoupleSetup() {
  digitalWrite(thermocoupleGndPin,LOW);
  digitalWrite(thermocoupleVccPin,HIGH);
  pinMode(thermocoupleGndPin,OUTPUT);
  pinMode(thermocoupleVccPin,OUTPUT);
}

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
  temperatureMeasured = thermocouple.readKelvin();
  temperatureGoal = temperatureMeasured;
  pid.SetMode(pidMode);
  pid.SetTunings(config.Kp,config.Ki,config.Kd);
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
  Serial.print("setup.");
}

char cmdStr[80];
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

bool time(char *&str, double &sec)
{
  while (*str == ' ') ++str;
  if (*str == 0) return false;
  sec=0;
  double val; char unit;
  while (num(str,val,unit)) {
    if (unit == 'h') { sec += H(val); }
    else if (unit == 'm') { sec += M(val); }
    else if (unit == 's') { sec += S(val); }
    else { return false; }
  }
  return true;
}

bool temp(char *&str, double &kel)
{
  while (*str == ' ') ++str;
  if (*str == 0) return false;
  kel=0;
  double val; char unit;
  while (num(str,val,unit)) {
    if (unit == 'k') { kel += K(val); }
    else if (unit == 'c') { kel += C(val); }
    else if (unit == 'f') { kel += F(val); }
    else { return false; }
  }
  return true;
}

void cmd(char *&str) {
  while (*str == ' ') ++str;
  if (strncmp(str,"reset",5)==0) { str += 5; config.reset(); pidSetup(); return; }
  else if (strncmp(str,"save",4)==0) { str += 4; config.save(); return; }
  else if (strncmp(str,"load",4)==0) { str += 4; config.load(); pidSetup(); return; }
  else if (strncmp(str,"tuning",6)==0) {
    str += 6;
    if (strncmp(str,"=true",5)==0) { str += 5; tuning=true; return; }
    if (strncmp(str,"=false",6)==0)  { str += 6; tuning=false; return; }
    if (strncmp(str,"?",1)==0) { 
      str += 1; 
      Serial.print("tuning"); Serial.print('='); Serial.println(tuning?"true":"false"); 
      return; 
    }
  }
  else if (strncmp(str,"kp",2)==0 || strncmp(str,"ki",2)==0 || strncmp(str,"kd",2) == 0) {
    double *p; char c=str[1];
    str += 2;
    if (c == 'p') p=&config.Kp;
    if (c == 'i') p=&config.Ki;
    if (c == 'd') p=&config.Kd;
    if (strncmp(str,"=",1)==0) {
      str += 1;
      char u;
      num(str,*p,u);
      pidSetup();
      return;
    }
    if (strncmp(str,"?",1)==0) {
      str += 1;
      Serial.print('k'); Serial.print(c); Serial.print('='); Serial.print(*p,6);
      return;
    }
  }
  else if (strncmp(str,"t",1)==0) {
    str += 1;
    if (strncmp(str,"=",1)==0) { 
      str += 1; 
      double t1; 
      if (time(str,t1)) { t0=millis()/1000.0-t1; pidTimeout=serialTimeout=t1; pidSetup(); }
      return; 
    } 
    if (strncmp(str,"?",1)==0) { str += 1; Serial.print("t="); Serial.println(t,6); return; }
  }
  else if (strncmp(str,"profile",7)==0) {
    str += 7;
    if (strncmp(str,"=",1)==0) {
      str += 1;
      double sec,kel;
      config.profile.reset();
      while (time(str,sec) && temp(str,kel)) config.profile.add(sec,kel);
      return;
    }
    if (strncmp(str,"?",1)==0) {
      str += 1;
      Serial.print("profile"); Serial.print('=');
      for (int i=0; i<config.profile.nTimeVsTemps; ++i) {
        double sec=config.profile.timeVsTemps[i].time-(i>0?config.profile.timeVsTemps[i-1].time:0.0);
        int min=floor(sec/60); sec=sec-60*min;
        int hrs=floor(min/60); min=min-60*hrs;

        double kel=config.profile.timeVsTemps[i].temp;
        double cel=kel-273.16;
        double fah=(9.0/5.0)*cel+32.0;

        if (i > 0) Serial.print(' ');
        if (hrs>0) { Serial.print(hrs); Serial.print('h'); }
        if (min>0) { Serial.print(min); Serial.print('m'); }
        if (sec>0 || (hrs == 0 && min == 0)) { Serial.print(sec,0); Serial.print('s'); }
        Serial.print(' ');
        Serial.print(cel,1); Serial.print("c/");
        Serial.print(fah,1); Serial.print("f");
      }
      return;
    }
  }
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
      char *str=cmdStr;
      Serial.print("Command: '"); Serial.print(str); Serial.println("'");
      while (*str != 0) cmd(str);
      cmdLen=0; 
    } else if (cmdLen+1 < sizeof(cmdStr)) {
      cmdStr[cmdLen]=b;
      ++cmdLen;
      cmdStr[cmdLen]=0;
    }
  }
  if (t >= serialTimeout) {
    serialTimeout += 5;
    Serial.print(" t=");
    Serial.print(t,1);
    Serial.print(" goal=");
    Serial.print(temperatureGoal,1);
    Serial.print(" measured=");
    Serial.print(temperatureMeasured,1);
    Serial.print(" rel_err=");
    Serial.print((temperatureMeasured-temperatureGoal)/temperatureGoal,6);
    Serial.print(" duty="); Serial.print(powerOutput/255.0,3);
    Serial.println();
  }
}

void pidLoop()
{
  if (t >= pidTimeout) {
    pidTimeout += 1;

    temperatureGoal = config.profile(t);
    temperatureMeasured = thermocouple.readKelvin();
    pid.Compute();
    if (isnan(temperatureGoal) || temperatureGoal <= 0) {
      powerOutput = 0;
    }
  }
}

void heaterLoop() {
  heater.setDuty(powerOutput/255.0);
}

void tuneLoop()
{
  static bool last = false;
  
  if (last == false && tuning == true) {
    pidATune.SetNoiseBand(0.5);
    pidATune.SetOutputStep(20);
    pidATune.SetLookbackSec(10);
    pidATune.SetControlType(1);
    Serial.println("started tune.");
  }

  if (last == true && tuning == false) {
    pidATune.Cancel();
    pid.SetMode(pidMode);
    Serial.println("stopped tune.");
  }

  if (tuning) {
    if (pidATune.Runtime() != 0) {
      tuning = false;

      config.Kp = pidATune.GetKp();
      config.Ki = pidATune.GetKi();
      config.Kd = pidATune.GetKd();
      Serial.print("Auto Tune");
      Serial.print(" Kp="); Serial.print(config.Kp,4);
      Serial.print(" Ki="); Serial.print(config.Ki,4);
      Serial.print(" Kd="); Serial.print(config.Kd,4);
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
