#pragma once
// An explicit build option is required before any physical pin is used.
#ifndef BUZZER_PIN
#define BUZZER_PIN -1
#endif
static_assert(BUZZER_PIN==-1 || BUZZER_PIN==44,"Only unconfirmed D44 is reserved for cold tests");

namespace buzzer {
enum Signal : byte { Silent, Boot, Key, Start, Stop, Sensor, Fault, Reset, Check };
const uint16_t phases[][5]={
  {0},{100,0},{35,0},{90,90,90,0},{380,0},
  {160,1840,0},{350,350,350,1350,0},{65,70,65,0},{140,120,240,0}
};
Signal signal=Silent;
byte phase=0;
uint32_t since=0;
bool on=false,muted=false;
int buzzerType=0; // 0 muted, 1 active-high, 2 passive
int keySound=1;
void drive(bool value){
  on=value;
#if BUZZER_PIN >= 0
  if(buzzerType==2 && value)tone(BUZZER_PIN,signal==Key?1800:2400);
  else{
    noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN,buzzerType==1&&value?HIGH:LOW);
  }
#endif
}
void play(Signal next,uint32_t now){
  if(signal==Fault && next!=Fault && next!=Reset)return;
  if(next==Key && (!keySound || signal!=Silent))return;
  signal=next;phase=0;since=now;drive(true);
}
void acknowledge(){muted=true;signal=Silent;drive(false);}
void clear(){muted=false;signal=Silent;drive(false);}
void begin(){
#if BUZZER_PIN >= 0
  digitalWrite(BUZZER_PIN,LOW);pinMode(BUZZER_PIN,OUTPUT);
#endif
  clear();
}
void service(uint32_t now,bool fault,bool sensor){
  if(fault && muted)return;
  if(fault && signal!=Fault)play(Fault,now);
  if(!fault && (signal==Fault || (signal==Sensor&&!sensor)))clear();
  if(signal==Silent){
    if(sensor)play(Sensor,now);
    else return;
  }
  if(now-since<phases[signal][phase])return;
  since=now;
  if(!phases[signal][++phase]){
    if(signal==Fault||signal==Sensor)phase=0;
    else{signal=Silent;drive(false);return;}
  }
  drive(phase%2==0);
}
}
