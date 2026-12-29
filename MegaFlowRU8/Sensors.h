#pragma once
#include <Arduino.h>
const byte AIR=33, IR=34, KCLK=35, KCS=36, KSO=37;
uint32_t lastK=0,lastAir=0;
bool kRead=false;
byte kFrameFlags=0;
int humidity=-1;
int air10=-1, coolant4=-1, irRaw=0, irLevel=0;
void sensorsBegin(){
  pinMode(AIR,INPUT_PULLUP);pinMode(IR,INPUT_PULLUP);
  digitalWrite(KCS,HIGH);pinMode(KCS,OUTPUT);pinMode(KCLK,OUTPUT);
  pinMode(KSO,INPUT_PULLUP);
}
int readK(){
  uint16_t u=0;
  digitalWrite(KCS,LOW);delayMicroseconds(3);
  for(byte i=0;i<16;i++){
    digitalWrite(KCLK,HIGH);delayMicroseconds(2);
    u=(u<<1)|digitalRead(KSO);digitalWrite(KCLK,LOW);delayMicroseconds(2);
  }
  digitalWrite(KCS,HIGH);
  kFrameFlags=byte((u&0x8000?4:0)|(u&6)>>1);
  return kFrameFlags?-1:int(u>>3);
}
int lengthUs(byte level){
  uint32_t t=micros();
  while(digitalRead(AIR)==level)if(micros()-t>125)return -1;
  return int(micros()-t);
}
int readAir(){
  byte data[5]={};
  pinMode(AIR,INPUT_PULLUP);delayMicroseconds(8);
  if(lengthUs(HIGH)<0||lengthUs(LOW)<0||lengthUs(HIGH)<0)return -1;
  for(byte i=0;i<40;i++){
    if(lengthUs(LOW)<0)return -1;
    int w=lengthUs(HIGH);if(w<0)return -1;
    data[i/8]=(data[i/8]<<1)|(w>47);
  }
  if(byte(data[0]+data[1]+data[2]+data[3])!=data[4] ||
     data[2]>50 || data[3]>9 || data[0]==0 || data[0]>100)return -1;
  humidity=data[0];
  return 10*data[2]+data[3];
}
void sample(uint32_t now,const bool* enabled){
  static uint32_t d=0,k=0,r=0;
  static bool low=false;
  if(!enabled[0]){
    if(low)pinMode(AIR,INPUT_PULLUP);
    low=false;air10=-1;
  }else if(low && now-d>=20){air10=readAir();lastAir=now;low=false;d=now;}
  else if(!low && now-d>=2200){
    digitalWrite(AIR,LOW);pinMode(AIR,OUTPUT);low=true;d=now;
  }
  if(!enabled[1]){kRead=false;coolant4=-1;}
  else if(now-k>=400){coolant4=readK();k=lastK=now;kRead=true;}
  if(!enabled[2]){irLevel=-1;irRaw=-1;return;}
  irLevel=digitalRead(IR);
  if(now-r>=100){irRaw=analogRead(A0);r=now;}
}
