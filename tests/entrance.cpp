#include <initializer_list>
#include "../src/entrance.h"
#include <cassert>
int main(){
 assert(tokenIcon("BTC")==BITCOIN&&tokenIcon("ETH")==ETHER&&tokenIcon("SOL")==COIN);
 for(int mode=0;mode<=6;mode++)for(unsigned age=0;age<2000;age+=16){
  for(Icon icon: {BITCOIN,ETHER}){
   Entrance t(icon,age,mode);assert(!t.dx&&!t.dy&&!t.phase);
  }
  if(mode<2||mode>5)continue;
  Entrance e(FACE,age,mode);
  int n=0;
  for(int i=0;i<64;i++){
   int x=i%8,y=i/8;
   if(e.place(x,y)){assert(x>=0&&x<8&&y>=0&&y<8);n++;}
  }
  assert(n==(age>=336?64:8*(1+age/48))&&!e.phase);
 }
}
