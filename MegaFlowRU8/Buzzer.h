#pragma once

namespace buzzer {
constexpr byte outputPin=44;
enum Signal : byte { Silent, Boot, Key, Start, Stop, Sensor, Fault, Reset, Check };
const uint16_t phases[][5] PROGMEM={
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
  if(buzzerType==2 && value)tone(outputPin,signal==Key?1800:2400);
  else{
    noTone(outputPin);
    digitalWrite(outputPin,buzzerType==1&&value?HIGH:LOW);
  }
}
void play(Signal next,uint32_t now){
  if(signal==Fault && next!=Fault && next!=Reset)return;
  if(next==Key && (!keySound || signal!=Silent))return;
  signal=next;phase=0;since=now;drive(true);
}
void acknowledge(){muted=true;signal=Silent;drive(false);}
void clear(){muted=false;signal=Silent;drive(false);}
void begin(){
  digitalWrite(outputPin,LOW);pinMode(outputPin,OUTPUT);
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
  if(now-since<pgm_read_word(&phases[signal][phase]))return;
  since=now;
  if(!pgm_read_word(&phases[signal][++phase])){
    if(signal==Fault||signal==Sensor)phase=0;
    else{signal=Silent;drive(false);return;}
  }
  drive(phase%2==0);
}
}
