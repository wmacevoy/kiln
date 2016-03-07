#include <Arduino.h>
#include "Profile.h"

Profile::Profile() { nTimeVsTemps=0; }

Profile& Profile::add(double delta, double temp) {
  if (nTimeVsTemps < maxTimeVsTemps) {
    double t0=(nTimeVsTemps == 0) ? 0 : timeVsTemps[nTimeVsTemps-1].time;
    timeVsTemps[nTimeVsTemps].time=t0+delta;
    timeVsTemps[nTimeVsTemps].temp=temp;
    ++nTimeVsTemps;
  }
  return *this;
}

void Profile::reset() {
  nTimeVsTemps=0;
  memset(timeVsTemps,0,sizeof(timeVsTemps));
}

double Profile::operator()(double t) const {
  if (nTimeVsTemps < 2 ||
      t <= timeVsTemps[0].time ||
      t >= timeVsTemps[nTimeVsTemps-1].time) return 0;
    
  int i=1;
  while (i < nTimeVsTemps-1 && t >= timeVsTemps[i].time) {
    ++i;
  }
    
  double t0=timeVsTemps[i-1].time, t1=timeVsTemps[i].time;
  double k0=timeVsTemps[i-1].temp, k1=timeVsTemps[i].temp;
  
  double k=(k1)*(t-t0)/(t1-t0)+(k0)*(t1-t)/(t1-t0);
  return k;
}

void time(double sec);
void temp(double kel);

void Profile::print()
{
  if (nTimeVsTemps < 2) {
    Serial.print("only ");
    Serial.print(nTimeVsTemps);
    Serial.println(F(" of at least 2 set points."));
  } else {
    Serial.println(F("StartTime,StartTemp,Duration,EndTime,EndTemp"));
    for (int i=1; i<nTimeVsTemps; ++i) {
      time(timeVsTemps[i-1].time);
      Serial.print(",");
      temp(timeVsTemps[i-1].temp);
      Serial.print(",");
      time(timeVsTemps[i].time-timeVsTemps[i-1].time);
      Serial.print(",");      
      time(timeVsTemps[i].time);
      Serial.print(",");
      temp(timeVsTemps[i].temp);
      Serial.println();
    }
  }
}
