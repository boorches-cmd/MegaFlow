#include "Board.h"

void tick(uint32_t elapsed){
  clockMs+=elapsed;
  lastK=lastAir=clockMs;
  protection(clockMs);controls(clockMs);if(checkRunProtection(clockMs))advance(clockMs);render(clockMs);
}
void click(int p){
  pin[p]=0;tick(1);tick(30);pin[p]=1;tick(1);tick(30);
}
void turn(byte a,byte b){
  pin[a]=0;tick(1);pin[b]=0;tick(1);pin[a]=1;tick(1);pin[b]=1;tick(1);
}
void moveMenu(){turn(26,27);}
void changeValue(){turn(28,32);}
void holdMenu(){
  pin[38]=0;tick(1);tick(30);tick(999);assert(page!=HOME);
  tick(1);assert(page==HOME);pin[38]=1;tick(1);tick(30);assert(page==HOME);
}
int main(){
  clockMs=UINT32_MAX-100;
  setup();coolant4=180;kRead=true;tick(35);
  assert(direction[40]==0&&direction[41]==0);
  click(38);assert(page==MENU&&cursor==0);
  click(40);click(41);changeValue();assert(cursor==0);
  click(43);assert(page==TEMPS);
  click(43);moveMenu();assert(edit==22&&cursor==0);
  changeValue();assert(edit==23&&airTarget==22);
  click(38);assert(!editing&&airTarget==22);
  click(43);changeValue();click(29);assert(airTarget==23);
  moveMenu();click(43);changeValue();holdMenu();assert(!editing&&waterTarget==60);
  click(29);assert(page==GRAPHS);click(31);assert(page==HOME);
  mode=AUTO_VIEW;moveMenu();changeValue();assert(airTarget==24&&waterTarget==61);
  click(43);assert(modeDialog&&mode==AUTO_VIEW);
  click(43);assert(modeDialog&&mode==AUTO_VIEW);
  click(42);assert(!modeDialog&&mode==MAN);
  click(43);click(38);assert(!modeDialog&&mode==MAN&&page==HOME);
  click(43);tick(9999-(clockMs-modeAskedAt));assert(modeDialog&&mode==MAN);
  tick(1);assert(!modeDialog&&mode==MAN);
  click(43);click(31);assert(!modeDialog&&mode==MAN);
  click(38);
  for(int i=0;i<9;i++)moveMenu();
  click(43);assert(page==SYSTEM);
  moveMenu();click(43);assert(editing&&airTarget==24);
  click(38);assert(!editing&&airTarget==24);
  click(43);click(29);assert(page==HOME&&airTarget==22&&mode==MAN&&cutoff==100);
  for(int i=0;i<40;i++)config::service(clockMs);
  assert(!config::blocked());
  cutoff=80;waterTrim=-10;manualF=50;
  coolant4=321;kRead=true;lastK=clockMs;
  startRun(clockMs);
  assert(alarm==2&&!running()&&pin[39]==HIGH);
  assert(diag::fault.limit==80&&diag::fault.water==321);
  click(30);assert(!running());
  pin[31]=0;tick(1);tick(1999);assert(alarm==2);
  tick(1);assert(!alarm);
  for(int i=0;i<40;i++)tick(1);
  assert(!alarm&&state==State::Standby&&pin[39]==LOW);
  pin[31]=1;tick(1);tick(30);
  click(38);
  while(cursor!=2)moveMenu();
  click(43);assert(page==PROTECT);
  click(43);changeValue();click(29);assert(cutoff==81);
  moveMenu();moveMenu();click(43);turn(32,28);click(29);assert(!irControl);
  holdMenu();
  click(30);assert(running()&&diag::fault.limit==80);
  click(43);assert(modeDialog);
  coolant4=324;tick(1);assert(!modeDialog&&alarm==2&&!running()&&pin[39]==HIGH);
  telemetry::trackLoop(UINT32_MAX-100);
  telemetry::trackLoop(200);
  assert(telemetry::maxLoopGap==301);
  puts("RU8.4 controls, timeout, safety priority and cutoff reset OK");
}
