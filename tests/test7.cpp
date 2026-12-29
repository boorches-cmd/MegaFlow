#include "Board.h"
void tick(int n){
 while(n--){uint32_t t=clockMs++;lastK=lastAir=t;kRead=true;protection(t);controls(t);advance(t);config::service(t);render(t);
 for(byte p:outs)assert(!pin[p]);
 assert((state==State::Fault)==bool(alarm));
 if(!running() || waiting())assert(!pump&&!fan&&!stage);
 }
}
void click(int p){pin[p]=0;tick(80);pin[p]=1;tick(120);}
void turn(int a,int b){pin[a]=0;tick(1);pin[b]=0;tick(1);pin[a]=1;tick(1);pin[b]=1;tick(1);}
int main(){
 setup();assert(state==State::Standby && hasNote);
 pin[30]=0;manualF=20;cutoff=80;coolant4=180;tick(200);
 assert(!running());pin[30]=1;tick(100);
 config::load();
 clockMs=0xffffff00UL;air10=180;coolant4=180;irLevel=1;tick(300);
 click(38);assert(page==MENU);click(42);assert(page==TEMPS);
 click(42);turn(26,27);click(42);assert(airTarget==23);
 click(41);turn(28,32);click(42);assert(waterTarget==61);
 click(38);click(41);click(41);click(42);assert(page==PROTECT);
 click(42);for(int i=0;i<80;i++)turn(28,32);click(42);assert(cutoff==80);
 click(41);click(42);turn(28,32);click(42);assert(polarity==0);
 click(38);click(40);click(42);for(int i=0;i<4;i++)click(41);click(42);assert(page==LIMITS);
 for(int i=0;i<50;i++)turn(28,32);click(42);assert(fminPct==65);click(38);
 click(38);click(41);click(42);click(41);click(41);click(42);assert(page==SENS);click(41);click(42);click(41);click(42);
 assert(!enabled[1]&&mode==MAN);click(38);click(38);click(38);turn(26,27);turn(28,32);click(30);tick(300);assert(fan==5&&!pump);click(31);
 enabled[1]=true;tick(100);turn(28,32);click(30);assert(preview&&running());
 irLevel=0;tick(600);assert(preview&&watching);
 irLevel=1;tick(1);assert(alarm==3&&!running());tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 turn(28,32);click(30);coolant4=320;tick(1);assert(alarm==2&&!running());coolant4=180;tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 turn(28,32);irLevel=0;tick(600);click(30);assert(running()&&!preview);tick(2100);assert(pump==5);
 irLevel=1;tick(1);assert(alarm==3&&!running());tick(200);pin[31]=0;tick(2050);pin[31]=1;tick(200);assert(!alarm);
 irLevel=0;tick(600);turn(28,32);click(30);assert(running()&&!preview);coolant4=320;tick(1);assert(alarm==2);
 irLevel=1;coolant4=180;tick(20);pin[31]=0;tick(2050);pin[31]=1;tick(200);assert(!alarm);
 click(42);click(42);assert(mode==AUTO_VIEW);click(30);assert(waiting()&&stage==0&&!pump);tick(120000);assert(waiting()&&running());
 irLevel=0;tick(500);assert(waiting());tick(1);assert(stage==6&&!waiting());tick(120000);assert(running());
 irLevel=1;tick(1);assert(alarm==3&&!running());tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 click(30);assert(waiting());coolant4=320;tick(1);assert(alarm==2);coolant4=180;tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 irLevel=0;tick(600);click(30);assert(stage==6);coolant4=244;tick(1);assert(stage==5);
 for(int i=4;i>=1;i--){coolant4++;tick(5000);assert(stage==i);}
 coolant4=232;tick(5000);assert(stage==2);tick(15000);assert(stage==5);air10=230;tick(1);assert(stage==1);air10=200;tick(5000);assert(stage==2);
 air10=-1;tick(1);assert(alarm==4&&!running());
 pin[31]=0;tick(2100);assert(alarm==4);pin[31]=1;
 air10=180;irLevel=1;tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 mode=DEMO;click(30);assert(stage==6);testA=23;tick(1);assert(stage==1);tick(120000);assert(running());click(31);assert(!running());
 mode=MAN;manualF=25;manualP=0;irLevel=1;tick(100);click(30);tick(120000);assert(running()&&fan==25);click(31);
 manualP=20;click(30);tick(120000);assert(running()&&preview&&pump==20);click(31);
 irLevel=0;tick(600);click(30);assert(running()&&!preview);tick(61000);assert(running()&&pump==20);click(31);
 for(int l=0;l<=75;l+=5)for(int h=l+25;h<=100;h+=5){
 assert(level(l,h,1)==l&&level(l,h,6)==h);
 for(int n=2;n<=6;n++)assert(level(l,h,n)%5==0&&level(l,h,n)>level(l,h,n-1));}
 // Fan alone, including after the pump target returns to zero.
 manualP=0;click(30);irLevel=1;tick(1);assert(running()&&!alarm);
 irLevel=0;tick(600);irLevel=1;tick(1);assert(running()&&!alarm);click(31);
 irLevel=0;tick(600);manualP=5;click(30);turn(32,28);assert(!manualP&&!pump);
 irLevel=1;tick(1);assert(running()&&!alarm);
 click(38);assert(page==MENU);click(31);assert(!running()&&page==HOME);
 pin[31]=0;pin[30]=0;tick(10);pin[31]=1;tick(100);assert(!running());
 pin[30]=1;tick(100);
 mode=DEMO;testK=cutoff;click(30);assert(alarm==5);
 pin[31]=0;tick(2100);assert(alarm==5);
 turn(32,28);tick(2100);assert(testK<cutoff&&alarm==5);
 pin[31]=1;tick(50);pin[31]=0;tick(2000);assert(alarm==5);
 tick(1);assert(!alarm&&state==State::Standby);
 pin[31]=1;tick(100);
 mode=MAN;click(30);kRead=false;protection(clockMs);assert(alarm==1&&!running());
 puts("RU7 supervisory regression OK");
}
