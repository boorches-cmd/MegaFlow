#define TEST_ACTIVE_OUTPUTS
#include "Board.h"

void tick(uint32_t elapsed=1){
  clockMs+=elapsed;
  lastK=clockMs;kRead=true;coolant4=180;
  protection(clockMs);controls(clockMs);advance(clockMs);applyPowerOutputs(clockMs);render(clockMs);
}
void detent(byte a,byte b){
  pin[a]=LOW;tick();pin[b]=LOW;tick();pin[a]=HIGH;tick();pin[b]=HIGH;tick();
}
void settle(){for(int i=0;i<55;i++)tick(80);}
void compareDisplay(){
#if PANEL
  char actual[12],target[20];
  snprintf(actual,sizeof actual,"%d%%",shownPump());
  snprintf(target,sizeof target,"ЗАД. %d%%",manualPumpGoal());
  assert(!strcmp(actual,dash::saved[11]));
  assert(!strcmp(target,dash::saved[13]));
#endif
}
int main(){
  setup();
  cutoff=80;pmaxPct=90;mode=MAN;
  tick(40);pin[30]=LOW;tick();tick(30);pin[30]=HIGH;tick();tick(30);
  assert(running()&&!manualP);
  for(int i=0;i<400;i++)tick(20);
  compareDisplay();
  for(int demand=5;demand<=100;demand+=5){
    detent(28,32);settle();
    assert(manualP==demand&&manualPumpGoal()==demand);
    assert(shownPump()==(demand<10?10:min(90,demand)));
    compareDisplay();
  }
  for(int demand=95;demand>=0;demand-=5){
    detent(32,28);settle();
    assert(manualP==demand&&manualPumpGoal()==demand);
    assert(shownPump()==(demand==0?0:demand<10?10:min(90,demand)));
    compareDisplay();
  }
  // A rejected diagonal transition and contact bounce do not latch the decoder.
  pin[28]=pin[32]=LOW;tick();pin[28]=pin[32]=HIGH;tick();
  pin[28]=LOW;tick();pin[28]=HIGH;tick();
  assert(!manualP);
  detent(28,32);settle();assert(running()&&manualP==5&&shownPump()==10);
  detent(26,27);settle();assert(manualF==5&&manualP==5&&shownFan()>0);
  puts("MAN Pump encoder 0–100–0% at PWM max 90%; invalid transitions recover");
}
