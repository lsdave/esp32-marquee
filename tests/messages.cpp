#include "../src/messages.h"
#include <cassert>
int main(){
 Message m={"Doors open",9,0,0,3,0,{}};
 Playback p;Motion motion;
 m.start(p.base,motion);
 assert(p.base.duration==9000 && motion.travel==0);
 char s[6];
 m.pageAt(s,2999);assert(!strcmp(s,"Door"));
 p.interrupt(makeCard("Break",BELL,1),2500);
 m.pageAt(s,p.age(3500));assert(!strcmp(s,"Door"));
 m.pageAt(s,p.age(4000));assert(!strcmp(s,"s op"));
 m.pageAt(s,6000);assert(!strcmp(s,"en"));
 m.icon=NONE;m.start(p.base,motion);
 assert(p.base.duration==6000);
 m.scroll=1;m.speed=96;m.start(p.base,motion);
 assert(motion.travel==92 && p.base.duration==92*96);
}
