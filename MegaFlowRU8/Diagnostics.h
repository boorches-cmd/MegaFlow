#pragma once
#include "Persistence.h"
#include "Buzzer.h"

namespace diag {
enum Event : byte { Cleared=1, Boot, Start, Stop, AirBad, WaterBad, Mode, Reset, Fault, External };
const char* eventText(byte code){
  switch(code){
    case Boot:return "ПЕРЕЗАПУСК";
    case Start:return "ПУСК";
    case Stop:return "ОСТАНОВКА";
    case AirBad:return "ОШИБКА ВОЗДУХА";
    case WaterBad:return "ОШИБКА АНТИФРИЗА";
    case Mode:return "СМЕНА РЕЖИМА";
    case Reset:return "СБРОС АВАРИИ";
    case Fault:return "АВАРИЯ";
    case External:return "ВНЕШНЯЯ БЛОКИРОВКА";
    default:return "НЕТ ЗАПИСЕЙ";
  }
}
struct __attribute__((packed)) LegacyAlarm {
  byte mark;
  uint32_t seq;
  byte code,limit;
  uint16_t crc;
};
struct __attribute__((packed)) Alarm {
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
struct __attribute__((packed)) Entry {
  byte mark;
  uint32_t seq,total,uptime;
  int16_t air,water;
  byte code,detail,mode,stage;
  uint16_t crc;
};
constexpr int capacity=(storage::end-storage::journalBase)/sizeof(Entry);
static_assert(storage::alarmBase+2*sizeof(LegacyAlarm)<=storage::statsBase,"Legacy alarm overlaps statistics");
static_assert(storage::faultBase+2*sizeof(Alarm)<=storage::journalBase,"Alarm overlaps journal");
static_assert(sizeof(Entry)==23,"Keep legacy journal layout");
storage::Ring<Alarm,storage::faultBase,2,0x5a> latch;
storage::Ring<Entry,storage::journalBase,capacity> journal;
Alarm fault{};
Entry queue[6];
byte next=0,size=0;
bool journalError=false,latchError=false,clearing=false,resetComplete=false;
uint32_t clearedAt=0;
bool cleared=false;
uint32_t bootSeconds=0,totalSeconds=0,lastSecond=0;
bool airBad=false,waterBad=false;
int16_t snapshotAir(uint32_t now){
  return mode==DEMO?testA*10:enabled[0]&&validA(now)?airValue():INT16_MIN;
}
int16_t snapshotWater(uint32_t now){
  return mode==DEMO?testK*4:enabled[1]&&validK(now)?waterValue():INT16_MIN;
}
void enqueue(byte code,byte detail=0){
  if(size==sizeof(queue)/sizeof(queue[0])){
    journalError=true;
    if(code!=Fault)return;
    --size;
  }
  uint32_t now=millis();
  Entry entry={0,0,totalSeconds,bootSeconds,snapshotAir(now),snapshotWater(now),
               code,detail,mode,byte(stage)};
  if(code==Fault){
    entry.air=fault.air;entry.water=fault.water;entry.detail=fault.detail;
    entry.mode=faultFormat|byte(stage<<2)|mode;
    entry.stage=fault.limit;
  }
  queue[(next+size)%6]=entry;
  ++size;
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
  fault={0,0,snapshotAir(now),why==2?int16_t(cutoffWater()):snapshotWater(now),
         detail,byte(why==2||why==5?cutoff:0),0};
  if(isAnalogFault(detail)){
    // Code 3 with the analog flag uses these two snapshot fields for ADC data.
    fault.air=irRaw;
    fault.water=irThreshold;
  }
  enqueue(Fault,why);
}
void persistAlarm(const Alarm& record){latch.start(record);}
template<class Ring> bool invalidSlot(const Ring& ring,int slot){
  decltype(ring.pending) record;
  return !ring.read(slot,record)&&!storage::blank(ring.address(slot),ring.address(slot+1));
}
void restoreAlarm(){
  fault={0,0,INT16_MIN,INT16_MIN,0,0,0};
  alarm=0;
  clearing=resetComplete=false;
  bool found=latch.load(fault);
  latchError=invalidSlot(latch,0)||invalidSlot(latch,1);
  if(found){
    alarm=reason(fault.detail);
    if(!knownAlarm(alarm)){alarm=0;latchError=true;}
    return;
  }
  storage::Ring<LegacyAlarm,storage::alarmBase,2> legacy;
  LegacyAlarm saved{};
  if(legacy.load(saved)){
    if(knownAlarm(saved.code)){
      alarm=fault.detail=saved.code;
      fault.limit=saved.code==2||saved.code==5?saved.limit:0;
    }else latchError=true;
  }
  latchError|=invalidSlot(legacy,0)||invalidSlot(legacy,1);
}
void clearAlarm(){
  clearing=true;
  if(!latch.step)persistAlarm({0,0,INT16_MIN,INT16_MIN,0,0,0});
}
void serviceAlarm(){
  if(!latch.step)return;
  latch.service();
  if(latch.step)return;
  if(latch.failed){latchError=true;clearing=false;return;}
  if(!clearing)return;
  if(reason(latch.pending.detail)||invalidSlot(latch,0)||invalidSlot(latch,1)){
    persistAlarm({0,0,INT16_MIN,INT16_MIN,0,0,0});
    return;
  }
  enqueue(Reset,alarm);
  alarm=0;latchError=clearing=false;resetComplete=true;
}
void loadJournal(){
  Entry last;
  journal.load(last);
  cleared=false;journalError=false;
  for(int slot=0;slot<capacity;slot++){
    Entry entry;
    if(invalidSlot(journal,slot))journalError=true;
    if(journal.read(slot,entry)&&entry.code==Cleared&&(!cleared||storage::newer(entry.seq,clearedAt))){
      clearedAt=entry.seq;cleared=true;
    }
  }
  next=size=0;
  airBad=waterBad=false;
  bootSeconds=0;lastSecond=millis();
  buzzer::clear();
  enqueue(Boot,resetFlags);
  buzzer::play(alarm?buzzer::Fault:buzzer::Boot,millis());
}
bool entryAt(int age,Entry& entry){
  if(journal.head<0)return false;
  for(int i=0;i<capacity;i++){
    int slot=(journal.head+capacity-i)%capacity;
    if(!journal.read(slot,entry))continue;
    if(cleared && !storage::newer(entry.seq,clearedAt))break;
    if(!age--)return true;
  }
  return false;
}
struct JournalPreview {
  Entry entry{};
  uint32_t generation=0;
  int age=-1,remaining=0,offset=0;
  bool found=false,pending=false;
  void update(int requested){
    if(age!=requested||generation!=journal.seq){
      age=requested;generation=journal.seq;remaining=age;offset=0;
      found=false;pending=journal.head>=0;
    }
    if(!pending||!storage::ready())return;
    for(byte read=0;read<4 && offset<capacity;read++){
      int slot=(journal.head+capacity-offset++)%capacity;
      if(!journal.read(slot,entry))continue;
      if(cleared&&!storage::newer(entry.seq,clearedAt)){pending=false;return;}
      if(!remaining--){found=true;pending=false;return;}
    }
    if(offset==capacity)pending=false;
  }
};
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
  if(!journal.step&&size){
    journal.start(queue[next]);next=(next+1)%6;--size;
  }
  if(journal.step){
    journal.service();
    if(!journal.step){
      journalError|=journal.failed;
      if(!journal.failed&&journal.pending.code==Cleared){cleared=true;clearedAt=journal.seq;}
      if(cleared && journal.seq-clearedAt>=capacity)cleared=false;
    }
  }
}
}
