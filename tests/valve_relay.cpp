#define TEST_ACTIVE_OUTPUTS
#include "Board.h"

void verify(bool closed){
  assert(direction[39]==OUTPUT);
  assert(pin[39]==(closed?HIGH:LOW));
}
void poll(uint32_t elapsed){
  clockMs+=elapsed;
  lastK=lastAir=clockMs;
  kRead=true;
  protection(clockMs);controls(clockMs);advance(clockMs);applyPowerOutputs(clockMs);serviceRetainedAlarm(clockMs);
}
void drain(){while(serviceRetainedAlarm(clockMs)){}}
void reboot(){
  drain();
  direction[39]=INPUT;pin[39]=LOW;levelWritten[39]=false;
  setup();
  assert(levelWritten[39]);
}
int main(){
  setup();verify(false);
  cutoff=80;waterTarget=60;coolant4=180;air10=190;
  poll(40);
  manualF=20;manualP=20;
  startRun(clockMs);
  // The regular output test covers PWM; here armed states must leave D39 open.
  verify(false);
  stopRun();verify(false);
  mode=AUTO_VIEW;polarity=0;irLevel=1;
  poll(1);startRun(clockMs);assert(waiting());verify(false);
  stopRun();
  mode=DEMO;testK=45;startRun(clockMs);assert(running());verify(false);
  testK=80;poll(1);assert(alarm==5);verify(false);
  reboot();assert(alarm==5);verify(false);
  testK=79;poll(1);pin[31]=LOW;poll(1);poll(2000);drain();
  assert(!alarm);verify(false);
  pin[31]=HIGH;poll(30);

  mode=MAN;cutoff=80;coolant4=180;
  trip(2);verify(true);assert(!running());
  buzzer::acknowledge();verify(true);
  reboot();assert(alarm==2);verify(true);
  mode=MAN;poll(50);pin[31]=LOW;poll(1);poll(1999);
  assert(alarm==2);verify(true);
  poll(1);drain();assert(!alarm&&!running());verify(false);
  reboot();assert(!alarm);verify(false);

  mode=MAN;cutoff=80;coolant4=180;
  trip(2);verify(true);
  EEPROM.broken=true;
  poll(50);pin[31]=LOW;poll(1);poll(2000);drain();
  assert(alarm==2&&diag::latchError&&!running());verify(true);
  puts("D39: open in normal states, closed on real/retained faults, open only after reset");
}
