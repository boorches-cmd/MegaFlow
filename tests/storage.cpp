#include "Board.h"
using namespace config;

void finishWrite(uint32_t now){
  assert(step==1);
  for(int i=0;i<21;i++)service(now);
  assert(!step);
}
int main(){
  setup();
  assert(hasNote && active==-1 && equal(capture(),defaults));
  uint32_t t=0xfffff000;
  service(t);mode=DEMO;service(t);
  t+=29000;cutoff=80;manualF=25;manualP=10;polarity=1;service(t);
  service(t+29999);assert(!EEPROM.writes);
  t+=30000;service(t);finishWrite(t);
  assert(sequence==1 && active==0 && !dirty);
  Values first=capture();
  apply(defaults);setup();
  assert(equal(first,capture()) && !running() && !fan && !pump && !stage);
  pin[30]=0;for(clockMs=0;clockMs<3000;++clockMs)loop();
  assert(state==State::Standby && !stage && !pump && !fan);
  pin[30]=1;
  unsigned count=EEPROM.writes;
  service(t+60000);airTarget++;service(t+60001);airTarget--;service(t+60002);
  service(t+100000);assert(count==EEPROM.writes && !dirty);
  t+=100001;airTarget++;service(t);t+=30000;service(t);finishWrite(t);
  assert(sequence==2 && active==1);
  Values second=capture();
  MockEEPROM both=EEPROM;
  // Power loss before every operation, including the final verification.
  for(int n=0;n<=22;n++){
    EEPROM=both;load();waterTarget++;Values third=capture();service(t);
    for(int i=0;i<n;i++)service(t+30000);
    load();assert(equal(capture(),n<21?second:third));
  }
  for(int i=20;i<40;i++){
    EEPROM=both;EEPROM.bytes[i]^=1;hasNote=false;load();
    assert(equal(capture(),first)&&hasNote);
  }
  EEPROM.bytes[5]^=1;load();assert(active==-1 && equal(capture(),defaults));
  EEPROM=both;
  Record r;assert(readSlot(1,r));
  r.values.selected=255;r.crc=checksum(r);memcpy(EEPROM.bytes+20,&r,20);
  load();assert(active==0);
  r.values=first;r.sequence=UINT32_MAX;r.crc=checksum(r);memcpy(EEPROM.bytes,&r,20);
  r.values=second;r.sequence=0;r.crc=checksum(r);memcpy(EEPROM.bytes+20,&r,20);
  load();assert(active==1);
  EEPROM.broken=true;airTarget++;service(t);service(t+30000);finishWrite(t+30000);
  assert(failed && dirty && active==1);load();assert(equal(capture(),second));
  EEPROM.broken=false;airTarget++;service(t);service(t+30000);
  airTarget++;finishWrite(t+30001);assert(dirty);
  service(t+60000);assert(!step);service(t+60001);finishWrite(t+60001);
  load();assert(airTarget==second.air+2);
  puts("RU7 EEPROM regression OK");
}
