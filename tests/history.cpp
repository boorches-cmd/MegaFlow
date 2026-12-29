#include "Board.h"
int main(){
  setup();mode=DEMO;
  clockMs=UINT32_MAX-15000;history::begin(clockMs);
  for(int i=0;i<30;i++){
    testA=i<20?10:40;testK=50;stage=3;
    clockMs+=30000;history::service(clockMs);
  }
  assert(history::shortTerm.size==30&&history::sixHours.size==3&&history::day.size==1);
  assert(history::get(3,0,0)==history::encode(20));
  assert(history::get(2,0,0)==history::encode(40));
  assert(history::get(3,0,2)==3);
  mode=MAN;history::service(clockMs);assert(!history::shortTerm.size);
  for(int i=0;i<2880;i++)history::add({history::missing,50,0});
  assert(history::shortTerm.size==120&&history::sixHours.size==72&&history::day.size==96);
  assert(history::get(3,0,0)==history::missing);
  stats::begin(UINT32_MAX-1000);stats::activity=1;
  stats::record(diag::Start);stats::tally(59999);
  assert(stats::counts.total==61&&stats::counts.virtualRun==61&&stats::counts.modelRun==0);
  stats::activity=2;stats::tally(359999);
  assert(stats::counts.modelRun==300);
  stats::record(diag::Stop);
  assert(stats::counts.total==361&&stats::counts.starts==1&&stats::counts.stops==1);
  unsigned writes=EEPROM.writes;
  stats::begin(100);
  assert(!stats::counts.total&&!stats::counts.starts&&!stats::lastDay().total);
  stats::activity=2;stats::tally(25UL*3600000+100);
  assert(stats::lastDay().total==86400&&stats::lastDay().modelRun==86400);
  stats::reset();
  assert(!stats::counts.modelRun&&!stats::counts.starts&&stats::counts.resetAt==stats::counts.total);
  assert(!stats::lastDay().total&&EEPROM.writes==writes);
  history::Series<3> packed;
  packed.add({0,254,0});packed.add({254,0,6});packed.add({90,91,history::missing});
  assert(packed.get(0,2)==history::missing&&packed.get(1,2)==6&&packed.get(2,2)==0);
  packed.add({254,history::missing,3});
  assert(packed.get(0,0)==254&&packed.get(0,1)==history::missing&&packed.get(0,2)==3&&packed.get(2,2)==6);
  setup();
  assert(!stats::counts.total&&!history::shortTerm.size&&!history::sixHours.size&&!history::day.size);
  puts("RU8.6 graph precision, ring wrap and volatile statistics OK");
}
