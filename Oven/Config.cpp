#include <Arduino.h>
#include <EEPROM.h>

#include "Config.h"

Config config;

Config::Config() {
  reset();
}

bool Config::match() {
{
  int i;
  for (i=0; i<sizeof(version); ++i) {
    if (EEPROM.read(BASE+i) != version[i]) return false;
  }
  return (EEPROM.read(BASE+i) == version[i]);
 }
}

bool Config::load() {
  if (!match()) return false;
  for (int i=sizeof(version); i<sizeof(Config); ++i) {
    ((char*)this)[i]=EEPROM.read(BASE+i);
  }
  return true;
}

void Config::save() {
  for (int i=0; i<sizeof(Config); ++i) {  
    EEPROM.write(BASE + i, ((char*)this)[i]);
  }
}

void Config::reset() {
  memset(version,0,sizeof(version));
  strncpy(version,"1.0",sizeof(version));
  Kp=1.0;
  Ki=2.5;
  Kd=0.5;
  profile.reset();
  profile
    .add(HMS( 0, 0, 0), F( 100))
    .add(HMS( 0,15, 0), F( 500))
    .add(HMS( 0,45, 0), F(1000))
    .add(HMS( 0,15, 0), F(1400))
    .add(HMS( 0,15, 0), F(1400))
    .add(HMS( 0,20, 0), F( 920))
    .add(HMS( 2,00, 0), F( 400));
}
