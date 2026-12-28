#include "../src/timing.h"
#include <cassert>
int main(){
 Playback p;
 Motion m;
 p.base=makeCard("72F Cloudy",CLOUD);
 m.plan(p.base,3000,750,1000,100,5000);
 assert(!strcmp(m.temperature,"72F")&&!strcmp(p.base.text,"Cloudy"));
 assert(m.travel==12 && p.base.duration==5950);
 assert(m.offset(3750)==0 && m.offset(3850)==1 && m.offset(5949)==12);
 p.interrupt(makeCard("TEST",BELL,2),1500);
 assert(p.age(3500)==1500 && !p.active);
 assert(p.age(4999)<m.intro && p.age(5000)==m.intro);
 Card c=makeCard("-10C Fog",CLOUD);
 m.plan(c,1000,500,0,80,2500);
 assert(c.duration==3500 && !m.travel);
 c=makeCard("72F Cloudy",CLOUD);
 m.plan(c,0,500,1000,80,2500);
 assert(!m.intro && !strcmp(c.text,"72F Cloudy"));
}
