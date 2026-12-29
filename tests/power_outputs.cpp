#define TEST_ACTIVE_OUTPUTS
#include "Board.h"

void released(){
  for(byte p:outs)assert(pin[p]==LOW);
  assert(!fanOutput.percent&&!pumpOutput.percent);
}
void step(uint32_t elapsed=1){
  clockMs+=elapsed;
  lastAir=lastK=clockMs;
  air10=190;kRead=true;
  protection(clockMs);
  controls(clockMs);
  advance(clockMs);
  applyPowerOutputs(clockMs);
  serviceRetainedAlarm(clockMs);
  assert(pin[39]==(valveCloseRequested()?HIGH:LOW)&&pin[6]==LOW&&pin[8]==LOW);
}
void turn(byte a,byte b){
  pin[a]=0;step();pin[b]=0;step();pin[a]=1;step();pin[b]=1;step();
}
void drain(){while(serviceRetainedAlarm(clockMs)){}}
void click(byte pinNumber){
  pin[pinNumber]=LOW;step();step(30);pin[pinNumber]=HIGH;step();step(30);
}
int main(){
  setup();released();
  cutoff=80;coolant4=180;waterTarget=60;
  irControl=false;polarity=-1;
  fminPct=20;fmaxPct=45;pminPct=10;pmaxPct=80;
  step(40);click(30);assert(running());released();
  turn(28,32);assert(manualP==5&&!manualF);
  step(80);

  assert(running()&&pumpOutput.percent==10&&pin[7]==26);
  assert(pin[24]==HIGH&&pin[25]==HIGH);
  turn(26,27);step(80);assert(manualF==5&&fanOutput.percent==20&&pin[22]==HIGH&&pin[23]==HIGH);
  turn(32,28);step();assert(running()&&!manualP&&!pumpOutput.percent&&fanOutput.percent==20);
  turn(27,26);step();assert(running()&&!manualF);released();
  turn(28,32);step(80);assert(running()&&pumpOutput.percent==10&&!fanOutput.percent);
  manualF=100;
  step(3000);
  manualP=100;
  for(int i=0;i<54;i++)step(80);
  assert(pumpOutput.percent==80&&pin[7]==204&&fanOutput.percent==45);
  step(61000);assert(running()&&pumpOutput.percent==80);
  manualP=0;step();
  assert(!pumpOutput.percent&&pin[7]==LOW&&pin[24]==LOW&&pin[25]==LOW);

  pin[31]=LOW;
  applyPowerOutputs(clockMs); // STOP arriving after the UI read.
  assert(!running());released();
  pin[31]=HIGH;step();step(30);

  manualP=35;click(30);assert(pumpOutput.percent>0);
  coolant4=320;step();assert(alarm==2&&!running());released();
  coolant4=180;step();
  pin[31]=LOW;step();step(2000);drain();pin[31]=HIGH;step();step(30);
  assert(!alarm&&!running());released();

  manualP=35;click(30);assert(running()&&pumpOutput.percent>0);
  kRead=false;
  applyPowerOutputs(clockMs);assert(alarm==1&&!running());released();
  drain();setup();assert(alarm==1&&!running());released();
  coolant4=180;step();
  pin[31]=LOW;step();step(2000);drain();pin[31]=HIGH;step();step(30);
  assert(!alarm&&!running());

  cutoff=80;mode=DEMO;click(30);assert(running()&&stage>0&&pump>0);released();
  click(31);released();
  irControl=true;polarity=0;irLevel=1;
  mode=AUTO_VIEW;step();click(30);
  assert(waiting());released();
  irLevel=0;step();step(500);
  assert(running()&&!waiting()&&pumpOutput.percent>0);
  // A real AUTO command is already active, so this detects missing shutdown.
  irLevel=1;step();assert(alarm==3&&!running());released();

  drain();setup();assert(alarm==3&&!running());released();
  step();pin[31]=LOW;step();step(2000);drain();pin[31]=HIGH;step();step(30);
  mode=AUTO_VIEW;cutoff=80;irControl=false;polarity=-1;
  fminPct=20;fmaxPct=45;pminPct=15;pmaxPct=60;
  click(30);assert(modeDialog&&!running());click(42);assert(!running());
  click(30);assert(running()&&!waiting()&&fanOutput.percent==45&&pumpOutput.percent==60);
  unsigned writes=EEPROM.writes;
  for(int i=0;i<60;i++){diag::enqueue(diag::Mode);stats::tally(clockMs);diag::service(clockMs);step(1000);}
  stats::reset();diag::clearJournal();
  assert(EEPROM.writes==writes&&running()&&!alarm);
  coolant4=320;step();assert(alarm==2&&!running());released();
  puts("Motor PWM limits, STOP, alarms, model and automatic wait OK");
}
