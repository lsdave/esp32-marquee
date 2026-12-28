#pragma once
#include <stdint.h>
#include <string.h>
struct Dissolve {
 uint8_t last[768]={};
 unsigned duration=0;
 bool ready=false;
 void begin(unsigned ms){duration=ready?ms:0;}
 unsigned contentAge(unsigned elapsed)const{return elapsed>duration?elapsed-duration:0;}
 // Blend only completed, current-limited frames. Rounding down keeps the
 // channel sum within the larger of the two input budgets.
 unsigned mix(uint8_t* out,unsigned elapsed){
  if(elapsed>=duration){
   memcpy(last,out,sizeof last);ready=true;return 0;
  }
  unsigned sum=0;
  for(unsigned i=0;i<sizeof last;i++){
   out[i]=(last[i]*(duration-elapsed)+out[i]*elapsed)/duration;
   sum+=out[i];
  }
  return sum;
 }
};
