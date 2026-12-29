#include <cstdio>
#define LED_BUILTIN 13
#include <stdint.h>
#include <cassert>
#include <algorithm>
using std::min;
using std::max;
using byte=uint8_t;
int pin[80]; uint32_t clockMs;
enum{LOW,HIGH,INPUT,OUTPUT,INPUT_PULLUP,WDTO_1S};
int direction[80];
bool lowBeforeOutput[80];
bool levelWritten[80];
bool powerOutput(int p){return p==39||(p>=5&&p<=8)||(p>=22&&p<=25);}
void pinMode(int p,int m){
  if(m==OUTPUT&&p==39)assert(levelWritten[p]);
  else if(m==OUTPUT&&(powerOutput(p)||p==44))assert(lowBeforeOutput[p]&&pin[p]==LOW);
  if(m==INPUT_PULLUP)pin[p]=HIGH;
  direction[p]=m;
}
void digitalWrite(int p,int v){
#ifdef TEST_ACTIVE_OUTPUTS
  assert(!v||!powerOutput(p)||p==39||p==22||p==23||p==24||p==25);
#else
  assert(!v||!powerOutput(p)||p==39);
#endif
  levelWritten[p]=true;
  lowBeforeOutput[p]=v==LOW;
  pin[p]=v;
}
void analogWrite(int p,int v){
#ifdef TEST_ACTIVE_OUTPUTS
  assert(!v||!powerOutput(p)||p==5||p==7);
#else
  assert(!v||!powerOutput(p));
#endif
  assert(v>=0&&v<=255);
  pin[p]=v;
}
int digitalRead(int p){return pin[p];}
int watchdogPeriod=-1;
unsigned watchdogKicks=0;
void wdt_enable(int period){watchdogPeriod=period;}
void wdt_reset(){assert(watchdogPeriod==WDTO_1S);++watchdogKicks;}
uint32_t millis(){return clockMs;}
int constrain(int x,int a,int b){return std::clamp(x,a,b);}
struct Mock{void begin(int){} int availableForWrite(){return 60;} template<class T> void print(T){} void println(const char* x){(void)x;}}Serial;
#include <cstring>
#ifndef PANEL
#define PANEL 0
#endif
void delay(int){}
int tonePin=-1;
void tone(int p,unsigned int){assert(p==44);tonePin=p;}
void noTone(int p){assert(p==44);tonePin=-1;}
#if PANEL
#include <avr/pgmspace.h>
constexpr byte SPIF=7,SPE=6,MSTR=4,SPI2X=0;
#define _BV(bit) (1U<<(bit))
int SPCR=0;
struct MockStatus {
  void operator=(int){}
  operator int() const {return _BV(SPIF);}
} SPSR;
struct MockSpi {
  byte command=0,position=0;
  int first=0,last=0,x=0,y=0,w=0,h=0;
  uint32_t expected=0,pixels=0,windows=0;
  void operator=(byte v){
    assert(!pin[49]);
    if(!pin[48]){
      assert(!expected||pixels==expected);
      command=v;position=0;expected=pixels=0;
      if(command==0x2c){assert(w>0&&h>0);expected=uint32_t(w)*h*(PANEL==9488?3:2);++windows;}
      return;
    }
    if(command==0x2c){assert(++pixels<=expected);return;}
    if(command!=0x2a&&command!=0x2b)return;
    switch(position++){
      case 0:first=int(v)<<8;break;
      case 1:first|=v;break;
      case 2:last=int(v)<<8;break;
      case 3:
        last|=v;
        assert(first<=last);
        if(command==0x2a){assert(last<480);x=first;w=last-first+1;}
        else{assert(last<320);y=first;h=last-first+1;}
        break;
      default:assert(false);
    }
  }
} SPDR;
#endif
#define A0 54
int adcValue=512;
int analogRead(int p){assert(p==A0);return adcValue;}
uint32_t micros(){static int t;return t++;}
void delayMicroseconds(int){}
#include "../MegaFlowRU8/MegaFlowRU8.ino"
