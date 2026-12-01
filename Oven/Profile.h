#pragma once

#define H2S(h) (double(h)*3600.0)
#define M2S(m) (double(m)*60.0)
#define S2S(s) (double(s))
#define HMS(h,m,s) (H2S(h)+M2S(m)+S2S(s))

#define K2K(k) (double(k))
#define C2K(c) (double(c)+273.15)
#define F2K(f) ((5.0/9.0)*double(f-32.0)+273.15)

struct Profile {
  enum { maxTimeVsTemps = 20 };
  struct TimeVsTemp {
    double time;
    double temp;
  };
  TimeVsTemp timeVsTemps[maxTimeVsTemps];  
  int nTimeVsTemps;
  Profile();
  Profile& add(double delta, double temp);
  void reset();
  void print();
  double operator()(double t) const;
};

