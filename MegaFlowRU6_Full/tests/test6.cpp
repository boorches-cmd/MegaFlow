#include <cstdio>
#define LED_BUILTIN 13
#include <stdint.h>
#include <cassert>
#include <algorithm>
using std::min;
using byte=uint8_t;
int pin[80]; uint32_t clockMs;
enum{LOW,HIGH,INPUT,OUTPUT,INPUT_PULLUP,WDTO_1S};
void pinMode(int p,int m){if(m==INPUT_PULLUP)pin[p]=1;}
void digitalWrite(int p,int v){pin[p]=v;}
void analogWrite(int p,int v){pin[p]=v;}
int digitalRead(int p){return pin[p];}
void wdt_enable(int){}
void wdt_reset(){}
uint32_t millis(){return clockMs;}
int constrain(int x,int a,int b){return std::clamp(x,a,b);}
struct Mock{void begin(int){} int availableForWrite(){return 60;} template<class T> void print(T){} void println(const char* x){puts(x);}}Serial;
#include <cstdio>
#include <cstring>
#define PANEL 0
#define A0 54
int analogRead(int){return 512;}
uint32_t micros(){static int t;return t++;}
void delayMicroseconds(int){}
#include "../MegaFlowRU6/MegaFlowRU6.ino"
void tick(int n){
 while(n--){uint32_t t=clockMs++;lastK=lastAir=t;kRead=true;protection(t);controls(t);advance(t);render(t);
 assert(pin[39]==realPump);if(!realPump)assert(!pin[7]&&!pin[24]&&!pin[25]);
 if(mode!=MAN||alarm||!running)assert(!pin[39]&&!pin[5]&&!pin[7]&&!pin[24]&&!pin[22]);
 if(!critical())assert(!pin[7]&&!pin[39]);
 }
}
void click(int p){pin[p]=0;tick(80);pin[p]=1;tick(120);}
void turn(int a,int b){pin[a]=0;tick(1);pin[b]=0;tick(1);pin[a]=1;tick(1);pin[b]=1;tick(1);}
int main(){
 setup();clockMs=0xffffff00UL;air10=180;coolant4=180;irLevel=1;tick(300);
 click(38);assert(page==MENU);click(41);click(42);assert(page==TEMPS);
 click(42);turn(26,27);click(42);assert(airTarget==23);
 click(41);turn(28,32);click(42);assert(waterTarget==61);
 click(41);click(42);for(int i=0;i<80;i++)turn(28,32);click(42);assert(cutoff==80);
 click(41);click(42);turn(28,32);click(42);assert(polarity==0);
 click(38);click(41);click(42);assert(page==LIMITS);
 for(int i=0;i<50;i++)turn(28,32);click(42);assert(fminPct==65);click(38);
 click(41);click(42);assert(page==SENS);click(41);click(42);click(41);click(42);
 assert(!enabled[1]&&mode==MAN);click(38);click(38);turn(26,27);turn(28,32);click(30);tick(300);assert(fan==5&&!pump);click(31);
 enabled[1]=true;tick(100);turn(28,32);click(30);assert(preview&&running&&!realPump);
 irLevel=0;tick(600);assert(preview&&watching&&!realPump);
 irLevel=1;tick(1);assert(alarm==3&&!running);tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 turn(28,32);click(30);coolant4=320;tick(1);assert(alarm==2&&!running);coolant4=180;tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 turn(28,32);irLevel=0;tick(600);click(30);assert(realPump&&running);tick(2100);assert(pump==5);
 irLevel=1;tick(1);assert(alarm==3&&!running);tick(200);pin[31]=0;tick(2050);pin[31]=1;tick(200);assert(!alarm);
 irLevel=0;tick(600);turn(28,32);click(30);assert(realPump);coolant4=320;tick(1);assert(alarm==2);
 irLevel=1;coolant4=180;tick(20);pin[31]=0;tick(2050);pin[31]=1;tick(200);assert(!alarm);
 click(38);click(42);click(40);click(42);assert(mode==AUTO_VIEW);click(38);click(30);assert(waiting&&stage==0&&!pump);tick(120000);assert(waiting&&running);
 irLevel=0;tick(500);assert(waiting);tick(1);assert(stage==6&&!waiting);tick(120000);assert(running);
 irLevel=1;tick(1);assert(alarm==3&&!running);tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 click(30);assert(waiting);coolant4=320;tick(1);assert(alarm==2);coolant4=180;tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 irLevel=0;tick(600);click(30);assert(stage==6);coolant4=244;tick(1);assert(stage==5);
 for(int i=4;i>=1;i--){coolant4++;tick(5000);assert(stage==i);}
 coolant4=232;tick(5000);assert(stage==2);tick(15000);assert(stage==5);air10=230;tick(1);assert(stage==1);air10=200;tick(5000);assert(stage==2);
 air10=-1;tick(1);assert(alarm==4&&!running);tick(100);pin[31]=0;tick(2100);pin[31]=1;tick(200);
 mode=DEMO;click(30);assert(stage==6);testA=23;tick(1);assert(stage==1);tick(120000);assert(running);click(31);assert(!running);
 mode=MAN;manualF=25;manualP=0;irLevel=1;tick(100);click(30);tick(120000);assert(running&&fan==25&&!realPump);click(31);
 manualP=20;click(30);tick(120000);assert(running&&preview&&!realPump&&pump==20);click(31);
 irLevel=0;tick(600);click(30);assert(realPump);tick(59999-(uint32_t)(clockMs-began));assert(realPump&&running);tick(1);assert(realPump);tick(1);assert(!running&&!realPump&&!pin[39]&&!pin[5]&&!pin[7]);
 for(int l=0;l<=75;l+=5)for(int h=l+25;h<=100;h+=5){
 assert(level(l,h,1)==l&&level(l,h,6)==h);
 for(int n=2;n<=6;n++)assert(level(l,h,n)%5==0&&level(l,h,n)>level(l,h,n-1));}
}
