#include "Board.h"

void tick(uint32_t elapsed){
  clockMs+=elapsed;
  lastK=lastAir=clockMs;kRead=true;
  protection(clockMs);controls(clockMs);if(checkRunProtection(clockMs))advance(clockMs);
}
void checkOutputs(){
  for(byte p:outs)assert(pin[p]==LOW&&direction[p]==OUTPUT&&lowBeforeOutput[p]);
}
int main(){
  setup();checkOutputs();
  assert(watchdogPeriod==WDTO_1S);
  unsigned kicks=watchdogKicks;
  loop();
  assert(watchdogKicks==kicks+1);
  checkOutputs();
  assert(state==State::SelfTest);
  mode=MAN;manualF=35;cutoff=80;coolant4=320;air10=200;
  pin[30]=LOW;tick(40);tick(40);
  assert(state==State::SelfTest&&!running());checkOutputs();
  coolant4=180;tick(40);assert(state==State::Standby&&!running());
  pin[30]=HIGH;tick(1);tick(30);
  config::service(0);config::service(30000);
  while(config::step)config::service(30000);
  tick(50);pin[30]=LOW;tick(1);tick(30);
  assert(running());tick(80);assert(fan>0);checkOutputs();

  // Keep EEPROM and the held PUSK, as after an independent power cut.
  for(byte p:outs){direction[p]=INPUT;pin[p]=LOW;lowBeforeOutput[p]=false;}
  watchdogPeriod=-1;
  setup();assert(watchdogPeriod==WDTO_1S);
  pin[30]=LOW;tick(1);tick(100);
  assert(manualF==35&&cutoff==80&&!running()&&!fan&&!pump&&!stage);
  checkOutputs();
  pin[30]=HIGH;tick(1);tick(30);
  pin[30]=LOW;tick(1);tick(30);
  assert(running());checkOutputs();
  pin[30]=HIGH;pin[31]=LOW;tick(1);
  assert(!running());checkOutputs();

  // A transient Arduino fault is cleared at power-up, but an actual
  // overtemperature still holds self-test and a held PUSK is ignored.
  pin[31]=HIGH;coolant4=320;trip(2);
  unsigned writes=EEPROM.writes;
  setup();assert(!alarm&&state==State::SelfTest);checkOutputs();
  pin[30]=LOW;tick(1);tick(100);assert(state==State::SelfTest);
  coolant4=180;tick(100);assert(state==State::Standby&&!running());
  pin[30]=HIGH;tick(1);tick(30);
  pin[30]=LOW;tick(1);tick(30);assert(running());
  assert(EEPROM.writes==writes);
  puts("Watchdog, output initialization, live self-test and manual restart OK");
}
