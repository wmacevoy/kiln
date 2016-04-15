#pragma once

#include "Profile.h"

struct Config {
  enum { BASE = 0 };    // Base address for EEPROM 
  char version[4];      // Version ID
  char tempUnit;        // 'c' or 'f'
  double serialInterval;// how often to report status
  double Kp,Ki,Kd;
  Profile profile;      // time/temp profile
  Config();
  void reset();         // reset to "factory"
  bool load();          // load (if version matches)
  void save();          // save (and set version)
  bool match();         // check if EEPROM version matches
};

extern Config config;
