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
  assert(pin[39]==(valveCloseRequested()?HIGH:LOW)&&pin[6]==LOW&&pin[8]==LOW);
}
void click(byte pinNumber){
  pin[pinNumber]=LOW;step();step(30);pin[pinNumber]=HIGH;step();step(30);
}
int main(){
  setup();released();
  cutoff=80;coolant4=180;waterTarget=60;
  manualF=35;manualP=5;enabled[2]=false;polarity=-1;
  step(40);click(30);
  assert(running()&&pumpOutput.percent==10&&pin[7]==26);
  assert(pin[24]==HIGH&&pin[25]==HIGH);
  step(3000);assert(fanOutput.percent>0&&pin[22]==HIGH&&pin[23]==HIGH);
  manualP=100;
  for(int i=0;i<54;i++)step(80);
  assert(pumpOutput.percent==95&&pin[7]==242);
  step(61000);assert(running()&&pumpOutput.percent==95);
  manualP=0;step();
  assert(!pumpOutput.percent&&pin[7]==LOW&&pin[24]==LOW&&pin[25]==LOW);

  pin[31]=LOW;
  applyPowerOutputs(clockMs); // STOP arriving after the UI read.
  assert(!running());released();
  pin[31]=HIGH;step();step(30);

  manualP=35;click(30);assert(pumpOutput.percent>0);
  coolant4=320;step();assert(alarm==2&&!running());released();
  coolant4=180;step();
  pin[31]=LOW;step();step(2000);pin[31]=HIGH;step();step(30);
  assert(!alarm&&!running());released();

  manualP=35;click(30);assert(running()&&pumpOutput.percent>0);
  kRead=false;
  applyPowerOutputs(clockMs);assert(alarm==1&&!running());released();
  setup();assert(alarm==1&&!running());released();
  coolant4=180;step();
  pin[31]=LOW;step();step(2000);pin[31]=HIGH;step();step(30);
  assert(!alarm&&!running());

  cutoff=80;mode=DEMO;click(30);assert(running()&&stage>0&&pump>0);released();
  click(31);released();
  enabled[2]=true;polarity=0;irLevel=1;
  mode=AUTO_VIEW;step();click(30);
  assert(waiting());released();
  irLevel=0;step();step(500);
  assert(running()&&!waiting()&&pumpOutput.percent>0);
  // A real AUTO command is already active, so this detects missing shutdown.
  irLevel=1;step();assert(alarm==3&&!running());released();

  setup();assert(alarm==3&&!running());released();
  puts("Motor PWM limits, STOP, alarms, model and automatic wait OK");
}
