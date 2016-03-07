#pragma once

#define H(h) (double(h)*3600.0)
#define M(m) (double(m)*60.0)
#define S(s) (double(s))
#define HMS(h,m,s) (H(h)+M(m)+S(s))

#define K(k) (double(k))
#define C(c) (double(c)+273.16)
#define F(f) ((5.0/9.0)*double(f-32.0)+273.16)

struct Profile {
  enum { maxTimeVsTemps = 16 };
  struct TimeVsTemp {
    double time;
    double temp;
  };
  TimeVsTemp timeVsTemps[maxTimeVsTemps];  
  int nTimeVsTemps;
  Profile();
  Profile& add(double delta, double temp);
  void reset();
  double operator()(double t) const;
};

