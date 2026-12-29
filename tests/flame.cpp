#define TEST_ACTIVE_OUTPUTS
#include "Board.h"

void cycle(uint32_t elapsed=1,bool sampleADC=true){
  clockMs+=elapsed;
  air10=180;coolant4=180;lastK=lastAir=clockMs;kRead=true;
  if(sampleADC)sampleFlame(clockMs);
  protection(clockMs);controls(clockMs);advance(clockMs);applyPowerOutputs(clockMs);
  serviceRetainedAlarm(clockMs);
}
void tick(int n){while(n--)cycle();}
void click(int p){pin[p]=LOW;tick(35);pin[p]=HIGH;tick(35);}
void onTime(uint32_t time){while(clockMs!=time)cycle();}

void analogControl(bool below){
  EEPROM=MockEEPROM{};setup();clockMs=UINT32_MAX-100;
  irControl=true;analogFlameInput=true;irBelow=below;
  irThreshold=500;irHysteresis=20;polarity=-1;mode=AUTO_VIEW;
  const int background=below?530:470, bright=below?499:501;
  adcValue=bright;tick(700);
  assert(analogSignal&&!proved); // Optical indication and start interlock differ.
  click(30);assert(waiting()&&!fanOutput.percent&&!pumpOutput.percent);
  adcValue=background;tick(10);assert(!analogSignal&&dark);
  adcValue=bright;tick(10);assert(!analogSignal&&!proved);
  adcValue=background;tick(10);assert(!analogSignal&&!proved);
  adcValue=bright;tick(30);assert(analogSignal&&light&&!proved);
  onTime(litAt+499);assert(!proved&&waiting()&&!pumpOutput.percent);
  cycle();assert(proved&&!waiting()&&running()&&pumpOutput.percent);
  adcValue=500;
  onTime(irSampleAt+irSamplePeriod);
  assert(!proved&&alarm==3&&!running()&&!pumpOutput.percent&&pin[39]==HIGH);
  assert(diag::isAnalogFault(diag::fault.detail));
  assert(diag::fault.air==500&&diag::fault.water==500);
  assert(bool(diag::fault.detail&diag::analogFaultBelow)==below);
  while(serviceRetainedAlarm(clockMs)){}
  for(int i=0;i<150;i++)diag::service(clockMs);
  diag::Entry entry;
  bool found=false;
  for(int age=0;diag::entryAt(age,entry);age++){
    if(entry.code!=diag::Fault)continue;
    assert(diag::isAnalogFault(entry.detail)&&entry.air==500&&entry.stage==0&&entry.water==500);
    found=true;
  }
  assert(found);
  // A new candidate inside the hysteresis band cannot re-arm the interlock.
  adcValue=bright;tick(600);assert(analogSignal&&!proved);
  adcValue=background;tick(10);adcValue=bright;tick(540);assert(proved);
}
int main(){
  analogControl(false);
  analogControl(true);
  EEPROM=MockEEPROM{};setup();clockMs=0;
  irControl=true;analogFlameInput=true;mode=AUTO_VIEW;
  adcValue=400;tick(50);adcValue=600;tick(550);
  assert(proved);
  startRun(clockMs);cycle();assert(running()&&pumpOutput.percent);
  cycle(irMaxAge,false);assert(alarm==3&&!running()&&(diag::fault.detail&diag::analogFaultStale));

  EEPROM=MockEEPROM{};setup();clockMs=0;
  irControl=false;analogFlameInput=true;mode=MAN;
  adcValue=400;tick(50);adcValue=600;tick(550);
  assert(analogSignal&&freshIR(clockMs));
  click(43);assert(modeDialog&&mode==MAN);click(38);assert(!modeDialog&&mode==MAN);
  click(43);assert(!autoWithoutIrConfirmed);click(42);
  assert(mode==AUTO_VIEW&&autoWithoutIrConfirmed&&!running());
  click(30);assert(running()&&!waiting()&&pumpOutput.percent);
  adcValue=380;tick(40);assert(irRaw==380&&!analogSignal&&running()&&!alarm);
  click(43);click(42);assert(mode==MAN&&running()&&!autoWithoutIrConfirmed);
  click(43);click(42);assert(mode==AUTO_VIEW&&running()&&autoWithoutIrConfirmed);
  click(31);assert(!running());
  coolant4=400;lastK=clockMs;
  startRun(clockMs);assert(alarm==2&&!running());
  puts("RU8.5 IR acquisition, both polarities, proof/loss, hysteresis and confirmation OK");
}
