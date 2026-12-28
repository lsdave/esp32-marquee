#include "../src/power.h"
#include <cassert>
#include <cstring>
int main(){
 uint8_t p[768]={};
 assert(applyLimit(p,256,255,60,1000).ma==256);
 memset(p,255,sizeof p);
 assert(applyLimit(p,256,255,60,20000).ma==15616);
 Power w=applyLimit(p,256,255,60,1000);
 assert(w.ma==979 && w.scale==12 && w.limited);
 memset(p,0,sizeof p);
 p[0]=255;
 assert(applyLimit(p,256,255,60,1000).ma==276);
 memset(p,0,sizeof p); p[3]=255; applyLimit(p,256,25,60,300); assert(p[0]==0 && p[3]==25);
 for(unsigned b=1;b<=255;b+=3)for(unsigned budget=300;budget<=16000;budget+=101){
  for(unsigned i=0;i<768;i++)p[i]=(i*19+b)%256;
  auto a=applyLimit(p,256,b,80,budget);
  assert(a.ma<=budget&&a.scale<=b);
 }
}
