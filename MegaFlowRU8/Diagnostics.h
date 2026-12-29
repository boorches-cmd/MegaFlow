#pragma once
#include "Persistence.h"
#include "Buzzer.h"

namespace diag {
enum Event : byte { Cleared=1, Boot, Start, Stop, AirBad, WaterBad, Mode, Reset, Fault, External };
const char* eventText(byte code){
  switch(code){
    case Boot:return UI("ПЕРЕЗАПУСК");
    case Start:return UI("ПУСК");
    case Stop:return UI("ОСТАНОВКА");
    case AirBad:return UI("ОШИБКА ВОЗДУХА");
    case WaterBad:return UI("ОШИБКА АНТИФРИЗА");
    case Mode:return UI("СМЕНА РЕЖИМА");
    case Reset:return UI("СБРОС АВАРИИ");
    case Fault:return UI("АВАРИЯ");
    case External:return UI("ВНЕШНЯЯ БЛОКИРОВКА");
    default:return UI("НЕТ ЗАПИСЕЙ");
  }
}
struct __attribute__((packed)) LegacyAlarm {
  byte mark;
  uint32_t seq;
  byte code,limit;
  uint16_t crc;
};
struct __attribute__((packed)) PreviousAlarm {
  byte mark;
  uint32_t seq;
  int16_t air,water;
  byte detail,limit;
  uint16_t crc;
};
constexpr byte reason(byte detail){return detail&7;}
constexpr byte analogFault=64,analogFaultBelow=8,analogFaultStale=16;
bool isAnalogFault(byte detail){return reason(detail)==3&&(detail&analogFault);}
constexpr byte faultFormat=128;
bool knownAlarm(byte code){return code<=5||code==7;}
struct Alarm {
  int16_t air,water;
  byte detail,limit;
};
struct __attribute__((packed)) Interlock {
  byte mark;
  uint32_t seq;
  byte code;
  uint16_t crc;
};
struct __attribute__((packed)) Entry {
  uint32_t seq,uptime;
  int16_t air,water;
  byte code,detail,mode,stage;
};
constexpr byte capacity=10;
static_assert(sizeof(Entry)==16,"Journal RAM budget");
static_assert(storage::interlockBase+2*sizeof(Interlock)==storage::alarmBase,"Interlock EEPROM bounds");
storage::Ring<Interlock,storage::interlockBase,2,0x5a> latch;
Alarm fault{};
Entry entries[capacity];
byte next=0,size=0;
uint32_t eventSequence=0,bootSeconds=0,lastSecond=0;
bool latchError=false,clearing=false,resetComplete=false,faultSnapshot=false;
bool airBad=false,waterBad=false;
int16_t snapshotAir(uint32_t now){
  return mode==DEMO?testA*10:enabled[0]&&validA(now)?airValue():INT16_MIN;
}
int16_t snapshotWater(uint32_t now){
  return mode==DEMO?testK*4:enabled[1]&&validK(now)?waterValue():INT16_MIN;
}
void enqueue(byte code,byte detail=0){
  uint32_t now=millis();
  Entry entry={++eventSequence,uint32_t(bootSeconds+(now-lastSecond)/1000UL),
               snapshotAir(now),snapshotWater(now),code,detail,mode,byte(stage)};
  if(code==Fault){
    entry.air=fault.air;entry.water=fault.water;entry.detail=fault.detail;
    entry.mode=faultFormat|byte(stage<<2)|mode;
    entry.stage=fault.limit;
  }
  entries[next]=entry;
  next=(next+1)%capacity;
  if(size<capacity)++size;
}
void captureFault(byte why){
  uint32_t now=millis();
  byte detail=why;
  if(why==1){
    byte status=!kRead||now-lastK>=800UL?1:kFrameFlags&2?2:kFrameFlags?3:4;
    detail|=byte(status<<3);
  }else if(why==3){
    if(analogFlameInput)detail|=analogFault|(irBelow?analogFaultBelow:0)|(freshIR(now)?0:analogFaultStale);
    else detail|=32|byte((irLevel!=0)<<3)|byte((polarity==1)<<4);
  }
  faultSnapshot=true;
  fault={snapshotAir(now),why==2?int16_t(cutoffWater()):snapshotWater(now),
         detail,byte(why==2||why==5?cutoff:0)};
  if(isAnalogFault(detail)){
    // Code 3 with the analog flag uses these two snapshot fields for ADC data.
    fault.air=irRaw;
    fault.water=irThreshold;
  }
  enqueue(Fault,why);
}
void persistAlarm(byte code){latch.start({0,0,code,0});}
template<class Ring> bool invalidSlot(const Ring& ring,int slot){
  decltype(ring.pending) record;
  return !ring.read(slot,record)&&!storage::blank(ring.address(slot),ring.address(slot+1));
}
void restoreAlarm(){
  fault={INT16_MIN,INT16_MIN,0,0};
  alarm=0;
  clearing=resetComplete=faultSnapshot=false;
  Interlock saved{};
  bool found=latch.load(saved);
  latchError=invalidSlot(latch,0)||invalidSlot(latch,1);
  if(found){
    if(knownAlarm(saved.code))alarm=fault.detail=saved.code;
    else latchError=true;
    return;
  }
  // Read only. A retained RU8.5 (or older) interlock remains authoritative
  // until the first verified RU8.6 record supersedes it.
  storage::Ring<PreviousAlarm,storage::faultBase,2> previous;
  PreviousAlarm old{};
  bool hasPrevious=previous.load(old);
  bool previousDamaged=invalidSlot(previous,0)||invalidSlot(previous,1);
  if(hasPrevious){
    byte code=reason(old.detail);
    if(knownAlarm(code)){
      alarm=code;
      fault={old.air,old.water,old.detail,old.limit};
      faultSnapshot=code!=0;
    }else latchError=true;
  }
  latchError|=previousDamaged;
  if(hasPrevious||previousDamaged)return;
  storage::Ring<LegacyAlarm,storage::alarmBase,2> legacy;
  LegacyAlarm older{};
  if(legacy.load(older)){
    if(knownAlarm(older.code)){
      alarm=fault.detail=older.code;
      if(alarm==2||alarm==5)fault.limit=older.limit;
    }else latchError=true;
  }
  latchError|=invalidSlot(legacy,0)||invalidSlot(legacy,1);
}
void clearAlarm(){
  clearing=true;
  if(!latch.step)persistAlarm(0);
}
void serviceAlarm(){
  if(!latch.step)return;
  latch.service();
  if(latch.step)return;
  if(latch.failed){latchError=true;clearing=false;return;}
  if(!clearing)return;
  if(latch.pending.code||invalidSlot(latch,0)||invalidSlot(latch,1)){
    persistAlarm(0);
    return;
  }
  enqueue(Reset,alarm);
  alarm=0;latchError=clearing=false;resetComplete=true;
}
void clearJournal(){next=size=0;}
void loadJournal(){
  clearJournal();eventSequence=0;
  airBad=waterBad=false;
  bootSeconds=0;lastSecond=millis();
  buzzer::clear();
  enqueue(Boot,resetFlags);
  buzzer::play(alarm?buzzer::Fault:buzzer::Boot,millis());
}
const Entry* entryAt(byte age){
  if(age>=size)return nullptr;
  return &entries[(next+capacity-1-age)%capacity];
}
void service(uint32_t now){
  uint32_t seconds=(now-lastSecond)/1000UL;
  bootSeconds+=seconds;lastSecond+=seconds*1000UL;
  if(bootSeconds>=4){
    bool a=enabled[0]&&!validA(now),k=enabled[1]&&!validK(now);
    if(a&&!airBad)enqueue(AirBad);
    if(k&&!waterBad)enqueue(WaterBad);
    airBad=a;waterBad=k;
  }
  buzzer::service(now,alarm,airBad||waterBad);
}
}
