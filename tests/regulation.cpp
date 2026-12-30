#include "Board.h"

void cycle(){
  lastAir=lastK=clockMs;
  kRead=true;
  protection(clockMs);
  controls(clockMs);
  if(checkRunProtection(clockMs))advance(clockMs);

  config::service(clockMs);
  for(byte p:outs)assert(!pin[p]);
}
void tick(int n){
  while(n--){++clockMs;cycle();}
}
void click(int p){
  pin[p]=0;tick(40);pin[p]=1;tick(40);
}
void turn(int a,int b){pin[a]=0;tick(1);pin[b]=0;tick(1);pin[a]=1;tick(1);pin[b]=1;tick(1);}
void settingsMenu(){
  click(38);turn(26,27);click(43);assert(page==REG);
  click(43);turn(28,32);click(29);assert(priorityWater==1);
  turn(26,27);click(43);turn(28,32);click(29);assert(airBand==2);
  turn(26,27);click(43);turn(28,32);click(29);assert(waterBand==3);
  turn(26,27);click(43);turn(32,28);click(29);assert(intervalSec==4);
  click(38);for(int i=0;i<3;i++)turn(27,26);
  click(43);assert(page==SERVICE);
  click(43);assert(mode==DEMO&&page==HOME);
}
void temperatureCurve(){
  priorityWater=0; airBand=2; waterBand=3; intervalSec=4;
  uint32_t t=UINT32_MAX-3000;
  calculate(t,180,200,true);assert(stage==6);
  calculate(t,220,200,false);assert(stage==1);
  calculate(t+4000,201,200,false);assert(stage==1);
  calculate(t+7999,200,200,false);assert(stage==1);
  calculate(t+8000,200,200,false);assert(stage==2);
  calculate(t+8001,160,240,false);assert(stage==1&&limited);
  calculate(t+12001,160,229,false);assert(stage==1);
  calculate(t+12001,160,228,false);assert(stage==2&&!limited);
  priorityWater=1;
  calculate(t,180,200,true);assert(stage==6);
  calculate(t+1,220,200,false);assert(stage==5&&limited);
  calculate(t+4000,225,200,false);assert(stage==5);
  calculate(t+4001,225,200,false);assert(stage==4);
  calculate(t+8001,201,200,false);assert(stage==4);
  calculate(t+8001,200,200,false);assert(stage==4&&!limited);
  calculate(t+8002,180,240,false);assert(stage==1);
  calculate(t+12002,180,229,false);assert(stage==1);
  calculate(t+16002,180,228,false);assert(stage==2);
}
void transfers(){
  mode=MAN;priorityWater=0;cutoff=80;polarity=0;
  air10=180;coolant4=180;irLevel=1;
  manualF=25;manualP=20;
  tick(80);irLevel=0;tick(510);
  click(30);tick(3000);
  assert(fan==25&&pump==20&&running());
  uint32_t started=began,turnAt=clockMs;
  click(43);assert(mode==MAN);
  click(42);assert(mode==AUTO_VIEW&&running()&&fan==25&&pump==20&&began==started);
  tick(100);assert(fan==25&&pump==20&&watching);
  tick(4200);assert(clockMs>turnAt&&stage>=1&&!autoHandoff);
  int f=fan,p=pump;
  click(43);click(42);assert(mode==MAN&&running()&&fan==f&&pump==p&&began==started);
  tick(200);assert(fan==f&&pump==p&&!watching);
  irLevel=1;tick(1);assert(!alarm&&running()&&fan==f&&pump==p);
  click(43);click(42);assert(mode==MAN&&running()); // Live return to auto needs IR.
  air10=-1;tick(1);assert(alarm==4&&!running()&&!fan&&!pump);
  air10=180;tick(20);pin[31]=0;tick(2001);pin[31]=1;tick(50);assert(!alarm);
  mode=AUTO_VIEW;priorityWater=1;air10=180;irLevel=0;tick(510);
  click(30);assert(running());
  // Even with water priority, the existing air-data interlock stays active.
  air10=-1;tick(1);assert(alarm==4&&!fan&&!pump);
  tick(50);pin[31]=0;tick(2050);pin[31]=1;tick(50);
  air10=180;irLevel=1;tick(10);irLevel=0;tick(510);
  click(30);coolant4=320;tick(1);assert(alarm==2&&!fan&&!pump);
  priorityWater=0;irLevel=1;
  coolant4=180;tick(50);pin[31]=0;tick(2001);pin[31]=1;tick(50);
  assert(!alarm);irLevel=0;tick(510);click(30);assert(running());
  kRead=false;checkRunProtection(clockMs);assert(alarm==1&&!fan&&!pump);
}
int main(){
  setup();tick(80);
  settingsMenu();
  temperatureCurve();
  transfers();
  puts("RU7.1 regulation and transfer OK");
}
