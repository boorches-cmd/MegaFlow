#include "Board.h"
using namespace config;

void finishWrite(uint32_t now){
  assert(step==1);
  for(int i=0;i<sizeof(Record)+1;i++)service(now);
  assert(!step);
}
void migration(){
  EEPROM=MockEEPROM{};
  LegacyRecord first={committed,1,7,{21,59,80,1,10,90,10,90,7,DEMO,20,10},0};
  first.crc=checksum(first);
  LegacyRecord second=first;
  second.sequence=8;second.values[0]=24;second.crc=checksum(second);
  memcpy(EEPROM.bytes,&first,sizeof first);
  memcpy(EEPROM.bytes+sizeof first,&second,sizeof second);
  setup();
  assert(airTarget==24&&mode==DEMO&&manualF==20&&cutoff==80&&!running());
  assert(priorityWater==0&&airBand==1&&waterBand==2&&intervalSec==5);
  EEPROM.bytes[sizeof first+4]^=1;load();assert(airTarget==21);
  EEPROM.bytes[sizeof first+4]^=1;load();assert(airTarget==24);
  priorityWater=1;airBand=3;waterBand=4;intervalSec=9;
  service(10);service(30009);assert(!step&&!EEPROM.writes);
  service(30010);finishWrite(30010);
  assert(!memcmp(EEPROM.bytes,&first,sizeof first));
  assert(!memcmp(EEPROM.bytes+sizeof first,&second,sizeof second));
  setup();
  assert(mode==DEMO&&!running()&&priorityWater==1&&airBand==3&&waterBand==4&&intervalSec==9);
  EEPROM=MockEEPROM{};
  PreviousRecord old={committed,2,11,{22,60,80,1,10,90,10,90,7,AUTO_VIEW,20,10,1,3,4,9},0};
  old.crc=checksum(old);memcpy(EEPROM.bytes+40,&old,sizeof old);
  setup();
  assert(mode==AUTO_VIEW&&!running()&&priorityWater==1&&airBand==3&&intervalSec==9);
  assert(!airTrim&&!waterTrim&&!nightMode&&animations&&buzzer::keySound);
  airTrim=-4;waterTrim=3;nightMode=1;animations=0;buzzer::keySound=0;buzzer::buzzerType=2;
  service(1);service(30001);finishWrite(30001);setup();
  assert(airTrim==-4&&waterTrim==3&&nightMode&&!animations&&!buzzer::keySound&&buzzer::buzzerType==2);
  EEPROM=MockEEPROM{};setup();
  mode=MAN;irControl=false;polarity=-1;manualP=25;
  service(0);service(30000);finishWrite(30000);
  setup();
  assert(mode==MAN&&!irControl&&polarity==-1&&manualP==25&&!running());


}
int main(){
  setup();
  assert(!blocked() && active==-1 && equal(capture(),defaults));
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
  assert(!running() && !stage && !pump && !fan);
  pin[30]=1;
  unsigned count=EEPROM.writes;
  service(t+60000);airTarget++;service(t+60001);airTarget--;service(t+60002);
  service(t+100000);assert(count==EEPROM.writes && !dirty);
  t+=100001;airTarget++;service(t);t+=30000;service(t);finishWrite(t);
  assert(sequence==2 && active==1);
  Values second=capture();
  MockEEPROM both=EEPROM;
  // Power loss before every operation, including the final verification.
  for(int n=0;n<=sizeof(Record)+2;n++){
    EEPROM=both;load();waterTarget++;Values third=capture();service(t);
    for(int i=0;i<n;i++)service(t+30000);
    load();assert(equal(capture(),n<sizeof(Record)+1?second:third));
  }
  for(int i=slotStart+sizeof(Record);i<slotStart+2*sizeof(Record);i++){
    EEPROM=both;EEPROM.bytes[i]^=1;hasNote=false;load();
    assert(equal(capture(),first)&&hasNote);
  }
  EEPROM.bytes[slotStart+5]^=1;load();assert(active==-1 && blocked() && equal(capture(),defaults));
  EEPROM=both;
  Record r;assert(readSlot(1,r));
  r.values.selected=255;r.crc=checksum(r);memcpy(EEPROM.bytes+slotStart+sizeof(Record),&r,sizeof r);
  load();assert(active==0);
  r.values=first;r.sequence=UINT32_MAX;r.crc=checksum(r);memcpy(EEPROM.bytes+slotStart,&r,sizeof r);
  r.values=second;r.sequence=0;r.crc=checksum(r);memcpy(EEPROM.bytes+slotStart+sizeof(Record),&r,sizeof r);
  load();assert(active==1);
  EEPROM.broken=true;airTarget++;service(t);service(t+30000);finishWrite(t+30000);
  assert(failed && dirty && active==1);load();assert(equal(capture(),second));
  EEPROM.broken=false;airTarget++;service(t);service(t+30000);
  airTarget++;finishWrite(t+30001);assert(dirty);
  service(t+60000);assert(!step);service(t+60001);finishWrite(t+60001);
  load();assert(airTarget==second.air+2);
  migration();
  for(byte value:{0,255}){
    EEPROM=MockEEPROM{};memset(EEPROM.bytes,value,sizeof EEPROM.bytes);
    setup();assert(!blocked()&&!alarm&&diag::size==1&&!stats::counts.total);
    assert(waterTarget==60&&cutoff==100);
  }
  EEPROM=both;
  EEPROM.bytes[slotStart+5]^=1;
  EEPROM.bytes[slotStart+sizeof(Record)+5]^=1;
  setup();assert(blocked());
  clockMs=300;manualF=25;coolant4=180;lastK=clockMs;kRead=true;
  startRun(clockMs);assert(!running());
  restoreDefaults();
  EEPROM.broken=true;
  service(clockMs);finishWrite(clockMs);
  assert(blocked()&&failed);
  EEPROM.broken=false;
  restoreDefaults();service(clockMs);finishWrite(clockMs);
  assert(!blocked());setup();assert(!blocked()&&cutoff==100&&waterTarget==60);
  EEPROM=MockEEPROM{};
  Record v3={committed,3,12,{23,61,83,1,15,90,10,90,11,AUTO_VIEW,35,40,1,2,3,9,7,12,3,6},0};
  v3.crc=checksum(v3);
  memcpy(EEPROM.bytes+slotStart,&v3,sizeof v3);
  setup();
  assert(mode==AUTO_VIEW&&!irControl&&!autoWithoutIrConfirmed&&polarity==0);
  assert(airTarget==23&&waterTarget==61&&cutoff==83&&manualP==40&&pmaxPct==90);
  assert(airTrim==-3&&waterTrim==2&&nightMode&&animations&&buzzer::buzzerType==2);
  assert(!analogFlameInput&&irThreshold==512&&irHysteresis==16);
  for(int threshold=0;threshold<=1023;threshold++){
    irThreshold=threshold;irHysteresis=threshold%64;irBelow=threshold%2;
    Values packed=capture();assert(valid(packed));apply(packed);
    assert(irThreshold==threshold&&irHysteresis==threshold%64&&irBelow==bool(threshold%2));
  }
  analogFlameInput=true;irBelow=true;irHysteresis=63;
  service(clockMs);service(clockMs+30000);finishWrite(clockMs+30000);
  setup();
  assert(active==1&&sequence==13&&irThreshold==1023&&irHysteresis==63&&irBelow&&analogFlameInput);
  assert(!irControl&&!autoWithoutIrConfirmed&&mode==AUTO_VIEW&&!blocked());
  EEPROM.bytes[slotStart+sizeof(Record)+5]^=1;
  setup();assert(active==0&&mode==AUTO_VIEW&&!irControl&&!autoWithoutIrConfirmed&&!analogFlameInput);
  EEPROM=MockEEPROM{};
  Record old={committed,formatVersion,13,defaults,0};
  old.values.pLo=0;old.values.pHi=25;old.crc=checksum(old);
  memcpy(EEPROM.bytes+slotStart,&old,sizeof old);
  setup();
  assert(!blocked()&&pminPct==10&&pmaxPct==25&&!EEPROM.writes);
  enabled[1]=false;manualP=40;
  service(clockMs);service(clockMs+30000);finishWrite(clockMs+30000);
  setup();
  assert(!blocked()&&!enabled[1]&&manualP==40&&pminPct==10&&pmaxPct==25);

  EEPROM=MockEEPROM{};
  old.values.pLo=75;old.values.pHi=100;old.crc=checksum(old);
  memcpy(EEPROM.bytes+slotStart,&old,sizeof old);
  setup();
  assert(!blocked()&&pminPct==75&&pmaxPct==95&&!EEPROM.writes);
  page=LIMITS;cursor=3;edit=pmaxPct;changeEdit(1);assert(edit==95);
  cursor=2;edit=pminPct;changeEdit(-1);assert(edit==70);
  puts("RU7 EEPROM regression OK");
}
