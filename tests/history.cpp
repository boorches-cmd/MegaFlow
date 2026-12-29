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
  stats::record(diag::Stop);stats::service();
  while(stats::store.step)stats::service();
  stats::begin(100);
  assert(stats::counts.total==361&&stats::counts.starts==1&&stats::counts.stops==1);
  MockEEPROM saved=EEPROM;
  for(byte i=0;i<=sizeof(stats::Record)+2;i++){
    EEPROM=saved;stats::begin(0);
    stats::reset();
    for(byte step=0;step<i;step++)stats::service();
    stats::begin(0);
    assert(stats::counts.starts==(i<sizeof(stats::Record)+1?1UL:0UL));
  }
  EEPROM=saved;stats::begin(100);
  stats::activity=2;stats::tally(25UL*3600000+100);
  assert(stats::lastDay().total==86400&&stats::lastDay().modelRun==86400);
  stats::reset();stats::service();while(stats::store.step)stats::service();
  stats::begin(0);
  assert(!stats::counts.modelRun&&!stats::counts.starts&&stats::counts.resetAt==stats::counts.total);
  puts("RU7.3 history and statistics OK");
}
