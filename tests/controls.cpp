#include "Board.h"
void tick(uint32_t elapsed){
  clockMs+=elapsed;controls(clockMs);render(clockMs);
}
void click(int p){
  pin[p]=0;tick(1);tick(30);pin[p]=1;tick(1);tick(30);
}
void turn(byte a,byte b){
  pin[a]=0;tick(1);pin[b]=0;tick(1);pin[a]=1;tick(1);pin[b]=1;tick(1);
}
int main(){
  clockMs=UINT32_MAX-100;
  setup();tick(35);
  click(38);assert(page==MENU&&cursor==0);
  pin[41]=0;tick(1);tick(29);assert(cursor==0);
  tick(1);assert(cursor==1);tick(449);assert(cursor==1);tick(1);assert(cursor==2);
  pin[41]=1;tick(1);tick(30);
  tick(60000);assert(page==HOME);
  click(29);assert(page==GRAPHS);click(31);assert(page==HOME);
  mode=AUTO_VIEW;turn(26,27);turn(28,32);assert(airTarget==23&&waterTarget==61);
  click(43);assert(editing);click(43);assert(mode==MAN);
  click(38);
  for(int i=0;i<9;i++)click(41);
  click(42);assert(page==SYSTEM);
  click(41);click(42);assert(editing&&airTarget==23);
  click(38);assert(!editing&&airTarget==23);
  click(42);click(42);assert(page==HOME&&airTarget==22&&mode==MAN);
  cutoff=80;waterTrim=-10;manualF=50;
  coolant4=320;kRead=true;lastK=clockMs;
  startRun(clockMs);
  assert(alarm==2&&!running());
  assert(pin[39]==HIGH);
  click(38);assert(page==PROTECT&&cursor==0&&alarm==2);
  click(42);assert(editing&&edit==80);
  click(40);assert(edit==81);
  click(42);assert(!editing&&cutoff==81&&diag::faultLimit==80&&alarm==2);
  click(30);assert(!running()&&pin[39]==HIGH);
  click(38);assert(page==HOME&&alarm==2&&pin[39]==HIGH);
  telemetry::trackLoop(UINT32_MAX-100);
  telemetry::trackLoop(200);
  assert(telemetry::maxLoopGap==301);
  puts("RU7.4 controls and settings OK");
}
