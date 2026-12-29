#pragma once
#include <EEPROM.h>

namespace config {
// Only committed settings. Never persist a running state or sampled inputs.
struct Values {
  byte air, water, limit, irCode, fLo, fHi, pLo, pHi, sensors, selected, manualAir, manualOil;
};
Values capture(){
  return {byte(airTarget),byte(waterTarget),byte(cutoff),byte(polarity+1),
          byte(fminPct),byte(fmaxPct),byte(pminPct),byte(pmaxPct),
          byte(enabled[0]|enabled[1]<<1|enabled[2]<<2),mode,byte(manualF),byte(manualP)};
}
void apply(const Values& v){
  airTarget=v.air; waterTarget=v.water; cutoff=v.limit; polarity=int(v.irCode)-1;
  fminPct=v.fLo; fmaxPct=v.fHi; pminPct=v.pLo; pmaxPct=v.pHi;
  for(byte i=0;i<3;i++)enabled[i]=v.sensors&(1<<i);
  mode=v.selected; manualF=v.manualAir; manualP=v.manualOil;
}
bool percent(byte x){return x<=100 && x%POWER_STEP==0;}
bool valid(const Values& v){
  return v.air>=1 && v.air<=50 && v.water>=1 && v.water<=119 &&
    v.limit<=120 && v.irCode<=2 && v.sensors<=7 && v.selected<=DEMO &&
    (v.selected!=AUTO_VIEW || v.sensors==7) &&
    (!v.manualOil || (v.sensors&6)==6) &&
    percent(v.manualAir) && percent(v.manualOil) &&
    percent(v.fLo) && percent(v.fHi) && v.fHi-v.fLo>=MIN_SPAN &&
    percent(v.pLo) && percent(v.pHi) && v.pHi-v.pLo>=MIN_SPAN;
}
struct __attribute__((packed)) Record {
  byte marker, version;
  uint32_t sequence;
  Values values;
  uint16_t crc;
};
static_assert(sizeof(Record)==20,"EEPROM layout");
const byte committed=0xa7;
const Values defaults=capture();
Values saved, observed;
Record pending;
int active=-1;
uint32_t sequence, changedAt;
byte step;
bool dirty, failed;
uint16_t checksum(const Record& r){
  uint16_t crc=0xffff;
  const byte* data=reinterpret_cast<const byte*>(&r);
  for(byte i=1;i<sizeof(r)-2;i++){
    crc^=uint16_t(data[i])<<8;
    for(byte b=0;b<8;b++)crc=(crc&0x8000)?(crc<<1)^0x1021:crc<<1;
  }
  return crc;
}
bool readSlot(int slot,Record& r){
  EEPROM.get(slot*sizeof r,r);
  return r.marker==committed && r.version==1 && checksum(r)==r.crc && valid(r.values);
}
bool blank(const Record& r){
  for(byte i=0;i<sizeof r;i++)if(reinterpret_cast<const byte*>(&r)[i]!=0xff)return false;
  return true;
}
void load(){
  Record a,b;
  bool first=readSlot(0,a),second=readSlot(1,b);
  active=second && (!first || int32_t(b.sequence-a.sequence)>0)?1:first?0:-1;
  const Record& newest=active==1?b:a;
  saved=observed=active<0?defaults:newest.values;
  sequence=active<0?0:newest.sequence;
  dirty=failed=false; step=0;
  apply(saved);
  if(active<0)info("ПАМЯТЬ / ЗАВОДСКИЕ");
  else if((!first&&!blank(a))||(!second&&!blank(b)))info("ПАМЯТЬ / РЕЗЕРВ");
}
bool equal(const Values& a,const Values& b){return !memcmp(&a,&b,sizeof a);}
void service(uint32_t now){
  Values current=capture();
  if(!equal(current,observed)){
    observed=current; changedAt=now; failed=false;
    dirty=!equal(current,saved);
  }
  int slot=active==0?1:0;
  int base=slot*sizeof(Record);
  // One byte per pass. Invalidate the older slot before writing the body.
  if(!step){
    if(!dirty || failed || now-changedAt<30000UL)return;
    pending={committed,1,sequence+1,current,0};
    pending.crc=checksum(pending);
    EEPROM.update(base,0);
    step=1;
  }else if(step<sizeof pending){
    EEPROM.update(base+step,reinterpret_cast<const byte*>(&pending)[step]);
    ++step;
  }else if(step==sizeof pending){
    EEPROM.update(base,committed);
    ++step;
  }else{
    Record check;
    step=0;
    if(!readSlot(slot,check)||memcmp(&check,&pending,sizeof check)){
      failed=true; info("ОШИБКА ЗАПИСИ"); return;
    }
    active=slot; sequence=check.sequence; saved=check.values;
    dirty=!equal(current,saved);
  }
}
}
