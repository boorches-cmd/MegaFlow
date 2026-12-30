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
  snprintf(actual,sizeof actual,"%d%%",shownFan());
  snprintf(target,sizeof target,"%d%%",manualFanGoal());
  assert(!strcmp(actual,dash::saved[10]));
  assert(!strcmp(target,dash::saved[12]));
  snprintf(actual,sizeof actual,"%d%%",shownPump());
  snprintf(target,sizeof target,"ЗАД. %d%%",manualPumpGoal());
  assert(!strcmp(actual,dash::saved[11]));
  assert(!strcmp(target,dash::saved[13]));
#endif
}
void verify(int fanGoal,int pumpGoal){
  assert(running()&&!alarm&&manualFanGoal()==fanGoal&&manualPumpGoal()==pumpGoal);
  int expectedFan=fanGoal?constrain(fanGoal,15,85):0;
  int expectedPump=pumpGoal?constrain(pumpGoal,10,90):0;
  assert(shownFan()==expectedFan&&shownPump()==expectedPump);
  assert(pin[5]==(expectedFan*255+50)/100&&pin[7]==(expectedPump*255+50)/100);
  assert(pin[6]==LOW&&pin[8]==LOW);
  assert(pin[22]==bool(expectedFan)&&pin[23]==bool(expectedFan));
  assert(pin[24]==bool(expectedPump)&&pin[25]==bool(expectedPump));
  compareDisplay();
}
int main(){
  setup();
  cutoff=80;fminPct=15;fmaxPct=85;pmaxPct=90;mode=MAN;
  tick(40);pin[30]=LOW;tick();tick(30);pin[30]=HIGH;tick();tick(30);
  for(int i=0;i<400;i++)tick(20);
  verify(0,0);
  for(int demand=5;demand<=100;demand+=5){
    detent(26,27);detent(28,32);settle();
    verify(demand,demand);
  }
  for(int demand=95;demand>=0;demand-=5){
    detent(32,28);settle();
    verify(100,demand);
  }
  for(int demand=5;demand<=100;demand+=5){
    detent(27,26);detent(28,32);settle();
    verify(100-demand,demand);
  }
  for(int demand=95;demand>=0;demand-=5){
    detent(32,28);settle();
    verify(0,demand);
  }
  // Rejected diagonal transitions and contact bounce must leave both axes responsive.
  pin[28]=pin[32]=LOW;tick();pin[28]=pin[32]=HIGH;tick();
  pin[28]=LOW;tick();pin[28]=HIGH;tick();
  pin[26]=pin[27]=LOW;tick();pin[26]=pin[27]=HIGH;tick();
  pin[26]=LOW;tick();pin[26]=HIGH;tick();
  verify(0,0);
  detent(28,32);detent(26,27);settle();verify(5,5);
  puts("MAN both encoders and PWM across 0–100–0%, including 35–50%, OK");
}
