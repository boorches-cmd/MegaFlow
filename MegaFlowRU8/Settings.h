#pragma once
#include <EEPROM.h>
#ifdef __AVR__
#include <avr/eeprom.h>
#endif

namespace config {
bool ready(){
#ifdef __AVR__
  return eeprom_is_ready();
#else
  return true;
#endif
}

// Only committed settings. Never persist a running state or sampled inputs.
struct Values {
  byte air, water, limit, irCode, fLo, fHi, pLo, pHi, sensors, selected, manualAir, manualOil, waterFirst, airH, waterH, seconds, airOffset, waterOffset, screen, sound;
};
// Format 4 keeps both 28-byte slots at their existing addresses. The upper
// bits of the sound, sensors and IR bytes carry the ten ADC threshold bits.
constexpr byte formatVersion=4;
void packFlame(Values& v,bool control,bool analog,bool below,int threshold,int hysteresis){
  v.irCode=(v.irCode&3)|(analog<<2)|(below<<3)|((threshold&0x200)>>5);
  v.sensors=(v.sensors&3)|(control<<2)|((threshold&0x1e0)>>1);
  v.screen=(v.screen&3)|(hysteresis<<2);
  v.sound=(v.sound&7)|((threshold&0x1f)<<3);
}
Values capture(){
  Values v={byte(airTarget),byte(waterTarget),byte(cutoff),byte(polarity+1),
            byte(fminPct),byte(fmaxPct),byte(pminPct),byte(pmaxPct),
            byte(enabled[0]|enabled[1]<<1),mode,byte(manualF),byte(manualP),
            byte(priorityWater),byte(airBand),byte(waterBand),byte(intervalSec),byte(airTrim+10),byte(waterTrim+10),
            byte(nightMode|animations<<1),byte(buzzer::buzzerType|buzzer::keySound<<2)};
  packFlame(v,irControl,analogFlameInput,irBelow,irThreshold,irHysteresis);
  return v;
}
void apply(const Values& v){
  airTarget=v.air; waterTarget=v.water; cutoff=v.limit; polarity=int(v.irCode&3)-1;
  fminPct=v.fLo; fmaxPct=v.fHi; pminPct=v.pLo; pmaxPct=v.pHi;
  for(byte i=0;i<2;i++)enabled[i]=v.sensors&(1<<i);
  irControl=v.sensors&4;
  analogFlameInput=v.irCode&4;
  irBelow=v.irCode&8;
  irThreshold=((v.irCode&16)<<5)|((v.sensors&0xf0)<<1)|(v.sound>>3);
  irHysteresis=v.screen>>2;
  mode=v.selected; manualF=v.manualAir; manualP=v.manualOil;
  priorityWater=v.waterFirst; airBand=v.airH; waterBand=v.waterH; intervalSec=v.seconds;
  airTrim=int(v.airOffset)-10;waterTrim=int(v.waterOffset)-10;
  nightMode=v.screen&1;animations=(v.screen>>1)&1;
  buzzer::buzzerType=v.sound&3;buzzer::keySound=(v.sound>>2)&1;
}
bool percent(byte x){return x<=100 && x%POWER_STEP==0;}
bool safePumpLimits(const Values& v){
  return v.pLo>=pumpSafeMin&&v.pHi<=pumpSafeMax;
}
void normalizePumpLimits(Values& v){
  v.pLo=max(int(v.pLo),pumpSafeMin);
  v.pHi=min(int(v.pHi),pumpSafeMax);
}
bool valid(const Values& v){
  return v.airOffset<=20 && v.waterOffset<=20 && (v.sound&3)!=3 && v.waterFirst<=1 && v.airH>=1 && v.airH<=v.air &&
    v.waterH>=1 && v.waterH<=v.water && v.seconds>=1 &&
    v.air>=1 && v.air<=50 && v.water>=1 && v.water<=119 &&
    v.limit<=120 && (v.irCode&3)<=2 && v.irCode<32 && !(v.sensors&8) && v.selected<=DEMO &&
    (v.selected!=AUTO_VIEW || (v.sensors&3)==3) &&
    percent(v.manualAir) && percent(v.manualOil) &&
    percent(v.fLo) && percent(v.fHi) && v.fHi-v.fLo>=MIN_SPAN &&
    percent(v.pLo) && percent(v.pHi) &&
    (v.pHi-v.pLo>=MIN_SPAN ||
     (safePumpLimits(v)&&v.pHi-v.pLo>=MIN_SPAN-pumpSafeMin&&
      (v.pLo==pumpSafeMin||v.pHi==pumpSafeMax)));
}
bool legacyValuesValid(const Values& v){
  return v.screen<=3&&v.sound<=6&&v.irCode<=2&&v.sensors<=15&&
    (v.selected!=AUTO_VIEW||((v.sensors&3)==3&&(v.sensors&12)));
}
void upgradeFlame(Values& v){
  bool usedIR=(v.sensors&4)&&!(v.sensors&8);
  packFlame(v,usedIR,false,false,defaultIrThreshold,defaultIrHysteresis);
}
struct __attribute__((packed)) Record {
  byte marker, version;
  uint32_t sequence;
  Values values;
  uint16_t crc;
};
static_assert(sizeof(Record)==28,"EEPROM layout");
struct __attribute__((packed)) LegacyRecord {
  byte marker, version;
  uint32_t sequence;
  byte values[12];
  uint16_t crc;
};
static_assert(sizeof(LegacyRecord)==20,"RU7.0 EEPROM layout");
const byte committed=0xa7;
struct __attribute__((packed)) PreviousRecord {
  byte marker,version;
  uint32_t sequence;
  byte values[16];
  uint16_t crc;
};
static_assert(sizeof(PreviousRecord)==24,"RU7.1 EEPROM layout");
const int slotStart=88;
static_assert(slotStart+2*sizeof(Record)==144,"EEPROM settings layout");
const Values defaults=capture();
Values saved, observed;
Record pending;
int active=-1;
uint32_t sequence, changedAt;
byte step;
bool dirty, failed, recovery, factoryPending;
bool blocked(){return recovery||factoryPending;}
template<class T> uint16_t checksum(const T& r){
  uint16_t crc=0xffff;
  const byte* data=reinterpret_cast<const byte*>(&r);
  for(byte i=1;i<sizeof(r)-2;i++){
    crc^=uint16_t(data[i])<<8;
    for(byte b=0;b<8;b++)crc=(crc&0x8000)?(crc<<1)^0x1021:crc<<1;
  }
  return crc;
}
bool readSlot(int slot,Record& r){
  EEPROM.get(slotStart+slot*sizeof r,r);
  if(r.marker!=committed||checksum(r)!=r.crc)return false;
  if(r.version==formatVersion)return valid(r.values);
  if(r.version!=3||!legacyValuesValid(r.values))return false;
  Values upgraded=r.values;
  upgradeFlame(upgraded);
  return valid(upgraded);
}
bool blank(const Record& r){
  const byte* data=reinterpret_cast<const byte*>(&r);
  if(data[0]!=0 && data[0]!=0xff)return false;
  for(byte i=1;i<sizeof r;i++)if(data[i]!=data[0])return false;
  return true;
}
template<class T> bool readPrevious(int addr,byte version,T& r,Values& values){
  EEPROM.get(addr,r);
  if(r.marker!=committed || r.version!=version || checksum(r)!=r.crc)return false;
  values=defaults;
  values.screen&=3;
  values.sound&=7;
  memcpy(&values,r.values,sizeof r.values);
  if(!legacyValuesValid(values))return false;
  upgradeFlame(values);
  return valid(values);
}
template<class T> bool migrate(int addr,byte version){
  T a,b;
  Values va,vb;
  bool first=readPrevious(addr,version,a,va),second=readPrevious(addr+sizeof a,version,b,vb);
  if(!first&&!second)return false;
  saved=second&&(!first||int32_t(b.sequence-a.sequence)>0)?vb:va;
  normalizePumpLimits(saved);
  observed=saved;
  apply(saved);
  return true;
}
void load(){
  Record a,b;
  bool first=readSlot(0,a),second=readSlot(1,b);
  active=second && (!first || int32_t(b.sequence-a.sequence)>0)?1:first?0:-1;
  const Record& newest=active==1?b:a;
  saved=active<0?defaults:newest.values;
  if(active>=0&&newest.version==3)upgradeFlame(saved);
  normalizePumpLimits(saved);
  observed=saved;
  sequence=active<0?0:newest.sequence;
  dirty=failed=recovery=factoryPending=false; step=0;
  apply(saved);
  if(active<0){
    if(blank(a)&&blank(b)&&migrate<PreviousRecord>(40,2))info(UI("НАСТРОЙКИ РУ7.1"));
    else if(blank(a)&&blank(b)&&migrate<LegacyRecord>(0,1))info(UI("НАСТРОЙКИ РУ7.0"));
    else{
      recovery=!blank(a)||!blank(b);
      for(int p=0;p<slotStart&&!recovery;p++){
        byte value=EEPROM.read(p);
        if(value!=0 && value!=0xff)recovery=true;
      }
      if(recovery)info(UI("ПАМЯТЬ / ВОССТАНОВИТЕ"));
    }
  }
  else if((!first&&!blank(a))||(!second&&!blank(b)))info(UI("ПАМЯТЬ / РЕЗЕРВ"));
}
bool equal(const Values& a,const Values& b){return !memcmp(&a,&b,sizeof a);}
void restoreDefaults(){
  apply(defaults);factoryPending=true;failed=false;step=0;
}
void service(uint32_t now){
  Values current=capture();
  if(!equal(current,observed)){
    observed=current; changedAt=now; failed=false;
    dirty=!equal(current,saved);
  }
  int slot=active==0?1:0;
  int base=slotStart+slot*sizeof(Record);
  // One byte per pass. Invalidate the older slot before writing the body.
  if(!step){
    if(failed||(!factoryPending&&(!dirty||now-changedAt<30000UL)))return;
    if(!valid(current)||!safePumpLimits(current)){failed=recovery=true;info(UI("ПАМЯТЬ / НАСТРОЙКИ"));return;}
    pending={committed,formatVersion,sequence+1,current,0};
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
      failed=recovery=true; info(UI("ОШИБКА ЗАПИСИ")); return;
    }
    active=slot; sequence=check.sequence; saved=check.values;
    recovery=factoryPending=false;
    dirty=!equal(current,saved);
  }
}
}
