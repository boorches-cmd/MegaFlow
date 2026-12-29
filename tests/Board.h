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
void pinMode(int p,int m){if(m==INPUT_PULLUP)pin[p]=1;}
void digitalWrite(int p,int v){assert(!v || !(p==39 || (p>=5&&p<=8) || (p>=22&&p<=25)));pin[p]=v;}
void analogWrite(int p,int v){assert(!v || !(p==39 || (p>=5&&p<=8) || (p>=22&&p<=25)));pin[p]=v;}
int digitalRead(int p){return pin[p];}
void wdt_enable(int){}
void wdt_reset(){}
uint32_t millis(){return clockMs;}
int constrain(int x,int a,int b){return std::clamp(x,a,b);}
struct Mock{void begin(int){} int availableForWrite(){return 60;} template<class T> void print(T){} void println(const char* x){(void)x;}}Serial;
#include <cstring>
#define PANEL 0
#define A0 54
int analogRead(int){return 512;}
uint32_t micros(){static int t;return t++;}
void delayMicroseconds(int){}
#include "../MegaFlowRU7/MegaFlowRU7.ino"
