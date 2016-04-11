#pragma once

#include "Profile.h"

struct Config {
  enum { BASE = 0 };
  char version[4];
  char tempUnit;
  double serialInterval;
  double Kp,Ki,Kd;
  Profile profile;
  Config();
  void reset();
  bool load();
  void save();
  bool match();
};

extern Config config;
