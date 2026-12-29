#pragma once

namespace history {
constexpr byte missing=255;
struct Point {byte air,water,stage;};
template<int N> struct Series {
  byte temperatures[N][2];
  // Two four-bit stage values per byte. Seven encodes a missing point.
  byte stages[(N+1)/2]={};
  byte head=0,size=0;
  void add(Point point){
    temperatures[head][0]=point.air;
    temperatures[head][1]=point.water;
    byte shift=(head&1)*4;
    byte& pair=stages[head/2];
    byte value=point.stage==missing?7:point.stage;
    pair=(pair&~(0x0f<<shift))|(value<<shift);
    head=(head+1)%N;
    if(size<N)++size;
  }
  byte get(int age,byte channel) const {
    if(age<0||age>=size)return missing;
    byte index=(head+N-1-age)%N;
    if(channel<2)return temperatures[index][channel];
    byte value=(stages[index/2]>>((index&1)*4))&0x0f;
    return value==7?missing:value;
  }
};
struct Average {
  uint16_t sum[3]={};
  byte count[3]={};
  void add(Point point){
    byte values[]={point.air,point.water,point.stage};
    for(byte i=0;i<3;i++)if(values[i]!=missing){sum[i]+=values[i];++count[i];}
  }
  byte value(byte i) const {return count[i]?(sum[i]+count[i]/2)/count[i]:missing;}
  Point finish(){
    Point result={value(0),value(1),value(2)};
    *this=Average{};return result;
  }
};
Series<120> shortTerm;
Series<72> sixHours;
Series<96> day;
Average fiveMinutes,fifteenMinutes;
byte samples=0;
bool model=false;
uint32_t last=0,revision=0;
constexpr byte points[] PROGMEM={30,120,72,96};
byte encode(int degrees){return constrain(degrees+20,0,254);}
void add(Point point){
  shortTerm.add(point);
  fiveMinutes.add(point);fifteenMinutes.add(point);
  if(++samples%10==0)sixHours.add(fiveMinutes.finish());
  if(samples==30){day.add(fifteenMinutes.finish());samples=0;}
  ++revision;
}
void begin(uint32_t now){
  shortTerm.size=shortTerm.head=sixHours.size=sixHours.head=day.size=day.head=0;
  fiveMinutes=Average{};fifteenMinutes=Average{};
  last=now;samples=0;++revision;model=mode==DEMO;
}
void service(uint32_t now){
  if(model!=(mode==DEMO))begin(now);
  uint32_t elapsed=(now-last)/30000UL;
  if(!elapsed)return;
  if(elapsed>288){begin(now-30000UL);elapsed=1;}
  last+=elapsed*30000UL;
  while(--elapsed)add({missing,missing,missing});
  byte a=mode==DEMO?encode(testA):enabled[0]&&validA(now)?encode(airValue()/10):missing;
  byte k=mode==DEMO?encode(testK):enabled[1]&&validK(now)?encode(waterValue()/4):missing;
  add({a,k,byte(stage)});
}
byte get(byte span,int age,byte channel){
  if(span<2)return shortTerm.get(age,channel);
  return span==2?sixHours.get(age,channel):day.get(age,channel);
}
}
